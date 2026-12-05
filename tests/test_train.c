/*
 * Copyright (c) 2026 TSN Lab, Inc.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This file is part of TickLE. TickLE is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License, version 3, as published by the Free
 * Software Foundation. A proprietary license is also available on request - see README.md.
 */

// The packet train (tt_HEARTBEAT_FLAG_TRAIN; adaptive_pacing/DESIGN.md 28), through the mock HAL, built as rmw_tickle
// builds core:
//   - the estimator (ap_train_sample()): a first sample, an immediate drop, a bounded rise and a rise the median
//   confirms, the
//     recovery after a one-sample dip, an outlier too high, implausible samples, the least over one round's readers,
//     the guards that block rises when trains read too high, a believed prior;
//   - the reader (train_rx_note(), train_rx_close(), train_rx_take()): the span of a complete train in 8 us units, none
//   for a
//     lost, reordered, too long or stale one, a sequence wrap, one slot a writer;
//   - the writer on an ADAPTIVE link: the first 20 datagrams go back to back, the TRAIN HEARTBEAT names the 20th, the
//   rest is
//     paced after the train's debt; an answer sets the rate; an answer of 0 (an older reader), or one with no train
//     outstanding, changes nothing; three unanswered trains stop them for TRAIN_SKIP_SAMPLES samples; no train goes on
//     a link that is not ADAPTIVE;
//   - 2.3.0 (DESIGN.md 29): the loss-aware share, the loss estimate and the burst budget's AIMD; a burst after the
//   train
//     unpaced and not charged; a re-train at fragment 256 that the reader stamps by the fixed convention, and an
//     unanswered re-train counted apart from the head's trains; a reader that has answered a train is never skipped.

#define tt_MAX_BUFFER_LENGTH 65507
#define tt_LARGE_SAMPLES 1 // as rmw_tickle builds core

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <tickle/tickle.h>

#define TEST_COMMON_DEFINE_STORAGE
#include "test_common.h"
#define TEST_MOCK_DEFINE_STORAGE
#include "test_mock.h"

#ifndef TICKLE_C
#define TICKLE_C "../src/tickle.c"
#endif
#include TICKLE_C // NOLINT(bugprone-suspicious-include) -- whitebox

#define MBIT 1000000ULL
#define LINK_BROADCAST "10.0.0.255"
#define PEER_ID 9
#define PEER_IP 0x0a000009U
#define PEER_ENTITY 0x22220001U
#define MS_NS 1000000ULL

static struct tt_Context node;
static struct tt_TypeSupport topic;
static struct tt_Publisher pub;
static uint64_t pub_storage[(size_t)256U * 1024U / sizeof(uint64_t)];
static uint32_t sample_len;
static uint32_t buffers_out;

static bool within_pct(uint64_t value, uint64_t expected, uint64_t pct) {
    uint64_t slack = expected * pct / 100U;
    return value + slack >= expected && value <= expected + slack;
}

// ---- The estimator

static void new_pacer(struct ap_pacer* ap) {
    ap_init(ap, 100000ULL, 1000000000ULL, 0, 20U * MS_NS, 1538U);
}

// A sample of `bps` read over a span of 1 ms (long enough to be believed).
static bool sample(struct ap_pacer* ap, uint32_t round, uint64_t bps) {
    return ap_train_sample(ap, 10U * tt_SECOND, round, bps, 1U * MS_NS);
}

static void test_first_sample_sets_the_rate(void) {
    struct ap_pacer ap;
    new_pacer(&ap);
    EXPECT_TRUE(ap.state == AP_START);
    EXPECT_TRUE(sample(&ap, 1, 30U * MBIT));
    EXPECT_TRUE(ap.state == AP_CRUISE);
    EXPECT_EQ_U64(30U * MBIT, ap.train_est_bps);
    EXPECT_EQ_U64(30000000ULL, ap.rate_bps); // 100 % of the capacity
    EXPECT_EQ_U64(30000000ULL, ap_btlbw_bps(&ap));
    EXPECT_TRUE(ap.train_fresh_until_ns > 10U * tt_SECOND); // probes wait
}

static void test_a_drop_is_taken_at_once_and_a_rise_is_bounded(void) {
    struct ap_pacer ap;
    new_pacer(&ap);
    EXPECT_TRUE(sample(&ap, 1, 30U * MBIT));
    EXPECT_TRUE(sample(&ap, 2, 4U * MBIT)); // one train says the link fell: believed at once
    EXPECT_EQ_U64(4U * MBIT, ap.train_est_bps);
    EXPECT_EQ_U64(4000000ULL, ap.rate_bps);
    EXPECT_TRUE(sample(&ap, 3, 4U * MBIT));
    // A real step up: 4 -> 30. Median of (4, 4, 30) is 4: one train raises it by 1.5x only; the next agrees, and it is
    // taken.
    EXPECT_TRUE(sample(&ap, 4, 30U * MBIT));
    EXPECT_EQ_U64(6U * MBIT, ap.train_est_bps);
    EXPECT_TRUE(sample(&ap, 5, 30U * MBIT));
    EXPECT_EQ_U64(30U * MBIT, ap.train_est_bps);
    EXPECT_EQ_U64(30000000ULL, ap.rate_bps);
}

static void test_a_one_train_dip_recovers_at_the_next(void) {
    struct ap_pacer ap;
    new_pacer(&ap);
    EXPECT_TRUE(sample(&ap, 1, 30U * MBIT));
    EXPECT_TRUE(sample(&ap, 2, 30U * MBIT));
    EXPECT_TRUE(sample(&ap, 3, 4U * MBIT)); // the outlier, low: taken (an over-estimate is the dangerous one)
    EXPECT_EQ_U64(4U * MBIT, ap.train_est_bps);
    EXPECT_TRUE(sample(&ap, 4, 30U * MBIT)); // median of (30, 4, 30) is 30: back at once
    EXPECT_EQ_U64(30U * MBIT, ap.train_est_bps);
}

static void test_one_train_too_high_is_bounded(void) {
    struct ap_pacer ap;
    new_pacer(&ap);
    EXPECT_TRUE(sample(&ap, 1, 30U * MBIT));
    EXPECT_TRUE(sample(&ap, 2, 30U * MBIT));
    EXPECT_TRUE(sample(&ap, 3, 300U * MBIT)); // 10x: plausible, but alone it moves the estimate 1.5x at most
    EXPECT_EQ_U64(45U * MBIT, ap.train_est_bps);
    EXPECT_TRUE(sample(&ap, 4, 30U * MBIT));
    EXPECT_EQ_U64(30U * MBIT, ap.train_est_bps);
}

static void test_implausible_samples_are_not_read(void) {
    struct ap_pacer ap;
    new_pacer(&ap);
    EXPECT_TRUE(!ap_train_sample(&ap, 5U * tt_SECOND, 1, 30U * MBIT, 0));              // no span
    EXPECT_TRUE(!ap_train_sample(&ap, 5U * tt_SECOND, 1, 30U * MBIT, 8000U));          // under the clock's resolution
    EXPECT_TRUE(!ap_train_sample(&ap, 5U * tt_SECOND, 1, 30U * MBIT, 3U * tt_SECOND)); // a train that took 3 s
    EXPECT_TRUE(!ap_train_sample(&ap, 5U * tt_SECOND, 1, 0, 1U * MS_NS));              // no rate
    EXPECT_TRUE(!ap_train_sample(&ap, 5U * tt_SECOND, 1, 2000U * MBIT, 1U * MS_NS));   // above the line rate
    EXPECT_EQ_U64(0, ap.train_applied);
    EXPECT_TRUE(ap.state == AP_START);
    EXPECT_TRUE(sample(&ap, 1, 30U * MBIT));
    EXPECT_TRUE(!sample(&ap, 2, 600U * MBIT)); // more than 16x the last estimate
    EXPECT_EQ_U64(30U * MBIT, ap.train_est_bps);
    EXPECT_EQ_U64(6, ap.train_rejected);
}

static void test_the_least_over_a_rounds_readers(void) {
    struct ap_pacer ap;
    new_pacer(&ap);
    EXPECT_TRUE(sample(&ap, 1, 30U * MBIT));
    EXPECT_TRUE(sample(&ap, 2, 30U * MBIT));
    EXPECT_TRUE(sample(&ap, 2, 20U * MBIT)); // a second reader of the same sample reads less: the link's is the least
    EXPECT_EQ_U64(20U * MBIT, ap.train_est_bps);
    EXPECT_TRUE(sample(&ap, 2, 25U * MBIT)); // and a third that reads more does not raise it
    EXPECT_EQ_U64(20U * MBIT, ap.train_est_bps);
    EXPECT_EQ_U32(2, ap.train_hist_n);
}

static void test_trains_that_read_too_high_are_blocked(void) {
    struct ap_pacer ap;
    new_pacer(&ap);
    // A burst-forming link: every train reads the burst's line rate, and what is sent at it trips the guards.
    EXPECT_TRUE(sample(&ap, 1, 900U * MBIT));
    EXPECT_EQ_U64(900U * MBIT, ap.train_est_bps);
    ap.train_late_trips += 3;                 // guard trips after the train settled
    EXPECT_TRUE(sample(&ap, 2, 900U * MBIT)); // one sample after the guards tripped
    ap.train_late_trips += 3;                 // guard trips after the train settled
    EXPECT_TRUE(sample(&ap, 3, 900U * MBIT)); // two in a row: rises are blocked from now
    EXPECT_EQ_U32(AP_TRAIN_BLOCK_SAMPLES, ap.train_block);
    // The estimator finds the real rate by itself (the drop guard's reset); the train's reading no longer pushes it up.
    ap_filter_reset(&ap.bw, 28U * MBIT, ap.rounds);
    EXPECT_TRUE(sample(&ap, 4, 900U * MBIT));
    EXPECT_EQ_U64(28U * MBIT, ap_btlbw_bps(&ap)); // the train's 900 does not raise it
    // But a train that reads lower than that is still believed.
    EXPECT_TRUE(sample(&ap, 5, 10U * MBIT));
    EXPECT_EQ_U64(10000000ULL, ap_btlbw_bps(&ap));
    // And the block ends: AP_TRAIN_BLOCK_SAMPLES rounds on, a train rises again (by the bounded step).
    for (uint32_t round = 6; round < 6U + AP_TRAIN_BLOCK_SAMPLES; round++) {
        EXPECT_TRUE(sample(&ap, round, 10U * MBIT));
    }
    EXPECT_EQ_U32(0, ap.train_block);
}

static void test_a_believed_prior_is_corrected_only_when_wrong(void) {
    struct ap_pacer ap;
    ap_init(&ap, 100000ULL, 30U * MBIT, 0, 20U * MS_NS, 1538U); // a prior: 30 Mbit/s
    EXPECT_TRUE(ap.state == AP_ANCHOR);
    uint64_t rate = ap.rate_bps;
    EXPECT_TRUE(sample(&ap, 1, 29U * MBIT)); // agrees: nothing changes
    EXPECT_TRUE(ap.state == AP_ANCHOR);
    EXPECT_EQ_U64(rate, ap.rate_bps);
    EXPECT_TRUE(sample(&ap, 2, 10U * MBIT)); // a link a third of it: the prior is wrong
    EXPECT_TRUE(ap.state == AP_CRUISE);
    EXPECT_TRUE(within_pct(ap.rate_bps, 10500000ULL, 2));
}

static void test_a_train_stays_fresh_over_one_missed_one(void) {
    struct ap_pacer ap;
    new_pacer(&ap);
    EXPECT_TRUE(sample(&ap, 1, 30U * MBIT)); // applied at 10 s: fresh until 15 s
    EXPECT_EQ_U64(15U * tt_SECOND, ap.train_fresh_until_ns);
    ap_train_carry(&ap, 14U * tt_SECOND); // a sample at 14 s (its train will go unanswered): fresh through 19 s
    EXPECT_EQ_U64(19U * tt_SECOND, ap.train_fresh_until_ns);
    ap_train_carry(&ap, 18U * tt_SECOND); // a second: still within 10 s of the train
    EXPECT_EQ_U64(23U * tt_SECOND, ap.train_fresh_until_ns);
    ap_train_carry(&ap, 22U * tt_SECOND); // a third: 12 s after it - no longer carried
    EXPECT_EQ_U64(23U * tt_SECOND, ap.train_fresh_until_ns);
    struct ap_pacer none;
    new_pacer(&none);
    ap_train_carry(&none, 14U * tt_SECOND); // no train yet: nothing to carry
    EXPECT_EQ_U64(0, none.train_fresh_until_ns);
    none.train_est_bps = 30U * MBIT;
    none.train_applied_ns = 10U * tt_SECOND;
    none.train_block = 3U; // blocked trains hold nothing back
    ap_train_carry(&none, 14U * tt_SECOND);
    EXPECT_EQ_U64(0, none.train_fresh_until_ns);
}

static void test_no_train_is_no_change(void) {
    struct ap_pacer ap;
    new_pacer(&ap);
    EXPECT_EQ_U64(0, ap.train_est_bps);
    EXPECT_EQ_U64(0, ap.train_fresh_until_ns);
    EXPECT_EQ_U64(0, ap.train_samples);
}

// ---- The rig's smoke run (2026-11-28): what went wrong after a train, and its fixes

#define T_APPLY (10U * tt_SECOND)

static void test_a_round_reads_no_more_than_a_fresh_train(void) {
    // The round that holds a train delivers its burst at once: up to 1.5 x the rate, which the max filter took (43.5 on
    // a 30 Mbit/s train) and the rate followed into a queue.
    struct ap_pacer ap;
    new_pacer(&ap);
    EXPECT_TRUE(ap_train_sample(&ap, T_APPLY, 1, 30U * MBIT, 1U * MS_NS));
    ap.round_sent = 1000000U;
    ap.delivered = ap.round_delivered + 1000000U; // 1 MB in 50 ms: 160 Mbit/s, capped at 1.5 x the rate
    ap_end_round(&ap, T_APPLY + (50U * MS_NS));
    EXPECT_TRUE(ap_btlbw_bps(&ap) <= 30000000ULL);
    EXPECT_TRUE(ap.rate_bps <= 30000000ULL);
}

static void test_the_idle_before_the_first_publish_sets_no_btlbw(void) {
    // DESIGN.md 29.11, the rig's S2 1 MiB AUTO (2e200dcf, settle round 2): the context starts, its first publish comes
    // 2 s later, and the first round - 41 units sent, 4 shown held 62 ms on - read 23 kbit/s over the 2 s. BtlBw was 0
    // and took it. An application-limited round no longer sets BtlBw from nothing: START goes on at its rate.
    struct ap_pacer ap;
    ap_init(&ap, 100000ULL, 1000000000ULL, 0, 40U * MS_NS, 1538U);
    uint64_t now = tt_SECOND;
    ap_on_feedback(&ap, now, 0, 0); // the round starts at the context's start
    now = 3U * tt_SECOND;
    for (uint32_t unit = 0; unit < 41U; unit++) {
        ap_note_send(&ap, now, 1538U, false);
        ap_note_data_sent(&ap, now, 1538U, 1U);
        now += 1538000ULL; // 8 Mbit/s
    }
    now = (3U * tt_SECOND) + (62U * MS_NS);
    ap_on_feedback(&ap, now, 4U, 4U);
    EXPECT_EQ_U64(0, ap_btlbw_bps(&ap));
    EXPECT_TRUE(ap.state == AP_START);
    EXPECT_EQ_U64(8000000ULL, ap.rate_bps);
}

static void test_starts_overshoot_cut_stops_at_a_quarter_of_the_start_rate(void) {
    // DESIGN.md 29.11: the round after it went on repairs and read 150 kbit/s (repairs on their way not counted held);
    // START's overshoot cut took the rate to 100 kbit/s and it sat there 17 s. The cut now stops at 8 / 4 = 2 Mbit/s.
    struct ap_pacer ap;
    ap_init(&ap, 100000ULL, 1000000000ULL, 0, 40U * MS_NS, 1538U);
    EXPECT_TRUE(ap.state == AP_START);
    ap.round_sent = 126000U;
    ap.round_repair = 80000U;
    struct ap_round round = {.sample_bps = 150000ULL};
    uint64_t lowered = ap_drop_guard(&ap, &round, 23000ULL);
    EXPECT_TRUE(ap.state == AP_CRUISE);
    EXPECT_EQ_U64(ap_start_rate_bps(&ap) / AP_START_CUT_FLOOR_DIV, lowered);
    // In CRUISE the drop guard still goes under it on a link that is slower.
    ap.round_sent = 126000U;
    ap.round_repair = 80000U;
    EXPECT_TRUE(ap_drop_guard(&ap, &round, lowered) < lowered);
}

// A START pacer on a 12 ms path (the rig's S1 1 MiB AUTO, DESIGN.md 29.12) that has read 4.05 Mbit/s, rate 8 Mbit/s.
static void s1_start(struct ap_pacer* ap, uint64_t now) {
    ap_init(ap, 100000ULL, 1000000000ULL, 0, 12U * MS_NS, 1538U);
    ap_filter_put(&ap->rtt, 12U * MS_NS, now);
    ap_filter_reset(&ap->bw, 4048000ULL, ap->rounds);
    ap->prev_round_bps = 4048000ULL;
    ap->rate_bps = 8000000ULL;
    ap_round_begin(ap, now);
}

// A round of `ms` that delivered `bytes` and sent `sent`, `repair` of it repairs.
static void s1_round(struct ap_pacer* ap, uint64_t now, uint64_t ms, uint64_t bytes, uint64_t sent, uint64_t repair) {
    ap->round_sent = sent;
    ap->round_repair = repair;
    ap->delivered = ap->round_delivered + bytes;
    ap_end_round(ap, now + (ms * MS_NS));
}

static void test_start_takes_no_reading_while_its_queue_builds(void) {
    // S1 replay: 26 kB in 27 ms (7.7 Mbit/s on a 4 Mbit/s link) at a 93 ms round trip on a 12 ms path - the queue START
    // built. The reading is not taken and the rate does not rise; the round counts as a stall (DESIGN.md 29.15).
    struct ap_pacer ap;
    uint64_t now = 10U * tt_SECOND;
    s1_start(&ap, now);
    ap.recent_rtt[0] = 93U * MS_NS;
    ap.recent_n = 1U;
    s1_round(&ap, now, 27U, 26146U, 30892U, 0U);
    EXPECT_EQ_U64(4048000ULL, ap_btlbw_bps(&ap));
    EXPECT_EQ_U64(8000000ULL, ap.rate_bps);
    EXPECT_EQ_U32(1U, ap.stalls);
    EXPECT_TRUE(ap.state == AP_START);
}

static void test_a_distrusted_start_ends_at_an_estimate(void) {
    // S2 1 MiB AUTO replay (aa394c1e, DESIGN.md 29.15): START with no estimate after the 2 s idle; every round reads
    // 3.8-9.3 Mbit/s on a 4 Mbit/s link while the newest round trip is 88 ms on a 41 ms path - all distrusted, so
    // START held 8 Mbit/s for 1.7 s and the first sample took 9.3 s. Now the first distrusted round gives an estimate
    // (at most half the rate), and three end START there. What CRUISE reads after that is taken as before: the rule
    // tried for it could not hold to a fresh round trip on the rig's S1 (DESIGN.md 29.15).
    struct ap_pacer ap;
    uint64_t now = 10U * tt_SECOND;
    ap_init(&ap, 100000ULL, 1000000000ULL, 0, 41U * MS_NS, 1538U);
    ap_filter_put(&ap.rtt, 41U * MS_NS, now);
    ap.recent_rtt[0] = 88U * MS_NS;
    ap.recent_n = 1U;
    ap_round_begin(&ap, now);
    static const uint64_t bytes[5] = {24600U, 40000U, 26000U, 47600U, 40000U}; // 3.8, 4.4, 4.1, 9.3, 7.6 Mbit/s
    static const uint64_t ms[5] = {52U, 73U, 51U, 41U, 42U};
    for (uint32_t round = 0; round < 5U; round++) {
        s1_round(&ap, now, ms[round], bytes[round], 52000U, 0U);
        now += ms[round] * MS_NS;
        ap_round_begin(&ap, now);
        if (round == 2U) {
            EXPECT_TRUE(ap.state == AP_CRUISE);
            EXPECT_TRUE(ap_btlbw_bps(&ap) <= 4000000ULL);
            EXPECT_TRUE(ap.rate_bps <= 4000000ULL);
        }
    }
}

static void test_start_does_not_rise_on_a_jump_while_repairs_are_about(void) {
    // No round trip says queue, but the round went on repairs and read 1.9 x the last: no rise.
    struct ap_pacer ap;
    uint64_t now = 10U * tt_SECOND;
    s1_start(&ap, now);
    s1_round(&ap, now, 27U, 26146U, 30892U, 6000U);
    EXPECT_EQ_U64(4048000ULL, ap_btlbw_bps(&ap));
    EXPECT_EQ_U64(8000000ULL, ap.rate_bps);
    // the same reading with no repair about is a growth START acts on
    s1_start(&ap, now);
    ap.last_repair_ns = 0;
    s1_round(&ap, now, 27U, 26146U, 30892U, 0U);
    EXPECT_TRUE(ap_btlbw_bps(&ap) > 7000000ULL);
}

static void test_one_drain_cuts_btlbw_no_lower_than_half(void) {
    // S1 replay, the drain: round trips of 175 ms on a 12 ms path - the queue START built, then the recovery of what it
    // lost - tripped the queue guard again and again, each trip cutting BtlBw to the round's delivery (0.6-0.8 Mbit/s
    // of 4, for 10 s). Trips within one drain now cut it no lower than half where the drain began.
    struct ap_pacer ap;
    uint64_t now = 20U * tt_SECOND;
    s1_start(&ap, now);
    ap.state = AP_CRUISE;
    ap.recent_rtt[0] = 175U * MS_NS;
    ap.recent_rtt[1] = 175U * MS_NS;
    ap.recent_n = 2U;
    for (uint32_t trip = 0; trip < 6U; trip++) {
        ap_round_begin(&ap, now);
        ap.delivered = ap.round_delivered + 2000U; // 2 kB in 50 ms: 0.32 Mbit/s
        now += 50U * MS_NS;
        for (uint32_t over = 0; over < AP_QUEUE_TRIPS; over++) {
            ap_queue_guard(&ap, now);
        }
        EXPECT_TRUE(ap.draining);
    }
    EXPECT_EQ_U64(6U, ap.queue_trips);
    EXPECT_TRUE(ap_btlbw_bps(&ap) >= 4048000ULL / AP_DRAIN_FLOOR_DIV);
}

static void test_a_trains_own_units_are_not_the_queue_guards(void) {
    for (int marked = 1; marked >= 0; marked--) {
        struct ap_pacer ap;
        new_pacer(&ap);
        ap_filter_put(&ap.rtt, 10U * MS_NS, 0);
        ap.rtt_samples = 3;
        if (marked != 0) {
            ap_note_train_units(&ap, 16);
        }
        for (uint32_t i = 0; i < 16; i++) {
            ap_note_data_sent(&ap, T_APPLY, 1538U, 1U);
        }
        for (uint32_t i = 0; i < 16; i++) { // each waits behind the ones before it: a queue the train itself made
            ap_note_held_units(&ap, T_APPLY + (10U * MS_NS) + ((uint64_t)i * 4U * MS_NS), i + 1U, 1U);
        }
        if (marked != 0) {
            EXPECT_EQ_U32(0, ap.recent_n);
            EXPECT_EQ_U64(0, ap.queue_trips);
        } else {
            EXPECT_TRUE(ap.recent_n > 0); // the control: the same round trips, not a train's, are the guard's
        }
    }
}

static void test_guard_trips_while_the_train_settles_do_not_count(void) {
    struct ap_pacer ap;
    new_pacer(&ap);
    EXPECT_TRUE(ap_train_sample(&ap, T_APPLY, 1, 30U * MBIT, 1U * MS_NS));
    ap_filter_put(&ap.rtt, 10U * MS_NS, T_APPLY);
    ap.rtt_samples = 3;
    ap.recent_rtt[0] = 100U * MS_NS;
    ap.recent_rtt[1] = 100U * MS_NS;
    ap.recent_n = 2;
    for (uint32_t i = 0; i < AP_QUEUE_TRIPS; i++) {
        ap_queue_guard(&ap, T_APPLY + (50U * MS_NS)); // the train's own queue, draining
    }
    EXPECT_EQ_U64(1, ap.queue_trips);
    EXPECT_EQ_U64(0, ap.train_late_trips);
    for (uint32_t i = 0; i < AP_QUEUE_TRIPS; i++) {
        ap_queue_guard(&ap, T_APPLY + tt_SECOND); // a queue a second on is the rate's
    }
    EXPECT_EQ_U64(1, ap.train_late_trips);
}

static void test_a_collapsed_rate_is_lifted_by_the_next_train(void) {
    struct ap_pacer ap;
    new_pacer(&ap);
    EXPECT_TRUE(sample(&ap, 1, 30U * MBIT));
    // The guards pull BtlBw and the rate down to 0.5 Mbit/s; the next train reads the link again.
    ap_filter_reset(&ap.bw, 500000U, ap.rounds);
    ap.rate_bps = 500000U;
    EXPECT_TRUE(sample(&ap, 2, 30U * MBIT));
    EXPECT_EQ_U64(30000000ULL, ap_btlbw_bps(&ap));
    EXPECT_EQ_U64(30000000ULL, ap.rate_bps);
    // And the bound against implausible rises is the most the recent trains said, not a collapsed estimate.
    ap.train_est_bps = 500000U;
    EXPECT_TRUE(sample(&ap, 3, 30U * MBIT));
}

static void test_the_floor_holds_only_a_train_the_link_confirmed(void) {
    struct ap_pacer ap;
    new_pacer(&ap);
    EXPECT_TRUE(ap_train_sample(&ap, T_APPLY, 1, 30U * MBIT, 1U * MS_NS));
    EXPECT_EQ_U64(100000U, ap_clamp_rate(&ap, 100000U)); // not confirmed: the floor is the link's own
    // A round after the train settled delivers 20 Mbit/s (more than half of 30): confirmed.
    uint64_t start = T_APPLY + tt_SECOND;
    ap_round_begin(&ap, start);
    ap.round_sent = 250000U;
    ap.delivered = ap.round_delivered + 250000U;
    ap_end_round(&ap, start + (100U * MS_NS));
    EXPECT_TRUE(ap.train_confirmed);
    EXPECT_EQ_U64(5000000ULL, ap_clamp_rate(&ap, 100000U)); // a quarter of what it delivered (20), not of 30
    ap.round_end_ns = ap.train_fresh_until_ns;              // the train is no longer fresh
    EXPECT_EQ_U64(100000U, ap_clamp_rate(&ap, 100000U));
}

static void test_trips_on_a_link_that_delivered_the_train_do_not_block(void) {
    // The rig's second smoke (S1): the estimator's own queue tripped the guards after trains that read the link right,
    // and blocked them; the rate then could not come back.
    struct ap_pacer ap;
    new_pacer(&ap);
    uint64_t now = T_APPLY;
    for (uint32_t round = 1; round <= 4; round++) {
        EXPECT_TRUE(ap_train_sample(&ap, now, round, 4U * MBIT, 1U * MS_NS));
        ap_round_begin(&ap, now + tt_SECOND);
        ap.round_sent = 50000U;
        ap.delivered = ap.round_delivered + 50000U; // 4 Mbit/s for 100 ms: what the train said
        ap_end_round(&ap, now + tt_SECOND + (100U * MS_NS));
        ap.train_late_trips += 5;
        now += 4U * tt_SECOND;
    }
    EXPECT_TRUE(ap.train_confirmed);
    EXPECT_EQ_U32(0, ap.train_block);
}

static void test_the_floor_follows_a_lower_train_not_a_collapse(void) {
    struct ap_pacer ap;
    new_pacer(&ap);
    EXPECT_TRUE(ap_train_sample(&ap, T_APPLY, 1, 30U * MBIT, 1U * MS_NS));
    ap_round_begin(&ap, T_APPLY + tt_SECOND);
    ap.round_sent = 350000U;
    ap.delivered = ap.round_delivered + 350000U; // 28 Mbit/s
    ap_end_round(&ap, T_APPLY + tt_SECOND + (100U * MS_NS));
    EXPECT_EQ_U64(7000000ULL, ap_clamp_rate(&ap, 100000U));
    // The guards cut and rounds deliver 0.5 Mbit/s: the floor stays what the link delivered.
    ap_round_begin(&ap, T_APPLY + (2U * tt_SECOND));
    ap.round_sent = 6250U;
    ap.delivered = ap.round_delivered + 6250U;
    ap_end_round(&ap, T_APPLY + (2U * tt_SECOND) + (100U * MS_NS));
    EXPECT_EQ_U64(7000000ULL, ap_clamp_rate(&ap, 100000U));
    // A train that reads 4 Mbit/s lowers it: the link fell.
    EXPECT_TRUE(ap_train_sample(&ap, T_APPLY + (4U * tt_SECOND), 2, 4U * MBIT, 1U * MS_NS));
    EXPECT_EQ_U64(1000000ULL, ap_clamp_rate(&ap, 100000U));
}

static void test_blocked_trains_hold_nothing_back(void) {
    struct ap_pacer ap;
    new_pacer(&ap);
    EXPECT_TRUE(sample(&ap, 1, 900U * MBIT));
    ap.train_late_trips += 3;
    EXPECT_TRUE(sample(&ap, 2, 900U * MBIT));
    ap.train_late_trips += 3;
    EXPECT_TRUE(sample(&ap, 3, 900U * MBIT));
    EXPECT_TRUE(ap.train_block != 0);
    EXPECT_EQ_U64(0, ap.train_fresh_until_ns); // no cap, floor or probe hold from trains that read too high
}

// ---- The reader

static struct tt_Context rx;

static void rx_reset(void) {
    memset(&rx, 0, sizeof(rx));
    test_mock_reset();
    test_mock_now = 100U * tt_SECOND;
}

// Fragments 0 .. count-1 of a sample whose first fragment has seq_no `base`, `gap_us` apart.
static void rx_train(uint8_t source, uint32_t entity, uint32_t base, uint32_t count, uint64_t gap_ns) {
    uint64_t t0 = test_mock_now;
    for (uint32_t i = 0; i < count; i++) {
        test_mock_now = t0 + (i * gap_ns);
        train_rx_note(&rx, source, entity, base + i, i);
    }
}

static void test_reader_span_of_a_complete_train(void) {
    rx_reset();
    rx_train(5, 0x77, 100, 20, 50000ULL); // 19 gaps of 50 us: 950 us = 118.75 units of 8 us
    train_rx_close(&rx, 5, 0x77, 119);
    EXPECT_EQ_U32(119, train_rx_take(&rx, 5, 0x77));
    EXPECT_EQ_U32(0, train_rx_take(&rx, 5, 0x77)); // once
}

static void test_reader_gives_none_for_a_bad_train(void) {
    rx_reset();
    // one fragment missing in the middle: answered, its span scaled by 19 / 18 (950 us -> 1,002.8 us = 125 units of 8)
    uint64_t t0 = test_mock_now;
    for (uint32_t i = 0; i < 20; i++) {
        if (i != 7U) {
            test_mock_now = t0 + (i * 50000ULL);
            train_rx_note(&rx, 5, 0x77, 100 + i, i);
        }
    }
    train_rx_close(&rx, 5, 0x77, 119);
    EXPECT_EQ_U32(125, train_rx_take(&rx, 5, 0x77));
    // two missing, or the last: none
    static const uint32_t gaps[2][2] = {{7U, 11U}, {19U, 19U}};
    for (uint32_t g = 0; g < 2U; g++) {
        rx_reset();
        t0 = test_mock_now;
        for (uint32_t i = 0; i < 20; i++) {
            if (i != gaps[g][0] && i != gaps[g][1]) {
                test_mock_now = t0 + (i * 50000ULL);
                train_rx_note(&rx, 5, 0x77, 100 + i, i);
            }
        }
        train_rx_close(&rx, 5, 0x77, 119);
        EXPECT_EQ_U32(0, train_rx_take(&rx, 5, 0x77));
    }
    // reordered: fragment 9 stamped before fragment 8
    rx_reset();
    t0 = test_mock_now;
    for (uint32_t i = 0; i < 20; i++) {
        test_mock_now = t0 + (i * 50000ULL) - (i == 9U ? 100000ULL : 0U);
        train_rx_note(&rx, 5, 0x77, 100 + i, i);
    }
    train_rx_close(&rx, 5, 0x77, 119);
    EXPECT_EQ_U32(0, train_rx_take(&rx, 5, 0x77));
    // a train longer than the stamps kept, and one of a single datagram
    rx_reset();
    rx_train(5, 0x77, 100, tt_TRAIN_MAX_K, 50000ULL);
    train_rx_close(&rx, 5, 0x77, 100 + tt_TRAIN_MAX_K); // names one past the last kept
    EXPECT_EQ_U32(0, train_rx_take(&rx, 5, 0x77));
    train_rx_close(&rx, 5, 0x77, 100); // K = 1
    EXPECT_EQ_U32(0, train_rx_take(&rx, 5, 0x77));
    train_rx_close(&rx, 5, 0x77, 100 + tt_TRAIN_MAX_K - 1U); // the longest kept: fine
    EXPECT_TRUE(train_rx_take(&rx, 5, 0x77) != 0);
    // never heard of this writer
    train_rx_close(&rx, 6, 0x77, 119);
    EXPECT_EQ_U32(0, train_rx_take(&rx, 6, 0x77));
}

static void test_reader_span_is_stale_after_a_second_and_saturates(void) {
    rx_reset();
    rx_train(5, 0x77, 100, 20, 50000ULL);
    train_rx_close(&rx, 5, 0x77, 119);
    test_mock_now += 2U * tt_SECOND;
    EXPECT_EQ_U32(0, train_rx_take(&rx, 5, 0x77));
    rx_reset();
    rx_train(5, 0x77, 100, 20, 40000000ULL); // 19 x 40 ms = 760 ms = 95,000 units: saturates
    train_rx_close(&rx, 5, 0x77, 119);
    EXPECT_EQ_U32(UINT16_MAX, train_rx_take(&rx, 5, 0x77));
}

static void test_reader_sequence_wrap_and_new_samples(void) {
    rx_reset();
    rx_train(5, 0x77, 0xFFFFFFF5U, 20, 50000ULL); // seq_no wraps inside the train
    train_rx_close(&rx, 5, 0x77, 0xFFFFFFF5U + 19U);
    EXPECT_EQ_U32(119, train_rx_take(&rx, 5, 0x77));
    // A new sample's fragment 0 starts over: the HEARTBEAT of the old train, arriving late, finds none.
    rx_train(5, 0x77, 500, 3, 50000ULL);
    train_rx_close(&rx, 5, 0x77, 0xFFFFFFF5U + 19U);
    EXPECT_EQ_U32(0, train_rx_take(&rx, 5, 0x77));
    // Fragments of a sample whose fragment 0 was not seen are not stamped.
    train_rx_note(&rx, 5, 0x77, 901, 1);
    train_rx_close(&rx, 5, 0x77, 901);
    EXPECT_EQ_U32(0, train_rx_take(&rx, 5, 0x77));
}

static void test_reader_keeps_a_slot_a_writer(void) {
    rx_reset();
    for (uint32_t w = 0; w < tt_TRAIN_RX_WRITERS; w++) {
        rx_train((uint8_t)(10 + w), 0x100 + w, 100, 20, 50000ULL);
    }
    for (uint32_t w = 0; w < tt_TRAIN_RX_WRITERS; w++) {
        train_rx_close(&rx, (uint8_t)(10 + w), 0x100 + w, 119);
    }
    for (uint32_t w = 0; w < tt_TRAIN_RX_WRITERS; w++) {
        EXPECT_EQ_U32(119, train_rx_take(&rx, (uint8_t)(10 + w), 0x100 + w));
    }
    rx_train(99, 0x999, 100, 20, 50000ULL); // a fifth writer takes a slot (round robin), the table stays consistent
    train_rx_close(&rx, 99, 0x999, 119);
    EXPECT_EQ_U32(119, train_rx_take(&rx, 99, 0x999));
}

static void test_reader_stamps_a_retrain_at_fragment_256(void) {
    rx_reset();
    uint64_t t0 = test_mock_now;
    for (uint32_t i = 0; i < 300U; i++) { // a sample's fragments 0..299, 50 us apart, the first at seq_no 1000
        test_mock_now = t0 + (i * 50000ULL);
        train_rx_note(&rx, 5, 0x77, 1000U + i, i);
    }
    train_rx_close(&rx, 5, 0x77, 1000U + 256U + 19U); // a re-train of 20 from fragment 256
    EXPECT_EQ_U32(119, train_rx_take(&rx, 5, 0x77));  // 19 gaps of 50 us, as a head train's
    train_rx_close(&rx, 5, 0x77, 1000U + 19U);        // the head's fragments are no longer the slot's: none
    EXPECT_EQ_U32(0, train_rx_take(&rx, 5, 0x77));
}

// ---- 2.3.0: the loss-aware share, the loss estimate, the burst budget

static void test_the_loss_aware_share(void) {
    EXPECT_EQ_U32(AP_TRAIN_RATE_PCT, ap_loss_share_pct(0, false));
    EXPECT_EQ_U32(101, ap_loss_share_pct(10000U, false)); // 1 %: 100 / 0.99
    EXPECT_EQ_U32(105, ap_loss_share_pct(50000U, false));
    EXPECT_EQ_U32(105, ap_loss_share_pct(600000U, false));             // read at most 5 %
    EXPECT_EQ_U32(AP_TRAIN_RATE_PCT, ap_loss_share_pct(50000U, true)); // a guard tripped: the loss was the queue's
    struct ap_pacer ap;
    new_pacer(&ap);
    ap.train_pct = 105U;
    EXPECT_TRUE(sample(&ap, 1, 30U * MBIT));
    EXPECT_TRUE(within_pct(ap.rate_bps, 31500000ULL, 1));
}

static void test_the_loss_estimate(void) {
    EXPECT_EQ_U32(10000, ap_loss_ewma(0, 1, 100));      // the first sample is taken
    EXPECT_EQ_U32(15000, ap_loss_ewma(10000U, 3, 100)); // then a quarter of each
    EXPECT_EQ_U32(10000, ap_loss_ewma(10000U, 5, 10));  // too short a paced part says nothing
    EXPECT_EQ_U32(AP_PPM, ap_loss_ewma(0, 500, 100));   // more asked for than sent (repairs of repairs): all of it
}

static void test_the_burst_budget(void) {
    EXPECT_EQ_U32(24, ap_burst_next(0, 16, 0, 16, 0));       // a whole head: one step up from the train
    EXPECT_EQ_U32(40, ap_burst_next(32, 16, 1, 32, 0));      // one loss is random loss's
    EXPECT_EQ_U32(20, ap_burst_next(40, 16, 2, 40, 0));      // two halve it
    EXPECT_EQ_U32(16, ap_burst_next(20, 16, 5, 20, 0));      // never under the train
    EXPECT_EQ_U32(58, ap_burst_next(50, 16, 2, 50, 10000U)); // 1 % of 50, twice, and one: 2 is random
    EXPECT_EQ_U32(AP_BURST_MAX, ap_burst_next(AP_BURST_MAX, 16, 0, 100, 0));
}

// ---- The writer on an ADAPTIVE link

static struct tt_InitOptions one_link(uint8_t profile) {
    struct tt_InitOptions opts;
    memset(&opts, 0, sizeof(opts));
    opts.net.links[0] = (struct tt_LinkOptions) {.broadcast = LINK_BROADCAST, .profile = profile};
    opts.net.link_count = 1;
    return opts;
}

static void mock_setup(void) {
    test_mock_reset();
    test_mock_now = 5 * tt_SECOND;
    test_mock_node_id = 7;
    test_mock_link_resolves = true;
    test_mock_link_addr = 0x0a000007U;
    test_mock_link_netmask = 0xffffff00U;
    test_mock_link_mtu = -1;
}

static int32_t sized_encode_size(struct tt_Data* data) {
    (void)data;
    return (int32_t)sample_len;
}

static int32_t sized_encode(struct tt_Data* data, uint8_t* payload, uint32_t len) {
    (void)data;
    memset(payload, 0x5A, len);
    return (int32_t)len;
}

static void* test_acquire(void* user, uint32_t bytes) {
    (void)user;
    buffers_out++;
    return malloc(bytes);
}

static void test_release(void* user, void* buffer) {
    (void)user;
    buffers_out--;
    free(buffer);
}

static bool large_unsent(void) {
    for (uint32_t i = 0; i < pub.large_count; i++) {
        if (!large_record_at(&pub, i)->sent) {
            return true;
        }
    }
    return false;
}

static void run_until_sent(void) {
    uint64_t give_up = test_mock_now + (120ULL * tt_SECOND);
    uint32_t entries = 0;
    while (large_unsent() && test_mock_now < give_up && entries < 1000000U) {
        uint64_t next = 0;
        bool has_next = false;
        if (!sched_next_time(&node, &next)) {
            break;
        }
        test_mock_now = next > test_mock_now ? next : test_mock_now;
        while (entries < 1000000U && run_due_entry(&node, test_mock_now, &has_next, &next)) {
            entries++;
        }
    }
}

enum sent_kind { SENT_OTHER, SENT_FRAGMENT, SENT_HEARTBEAT };
struct sent {
    uint64_t at_ns;
    uint8_t kind;
    uint8_t flags;
    uint32_t seq_no; // a HEARTBEAT's last_seq_no
};
static struct sent sent_log[1024];
static uint32_t sent_n;

static void capture(const void* buf, size_t len) {
    const uint8_t* bytes = buf;
    if (sent_n >= sizeof(sent_log) / sizeof(sent_log[0]) || len < 8U) {
        return;
    }
    bool single = bytes[0] == tt_SINGLE_MARKER_LE || bytes[0] == tt_SINGLE_MARKER_BE;
    uint8_t type = single ? bytes[3] : bytes[4];
    struct sent* entry = &sent_log[sent_n++];
    *entry = (struct sent) {.at_ns = test_mock_now};
    if (type == tt_SUBMESSAGE_TYPE_FRAG_FIRST_L || type == tt_SUBMESSAGE_TYPE_FRAG_CONT_L) {
        entry->kind = SENT_FRAGMENT;
    } else if (type == tt_SUBMESSAGE_TYPE_HEARTBEAT) {
        const struct tt_HeartbeatHeader* beat =
            (const struct tt_HeartbeatHeader*)(bytes + (single ? sizeof(struct tt_SingleHeader)
                                                               : sizeof(struct tt_Header) +
                                                                     sizeof(struct tt_SubmessageHeader)));
        entry->kind = SENT_HEARTBEAT;
        entry->flags = beat->flags;
        entry->seq_no = beat->last_seq_no;
    }
}

static void create_adaptive_with(uint8_t rate_control, uint8_t fragmentation) {
    struct tt_InitOptions opts = one_link(tt_LINK_PROFILE_WIFI);
    opts.net.links[0].rate_control = rate_control;
    opts.net.large_fragmentation = fragmentation;
    mock_setup();
    memset(&node, 0, sizeof(node));
    EXPECT_EQ_INT(tt_RET_OK, tt_Context_create_with(&node, &opts));
    memset(&topic, 0, sizeof(topic));
    topic.name = "train_topic";
    topic.data_size = 8;
    topic.data_encode_size = sized_encode_size;
    topic.data_encode = sized_encode;
    struct tt_QosProfile reliable = {.history = {.kind = tt_QOS_HISTORY_KEEP_LAST, .depth = 2},
                                     .reliability = {.kind = tt_QOS_RELIABILITY_RELIABLE}};
    size_t storage = tt_Publisher_storage_size(&topic, &reliable);
    EXPECT_TRUE(storage <= sizeof(pub_storage));
    struct tt_PublisherOptions unbatched = {.batching = tt_SWITCH_OFF};
    EXPECT_EQ_INT(tt_RET_OK, tt_Node_create_publisher(tt_Context_default_node(&node), &pub, &topic, "train", &reliable,
                                                      &unbatched, storage != 0 ? pub_storage : NULL, storage));
    EXPECT_EQ_INT(tt_RET_OK, tt_Context_set_large_buffers(&node, test_acquire, test_release, NULL));
    (void)upsert_peer(pub.peers, PEER_ID, PEER_IP, 8282);
    struct tt_PeerAck* ack = claim_peer_ack(&pub, PEER_ID, PEER_ENTITY);
    EXPECT_TRUE(ack != NULL);
    sample_len = 256U * 1024U;
    sent_n = 0;
    test_mock_send_hook = capture;
}

static void create_adaptive(uint8_t rate_control) {
    create_adaptive_with(rate_control,
                         tt_LARGE_FRAGMENTATION_MTU); // MTU units from the first sample: no hybrid measurement
}

static void destroy_adaptive(void) {
    test_mock_send_hook = NULL;
    EXPECT_EQ_INT(tt_RET_OK, tt_Context_destroy(&node));
    EXPECT_EQ_U32(0, buffers_out);
}

static void publish_and_send(void) {
    uint8_t data[8] = {0};
    EXPECT_EQ_INT(tt_RET_OK, tt_Publisher_publish(&pub, (struct tt_Data*)data));
    run_until_sent();
    EXPECT_TRUE(!large_unsent());
}

// As run_until_sent(), answering the reader's open train between events as a reader at `bps` would - all of them, or
// (heads_only) a sample's head trains only, as an older reader does.
static uint16_t span_for(const struct tt_PeerAck* ack, uint64_t bps);
static void run_until_sent_answering(uint64_t bps, bool heads_only) {
    struct tt_PeerAck* ack = find_peer_ack(&pub, PEER_ID, PEER_ENTITY);
    uint64_t give_up = test_mock_now + (120ULL * tt_SECOND);
    uint32_t entries = 0;
    while (large_unsent() && test_mock_now < give_up && entries < 1000000U) {
        if (ack != NULL && ack->train_open && !(heads_only && ack->train_retrain)) {
            rate_acknack(&node, PEER_IP, PEER_ID, ack, ack->train_seq + 1U, ack->train_seq + 1U, span_for(ack, bps));
        }
        uint64_t next = 0;
        bool has_next = false;
        if (!sched_next_time(&node, &next)) {
            break;
        }
        test_mock_now = next > test_mock_now ? next : test_mock_now;
        if (run_due_entry(&node, test_mock_now, &has_next, &next)) {
            entries++;
        }
    }
}

static void publish_answering(uint64_t bps, bool heads_only) {
    uint8_t data[8] = {0};
    EXPECT_EQ_INT(tt_RET_OK, tt_Publisher_publish(&pub, (struct tt_Data*)data));
    run_until_sent_answering(bps, heads_only);
    EXPECT_TRUE(!large_unsent());
}

static uint32_t count_trains(void) {
    uint32_t trains = 0;
    for (uint32_t i = 0; i < sent_n; i++) {
        trains += sent_log[i].kind == SENT_HEARTBEAT && (sent_log[i].flags & tt_HEARTBEAT_FLAG_TRAIN) != 0 ? 1U : 0U;
    }
    return trains;
}

static void test_the_first_datagrams_go_back_to_back_then_a_train_heartbeat(void) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    uint32_t first_seq = pub.seq_no + 1U;
    publish_and_send();
    // The first 16 fragments carry one send time (one batch, past the bucket), the 16th is followed by the HEARTBEAT.
    uint32_t fragments = 0;
    uint32_t heartbeat_at = UINT32_MAX;
    for (uint32_t i = 0; i < sent_n && heartbeat_at == UINT32_MAX; i++) {
        if (sent_log[i].kind == SENT_FRAGMENT) {
            fragments++;
        } else if (sent_log[i].kind == SENT_HEARTBEAT && (sent_log[i].flags & tt_HEARTBEAT_FLAG_TRAIN) != 0) {
            heartbeat_at = i;
        }
    }
    EXPECT_TRUE(heartbeat_at != UINT32_MAX);
    EXPECT_EQ_U32(16, fragments);
    EXPECT_EQ_U32(0, sent_log[heartbeat_at].flags & tt_HEARTBEAT_FLAG_FINAL); // a reply is required
    EXPECT_EQ_U32(first_seq + 15U, sent_log[heartbeat_at].seq_no);
    EXPECT_EQ_U64(sent_log[0].at_ns, sent_log[heartbeat_at - 1U].at_ns); // back to back: no pacing wait between
    EXPECT_EQ_U32(1, count_trains());
    // The rest is paced after the train's debt: its first datagram waits for the 16 before it at the start rate.
    uint32_t after = heartbeat_at + 1U;
    while (after < sent_n && sent_log[after].kind != SENT_FRAGMENT) {
        after++;
    }
    EXPECT_TRUE(after < sent_n);
    // The link's first train: the rest waits for its answer, here none (no reader), for TRAIN_WAIT_NS.
    EXPECT_TRUE(sent_log[after].at_ns >= sent_log[0].at_ns + TRAIN_WAIT_NS - TRAIN_POLL_NS);
    EXPECT_TRUE(node.rate[0].train_waited);
    // The reader's train is outstanding, with its length and the datagram's wire size.
    struct tt_PeerAck* ack = find_peer_ack(&pub, PEER_ID, PEER_ENTITY);
    EXPECT_TRUE(ack != NULL && ack->train_open);
    EXPECT_EQ_U32(16, ack->train_k);
    EXPECT_TRUE(ack->train_wire > 1400U);
    destroy_adaptive();
}

// The span (in 8 us units) a reader would report for a link of `bps`, for the outstanding train of `ack`.
static uint16_t span_for(const struct tt_PeerAck* ack, uint64_t bps) {
    uint64_t span_ns = ((uint64_t)(ack->train_k - 1U) * ack->train_wire * 8U * tt_SECOND) / bps;
    return (uint16_t)((span_ns + 4000U) / 8000U);
}

static void test_an_answer_sets_the_rate_and_zero_or_a_stray_one_does_not(void) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    publish_and_send();
    struct tt_PeerAck* ack = find_peer_ack(&pub, PEER_ID, PEER_ENTITY);
    EXPECT_TRUE(ack != NULL && ack->train_open);
    uint64_t before = node.rate[0].ap.rate_bps;
    // An ACKNACK that answers with 0: an older reader, or a train that did not arrive whole. Nothing changes, and the
    // train stays outstanding for the real answer.
    rate_acknack(&node, PEER_IP, PEER_ID, ack, 10, 10, 0);
    EXPECT_TRUE(ack->train_open);
    EXPECT_EQ_U64(0, node.rate[0].ap.train_samples);
    EXPECT_EQ_U64(before, node.rate[0].ap.rate_bps);
    // The answer: 30 Mbit/s.
    rate_acknack(&node, PEER_IP, PEER_ID, ack, 20, 20, span_for(ack, 30U * MBIT));
    EXPECT_TRUE(!ack->train_open);
    EXPECT_TRUE(within_pct(node.rate[0].ap.train_est_bps, 30U * MBIT, 2));
    EXPECT_TRUE(within_pct(node.rate[0].ap.rate_bps, 30000000ULL, 2));
    EXPECT_TRUE(node.rate[0].ap.state == AP_CRUISE);
    EXPECT_EQ_U64(node.rate[0].ap.rate_bps, node.rate[0].applied_bps); // the bucket has it
    // No train is outstanding now: a reserved field that is not zero is not read (a hand-built ACKNACK leaves it so).
    uint64_t samples = node.rate[0].ap.train_samples;
    rate_acknack(&node, PEER_IP, PEER_ID, ack, 30, 30, 0x7777);
    EXPECT_EQ_U64(samples, node.rate[0].ap.train_samples);
    destroy_adaptive();
}

static void test_the_first_acknack_counts_the_trains_units(void) {
    // The reader's first ACKNACK is the train's answer and already holds its 16 units: they are counted, not taken as
    // the baseline (the rig's third smoke: every later unit read 16 behind, every round trip 16 units of send time
    // long).
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    uint32_t first_seq = pub.seq_no + 1U;
    publish_and_send();
    struct tt_PeerAck* ack = find_peer_ack(&pub, PEER_ID, PEER_ENTITY);
    EXPECT_TRUE(ack != NULL && !ack->rate_units_valid);
    uint64_t before = node.rate[0].held_units;
    rate_acknack(&node, PEER_IP, PEER_ID, ack, first_seq + 16U, first_seq + 16U, span_for(ack, 4U * MBIT));
    EXPECT_EQ_U64(before + 16U, node.rate[0].held_units);
    EXPECT_EQ_U64(16, node.rate[0].mark_units);
    destroy_adaptive();
}

static void test_unanswered_trains_stop_for_a_while(void) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    for (uint32_t sample_no = 0; sample_no < 3; sample_no++) {
        publish_and_send(); // each one's train goes unanswered
    }
    EXPECT_EQ_U32(3, count_trains());
    EXPECT_EQ_U32(0, node.rate[0].train_skip);
    publish_and_send(); // the fourth finds three misses: no train, and none for the next samples
    EXPECT_EQ_U32(3, count_trains());
    EXPECT_EQ_U32(TRAIN_SKIP_SAMPLES, node.rate[0].train_skip);
    publish_and_send();
    EXPECT_EQ_U32(3, count_trains());
    EXPECT_EQ_U32(TRAIN_SKIP_SAMPLES - 1U, node.rate[0].train_skip);
    destroy_adaptive();
}

static void test_a_reader_that_answered_is_never_skipped(void) {
    // A reader that answered a train has it: its later unanswered trains did not arrive whole (a datagram lost), and
    // stop nothing - the rig's P3 1 MiB lost every train for 16 samples to three such in a row.
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    publish_answering(30U * MBIT, false);
    for (uint32_t sample_no = 0; sample_no < 4; sample_no++) {
        sent_n = 0;
        publish_and_send(); // unanswered
        EXPECT_EQ_U32(1, count_trains());
    }
    EXPECT_EQ_U32(0, node.rate[0].train_skip);
    EXPECT_EQ_U32(0, node.rate[0].train_skips);
    struct tt_PeerAck* ack = find_peer_ack(&pub, PEER_ID, PEER_ENTITY);
    EXPECT_EQ_U32(0, ack->train_misses);
    destroy_adaptive();
}

static void test_lost_trains_do_not_stop_trains(void) {
    // A train the reader asked a datagram of again was lost, not unread: three such in a row stop nothing (S2's
    // Gilbert-Elliott bursts took a link's first three trains on the rig). An intact one still counts (the test above).
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    struct tt_Peer reader = {PEER_ID, PEER_IP, 8282};
    for (uint32_t sample_no = 0; sample_no < 4; sample_no++) {
        uint32_t first_seq = pub.seq_no + 1U;
        sent_n = 0;
        publish_and_send(); // unanswered
        EXPECT_EQ_U32(1, count_trains());
        rate_note_resent(&node, &reader, large_find(&pub, first_seq), 3); // the reader asked for its fourth datagram
        EXPECT_TRUE(node.rate[0].train_hit);
    }
    EXPECT_EQ_U32(0, node.rate[0].train_skips);
    struct tt_PeerAck* ack = find_peer_ack(&pub, PEER_ID, PEER_ENTITY);
    EXPECT_EQ_U32(0, ack->train_misses);
    destroy_adaptive();
}

static void test_no_train_off_an_adaptive_link_or_for_a_short_sample(void) {
    create_adaptive(tt_RATE_CONTROL_OFF);
    publish_and_send();
    EXPECT_EQ_U32(0, count_trains());
    destroy_adaptive();
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    sample_len = 30U * 1400U; // fewer than 2 x 16 fragments
    publish_and_send();
    EXPECT_EQ_U32(0, count_trains());
    destroy_adaptive();
}

static void test_no_train_while_the_hybrid_transport_measures_the_reader(void) {
    // AUTO fragmentation sends a reader's first samples one datagram a call until its loss is measured (never as a
    // train).
    create_adaptive_with(tt_RATE_CONTROL_ADAPTIVE, tt_LARGE_FRAGMENTATION_AUTO);
    publish_and_send();
    EXPECT_EQ_U32(0, count_trains());
    destroy_adaptive();
}

static void test_the_train_grows_with_the_link(void) {
    struct tt_RateControl rate;
    memset(&rate, 0, sizeof(rate));
    rate.unit_wire = 1538U;
    EXPECT_EQ_U32(16, train_length(&rate)); // the link is not known
    rate.ap.train_est_bps = 4U * MBIT;
    EXPECT_EQ_U32(16, train_length(&rate)); // 10 ms of 4 Mbit/s is 3 datagrams: the least
    rate.ap.train_est_bps = 30U * MBIT;
    EXPECT_EQ_U32(24, train_length(&rate)); // 10 ms of 30 Mbit/s: 37.5 KB
    rate.ap.train_est_bps = 100U * MBIT;
    EXPECT_EQ_U32(tt_TRAIN_MAX_K, train_length(&rate)); // 81 datagrams: the most
    rate.ap.train_est_bps = 1000U * MBIT;
    EXPECT_EQ_U32(tt_TRAIN_MAX_K, train_length(&rate));
}

static void test_a_burst_follows_the_train_unpaced_and_uncharged(void) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    publish_and_send();              // the link's first train (waited for once)
    node.rate[0].burst_budget = 40U; // a head that lost nothing: 48 next
    sent_n = 0;
    publish_and_send();
    EXPECT_EQ_U32(48, node.rate[0].cur_burst);
    uint32_t fragments = 0;
    uint32_t last_burst = UINT32_MAX;
    uint32_t next_paced = UINT32_MAX;
    uint32_t train_heartbeat = UINT32_MAX;
    for (uint32_t i = 0; i < sent_n; i++) {
        if (sent_log[i].kind == SENT_HEARTBEAT && (sent_log[i].flags & tt_HEARTBEAT_FLAG_TRAIN) != 0) {
            train_heartbeat = fragments; // after this many fragments
        }
        if (sent_log[i].kind != SENT_FRAGMENT) {
            continue;
        }
        fragments++;
        if (fragments == 48U) {
            last_burst = i;
        } else if (fragments == 49U) {
            next_paced = i;
        }
    }
    EXPECT_EQ_U32(16, train_heartbeat);                           // the train is the burst's first 16
    EXPECT_EQ_U64(sent_log[0].at_ns, sent_log[last_burst].at_ns); // the 48 back to back
    // The 49th waits for the train's debt only, not the burst's: 16 datagrams at the rate, not 48.
    EXPECT_TRUE(node.rate[0].applied_bps != 0);
    uint64_t unit_ns = ((uint64_t)node.rate[0].unit_wire * 8U * tt_SECOND) /
                       (node.rate[0].applied_bps != 0 ? node.rate[0].applied_bps : 1U);
    EXPECT_TRUE(sent_log[next_paced].at_ns - sent_log[0].at_ns < 32U * unit_ns);
    destroy_adaptive();
}

static void test_a_retrain_at_fragment_256_and_its_misses_apart(void) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    sample_len = 600U * 1024U; // 439 fragments: a re-train at 256 (and none at 512)
    uint32_t first_seq = pub.seq_no + 1U;
    publish_answering(30U * MBIT, false);
    EXPECT_EQ_U32(2, count_trains());
    uint32_t k = node.rate[0].cur_k;
    uint32_t retrain_last = 0;
    for (uint32_t i = 0; i < sent_n; i++) {
        if (sent_log[i].kind == SENT_HEARTBEAT && (sent_log[i].flags & tt_HEARTBEAT_FLAG_TRAIN) != 0) {
            retrain_last = sent_log[i].seq_no;
        }
    }
    EXPECT_EQ_U32(first_seq + 256U + k - 1U, retrain_last); // closes the train from fragment 256
    EXPECT_EQ_U64(2, node.rate[0].ap.train_applied);        // both answers read
    EXPECT_EQ_U32(1, node.rate[0].retrains_sent);
    EXPECT_EQ_U32(1, node.rate[0].retrain_answers);
    destroy_adaptive();
    // A reader that answers the head's trains only (an older one): its re-trains go unanswered. Two in a row stop them
    // for TRAIN_SKIP_SAMPLES samples; the head's trains go on, and nothing counts against them.
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    sample_len = 600U * 1024U;
    publish_answering(30U * MBIT, true); // head answered, re-train not
    EXPECT_EQ_U32(2, count_trains());
    sent_n = 0;
    publish_answering(30U * MBIT, true); // finds one re-train miss; this one's re-train goes unanswered too
    EXPECT_EQ_U32(2, count_trains());
    EXPECT_EQ_U32(1, node.rate[0].retrain_misses);
    sent_n = 0;
    publish_answering(30U * MBIT, true); // finds the second: no re-train
    EXPECT_EQ_U32(1, count_trains());
    EXPECT_EQ_U32(TRAIN_SKIP_SAMPLES - 1U, node.rate[0].retrain_skip);
    EXPECT_EQ_U32(1, node.rate[0].retrain_skips);
    struct tt_PeerAck* ack = find_peer_ack(&pub, PEER_ID, PEER_ENTITY);
    EXPECT_EQ_U32(0, ack->train_misses);
    EXPECT_EQ_U32(0, node.rate[0].train_skip);
    destroy_adaptive();
}

// --- repair timing (2026-12-05, REPAIR_TIMING_128K_2026-12-05.md) ----------------------------------------------------

static const struct tt_Peer repair_peer = {.context_id = PEER_ID, .ip = PEER_IP, .port = 8282};

// Runs the scheduler's entries due up to `until` on the mock clock.
static void run_until(uint64_t until) {
    uint32_t entries = 0;
    while (entries < 100000U) {
        uint64_t next = 0;
        bool has_next = false;
        if (!sched_next_time(&node, &next) || next > until) {
            break;
        }
        test_mock_now = next > test_mock_now ? next : test_mock_now;
        if (!run_due_entry(&node, test_mock_now, &has_next, &next)) {
            break;
        }
        entries++;
    }
    test_mock_now = until > test_mock_now ? until : test_mock_now;
}

static uint32_t count_fragments_from(uint32_t from) {
    uint32_t fragments = 0;
    for (uint32_t i = from; i < sent_n; i++) {
        fragments += sent_log[i].kind == SENT_FRAGMENT ? 1U : 0U;
    }
    return fragments;
}

// Part 1: a repair an ADAPTIVE link's pacing refuses waits for the bucket's room and goes then, once, instead of being
// left to the reader's next request (which counted it on its way: N4 128 KiB, 460 ms). Mutants: the refusal is dropped
// (nothing goes); a second refusal of the same unit queues a second copy (two go).
static void test_a_refused_repair_waits_for_room_and_goes_once(void) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    uint32_t first_seq = pub.seq_no + 1U;
    publish_and_send();
    struct tt_Pacer* pacer = &node.pacers[0];
    EXPECT_TRUE(node.pacing && pacer->burst_ns != 0);
    pacer->until_ns = test_mock_now + (8U * pacer->burst_ns); // a backlog of 8 bursts: no repair may go now
    uint32_t mark = sent_n;
    uint64_t deferred = node.pacing_repairs_deferred;
    uint32_t resent = pub.retransmitted;
    EXPECT_EQ_INT(LARGE_RESEND_SENT, large_resend(&node, &pub, first_seq + 5U, &repair_peer));
    EXPECT_EQ_INT(LARGE_RESEND_SENT, large_resend(&node, &pub, first_seq + 5U, &repair_peer)); // asked again
    EXPECT_EQ_INT(LARGE_RESEND_SENT, large_resend(&node, &pub, first_seq + 9U, &repair_peer));
    EXPECT_EQ_U64(deferred + 3U, node.pacing_repairs_deferred);
    EXPECT_EQ_U32(2, pub.large_cursor.deferred_count); // the unit asked twice waits once
    EXPECT_TRUE(pub.large_cursor.deferred_scheduled);
    EXPECT_EQ_U32(0, count_fragments_from(mark));
    // Not before the backlog is down to two bursts less the datagram; both by the time it is empty.
    uint64_t room_at = pacer->until_ns - (2U * pacer->burst_ns);
    run_until(room_at - (pacer->burst_ns / 2U));
    EXPECT_EQ_U32(0, count_fragments_from(mark));
    run_until(pacer->until_ns + (10U * MS_NS));
    EXPECT_EQ_U32(2, count_fragments_from(mark));
    EXPECT_EQ_U32(resent + 2U, pub.retransmitted);
    EXPECT_EQ_U32(0, pub.large_cursor.deferred_count);
    EXPECT_TRUE(node.large.repairs_requeued >=
                2U); // each refusal that waited: the end HEARTBEATs may refill the bucket
    EXPECT_EQ_U64(2, node.large.requeued_sent);
    destroy_adaptive();
}

// Part 1: a refused repair that a request answered meanwhile is not sent a second time from the queue, and a Publisher
// destroyed with repairs waiting leaves no scheduler entry behind.
static void test_a_waiting_repair_answered_meanwhile_is_not_sent_twice(void) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    uint32_t first_seq = pub.seq_no + 1U;
    publish_and_send();
    struct tt_Pacer* pacer = &node.pacers[0];
    pacer->until_ns = test_mock_now + (8U * pacer->burst_ns);
    (void)large_resend(&node, &pub, first_seq + 7U, &repair_peer);
    EXPECT_EQ_U32(1, pub.large_cursor.deferred_count);
    test_mock_now += MS_NS;
    pacer->until_ns = test_mock_now; // room now: the reader's next request is answered at once
    uint32_t mark = sent_n;
    (void)large_resend(&node, &pub, first_seq + 7U, &repair_peer);
    EXPECT_EQ_U32(1, count_fragments_from(mark));
    run_until(test_mock_now + (100U * MS_NS));
    EXPECT_EQ_U32(1, count_fragments_from(mark)); // the queue's copy is not sent
    EXPECT_EQ_U64(0, node.large.requeued_sent);
    // Destroyed with one waiting: its entry goes with it (tt_Context_destroy() would run it on a freed Publisher).
    pacer->until_ns = test_mock_now + (8U * pacer->burst_ns);
    (void)large_resend(&node, &pub, first_seq + 11U, &repair_peer);
    EXPECT_TRUE(pub.large_cursor.deferred_scheduled);
    EXPECT_EQ_INT(tt_RET_OK, tt_Publisher_destroy(&pub));
    EXPECT_TRUE(!tt_Context_unschedule(&node, large_deferred_resume, &pub)); // nothing of it was left to find
    destroy_adaptive();
}

// Part 1: off an ADAPTIVE link a refused repair is left to the reader's next request, as before (wire identity).
static void test_a_refused_repair_off_an_adaptive_link_is_left_to_the_reader(void) {
    create_adaptive(tt_RATE_CONTROL_OFF);
    uint32_t first_seq = pub.seq_no + 1U;
    publish_and_send();
    large_defer_repair(&node, &pub, first_seq + 3U, &repair_peer, 1400U);
    EXPECT_EQ_U32(0, pub.large_cursor.deferred_count);
    EXPECT_TRUE(!pub.large_cursor.deferred_scheduled);
    EXPECT_EQ_U64(0, node.large.repairs_requeued);
    destroy_adaptive();
}

// The index of the first HEARTBEAT at or after `from`, or UINT32_MAX.
static uint32_t heartbeat_from(uint32_t from) {
    for (uint32_t i = from; i < sent_n; i++) {
        if (sent_log[i].kind == SENT_HEARTBEAT) {
            return i;
        }
    }
    return UINT32_MAX;
}

// Answers an ACKNACK of the reader naming `unit` (and nothing else), as process_acknack() does.
static void answer_request_for(uint32_t unit) {
    uint64_t bitmap[1] = {1U};
    retransmit_reliable_samples(&node, &pub, pub.reliable_cache, reliable_cache_depth(pub.reliable_cache), unit, bitmap,
                                1, &repair_peer);
}

// Part 2: on an ADAPTIVE link a batch of repairs ends with a HEARTBEAT that asks for an answer (FINAL clear), after the
// repairs; a request answered with nothing sends none, and a link that is not ADAPTIVE sends none (wire identity).
// Mutants: no HEARTBEAT; a FINAL one; one before the repairs.
static void test_a_repair_batch_ends_with_a_heartbeat_that_asks(void) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    uint32_t first_seq = pub.seq_no + 1U;
    publish_and_send();
    node.pacers[0].until_ns = test_mock_now; // room for the repair
    uint32_t mark = sent_n;
    answer_request_for(first_seq + 4U);
    EXPECT_EQ_U32(1, count_fragments_from(mark));
    uint32_t beat = heartbeat_from(mark);
    EXPECT_TRUE(beat != UINT32_MAX && sent_log[mark].kind == SENT_FRAGMENT && beat > mark);
    EXPECT_EQ_U32(0, beat != UINT32_MAX ? sent_log[beat].flags & tt_HEARTBEAT_FLAG_FINAL : 1U);
    EXPECT_EQ_U32(first_seq + count_fragments_from(0) - 2U, beat != UINT32_MAX ? sent_log[beat].seq_no : 0U);
    EXPECT_EQ_U64(1, node.large.repair_heartbeats);
    // A request for a unit already on its way to the reader, answered with nothing: no HEARTBEAT.
    struct large_order order;
    uint64_t bitmap[1] = {1U};
    large_order_begin(&node, &pub, &repair_peer, PEER_ENTITY, first_seq, first_seq + 4U, bitmap, 1, &order);
    node.large.acknack_order = &order;
    mark = sent_n;
    answer_request_for(first_seq + 4U);
    node.large.acknack_order = NULL;
    EXPECT_EQ_U32(0, count_fragments_from(mark));
    EXPECT_EQ_U32(UINT32_MAX, heartbeat_from(mark));
    EXPECT_EQ_U64(1, node.large.repair_heartbeats);
    destroy_adaptive();
    // Not ADAPTIVE: the repair goes, alone.
    create_adaptive(tt_RATE_CONTROL_OFF);
    first_seq = pub.seq_no + 1U;
    publish_and_send();
    mark = sent_n;
    answer_request_for(first_seq + 4U);
    EXPECT_EQ_U32(1, count_fragments_from(mark));
    EXPECT_EQ_U32(UINT32_MAX, heartbeat_from(mark));
    EXPECT_EQ_U64(0, node.large.repair_heartbeats);
    destroy_adaptive();
}

// Part 2: repairs that waited for the bucket (part 1) end with the HEARTBEAT too: each batch the bucket lets go, after
// its last repair.
static void test_repairs_sent_from_the_wait_end_with_one_heartbeat(void) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    uint32_t first_seq = pub.seq_no + 1U;
    publish_and_send();
    run_until(test_mock_now + tt_SECOND); // the sample's own end HEARTBEATs go first
    struct tt_Pacer* pacer = &node.pacers[0];
    pacer->until_ns = test_mock_now + (8U * pacer->burst_ns);
    (void)large_resend(&node, &pub, first_seq + 5U, &repair_peer);
    (void)large_resend(&node, &pub, first_seq + 6U, &repair_peer);
    uint32_t mark = sent_n;
    uint64_t beats = node.large.repair_heartbeats;
    run_until(pacer->until_ns + (5U * MS_NS));
    EXPECT_EQ_U32(2, count_fragments_from(mark));
    // One batch or two (the bucket may let one go at a time); every repair is followed by its batch's HEARTBEAT.
    uint64_t batches = node.large.repair_heartbeats - beats;
    EXPECT_TRUE(batches >= 1U && batches <= 2U);
    // Each repair is followed, at the same instant (the same scheduler entry), by its batch's HEARTBEAT, asking.
    for (uint32_t i = mark; i < sent_n; i++) {
        if (sent_log[i].kind != SENT_FRAGMENT) {
            continue;
        }
        uint32_t beat = heartbeat_from(i);
        EXPECT_TRUE(beat != UINT32_MAX && sent_log[beat].at_ns == sent_log[i].at_ns &&
                    (sent_log[beat].flags & tt_HEARTBEAT_FLAG_FINAL) == 0);
    }
    destroy_adaptive();
}

// Part 4: whether the reader's request for `unit`, `after` its one resend, is answered at once under `order`.
static bool due_after(uint32_t unit, uint64_t after, struct large_order* order) {
    test_mock_now += after;
    return large_resend_due(&node, &pub, unit, &repair_peer, order);
}

// Part 4: on an ADAPTIVE link RACK's time rule runs on the least round trip a repair took to be shown arrived when that
// is shorter than RACK.rtt (which carries the reader's ACKNACK delay), and the repair timeout runs from the resend
// whatever progress the reader shows on other units - without backing off for it. Off an ADAPTIVE link both are as
// before (wire identity). Mutants: the floor ignores the link; progress still restarts the timeout.
static void test_the_loss_timer_runs_on_the_least_repair_round_trip(void) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    uint32_t first_seq = pub.seq_no + 1U;
    publish_and_send();
    node.pacers[0].until_ns = test_mock_now;
    struct tt_PeerAck* ack = find_peer_ack(&pub, PEER_ID, PEER_ENTITY);
    EXPECT_TRUE(ack != NULL);
    // The order of an ACKNACK naming the unit: RACK.rtt 200 ms, the least arrived round trip 40 ms.
    ack->repair_rack_rtt_ns = 200U * (uint32_t)MS_NS;
    ack->repair_min_rtt_ns = 40U * (uint32_t)MS_NS;
    ack->repair_min_arrived_ns = 40U * (uint32_t)MS_NS;
    ack->repair_srtt_ns = 500U * (uint32_t)MS_NS; // the repair timeout (1 s) stays out of the way
    uint32_t unit = first_seq + 30U;
    answer_request_for(unit); // its one resend, now
    uint64_t bitmap[1] = {1U};
    struct large_order order;
    large_order_begin(&node, &pub, &repair_peer, PEER_ENTITY, unit, unit, bitmap, 1, &order);
    EXPECT_TRUE(order.active && order.adaptive);
    EXPECT_EQ_U32((uint32_t)((50U * MS_NS) >> LARGE_REPAIR_SHIFT) + 1U, order.rack_floor);
    EXPECT_TRUE(!due_after(unit, 30U * MS_NS, &order)); // not yet the least round trip and its window
    EXPECT_TRUE(due_after(unit, 30U * MS_NS, &order));  // 60 ms: past 50 ms, long before RACK.rtt's 210 ms
    // Progress on another unit 80 ms after this unit's second resend does not restart its 100 ms timeout.
    answer_request_for(unit);
    struct large_order timed = {.active = true, .timeout = (uint32_t)((100U * MS_NS) >> LARGE_REPAIR_SHIFT)};
    timed.adaptive = true;
    timed.progressed = true;
    timed.progress_at = (uint32_t)((test_mock_now + (80U * MS_NS)) >> LARGE_REPAIR_SHIFT);
    EXPECT_TRUE(!due_after(unit, 90U * MS_NS, &timed));
    EXPECT_TRUE(due_after(unit, 20U * MS_NS, &timed)); // 110 ms from the resend
    destroy_adaptive();

    // Not ADAPTIVE: RACK.rtt as before, and progress restarts the timeout.
    create_adaptive(tt_RATE_CONTROL_OFF);
    first_seq = pub.seq_no + 1U;
    publish_and_send();
    ack = find_peer_ack(&pub, PEER_ID, PEER_ENTITY);
    ack->repair_rack_rtt_ns = 200U * (uint32_t)MS_NS;
    ack->repair_min_rtt_ns = 40U * (uint32_t)MS_NS;
    ack->repair_min_arrived_ns = 40U * (uint32_t)MS_NS;
    ack->repair_srtt_ns = 500U * (uint32_t)MS_NS;
    unit = first_seq + 30U;
    answer_request_for(unit);
    large_order_begin(&node, &pub, &repair_peer, PEER_ENTITY, unit, unit, bitmap, 1, &order);
    EXPECT_TRUE(order.active && !order.adaptive);
    EXPECT_EQ_U32(0, order.rack_floor);
    EXPECT_TRUE(!due_after(unit, 60U * MS_NS, &order));
    EXPECT_TRUE(due_after(unit, 160U * MS_NS, &order)); // 220 ms: past RACK.rtt + min_RTT / 4
    answer_request_for(unit);
    timed.adaptive = false;
    timed.progress_at = (uint32_t)((test_mock_now + (80U * MS_NS)) >> LARGE_REPAIR_SHIFT);
    EXPECT_TRUE(!due_after(unit, 110U * MS_NS, &timed)); // 30 ms after the progress
    EXPECT_TRUE(due_after(unit, 80U * MS_NS, &timed));   // 110 ms after it
    destroy_adaptive();
}

// Part 4: the least arrived round trip is fed by a repair the watermark showed arrived, never by one an ACKNACK left
// out (which may read microseconds: test_large_sample's TVS case).
static void test_the_least_arrived_round_trip_is_fed_by_arrivals_only(void) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    uint32_t first_seq = pub.seq_no + 1U;
    publish_and_send();
    node.pacers[0].until_ns = test_mock_now;
    struct tt_PeerAck* ack = find_peer_ack(&pub, PEER_ID, PEER_ENTITY);
    uint32_t a = first_seq + 10U;
    uint32_t b = first_seq + 12U;
    answer_request_for(a);
    answer_request_for(b);
    test_mock_now += 30U * MS_NS;
    // An ACKNACK whose watermark passed a, naming b: a arrived, 30 ms after its resend.
    uint64_t bitmap[1] = {1U};
    struct large_order order;
    large_order_begin(&node, &pub, &repair_peer, PEER_ENTITY, first_seq, b, bitmap, 1, &order);
    EXPECT_TRUE(ack->repair_min_arrived_ns >= 29U * MS_NS && ack->repair_min_arrived_ns <= 31U * MS_NS);
    // An ACKNACK that leaves b out between two units it names, 1 ms later: RACK.rtt reads it, the arrived floor not.
    test_mock_now += MS_NS;
    uint64_t around[1] = {(1U << 0) | (1U << 2)};
    uint32_t arrived = ack->repair_min_arrived_ns;
    large_order_begin(&node, &pub, &repair_peer, PEER_ENTITY, b, b - 1U, around, 1, &order);
    EXPECT_EQ_U32(arrived, ack->repair_min_arrived_ns);
    destroy_adaptive();
}

int main(void) {
    tt_current_log_level = TT_LOG_NONE;
    test_first_sample_sets_the_rate();
    test_a_drop_is_taken_at_once_and_a_rise_is_bounded();
    test_a_one_train_dip_recovers_at_the_next();
    test_one_train_too_high_is_bounded();
    test_implausible_samples_are_not_read();
    test_the_least_over_a_rounds_readers();
    test_trains_that_read_too_high_are_blocked();
    test_a_believed_prior_is_corrected_only_when_wrong();
    test_no_train_is_no_change();
    test_a_train_stays_fresh_over_one_missed_one();
    test_a_round_reads_no_more_than_a_fresh_train();
    test_a_trains_own_units_are_not_the_queue_guards();
    test_start_takes_no_reading_while_its_queue_builds();
    test_start_does_not_rise_on_a_jump_while_repairs_are_about();
    test_a_distrusted_start_ends_at_an_estimate();
    test_one_drain_cuts_btlbw_no_lower_than_half();
    test_the_idle_before_the_first_publish_sets_no_btlbw();
    test_starts_overshoot_cut_stops_at_a_quarter_of_the_start_rate();
    test_guard_trips_while_the_train_settles_do_not_count();
    test_a_collapsed_rate_is_lifted_by_the_next_train();
    test_the_floor_holds_only_a_train_the_link_confirmed();
    test_blocked_trains_hold_nothing_back();
    test_trips_on_a_link_that_delivered_the_train_do_not_block();
    test_the_floor_follows_a_lower_train_not_a_collapse();
    test_reader_span_of_a_complete_train();
    test_reader_gives_none_for_a_bad_train();
    test_reader_span_is_stale_after_a_second_and_saturates();
    test_reader_sequence_wrap_and_new_samples();
    test_reader_keeps_a_slot_a_writer();
    test_the_first_datagrams_go_back_to_back_then_a_train_heartbeat();
    test_an_answer_sets_the_rate_and_zero_or_a_stray_one_does_not();
    test_the_first_acknack_counts_the_trains_units();
    test_unanswered_trains_stop_for_a_while();
    test_no_train_off_an_adaptive_link_or_for_a_short_sample();
    test_no_train_while_the_hybrid_transport_measures_the_reader();
    test_the_train_grows_with_the_link();
    test_reader_stamps_a_retrain_at_fragment_256();
    test_the_loss_aware_share();
    test_the_loss_estimate();
    test_the_burst_budget();
    test_a_burst_follows_the_train_unpaced_and_uncharged();
    test_a_retrain_at_fragment_256_and_its_misses_apart();
    test_a_reader_that_answered_is_never_skipped();
    test_lost_trains_do_not_stop_trains();
    test_a_refused_repair_waits_for_room_and_goes_once();
    test_a_waiting_repair_answered_meanwhile_is_not_sent_twice();
    test_a_refused_repair_off_an_adaptive_link_is_left_to_the_reader();
    test_a_repair_batch_ends_with_a_heartbeat_that_asks();
    test_repairs_sent_from_the_wait_end_with_one_heartbeat();
    test_the_loss_timer_runs_on_the_least_repair_round_trip();
    test_the_least_arrived_round_trip_is_fed_by_arrivals_only();
    if (test_failures != 0) {
        printf("test_train: %d check(s) failed\n", test_failures);
        return 1;
    }
    printf("test_train: all tests passed\n");
    return 0;
}
