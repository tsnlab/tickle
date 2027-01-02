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
    uint8_t type;    // the submessage type
    uint32_t seq_no; // a HEARTBEAT's last_seq_no
    uint32_t len;    // the datagram's bytes
    uint32_t hb_end; // a HEARTBEAT's: where struct tt_HeartbeatHeader ends in the datagram
    int batch;       // the tt_send_batch() call it went in (test_mock_send_batch_call_count then)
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
    *entry = (struct sent) {.at_ns = test_mock_now,
                            .type = type,
                            .len = (uint32_t)len,
                            .batch = test_mock_send_batch_call_count};
    if (type == tt_SUBMESSAGE_TYPE_FRAG_FIRST_L || type == tt_SUBMESSAGE_TYPE_FRAG_CONT_L ||
        type == tt_SUBMESSAGE_TYPE_FRAG_FIRST_LT || type == tt_SUBMESSAGE_TYPE_FRAG_CONT_LT) {
        entry->kind = SENT_FRAGMENT;
    } else if (type == tt_SUBMESSAGE_TYPE_HEARTBEAT) {
        const struct tt_HeartbeatHeader* beat =
            (const struct tt_HeartbeatHeader*)(bytes + (single ? sizeof(struct tt_SingleHeader)
                                                               : sizeof(struct tt_Header) +
                                                                     sizeof(struct tt_SubmessageHeader)));
        entry->kind = SENT_HEARTBEAT;
        entry->flags = beat->flags;
        entry->seq_no = beat->last_seq_no;
        entry->hb_end = (uint32_t)(((const uint8_t*)beat - bytes) + sizeof(struct tt_HeartbeatHeader));
        if ((beat->flags & tt_HEARTBEAT_FLAG_MEASURE_TX) != 0 && len >= entry->hb_end + sizeof(uint32_t)) {
            memcpy(&entry->seq_no, bytes + entry->hb_end, sizeof(uint32_t)); // its send time instead
        }
    }
}

static void create_adaptive_on(uint8_t profile, uint8_t rate_control, uint8_t fragmentation) {
    struct tt_InitOptions opts = one_link(profile);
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
    // The tests before ab/wire-fp-echo-g12e see the behaviour they were written for; its own switch them back on.
    node.large.g12e_off = G12E_K1_OFF | G12E_K2_OFF | G12E_K3_OFF | G12F_A_OFF | G12F_B_OFF | G12G_A1_OFF |
                          G12G_A2_OFF | G12H_A_OFF | G12I_F1_OFF | G12J_P_OFF | G12Q_OFF | G12S_OFF;
}

static void create_adaptive_with(uint8_t rate_control, uint8_t fragmentation) {
    create_adaptive_on(tt_LINK_PROFILE_WIFI, rate_control, fragmentation);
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

// ---- The receiver-side measurement (tt_RATE_CONTROL_ADAPTIVE_MEASURE, research) ----

// Fragments of the last publish: stamped (FRAG_FIRST_LT / _CONT_LT) and not.
static void count_fragments(uint32_t* stamped, uint32_t* plain) {
    *stamped = 0;
    *plain = 0;
    for (uint32_t i = 0; i < sent_n; i++) {
        if (sent_log[i].kind != SENT_FRAGMENT) {
            continue;
        }
        bool lt =
            sent_log[i].type == tt_SUBMESSAGE_TYPE_FRAG_FIRST_LT || sent_log[i].type == tt_SUBMESSAGE_TYPE_FRAG_CONT_LT;
        *stamped += lt ? 1U : 0U;
        *plain += lt ? 0U : 1U;
    }
}

static uint32_t count_measure_heartbeats(void) {
    uint32_t n = 0;
    for (uint32_t i = 0; i < sent_n; i++) {
        n += sent_log[i].kind == SENT_HEARTBEAT && (sent_log[i].flags & tt_HEARTBEAT_FLAG_MEASURE) != 0 ? 1U : 0U;
    }
    return n;
}

static void test_measure_negotiation(void) {
    // The writer announces; its originals stay unstamped until the reader has sent a block, go stamped after, and
    // drop back after MEASURE_MISS_LIMIT ACKNACKs without one.
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE_MEASURE);
    EXPECT_TRUE(node.rate[0].measure && node.rate[0].adaptive);
    publish_and_send();
    uint32_t stamped = 0;
    uint32_t plain = 0;
    count_fragments(&stamped, &plain);
    EXPECT_EQ_U32(0, stamped);
    EXPECT_TRUE(plain > 100U);
    EXPECT_TRUE(count_measure_heartbeats() >= 1U); // the sample's TRAIN HEARTBEAT, at least
    struct tt_PeerAck* ack = find_peer_ack(&pub, PEER_ID, PEER_ENTITY);
    EXPECT_TRUE(ack != NULL && ack->reliable_reader && !ack->measure_capable);
    struct tt_Header header = {.magic_value = NATIVE_MAGIC_VALUE, .version = tt_VERSION, .source = PEER_ID};
    struct tt_AckNackMeasure block = {.kind = tt_ACKNACK_MEASURE_KIND,
                                      .length = sizeof(struct tt_AckNackMeasure),
                                      .q_floor_8us = 0,
                                      .rx_units = 20,
                                      .rx_bytes = 20U * 1468U,
                                      .rx_span_us = 30000U};
    rate_measure(&node, PEER_IP, &header, ack, &block);
    EXPECT_TRUE(ack->measure_capable);
    EXPECT_EQ_U64(1, node.rate[0].measure_blocks);
    sent_n = 0;
    publish_and_send();
    count_fragments(&stamped, &plain);
    EXPECT_TRUE(stamped > 100U);
    EXPECT_EQ_U32(0, plain);
    for (uint32_t i = 0; i < MEASURE_MISS_LIMIT; i++) {
        rate_measure(&node, PEER_IP, &header, ack, NULL); // ACKNACKs without a block
    }
    EXPECT_TRUE(!ack->measure_capable);
    sent_n = 0;
    publish_and_send();
    count_fragments(&stamped, &plain);
    EXPECT_EQ_U32(0, stamped);
    destroy_adaptive();
}

static void test_measure_block_read_from_an_acknack(void) {
    // The writer's side end to end: an ACKNACK as a reader of a measuring writer sends it - header, a one-word bitmap,
    // the block after it - read by process_acknack(): the reader takes part, and the estimator has the block.
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE_MEASURE);
    publish_and_send();
    uint8_t datagram[sizeof(struct tt_AckNackHeader) + sizeof(uint64_t) + sizeof(struct tt_AckNackMeasure)];
    memset(datagram, 0, sizeof(datagram));
    struct tt_AckNackHeader* acknack = (struct tt_AckNackHeader*)datagram;
    acknack->endpoint_id = pub.endpoint.id;
    acknack->entity_id = pub.endpoint.entity_id;
    acknack->sender_entity_id = PEER_ENTITY;
    acknack->seq_no = pub.seq_no + 1U; // everything received
    acknack->bitmap_words = 1;
    struct tt_AckNackMeasure* block =
        (struct tt_AckNackMeasure*)(datagram + sizeof(struct tt_AckNackHeader) + sizeof(uint64_t));
    block->kind = tt_ACKNACK_MEASURE_KIND;
    block->length = sizeof(struct tt_AckNackMeasure);
    block->q_floor_8us = 0;
    block->rx_units = 40;
    block->rx_span_us = 100000U;
    struct tt_Header header = {.magic_value = NATIVE_MAGIC_VALUE, .version = tt_VERSION, .source = PEER_ID};
    EXPECT_TRUE(process_acknack(&node, &header, datagram, 0, (uint32_t)sizeof(datagram), PEER_IP, 8282));
    const struct tt_PeerAck* ack = find_peer_ack(&pub, PEER_ID, PEER_ENTITY);
    EXPECT_TRUE(ack != NULL && ack->measure_capable);
    EXPECT_EQ_U64(1, node.rate[0].measure_blocks);
    EXPECT_EQ_U64(1, node.rate[0].ap.m_blocks);
    // the same ACKNACK with a block of another kind: not read, and after MEASURE_MISS_LIMIT the reader is dropped
    block->kind = 9;
    for (uint32_t i = 0; i < MEASURE_MISS_LIMIT; i++) {
        EXPECT_TRUE(process_acknack(&node, &header, datagram, 0, (uint32_t)sizeof(datagram), PEER_IP, 8282));
    }
    EXPECT_EQ_U64(1, node.rate[0].measure_blocks);
    EXPECT_TRUE(!ack->measure_capable);
    destroy_adaptive();
}

static void test_measure_off_on_plain_adaptive(void) {
    // ADAPTIVE without the measurement: no announcement, nothing stamped, a reader's block ignored.
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    EXPECT_TRUE(!node.rate[0].measure);
    publish_and_send();
    EXPECT_EQ_U32(0, count_measure_heartbeats());
    struct tt_PeerAck* ack = find_peer_ack(&pub, PEER_ID, PEER_ENTITY);
    struct tt_Header header = {.magic_value = NATIVE_MAGIC_VALUE, .version = tt_VERSION, .source = PEER_ID};
    struct tt_AckNackMeasure block = {.kind = tt_ACKNACK_MEASURE_KIND, .length = sizeof(struct tt_AckNackMeasure)};
    rate_measure(&node, PEER_IP, &header, ack, &block);
    EXPECT_TRUE(!ack->measure_capable);
    uint32_t stamped = 0;
    uint32_t plain = 0;
    sent_n = 0;
    publish_and_send();
    count_fragments(&stamped, &plain);
    EXPECT_EQ_U32(0, stamped);
    destroy_adaptive();
}

static void test_measure_reader_block(void) {
    // The reader's side: the one-way delay against its least is the queue; the block carries the interval's least, its
    // datagrams, bytes and span, and the newest stamp with its hold. Stamps cross the 32-bit wrap.
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE_MEASURE);
    struct tt_TrainRx* slot = train_rx_find(&node, 5, 0x77, true);
    measure_rx_start(slot);
    // The writer's clock runs OFFSET ahead of the reader's, near the 32-bit wrap: stamps wrap within the test.
    const uint32_t offset = UINT32_MAX - (uint32_t)(test_mock_now / tt_MICROSECOND) - 5000U;
    for (uint32_t i = 0; i < 10; i++) { // 20 ms on the path, no queue
        test_mock_now += tt_MILLISECOND;
        uint32_t arrive_us = (uint32_t)(test_mock_now / tt_MICROSECOND);
        measure_rx_note(&node, 5, 0x77, true, arrive_us + offset - 20000U, 1468U);
    }
    struct tt_AckNackMeasure block;
    measure_rx_fill(slot, &block);
    EXPECT_EQ_U32(0, block.q_floor_8us);
    EXPECT_EQ_U32(10, block.rx_units);
    EXPECT_EQ_U32(10U * 1468U, block.rx_bytes);
    EXPECT_EQ_U32(9000U, block.rx_span_us);
    // a queue of 50 ms on every datagram of the next interval, the stamps past the wrap
    for (uint32_t i = 0; i < 5; i++) {
        test_mock_now += tt_MILLISECOND;
        uint32_t arrive_us = (uint32_t)(test_mock_now / tt_MICROSECOND);
        measure_rx_note(&node, 5, 0x77, true, arrive_us + offset - 70000U, 1468U);
    }
    test_mock_now += 4U * tt_MILLISECOND; // the ACKNACK goes 4 ms after the last arrival
    measure_rx_fill(slot, &block);
    EXPECT_EQ_U32(50000U / 8U, block.q_floor_8us);
    EXPECT_EQ_U32(5, block.rx_units);
    EXPECT_EQ_U32(4000U / 8U, block.echo_hold_8us);
    // an interval with nothing stamped says so
    measure_rx_note(&node, 5, 0x77, false, 0, 1472U);
    measure_rx_fill(slot, &block);
    EXPECT_EQ_U32(tt_ACKNACK_MEASURE_NONE, block.q_floor_8us);
    EXPECT_EQ_U32(1, block.rx_units);
    destroy_adaptive();
}

// A CRUISE on S2's 4 Mbit/s, 41 ms path with BtlBw `bw_bps` and rate `rate_bps`, the RTT filter holding 10 s of the
// path, at `now`.
static void measure_cruise(struct ap_pacer* ap, uint64_t now, uint64_t bw_bps, uint64_t rate_bps) {
    ap_init(ap, 100000ULL, 1000000000ULL, 0, 41U * MS_NS, 1538U);
    for (uint64_t back = AP_BUCKETS; back > 0; back--) {
        ap_filter_put(&ap->rtt, 41U * MS_NS, now - (back * (AP_RTT_WINDOW_NS / AP_BUCKETS)));
    }
    ap_filter_put(&ap->rtt, 41U * MS_NS, now);
    ap->rtt_samples = 3U;
    ap->state = AP_CRUISE;
    ap->phase = AP_PH_CRUISE;
    ap_filter_reset(&ap->bw, bw_bps, ap->rounds);
    ap->rate_bps = rate_bps;
    ap_round_begin(ap, now);
}

// A block at `now`: queue q_ms (UINT64_MAX: none), received at `rx_bps` for `span_ms` in 1538-byte units.
static void measure_block(struct ap_pacer* ap, uint64_t now, uint64_t q_ms, uint64_t rx_bps, uint64_t span_ms) {
    uint64_t bits = rx_bps * span_ms / 1000U;
    uint32_t units = (uint32_t)(bits / (1538ULL * 8ULL));
    ap_note_measure(ap, now, q_ms == UINT64_MAX ? UINT64_MAX : q_ms * MS_NS, bits, units, span_ms * MS_NS, 0);
}

static void test_measure_guard_reads_the_receiver_queue(void) {
    // S2 1 MiB AUTO collapse replay (WIRE_STAGE0_2026-12-05.md): the writer-side round trips were 450 ms waits behind
    // holes being repaired while the receiver's queue was 0; with the readers' blocks the guard does not trip on them.
    // A real queue (60 ms, twice) trips it, and BtlBw goes to the rate the receiver timed.
    struct ap_pacer ap;
    uint64_t now = 20U * tt_SECOND;
    measure_cruise(&ap, now, 2031000ULL, 1523000ULL);
    for (uint32_t i = 0; i < 8; i++) {
        now += 100U * MS_NS;
        measure_block(&ap, now, 0, 1500000ULL, 100);
        ap.stamp_ns[ap.units_sent % AP_STAMPS] = now - (450U * MS_NS);
        ap.units_sent++;
        ap_note_held_units(&ap, now, ap.units_sent, 1U); // a 450 ms writer-side round trip
    }
    EXPECT_EQ_U64(0, ap.queue_trips);
    EXPECT_TRUE(!ap.draining);
    EXPECT_EQ_U64(2031000ULL, ap_btlbw_bps(&ap));
    // a real queue: START's overshoot into the 4 Mbit/s link, the receiver timing the link
    measure_cruise(&ap, now, 7600000ULL, 7600000ULL);
    now += 50U * MS_NS;
    measure_block(&ap, now, 60, 3990000ULL, 50);
    EXPECT_EQ_U64(0, ap.queue_trips);
    now += 50U * MS_NS;
    measure_block(&ap, now, 62, 3990000ULL, 50);
    EXPECT_EQ_U64(1, ap.queue_trips);
    EXPECT_TRUE(ap.draining);
    EXPECT_TRUE(ap_btlbw_bps(&ap) <= 4000000ULL);
    EXPECT_TRUE(ap.rate_bps <= 3000000ULL); // the drain, 75 % of it
}

static void test_measure_btlbw_is_receiver_timed(void) {
    // S1 replay: the writer's count read 7.7 Mbit/s on the 4 Mbit/s link (units whose repairs were on their way); the
    // round's sample is the rate the receiver timed.
    struct ap_pacer ap;
    uint64_t now = 20U * tt_SECOND;
    measure_cruise(&ap, now, 4000000ULL, 4000000ULL);
    measure_block(&ap, now + (20U * MS_NS), 0, 3990000ULL, 25); // two ACKNACK intervals of 25 ms: 8 units each,
    measure_block(&ap, now + (45U * MS_NS), 0, 3990000ULL, 25); // a reading together
    s1_round(&ap, now, 50U, 48000U, 25000U, 0U);                // 7.7 Mbit/s by the writer's count
    EXPECT_TRUE(ap_btlbw_bps(&ap) <= 4000000ULL);
    // fewer than AP_MEASURE_MIN_UNITS or a span under AP_MEASURE_MIN_SPAN_NS is no reading
    measure_cruise(&ap, now, 4000000ULL, 4000000ULL);
    measure_block(&ap, now + (5U * MS_NS), 0, 400000ULL, 5);
    EXPECT_EQ_U64(0, ap.m_last_rx_bps); // and the readings that follow carry it until they reach both
}

static void test_measure_rule_a_floor(void) {
    // Rule A: a loss cut (the drop guard) goes no lower than the rate the receiver last timed while the writer sent at
    // least that - with no queue at the receiver (P6, N4: drop-guard cuts to 1 Mbit/s on links timed at 4).
    struct ap_pacer ap;
    uint64_t now = 20U * tt_SECOND;
    measure_cruise(&ap, now, 4000000ULL, 4000000ULL);
    measure_block(&ap, now + (20U * MS_NS), 0, 3990000ULL, 50);
    ap.round_end_ns = now + (50U * MS_NS);
    struct ap_round lossy = {.sample_bps = 1000000ULL};
    ap.round_repair = 30000U; // most of the round went on repairs
    ap.round_sent = 40000U;
    uint64_t kept = ap_drop_guard(&ap, &lossy, ap_btlbw_bps(&ap));
    EXPECT_EQ_U64(3990000ULL, kept);
    EXPECT_EQ_U64(1, ap.m_floor_holds);
    // with a queue at the receiver the floor does not hold: the cut goes to the round's reading (a quarter at least)
    measure_cruise(&ap, now, 4000000ULL, 4000000ULL);
    measure_block(&ap, now + (20U * MS_NS), 40, 3990000ULL, 50);
    ap.round_end_ns = now + (50U * MS_NS);
    ap.round_repair = 30000U;
    ap.round_sent = 40000U;
    kept = ap_drop_guard(&ap, &lossy, ap_btlbw_bps(&ap));
    EXPECT_EQ_U64(4000000ULL / AP_BW_RESET_FRACTION, kept); // the guard's own cut, as without the measurement
    // a step down 30 -> 10 Mbit/s: the reading that straddles it (14.7) is replaced by the new link's (10) before the
    // queue the step made clears - the floor never holds above the link
    measure_cruise(&ap, now, 30000000ULL, 30000000ULL);
    measure_block(&ap, now + (60U * MS_NS), 30, 14700000ULL, 60);
    measure_block(&ap, now + (120U * MS_NS), 45, 10000000ULL, 60);
    measure_block(&ap, now + (400U * MS_NS), 0, 10000000ULL, 60);
    EXPECT_EQ_U64(10000000ULL, ap.m_floor_bps);
}

static void test_measure_rule_b_probes_a_held_low_rate(void) {
    // Rule B: rounds that kept up with no receiver queue start a probe at once (S2: 1 Mbit/s held 5 s with no queue on
    // a 4 Mbit/s link), not after AP_PROBE_EVERY_ROUNDS.
    struct ap_pacer ap;
    uint64_t now = 20U * tt_SECOND;
    measure_cruise(&ap, now, 1015000ULL, 1015000ULL);
    uint32_t round = 0;
    for (; round < AP_PROBE_EVERY_ROUNDS && ap.phase != AP_PH_PROBE; round++) {
        measure_block(&ap, now + (80U * MS_NS), 0, 1015000ULL, 90);
        s1_round(&ap, now, 100U, 12700U, 12700U, 0U); // sent at the rate, all delivered
        now += 100U * MS_NS;
        ap_round_begin(&ap, now);
    }
    EXPECT_TRUE(ap.phase == AP_PH_PROBE);
    EXPECT_TRUE(round <= AP_MEASURE_B_ROUNDS + 1U);
    EXPECT_TRUE(ap.m_probes >= 1U);
    // the same rounds with a queue at the receiver: no early probe
    measure_cruise(&ap, now, 1015000ULL, 1015000ULL);
    for (round = 0; round < AP_MEASURE_B_ROUNDS + 1U; round++) {
        measure_block(&ap, now + (80U * MS_NS), 20, 1015000ULL, 90);
        measure_block(&ap, now + (85U * MS_NS), 3, 1015000ULL, 90); // over then under: no trip, but a queue was seen
        ap.m_queue = true;
        s1_round(&ap, now, 100U, 12700U, 12700U, 0U);
        now += 100U * MS_NS;
        ap_round_begin(&ap, now);
    }
    EXPECT_TRUE(ap.phase != AP_PH_PROBE);
}

// The climb after a cut (ap_measure_up()) on the 41 ms path: every 50 ms the writer sends `send_pct` of what its rate
// allows, and the reader times what a link of `link_bps` carried of what went a block before - unstamped (repairs), so
// no queue reading, unless `queue` (the newest stamped block showed one). `send_pct` over 100 is that share sent in
// bursts that the reader times at the full rate (an application-limited writer). Returns the climb's steps.
static uint64_t climb_blocks(struct ap_pacer* ap, uint64_t* now, uint64_t link_bps, uint32_t send_pct, bool queue,
                             uint32_t blocks) {
    uint64_t prev = ap->rate_bps;
    for (uint32_t i = 0; i < blocks; i++) {
        uint64_t rate = ap->rate_bps;
        uint32_t share = send_pct > 100U ? send_pct - 100U : send_pct;
        ap_note_send(ap, *now, (rate * share / 100U) / 8U / 20U, true); // 50 ms of the rate, repairs
        *now += 50U * MS_NS;
        if (queue) {
            ap->m_queue = true;
            ap->m_q_at_ns = *now;
        }
        measure_block(ap, *now, UINT64_MAX, ap_min_u64(send_pct > 100U ? prev : prev * send_pct / 100U, link_bps), 50);
        EXPECT_TRUE(ap->rate_bps <= 200U * MBIT); // never past where the cut began
        prev = rate;
    }
    return ap->m_up_steps;
}

// After a cut from 200 Mbit/s to 4 a link back at 200 is climbed to in a few readings: 1.25 x after two that kept up,
// then 2 x on each that timed the last step; never past the BtlBw the cut began at, and the cut is then forgotten.
// Mutant: no climb (the rate stays at 4 Mbit/s); no cap (past 200).
static void test_measure_climbs_back_after_a_cut(void) {
    struct ap_pacer ap;
    uint64_t now = 20U * tt_SECOND;
    measure_cruise(&ap, now, 4U * MBIT, 4U * MBIT);
    ap_note_cut(&ap, 200U * MBIT, true);
    uint32_t blocks = 0;
    while (blocks < 20U && ap.rate_bps < 200U * MBIT) {
        climb_blocks(&ap, &now, 200U * MBIT, 100U, false, 1);
        blocks++;
    }
    EXPECT_EQ_U64(200U * MBIT, ap.rate_bps);
    EXPECT_TRUE(blocks <= 16U); // 0.8 s, 20 round trips of the path
    EXPECT_TRUE(ap.m_up_steps >= 6U);
    climb_blocks(&ap, &now, 400U * MBIT, 100U, false, 4);
    EXPECT_EQ_U64(0, ap.m_cut_from_bps);
    EXPECT_EQ_U64(200U * MBIT, ap.rate_bps);
}

// A real drop: the link carries 4 Mbit/s, the rate is 4 after the cut. The climb takes one step (1.25 x) and stops at
// the first reading under it - one step's queue, no more. Mutant: the step not judged by the reading (it climbs on).
static void test_measure_climb_stops_on_a_real_drop(void) {
    struct ap_pacer ap;
    uint64_t now = 20U * tt_SECOND;
    measure_cruise(&ap, now, 4U * MBIT, 4U * MBIT);
    ap_note_cut(&ap, 200U * MBIT, true);
    EXPECT_TRUE(climb_blocks(&ap, &now, 4U * MBIT, 100U, false, 20) <= 1U);
    EXPECT_TRUE(ap.rate_bps <= 5U * MBIT);
}

// No climb: while the writer is application-limited (half its allowance), while the newest stamped block shows a
// receiver queue, without a cut, or when a receiver queue trips the guard. Mutants: the pacing-limited test gone; the
// queue test gone; the climb without a cut; ap_measure_trip() not ending it.
static void test_measure_climb_needs_room_and_a_cut(void) {
    struct ap_pacer ap;
    uint64_t now = 20U * tt_SECOND;
    measure_cruise(&ap, now, 4U * MBIT, 4U * MBIT);
    ap_note_cut(&ap, 200U * MBIT, true);
    EXPECT_EQ_U64(0, climb_blocks(&ap, &now, 200U * MBIT, 150U, false, 20)); // half, in bursts timed at the rate
    EXPECT_EQ_U64(0, climb_blocks(&ap, &now, 200U * MBIT, 100U, true, 20));
    EXPECT_EQ_U64(4U * MBIT, ap.rate_bps);
    measure_cruise(&ap, now, 4U * MBIT, 4U * MBIT); // no cut
    EXPECT_EQ_U64(0, climb_blocks(&ap, &now, 200U * MBIT, 100U, false, 20));
    EXPECT_EQ_U64(4U * MBIT, ap.rate_bps);
    // A receiver queue's trip records the cut and ends a climb under way.
    measure_cruise(&ap, now, 200U * MBIT, 200U * MBIT);
    measure_block(&ap, now + (10U * MS_NS), 60, 5U * MBIT, 50);
    measure_block(&ap, now + (20U * MS_NS), 60, 5U * MBIT, 50);
    EXPECT_EQ_U64(200U * MBIT, ap.m_cut_from_bps);
    EXPECT_TRUE(ap.rate_bps < 200U * MBIT);
    // and a trip that cuts nothing (the receiver timed more than BtlBw) still ends a climb
    measure_cruise(&ap, now, 50U * MBIT, 50U * MBIT);
    ap.m_up_bps = 50U * MBIT;
    measure_block(&ap, now + (30U * MS_NS), 60, 80U * MBIT, 50);
    measure_block(&ap, now + (40U * MS_NS), 60, 80U * MBIT, 50);
    EXPECT_EQ_U64(0, ap.m_up_bps);
}

// N2 1 MiB sample 33 (fix ba1c9f97 r2; WIRE_AB_2026-12-05.md section 11) as a model: a 17 ms path whose link
// carries 5.2 Mbit/s and 200 from `recover_ms` on (netem: queue 500 datagrams, one way 8 ms); the writer has `backlog`
// repairs to send (what the blockage's queue dropped), after a receiver-queue cut from 204 Mbit/s that left BtlBw 5.2
// and the rate at 3.9 (draining); the reader answers every 10 ms with what arrived (repairs are unstamped: no queue
// reading); the writer's rounds end every 100 ms. Gives the ms from the start the last repair arrived at, the ms after
// `recover_ms` the rate first reached 100 Mbit/s (UINT64_MAX: never), and the most the link queued.
struct n2_model {
    uint64_t done_ms;
    uint64_t up_ms;
    uint32_t max_queue;
};

#define N2_WIRE 1538U
#define N2_ONE_WAY_NS (8U * MS_NS)
#define N2_QUEUE 500U
#define N2_FLIGHT 4096U
#define N2_BLOCKS 64U

struct n2_sim {
    struct ap_pacer ap;
    uint64_t t0;
    uint64_t recover_ns;
    uint32_t backlog;
    uint64_t depart[N2_FLIGHT]; // when each repair left the link, by send order
    uint32_t sent;
    uint32_t served;
    uint32_t arrived;
    uint64_t next_send;
    uint64_t link_free;
    uint64_t blk_bits; // the reader's block being filled
    uint32_t blk_units;
    uint64_t blk_first;
    uint64_t blk_last;
    uint64_t pend_at[N2_BLOCKS]; // blocks on their way to the writer
    uint64_t pend_bits[N2_BLOCKS];
    uint32_t pend_units[N2_BLOCKS];
    uint64_t pend_span[N2_BLOCKS];
    uint32_t pend_n;
    struct n2_model out;
};

// The writer: each repair the pacer allows goes into the link's queue (paced at the link's rate from when it is free).
static void n2_send(struct n2_sim* sim, uint64_t now) {
    uint64_t link_bps = now - sim->t0 < sim->recover_ns ? 5200ULL * 1000U : 200U * MBIT;
    while (sim->sent < sim->backlog && sim->sent < N2_FLIGHT && now >= sim->next_send) {
        uint32_t queued = sim->sent - sim->served;
        EXPECT_TRUE(queued < N2_QUEUE); // a full queue would drop it: not reached at these rates
        ap_note_send(&sim->ap, now, N2_WIRE, true);
        sim->link_free = ap_max_u64(sim->link_free, now) + ((uint64_t)N2_WIRE * 8U * tt_SECOND / link_bps);
        sim->depart[sim->sent++] = sim->link_free;
        sim->out.max_queue = ap_max_u64(sim->out.max_queue, queued + 1U);
        sim->next_send = ap_max_u64(now, sim->next_send + ((uint64_t)N2_WIRE * 8U * tt_SECOND / sim->ap.rate_bps));
    }
}

// The link and the reader: what left the link arrives one way later, into the reader's block, sent every 10 ms.
static void n2_receive(struct n2_sim* sim, uint64_t now) {
    while (sim->served < sim->sent && sim->depart[sim->served] <= now) {
        sim->served++;
    }
    while (sim->arrived < sim->served && sim->depart[sim->arrived] + N2_ONE_WAY_NS <= now) {
        uint64_t at = sim->depart[sim->arrived] + N2_ONE_WAY_NS;
        sim->blk_first = sim->blk_units == 0 ? at : sim->blk_first;
        sim->blk_last = at;
        sim->blk_bits += (uint64_t)N2_WIRE * 8U;
        sim->blk_units++;
        sim->arrived++;
        sim->out.done_ms = (now - sim->t0) / MS_NS;
    }
    if ((now - sim->t0) % (10U * MS_NS) != 0 || sim->blk_units == 0 || sim->pend_n == N2_BLOCKS) {
        return;
    }
    uint32_t i = sim->pend_n++;
    sim->pend_at[i] = now + N2_ONE_WAY_NS;
    sim->pend_bits[i] = sim->blk_bits;
    sim->pend_units[i] = sim->blk_units;
    sim->pend_span[i] = sim->blk_last - sim->blk_first;
    sim->blk_bits = 0;
    sim->blk_units = 0;
}

// The writer reads the blocks that have come back.
static void n2_feedback(struct n2_sim* sim, uint64_t now) {
    while (sim->pend_n != 0 && sim->pend_at[0] <= now) {
        ap_note_measure(&sim->ap, now, UINT64_MAX, sim->pend_bits[0], sim->pend_units[0], sim->pend_span[0], 0);
        sim->pend_n--;
        memmove(&sim->pend_at[0], &sim->pend_at[1], sim->pend_n * sizeof(sim->pend_at[0]));
        memmove(&sim->pend_bits[0], &sim->pend_bits[1], sim->pend_n * sizeof(sim->pend_bits[0]));
        memmove(&sim->pend_units[0], &sim->pend_units[1], sim->pend_n * sizeof(sim->pend_units[0]));
        memmove(&sim->pend_span[0], &sim->pend_span[1], sim->pend_n * sizeof(sim->pend_span[0]));
    }
}

static struct n2_model n2_blockage_model(uint32_t recover_ms, uint32_t backlog) {
    static struct n2_sim sim;
    memset(&sim, 0, sizeof(sim));
    sim.t0 = 20U * tt_SECOND;
    sim.recover_ns = (uint64_t)recover_ms * MS_NS;
    sim.backlog = backlog;
    sim.next_send = sim.t0;
    sim.link_free = sim.t0;
    sim.out.up_ms = UINT64_MAX;
    measure_cruise(&sim.ap, sim.t0, 5200ULL * 1000U, 3900ULL * 1000U);
    ap_filter_reset(&sim.ap.rtt, 17U * MS_NS, sim.t0);
    sim.ap.draining = true;
    ap_note_cut(&sim.ap, 204U * MBIT, true);
    for (uint64_t now = sim.t0; now < sim.t0 + (5U * tt_SECOND) && sim.arrived < backlog; now += 100ULL * 1000U) {
        n2_send(&sim, now); // 0.1 ms steps
        n2_receive(&sim, now);
        n2_feedback(&sim, now);
        if ((now - sim.t0) % (100U * MS_NS) == 0 && now != sim.t0) {
            ap_end_round(&sim.ap, now);
        }
        if (sim.out.up_ms == UINT64_MAX && now - sim.t0 >= sim.recover_ns && sim.ap.rate_bps >= 100U * MBIT) {
            sim.out.up_ms = (now - sim.t0) / MS_NS - recover_ms;
        }
    }
    return sim.out;
}

// A step of the link's own (P6: 30 -> 10 Mbit/s): the cut left BtlBw a third of where it began, not under a quarter, so
// no climb - not over the 10 Mbit/s link, nor back to 30 if the link comes back (the rounds' probes find that). A cut
// from just over 4 x does climb, and the deep cut stays deep while the climb raises the rate; a later shallow cut is
// judged on its own. Mutants: the climb after any cut (one step over the 10 Mbit/s link, more back to 30); deep not
// held (the climb stops at 10.25); deep not forgotten at a new cut.
static void test_measure_climb_needs_a_deep_cut(void) {
    struct ap_pacer ap;
    uint64_t now = 20U * tt_SECOND;
    measure_cruise(&ap, now, 10U * MBIT, 10U * MBIT);
    ap_note_cut(&ap, 30U * MBIT, true);
    EXPECT_EQ_U64(0, climb_blocks(&ap, &now, 10U * MBIT, 100U, false, 20));
    EXPECT_EQ_U64(10U * MBIT, ap.rate_bps);
    EXPECT_EQ_U64(0, climb_blocks(&ap, &now, 30U * MBIT, 100U, false, 20));
    measure_cruise(&ap, now, 10U * MBIT, 10U * MBIT);
    ap_note_cut(&ap, 40U * MBIT, true); // exactly 4 x: not deep
    EXPECT_EQ_U64(0, climb_blocks(&ap, &now, 40U * MBIT, 100U, false, 20));
    measure_cruise(&ap, now, 10U * MBIT, 10U * MBIT);
    ap_note_cut(&ap, 41U * MBIT, true);
    for (uint32_t i = 0; i < 20U; i++) {
        climb_blocks(&ap, &now, 41U * MBIT, 100U, false, 1);
        ap_filter_reset(&ap.bw, ap.rate_bps, ap.rounds); // the rounds' delivery follows the climb
    }
    EXPECT_EQ_U64(41U * MBIT, ap.rate_bps); // climbed all the way: deep held past BtlBw 10.25
    EXPECT_EQ_U64(0, ap.m_cut_from_bps);
    // A later shallow cut (41 -> 15) is judged on its own, not by the deep one before it.
    uint64_t steps = ap.m_up_steps;
    ap_filter_reset(&ap.bw, 15U * MBIT, ap.rounds);
    ap.rate_bps = 15U * MBIT;
    ap_note_cut(&ap, 41U * MBIT, true);
    EXPECT_EQ_U64(steps, climb_blocks(&ap, &now, 41U * MBIT, 100U, false, 20));
}

// The model of N2 sample 33: the rate is back over 100 Mbit/s within 20 round trips (340 ms) of the link's return and
// the repairs are through 300 ms after it, where at the cut rate they took 600 ms more (the trace: 3.9 Mbit/s for 598
// ms); during the blockage the climb queues at most one step's worth. Mutant: no climb (the rate never comes back).
static void test_measure_climb_n2_blockage_model(void) {
    struct n2_model m = n2_blockage_model(200U, 260U);
    printf("n2 model: 260 repairs through at %llu ms (link back at 200), queue max %u\n", (unsigned long long)m.done_ms,
           m.max_queue);
    EXPECT_TRUE(m.done_ms <= 500U);
    EXPECT_TRUE(m.max_queue <= 60U);
    m = n2_blockage_model(200U, 3000U); // a backlog that outlasts the climb
    printf("n2 model: 3000 repairs, rate >= 100 Mbit/s %llu ms after the link came back, through at %llu ms, queue max "
           "%u\n",
           (unsigned long long)m.up_ms, (unsigned long long)m.done_ms, m.max_queue);
    EXPECT_TRUE(m.up_ms <= 340U);
    EXPECT_TRUE(m.max_queue <= 60U);
}

static void test_measure_falls_back_without_blocks(void) {
    // No block for AP_MEASURE_STALE_NS: the writer-side round trips drive the guard again.
    struct ap_pacer ap;
    uint64_t now = 20U * tt_SECOND;
    measure_cruise(&ap, now, 4000000ULL, 4000000ULL);
    measure_block(&ap, now, 0, 3990000ULL, 25);
    EXPECT_TRUE(ap_measure_active(&ap, now + (500U * MS_NS)));
    EXPECT_TRUE(!ap_measure_active(&ap, now + AP_MEASURE_STALE_NS));
    uint32_t taken = ap.recent_n;
    now += AP_MEASURE_STALE_NS + MS_NS;
    ap.stamp_ns[ap.units_sent % AP_STAMPS] = now - (60U * MS_NS);
    ap.units_sent++;
    ap_note_held_units(&ap, now, ap.units_sent, 1U);
    EXPECT_EQ_U32(taken + 1U, ap.recent_n);
}

static void test_measure_rate_counts_the_intervals_of_a_block(void) {
    // A block's span is first to last arrival: rx_units - 1 intervals. Blocks of 21 units 20 unit-times apart on a
    // 4 Mbit/s link read 4 Mbit/s (counting 21 units read 4.2); a block of one unit gives no rate.
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE_MEASURE);
    publish_and_send();
    struct tt_PeerAck* ack = find_peer_ack(&pub, PEER_ID, PEER_ENTITY);
    struct tt_Header header = {.magic_value = NATIVE_MAGIC_VALUE, .version = tt_VERSION, .source = PEER_ID};
    const uint64_t link_bps = 4000000ULL;
    const uint64_t unit_bits = (uint64_t)node.rate[0].unit_wire * 8U;
    const uint32_t span_us = (uint32_t)((20U * unit_bits * 1000000ULL) / link_bps);
    struct tt_AckNackMeasure block = {.kind = tt_ACKNACK_MEASURE_KIND,
                                      .length = sizeof(struct tt_AckNackMeasure),
                                      .q_floor_8us = 0,
                                      .rx_units = 21,
                                      .rx_bytes = 21U * 1468U,
                                      .rx_span_us = span_us};
    struct ap_pacer* ap = &node.rate[0].ap;
    rate_measure(&node, PEER_IP, &header, ack, &block);
    rate_measure(&node, PEER_IP, &header, ack, &block);
    EXPECT_TRUE(ap->m_last_rx_bps != 0);
    EXPECT_TRUE(ap->m_last_rx_bps * 1000U >= link_bps * 995U && ap->m_last_rx_bps * 1000U <= link_bps * 1005U);
    uint32_t acc = ap->m_acc_units;
    block.rx_units = 1;
    block.rx_span_us = 0;
    rate_measure(&node, PEER_IP, &header, ack, &block);
    EXPECT_EQ_U32(acc, ap->m_acc_units);
    EXPECT_EQ_U64(3, node.rate[0].measure_blocks); // read all the same: its queue and echo still count
    destroy_adaptive();
}

// --- repair timing (2026-12-05, REPAIR_TIMING_128K_2026-12-05.md) ----------------------------------------------------

// tt_HEARTBEAT_FLAG_MEASURE_TX: on a measuring link every HEARTBEAT that announces the measurement carries its send
// time after struct tt_HeartbeatHeader - four bytes, the us clock's low 32 bits; on plain ADAPTIVE none does (its bytes
// as before: tests/wire_identity_*.sh). Mutant: the time is not appended.
static void test_measure_heartbeats_carry_their_send_time(void) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE_MEASURE);
    publish_and_send();
    uint32_t stamped = 0;
    for (uint32_t i = 0; i < sent_n; i++) {
        const struct sent* beat = &sent_log[i];
        if (beat->kind != SENT_HEARTBEAT || (beat->flags & tt_HEARTBEAT_FLAG_MEASURE) == 0) {
            continue;
        }
        EXPECT_TRUE((beat->flags & tt_HEARTBEAT_FLAG_MEASURE_TX) != 0);
        EXPECT_TRUE(beat->len >= beat->hb_end + (uint32_t)sizeof(uint32_t));
        EXPECT_EQ_U32((uint32_t)(beat->at_ns / tt_MICROSECOND), beat->seq_no);
        stamped++;
    }
    EXPECT_TRUE(stamped >= 1U);
    EXPECT_EQ_U64(stamped, node.large.measure_hb_stamped);
    destroy_adaptive();

    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    publish_and_send();
    uint32_t beats = 0;
    for (uint32_t i = 0; i < sent_n; i++) {
        const struct sent* beat = &sent_log[i];
        if (beat->kind != SENT_HEARTBEAT) {
            continue;
        }
        EXPECT_TRUE((beat->flags & (tt_HEARTBEAT_FLAG_MEASURE | tt_HEARTBEAT_FLAG_MEASURE_TX)) == 0);
        beats++;
    }
    EXPECT_TRUE(beats >= 1U);
    EXPECT_EQ_U64(0, node.large.measure_hb_stamped);
    destroy_adaptive();
}

// A HEARTBEAT from writer `source` with `flags`, and after it `tx_us` when flags has tt_HEARTBEAT_FLAG_MEASURE_TX, read
// by process_heartbeat().
static void receive_heartbeat(uint8_t source, uint32_t entity_id, uint8_t flags, uint32_t tx_us) {
    uint8_t datagram[sizeof(struct tt_HeartbeatHeader) + sizeof(uint32_t)];
    memset(datagram, 0, sizeof(datagram));
    struct tt_HeartbeatHeader* beat = (struct tt_HeartbeatHeader*)datagram;
    beat->endpoint_id = 0x4321U; // no local reader: the measurement slot is the writer's all the same
    beat->entity_id = entity_id;
    beat->flags = flags;
    uint32_t length = (uint32_t)sizeof(struct tt_HeartbeatHeader);
    if ((flags & tt_HEARTBEAT_FLAG_MEASURE_TX) != 0) {
        memcpy(datagram + length, &tx_us, sizeof(tx_us));
        length += (uint32_t)sizeof(uint32_t);
    }
    struct tt_Header header = {.magic_value = NATIVE_MAGIC_VALUE, .version = tt_VERSION, .source = source};
    EXPECT_TRUE(process_heartbeat(&node, &header, datagram, 0, length, PEER_IP, 8282));
}

// The reader's side of tt_HEARTBEAT_FLAG_MEASURE_TX: once a HEARTBEAT carried its send time, the block goes as struct
// tt_AckNackMeasureEcho, its echo_last_us the newest send time to arrive - a HEARTBEAT's or a stamped fragment's -
// while echo_tx_us, the round trip's, stays the newest stamped fragment's. A writer whose HEARTBEATs carry none gets
// the 20-byte block as before. Mutants: the HEARTBEAT's time is not read; it replaces echo_tx_us.
static void test_measure_reader_echoes_the_newest_send_time(void) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE_MEASURE);
    receive_heartbeat(5, 0x77, (uint8_t)tt_HEARTBEAT_FLAG_MEASURE, 0);
    struct tt_TrainRx* plain = train_rx_find(&node, 5, 0x77, false);
    EXPECT_TRUE(plain != NULL && plain->measure && !plain->m_hb_tx);
    EXPECT_EQ_U32(sizeof(struct tt_AckNackMeasure), (uint32_t)measure_rx_length(plain));

    receive_heartbeat(6, 0x78, (uint8_t)(tt_HEARTBEAT_FLAG_MEASURE | tt_HEARTBEAT_FLAG_MEASURE_TX), 1000U);
    struct tt_TrainRx* slot = train_rx_find(&node, 6, 0x78, false);
    EXPECT_TRUE(slot != NULL && slot->measure && slot->m_hb_tx);
    EXPECT_EQ_U32(sizeof(struct tt_AckNackMeasureEcho), (uint32_t)measure_rx_length(slot));
    test_mock_now += tt_MILLISECOND;
    measure_rx_note(&node, 6, 0x78, true, 2000U, 1468U); // a stamped fragment sent later
    struct tt_AckNackMeasureEcho block;
    memset(&block, 0, sizeof(block));
    measure_rx_fill(slot, &block.measure);
    EXPECT_EQ_U32(sizeof(struct tt_AckNackMeasureEcho), block.measure.length);
    EXPECT_EQ_U32(2000U, block.measure.echo_tx_us);
    EXPECT_EQ_U32(2000U, block.echo_last_us);
    receive_heartbeat(6, 0x78, (uint8_t)(tt_HEARTBEAT_FLAG_MEASURE | tt_HEARTBEAT_FLAG_MEASURE_TX), 3000U);
    memset(&block, 0, sizeof(block));
    measure_rx_fill(slot, &block.measure);
    EXPECT_EQ_U32(2000U, block.measure.echo_tx_us); // the HEARTBEAT is no round trip sample
    EXPECT_EQ_U32(3000U, block.echo_last_us);
    EXPECT_EQ_U32(tt_ACKNACK_MEASURE_NONE, block.measure.q_floor_8us); // nor data: no queue, no units
    EXPECT_EQ_U32(0, block.measure.rx_units);
    destroy_adaptive();
}

// The writer reads the 24-byte block as it reads the 20-byte one; a block that claims 24 bytes without them is not
// read.
static void test_measure_echo_block_read_from_an_acknack(void) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE_MEASURE);
    publish_and_send();
    uint8_t datagram[sizeof(struct tt_AckNackHeader) + sizeof(uint64_t) + sizeof(struct tt_AckNackMeasureEcho)];
    memset(datagram, 0, sizeof(datagram));
    struct tt_AckNackHeader* acknack = (struct tt_AckNackHeader*)datagram;
    acknack->endpoint_id = pub.endpoint.id;
    acknack->entity_id = pub.endpoint.entity_id;
    acknack->sender_entity_id = PEER_ENTITY;
    acknack->seq_no = pub.seq_no + 1U;
    acknack->bitmap_words = 1;
    struct tt_AckNackMeasureEcho* block =
        (struct tt_AckNackMeasureEcho*)(datagram + sizeof(struct tt_AckNackHeader) + sizeof(uint64_t));
    block->measure.kind = tt_ACKNACK_MEASURE_KIND;
    block->measure.length = sizeof(struct tt_AckNackMeasureEcho);
    block->measure.rx_units = 40;
    block->measure.rx_span_us = 100000U;
    block->echo_last_us = 1234U;
    struct tt_Header header = {.magic_value = NATIVE_MAGIC_VALUE, .version = tt_VERSION, .source = PEER_ID};
    EXPECT_TRUE(process_acknack(&node, &header, datagram, 0, (uint32_t)sizeof(datagram), PEER_IP, 8282));
    const struct tt_PeerAck* ack = find_peer_ack(&pub, PEER_ID, PEER_ENTITY);
    EXPECT_TRUE(ack != NULL && ack->measure_capable);
    EXPECT_EQ_U64(1, node.rate[0].measure_blocks);
    EXPECT_TRUE(process_acknack(&node, &header, datagram, 0, (uint32_t)sizeof(datagram) - 4U, PEER_IP, 8282));
    EXPECT_EQ_U64(1, node.rate[0].measure_blocks);
    destroy_adaptive();
}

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

// Answers an ACKNACK of the reader naming `unit` (and nothing else), as process_acknack() does.
static void answer_request_for(uint32_t unit) {
    uint64_t bitmap[1] = {1U};
    retransmit_reliable_samples(&node, &pub, pub.reliable_cache, reliable_cache_depth(pub.reliable_cache), unit, bitmap,
                                1, &repair_peer);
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
    large_repair_slot(&node, unit)->asked = 0;          // the next look is the same request later, not a second (G2)
    EXPECT_TRUE(due_after(unit, 30U * MS_NS, &order));  // 60 ms: past 50 ms, long before RACK.rtt's 210 ms
    // Progress on another unit 80 ms after this unit's second resend does not restart its 100 ms timeout.
    answer_request_for(unit);
    struct large_order timed = {.active = true, .timeout = (uint32_t)((100U * MS_NS) >> LARGE_REPAIR_SHIFT)};
    timed.adaptive = true;
    timed.progressed = true;
    timed.progress_at = (uint32_t)((test_mock_now + (80U * MS_NS)) >> LARGE_REPAIR_SHIFT);
    EXPECT_TRUE(!due_after(unit, 90U * MS_NS, &timed));
    large_repair_slot(&node, unit)->asked = 0;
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

// The reader's block for large_order_echo(): echo_tx_us (a stamped fragment's send time) and, when echo_last_us is not
// 0, the 24-byte form with it; both as offsets in ns from `base`, sent at that time on the writer's us clock.
static void echo_order(uint64_t base, int64_t tx_off, int64_t last_off, struct large_order* order) {
    struct tt_AckNackMeasureEcho block;
    memset(&block, 0, sizeof(block));
    block.measure.kind = tt_ACKNACK_MEASURE_KIND;
    block.measure.length = last_off != 0 ? sizeof(struct tt_AckNackMeasureEcho) : sizeof(struct tt_AckNackMeasure);
    block.measure.echo_tx_us = (uint32_t)((uint64_t)((int64_t)base + tx_off) / tt_MICROSECOND);
    block.echo_last_us = last_off != 0 ? (uint32_t)((uint64_t)((int64_t)base + last_off) / tt_MICROSECOND) : 0U;
    struct tt_Header header = {.magic_value = NATIVE_MAGIC_VALUE, .version = tt_VERSION, .source = PEER_ID};
    large_order_echo(&node, &repair_peer, &header, &block.measure, order);
}

// The echo rule (large_order_echo()): a unit resent and asked for again is resent at once when the reader's block
// echoes a send that went more than the reorder window after the resend - a HEARTBEAT's (the 24-byte block) or a
// stamped fragment's - however long the repair timeout; an echo from before the resend, or inside the window, holds
// it as before. N4 128 KiB, fix r5 sample 24: the tail units' repairs went 311 and 927 ms after the first request, the
// HEARTBEATs between them reaching the reader every 100 ms. Mutants: the rule is gone (held for the timeout); the
// window is not kept (released 0.5 ms after the resend).
static void test_an_echo_sent_after_a_resend_shows_it_lost(void) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE_MEASURE);
    uint32_t first_seq = pub.seq_no + 1U;
    publish_and_send();
    node.pacers[0].until_ns = test_mock_now;
    struct tt_PeerAck* ack = find_peer_ack(&pub, PEER_ID, PEER_ENTITY);
    EXPECT_TRUE(ack != NULL);
    ack->repair_srtt_ns = 500U * (uint32_t)MS_NS; // the repair timeout: 1 s; no RACK yet
    ack->repair_rack_rtt_ns = 0;
    ack->repair_min_arrived_ns = 0;
    uint32_t unit = first_seq + 30U;
    answer_request_for(unit); // its one resend
    uint64_t resent = test_mock_now;
    test_mock_now += 40U * MS_NS; // the reader names it again 40 ms on
    uint64_t bitmap[1] = {1U};
    struct large_order order;
    large_order_begin(&node, &pub, &repair_peer, PEER_ENTITY, unit, unit, bitmap, 1, &order);
    EXPECT_TRUE(order.active && order.adaptive && !order.echo);
    EXPECT_TRUE(!large_resend_due(&node, &pub, unit, &repair_peer, &order)); // no echo: held for the timeout
    // Each look below is that one request read under another echo, not a second request (G2 sends a second again).
    large_repair_slot(&node, unit)->asked = 0;
    echo_order(resent, -10 * (int64_t)MS_NS, 0, &order); // the newest stamp went before the resend
    EXPECT_TRUE(order.echo);
    EXPECT_TRUE(!large_resend_due(&node, &pub, unit, &repair_peer, &order));
    large_repair_slot(&node, unit)->asked = 0;
    echo_order(resent, -10 * (int64_t)MS_NS, (int64_t)(MS_NS / 2U), &order); // a HEARTBEAT inside the window
    EXPECT_TRUE(!large_resend_due(&node, &pub, unit, &repair_peer, &order));
    large_repair_slot(&node, unit)->asked = 0;
    EXPECT_EQ_U64(0, node.large.measure_echo_releases);
    echo_order(resent, -10 * (int64_t)MS_NS, 20 * (int64_t)MS_NS, &order); // a HEARTBEAT 20 ms after the resend
    EXPECT_TRUE(large_resend_due(&node, &pub, unit, &repair_peer, &order));
    EXPECT_EQ_U64(1, node.large.measure_echo_releases);
    echo_order(resent, 20 * (int64_t)MS_NS, 0, &order); // the 20-byte block: a stamped fragment shows it the same
    EXPECT_TRUE(large_resend_due(&node, &pub, unit, &repair_peer, &order));
    // Resent again: the next echo must come after the second resend.
    answer_request_for(unit);
    resent = test_mock_now;
    test_mock_now += 40U * MS_NS;
    large_order_begin(&node, &pub, &repair_peer, PEER_ENTITY, unit, unit, bitmap, 1, &order);
    echo_order(resent, -20 * (int64_t)MS_NS, -30 * (int64_t)MS_NS, &order); // both before it
    EXPECT_TRUE(!large_resend_due(&node, &pub, unit, &repair_peer, &order));
    echo_order(resent, -20 * (int64_t)MS_NS, 30 * (int64_t)MS_NS, &order);
    EXPECT_TRUE(large_resend_due(&node, &pub, unit, &repair_peer, &order));
    // End to end: the reader's ACKNACK naming it again, with the 24-byte block, read by process_acknack() - resent.
    answer_request_for(unit);
    resent = test_mock_now;
    test_mock_now += 40U * MS_NS;
    node.pacers[0].until_ns = test_mock_now;
    uint8_t datagram[sizeof(struct tt_AckNackHeader) + sizeof(uint64_t) + sizeof(struct tt_AckNackMeasureEcho)];
    memset(datagram, 0, sizeof(datagram));
    struct tt_AckNackHeader* acknack = (struct tt_AckNackHeader*)datagram;
    acknack->endpoint_id = pub.endpoint.id;
    acknack->entity_id = pub.endpoint.entity_id;
    acknack->sender_entity_id = PEER_ENTITY;
    acknack->seq_no = unit;
    acknack->bitmap_words = 1;
    acknack->bitmap[0] = 1U;
    struct tt_AckNackMeasureEcho* block =
        (struct tt_AckNackMeasureEcho*)(datagram + sizeof(struct tt_AckNackHeader) + sizeof(uint64_t));
    block->measure.kind = tt_ACKNACK_MEASURE_KIND;
    block->measure.length = sizeof(struct tt_AckNackMeasureEcho);
    block->measure.q_floor_8us = tt_ACKNACK_MEASURE_NONE;
    block->measure.echo_tx_us = (uint32_t)((resent - (10U * MS_NS)) / tt_MICROSECOND);
    block->echo_last_us = (uint32_t)((resent + (20U * MS_NS)) / tt_MICROSECOND);
    struct tt_Header header = {.magic_value = NATIVE_MAGIC_VALUE, .version = tt_VERSION, .source = PEER_ID};
    uint64_t releases = node.large.measure_echo_releases;
    uint32_t mark = sent_n;
    EXPECT_TRUE(process_acknack(&node, &header, datagram, 0, (uint32_t)sizeof(datagram), PEER_IP, 8282));
    EXPECT_EQ_U64(releases + 1U, node.large.measure_echo_releases);
    EXPECT_EQ_U32(1, count_fragments_from(mark));
    destroy_adaptive();
}

// An ACKNACK of `unit` as its base naming nothing (a HEARTBEAT's answer that left it out as on its way), with the
// 24-byte block echoing a send `echo_off` after `resent`, read by process_acknack(). Returns the fragments it resent.
static uint32_t base_acknack(uint32_t unit, uint64_t resent, int64_t echo_off) {
    uint8_t datagram[sizeof(struct tt_AckNackHeader) + sizeof(struct tt_AckNackMeasureEcho)];
    memset(datagram, 0, sizeof(datagram));
    struct tt_AckNackHeader* acknack = (struct tt_AckNackHeader*)datagram;
    acknack->endpoint_id = pub.endpoint.id;
    acknack->entity_id = pub.endpoint.entity_id;
    acknack->sender_entity_id = PEER_ENTITY;
    acknack->seq_no = unit;
    acknack->bitmap_words = 0;
    struct tt_AckNackMeasureEcho* block = (struct tt_AckNackMeasureEcho*)(datagram + sizeof(struct tt_AckNackHeader));
    block->measure.kind = tt_ACKNACK_MEASURE_KIND;
    block->measure.length = sizeof(struct tt_AckNackMeasureEcho);
    block->measure.q_floor_8us = tt_ACKNACK_MEASURE_NONE;
    block->measure.echo_tx_us = (uint32_t)((resent - (10U * MS_NS)) / tt_MICROSECOND);
    block->echo_last_us = (uint32_t)((uint64_t)((int64_t)resent + echo_off) / tt_MICROSECOND);
    struct tt_Header header = {.magic_value = NATIVE_MAGIC_VALUE, .version = tt_VERSION, .source = PEER_ID};
    uint32_t mark = sent_n;
    EXPECT_TRUE(process_acknack(&node, &header, datagram, 0, (uint32_t)sizeof(datagram), PEER_IP, 8282));
    return count_fragments_from(mark);
}

// F1, the base rule (large_base_lost()): the unit at an ACKNACK's base, resent and lost, is resent when the ACKNACK
// leaves it out but echoes a send a reorder window (22 ms here) after the resend - N4 r3 AUTO sample 32: a HEARTBEAT's
// answer at 281 ms had base 3003 and named nothing, and 3003 went again only at 458 ms on the reader's timer. An echo
// inside the window, or of a unit not at the base, holds it. Mutants: the rule gone (nothing resent); the window not
// kept.
static void test_a_lost_resend_at_the_acknack_base_goes_again(void) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE_MEASURE);
    uint32_t first_seq = pub.seq_no + 1U;
    publish_and_send();
    node.pacers[0].until_ns = test_mock_now;
    struct tt_PeerAck* ack = find_peer_ack(&pub, PEER_ID, PEER_ENTITY);
    EXPECT_TRUE(ack != NULL);
    ack->repair_srtt_ns = 500U * (uint32_t)MS_NS; // the repair timeout: 1 s; no RACK yet
    ack->repair_rack_rtt_ns = 0;
    ack->repair_min_arrived_ns = 0;
    uint32_t unit = first_seq + 30U;
    answer_request_for(unit); // its one resend
    uint64_t resent = test_mock_now;
    test_mock_now += 80U * MS_NS;
    node.pacers[0].until_ns = test_mock_now;
    EXPECT_EQ_U32(0, base_acknack(unit, resent, (int64_t)(MS_NS / 2U))); // inside the window: on its way
    EXPECT_EQ_U64(0, node.large.measure_base_releases);
    EXPECT_EQ_U32(0, base_acknack(unit - 1U, resent, 40 * (int64_t)MS_NS)); // base below it: it may have arrived
    EXPECT_EQ_U32(1, base_acknack(unit, resent, 40 * (int64_t)MS_NS));      // 40 ms after the resend: lost
    EXPECT_EQ_U64(1, node.large.measure_base_releases);
    destroy_adaptive();
}

// An ACKNACK naming `unit` alone, no block, read by process_acknack().
static void named_acknack(uint32_t unit) {
    uint8_t datagram[sizeof(struct tt_AckNackHeader) + sizeof(uint64_t)];
    memset(datagram, 0, sizeof(datagram));
    struct tt_AckNackHeader* acknack = (struct tt_AckNackHeader*)datagram;
    acknack->endpoint_id = pub.endpoint.id;
    acknack->entity_id = pub.endpoint.entity_id;
    acknack->sender_entity_id = PEER_ENTITY;
    acknack->seq_no = unit;
    acknack->bitmap_words = 1;
    acknack->bitmap[0] = 1U;
    struct tt_Header header = {.magic_value = NATIVE_MAGIC_VALUE, .version = tt_VERSION, .source = PEER_ID};
    EXPECT_TRUE(process_acknack(&node, &header, datagram, 0, (uint32_t)sizeof(datagram), PEER_IP, 8282));
}

// The context's timers, due ones run, up to `until`; the clock ends there.
static void run_timers_until(uint64_t until) {
    for (uint32_t entries = 0; entries < 1000U; entries++) {
        uint64_t next = 0;
        bool has_next = false;
        if (!sched_next_time(&node, &next) || next > until) {
            break;
        }
        test_mock_now = next > test_mock_now ? next : test_mock_now;
        (void)run_due_entry(&node, test_mock_now, &has_next, &next);
    }
    test_mock_now = until > test_mock_now ? until : test_mock_now;
}

// An ACKNACK at `base` naming the units of `bits` (bit i: base + i), no block, read by process_acknack().
static void bitmap_acknack(uint32_t base, uint64_t bits) {
    uint8_t datagram[sizeof(struct tt_AckNackHeader) + sizeof(uint64_t)];
    memset(datagram, 0, sizeof(datagram));
    struct tt_AckNackHeader* acknack = (struct tt_AckNackHeader*)datagram;
    acknack->endpoint_id = pub.endpoint.id;
    acknack->entity_id = pub.endpoint.entity_id;
    acknack->sender_entity_id = PEER_ENTITY;
    acknack->seq_no = base;
    acknack->bitmap_words = 1;
    acknack->bitmap[0] = bits;
    struct tt_Header header = {.magic_value = NATIVE_MAGIC_VALUE, .version = tt_VERSION, .source = PEER_ID};
    EXPECT_TRUE(process_acknack(&node, &header, datagram, 0, (uint32_t)sizeof(datagram), PEER_IP, 8282));
}

// G1 model: the link's first sample, its 16-datagram train sent and its TRAIN HEARTBEAT outstanding; 20 ms on, the
// reader's ACKNACK names `bits` from the train's datagram `from`. The fragments sent by 100 ms after the train.
static uint32_t g1_fragments_by_100ms(uint32_t from, uint64_t bits, uint64_t* aborts) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    uint32_t first_seq = pub.seq_no + 1U;
    uint8_t data[8] = {0};
    EXPECT_EQ_INT(tt_RET_OK, tt_Publisher_publish(&pub, (struct tt_Data*)data));
    uint64_t t0 = sent_n != 0 ? sent_log[0].at_ns : test_mock_now;
    EXPECT_EQ_U32(1, count_trains());
    EXPECT_TRUE(pub.large_cursor.train_wait_ns != 0);
    run_timers_until(t0 + (20U * MS_NS));
    bitmap_acknack(first_seq + from, bits);
    run_timers_until(t0 + (100U * MS_NS));
    uint32_t fragments = count_fragments_from(0);
    *aborts = node.large.train_wait_aborts;
    run_until_sent();
    destroy_adaptive();
    return fragments;
}

// G1b model: the link's first sample with RTprop known (discovery's round trip to the reader, 10 ms) or not; an ACKNACK
// with base `base_off` from the train's first datagram, naming nothing, at `ack_at` ms (0: none). The fragments sent by
// 100 ms after the train.
static void bitmap_acknack_span(uint32_t base, uint64_t bits, uint16_t span) {
    uint8_t datagram[sizeof(struct tt_AckNackHeader) + sizeof(uint64_t)];
    memset(datagram, 0, sizeof(datagram));
    struct tt_AckNackHeader* acknack = (struct tt_AckNackHeader*)datagram;
    acknack->endpoint_id = pub.endpoint.id;
    acknack->entity_id = pub.endpoint.entity_id;
    acknack->sender_entity_id = PEER_ENTITY;
    acknack->seq_no = base;
    acknack->bitmap_words = 1;
    acknack->reserved = span; // the train's span in 8 us units (train_rx_take()); 0: none
    acknack->bitmap[0] = bits;
    struct tt_Header header = {.magic_value = NATIVE_MAGIC_VALUE, .version = tt_VERSION, .source = PEER_ID};
    EXPECT_TRUE(process_acknack(&node, &header, datagram, 0, (uint32_t)sizeof(datagram), PEER_IP, 8282));
}

static uint32_t g1b_fragments_by_100ms(bool rtt_known, uint32_t ack_at, uint32_t base_off, uint16_t span,
                                       uint64_t* timeouts) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    if (rtt_known) {
        node.announce_rtt_ns[PEER_ID] = 10U * (uint32_t)MS_NS; // discovery's: no ACKNACK yet to copy it to the pacer
    }
    uint32_t first_seq = pub.seq_no + 1U;
    uint8_t data[8] = {0};
    EXPECT_EQ_INT(tt_RET_OK, tt_Publisher_publish(&pub, (struct tt_Data*)data));
    uint64_t t0 = sent_n != 0 ? sent_log[0].at_ns : test_mock_now;
    EXPECT_TRUE(pub.large_cursor.train_wait_ns != 0);
    if (ack_at != 0) {
        run_timers_until(t0 + (ack_at * MS_NS));
        bitmap_acknack_span(first_seq + base_off, 0U, span);
    }
    run_timers_until(t0 + (100U * MS_NS));
    uint32_t fragments = count_fragments_from(0);
    *timeouts = node.large.train_wait_timeouts;
    run_until_sent();
    destroy_adaptive();
    return fragments;
}

// G1b (train_waiting()): with RTprop known, a first train no span answers within two round trips and the reader's
// answer time (30 ms here) ends its wait - an ACKNACK about it with no span does not stop that (G1b'), one with a span
// ends the wait as answered; with RTprop not known the wait is the 200 ms as before. Mutants: the rule gone; RTprop's
// seed taken as known; one round trip instead of two; discovery's round trip not used before the link's first
// ACKNACK; an ACKNACK with span 0 disarms it (G1b').
static void test_an_unanswered_first_train_ends_its_wait(void) {
    uint64_t timeouts = 0;
    EXPECT_TRUE(g1b_fragments_by_100ms(true, 0U, 0U, 0U, &timeouts) > 24U); // no answer by 30 ms: on
    EXPECT_EQ_U64(1, timeouts);
    // G1b': its whole train shown at 25 ms with no span - the reader could not time it - still on at 30 ms
    EXPECT_TRUE(g1b_fragments_by_100ms(true, 25U, 16U, 0U, &timeouts) > 24U);
    EXPECT_EQ_U64(1, timeouts);
    // its whole train shown at 25 ms with a span (2 ms): answered, on at once, no timeout
    EXPECT_TRUE(g1b_fragments_by_100ms(true, 25U, 16U, 250U, &timeouts) > 24U);
    EXPECT_EQ_U64(0, timeouts);
    EXPECT_TRUE(g1b_fragments_by_100ms(false, 0U, 0U, 0U, &timeouts) <= 18U); // RTprop not known: the 200 ms
    EXPECT_EQ_U64(0, timeouts);
}

// G1 (train_wait_unreadable()): an ACKNACK naming two of the first train's datagrams, or its first, or its last, ends
// the 200 ms wait for its answer; one named between them does not (the reader answers that train). Mutants: the rule
// gone; one named enough; the first and last not told apart.
static void test_an_unreadable_first_train_ends_its_wait(void) {
    uint64_t aborts = 0;
    EXPECT_TRUE(g1_fragments_by_100ms(5U, 3U, &aborts) > 24U); // datagrams 5 and 6 named: on at once
    EXPECT_EQ_U64(1, aborts);
    EXPECT_TRUE(g1_fragments_by_100ms(0U, 1U, &aborts) > 24U); // its first
    EXPECT_EQ_U64(1, aborts);
    EXPECT_TRUE(g1_fragments_by_100ms(15U, 1U, &aborts) > 24U); // its last
    EXPECT_EQ_U64(1, aborts);
    EXPECT_TRUE(g1_fragments_by_100ms(5U, 1U, &aborts) <= 18U); // one between them: its span may come; the wait holds
    EXPECT_EQ_U64(0, aborts);
}

// G2 (large_resend_due()): on an ADAPTIVE link a named unit is held for one request at most - the second since its
// resend sends it again - and no longer than RTprop and the ack chase's cap past its resend; a new resend starts the
// count afresh. Off an ADAPTIVE link it is held as before. Mutants: the rule gone; the request count not kept; the
// count not reset by a resend; the time bound gone; on any link.
static void test_a_named_unit_is_held_for_one_request_at_most(void) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    uint32_t first_seq = pub.seq_no + 1U;
    publish_and_send();
    node.pacers[0].until_ns = test_mock_now;
    struct tt_PeerAck* ack = find_peer_ack(&pub, PEER_ID, PEER_ENTITY);
    EXPECT_TRUE(ack != NULL);
    ack->repair_srtt_ns = 500U * (uint32_t)MS_NS; // the repair timeout: 1 s; no RACK
    ack->repair_rack_rtt_ns = 0;
    ack->repair_min_arrived_ns = 0;
    uint32_t unit = first_seq + 30U;
    uint32_t mark = sent_n;
    named_acknack(unit); // its resend
    EXPECT_EQ_U32(1, count_fragments_from(mark));
    test_mock_now += 10U * MS_NS;
    node.pacers[0].until_ns = test_mock_now;
    mark = sent_n;
    named_acknack(unit); // the first request since: held
    EXPECT_EQ_U32(0, count_fragments_from(mark));
    test_mock_now += 10U * MS_NS;
    node.pacers[0].until_ns = test_mock_now;
    mark = sent_n;
    named_acknack(unit); // the second: again
    EXPECT_EQ_U32(1, count_fragments_from(mark));
    EXPECT_EQ_U64(1, node.large.measure_named_releases);
    test_mock_now += 10U * MS_NS;
    node.pacers[0].until_ns = test_mock_now;
    mark = sent_n;
    named_acknack(unit); // the first since that resend: held
    EXPECT_EQ_U32(0, count_fragments_from(mark));
    // The time bound: the first request since a resend, RTprop and 100 ms after it.
    uint32_t other = first_seq + 40U;
    node.pacers[0].until_ns = test_mock_now;
    mark = sent_n;
    named_acknack(other);
    EXPECT_EQ_U32(1, count_fragments_from(mark));
    uint64_t resent = test_mock_now;
    uint64_t bound = ap_rtprop_ns(&node.rate[0].ap) + (100U * MS_NS);
    uint64_t named = node.large.measure_named_releases;
    test_mock_now = resent + bound + (2U * MS_NS);
    node.pacers[0].until_ns = test_mock_now;
    mark = sent_n;
    named_acknack(other);
    EXPECT_EQ_U32(1, count_fragments_from(mark));
    EXPECT_EQ_U64(named + 1U, node.large.measure_named_releases);
    // Off an ADAPTIVE link a second request is held as before.
    uint32_t plain_unit = first_seq + 50U;
    node.pacers[0].until_ns = test_mock_now;
    answer_request_for(plain_unit);
    struct large_order plain = {.active = true, .timeout = (uint32_t)(tt_SECOND >> LARGE_REPAIR_SHIFT)};
    EXPECT_TRUE(!due_after(plain_unit, 10U * MS_NS, &plain));
    EXPECT_TRUE(!due_after(plain_unit, 10U * MS_NS, &plain));
    destroy_adaptive();
}

// F2 (large_probe_heartbeat()): a resend on an ADAPTIVE_MEASURE link is followed a reorder window later by one
// HEARTBEAT, stamped (its answer's echo shows the resend lost or not); two resends inside the window bring one; a link
// that does not measure gets none, and resends every half window do not put it off. Mutants: not armed (none); no wait
// (it goes with the resend); not limited (put off by each later resend).
static void test_a_resend_is_followed_by_a_stamped_heartbeat(void) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE_MEASURE);
    uint32_t first_seq = pub.seq_no + 1U;
    publish_and_send();
    uint64_t reo = ap_rtprop_ns(&node.rate[0].ap) / 4U;
    reo = reo > LARGE_ECHO_REO_MIN_NS ? reo : LARGE_ECHO_REO_MIN_NS;
    node.pacers[0].until_ns = test_mock_now;
    uint64_t probes = node.large.measure_probe_heartbeats;
    uint64_t resent = test_mock_now;
    named_acknack(first_seq + 30U);
    named_acknack(first_seq + 31U); // a second resend inside the window
    EXPECT_TRUE(pub.large_probe_armed);
    run_timers_until(resent + reo - 1U);
    EXPECT_EQ_U64(probes, node.large.measure_probe_heartbeats); // not before the window
    uint32_t mark = sent_n;
    run_timers_until(resent + reo);
    EXPECT_EQ_U64(probes + 1U, node.large.measure_probe_heartbeats);
    bool stamped = false;
    for (uint32_t i = mark; i < sent_n; i++) {
        stamped =
            stamped || (sent_log[i].kind == SENT_HEARTBEAT && (sent_log[i].flags & tt_HEARTBEAT_FLAG_MEASURE_TX) != 0);
    }
    EXPECT_TRUE(stamped);
    run_timers_until(resent + (3U * reo));
    EXPECT_EQ_U64(probes + 1U, node.large.measure_probe_heartbeats); // one for the two
    // Resends every half window: one HEARTBEAT a window after the first, not put off by the ones after it.
    reo = ap_rtprop_ns(&node.rate[0].ap) / 4U; // RTprop moved with the round trips of the requests
    reo = reo > LARGE_ECHO_REO_MIN_NS ? reo : LARGE_ECHO_REO_MIN_NS;
    resent = test_mock_now;
    node.pacers[0].until_ns = test_mock_now;
    named_acknack(first_seq + 40U);
    run_timers_until(resent + (reo / 2U));
    node.pacers[0].until_ns = test_mock_now;
    named_acknack(first_seq + 41U);
    run_timers_until(resent + reo + (reo / 4U)); // the mock clock moves a little at each read
    EXPECT_EQ_U64(probes + 2U, node.large.measure_probe_heartbeats);
    destroy_adaptive();
    // Not on a link that does not measure.
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    first_seq = pub.seq_no + 1U;
    publish_and_send();
    node.pacers[0].until_ns = test_mock_now;
    named_acknack(first_seq + 30U);
    EXPECT_TRUE(!pub.large_probe_armed);
    destroy_adaptive();
}

// N4 128 KiB r7 fmtu sample 36 (wtc_taildiag_20261209; WIRE_AB_2026-12-05.md section 14) as a model: the sample's
// last unit, its first `lost` resends dropped, on a path 20 ms each way. The writer is the real one (process_acknack(),
// its timers); the reader is modelled as the traces show it: it names the unit on its retry timer, 100 ms after the
// last retry and doubling (karn_stall, at most 400 ms); it answers a stamped HEARTBEAT 15 ms after it, leaving the unit
// out (base only) when it named it within its repair transit time (300 ms: r7 AUTO sample 41 left it out 283 ms after
// naming it), naming it otherwise; and echoes the newest stamped HEARTBEAT. Gives the ms from the first request to the
// unit's arrival (UINT64_MAX: not within 3 s).
#define R36_ONE_WAY_NS (20U * MS_NS)
#define R36_QUEUE 64U
struct r36_flight {
    uint64_t at_ns; // arrival
    uint8_t kind;   // SENT_FRAGMENT or SENT_HEARTBEAT to the reader; 1 (named) or 0 (base only) to the writer
    uint32_t tx_us; // a HEARTBEAT's stamp; an ACKNACK's echo
};
struct r36_sim {
    uint32_t unit;
    uint32_t lost;
    uint32_t copies; // resends of the unit that reached the link
    uint32_t seen;   // sent_log entries read
    uint64_t done_ns;
    uint32_t hb_tx_us;  // the reader: the newest stamped HEARTBEAT it received
    uint64_t named_ns;  // ... when it last named the unit
    uint64_t retry_ns;  // ... when its retry timer last asked
    uint32_t karn;      // ... retries in a row
    uint64_t answer_ns; // ... a HEARTBEAT's answer due (0: none)
    struct r36_flight to_reader[R36_QUEUE];
    uint32_t to_reader_n;
    struct r36_flight to_writer[R36_QUEUE];
    uint32_t to_writer_n;
};

static void r36_push(struct r36_flight* queue, uint32_t* count, struct r36_flight flight) {
    if (*count < R36_QUEUE) {
        queue[(*count)++] = flight;
    }
}

// The first flight in `queue` due by `now`, taken out; false if none.
static bool r36_pop(struct r36_flight* queue, uint32_t* count, uint64_t now, struct r36_flight* out) {
    for (uint32_t i = 0; i < *count; i++) {
        if (queue[i].at_ns <= now) {
            *out = queue[i];
            queue[i] = queue[--(*count)];
            return true;
        }
    }
    return false;
}

// What the writer sent since the last look goes on the link: its fragments (resends of the unit) and its stamped
// HEARTBEATs.
static void r36_writer_sent(struct r36_sim* sim) {
    for (; sim->seen < sent_n; sim->seen++) {
        const struct sent* entry = &sent_log[sim->seen];
        bool stamped = entry->kind == SENT_HEARTBEAT && (entry->flags & tt_HEARTBEAT_FLAG_MEASURE_TX) != 0;
        if (entry->kind == SENT_FRAGMENT || stamped) {
            struct r36_flight flight = {entry->at_ns + R36_ONE_WAY_NS, entry->kind, stamped ? entry->seq_no : 0U};
            r36_push(sim->to_reader, &sim->to_reader_n, flight);
        }
    }
}

static void r36_reader_asks(struct r36_sim* sim, uint64_t now, bool named) {
    if (named) {
        sim->named_ns = now;
    }
    struct r36_flight flight = {now + R36_ONE_WAY_NS, named ? 1U : 0U, sim->hb_tx_us};
    r36_push(sim->to_writer, &sim->to_writer_n, flight);
}

static void r36_reader(struct r36_sim* sim, uint64_t now) {
    struct r36_flight flight;
    while (r36_pop(sim->to_reader, &sim->to_reader_n, now, &flight)) {
        if (flight.kind == SENT_FRAGMENT) {
            if (sim->copies++ >= sim->lost && sim->done_ns == 0) {
                sim->done_ns = now;
            }
        } else {
            sim->hb_tx_us = flight.tx_us;
            sim->answer_ns = sim->answer_ns == 0 ? now + (15U * MS_NS) : sim->answer_ns;
        }
    }
    if (sim->done_ns != 0) {
        return;
    }
    if (sim->answer_ns != 0 && now >= sim->answer_ns) {
        sim->answer_ns = 0;
        r36_reader_asks(sim, now, now - sim->named_ns >= 300U * MS_NS);
    }
    uint64_t interval = (100U * MS_NS) << (sim->karn < 2U ? sim->karn : 2U);
    if (now - sim->retry_ns >= interval) {
        sim->retry_ns = now;
        sim->karn++;
        r36_reader_asks(sim, now, true);
    }
}

// An ACKNACK with the unit at its base, named or not, echoing `echo_us`, read by the writer.
static void r36_writer_reads(const struct r36_sim* sim, bool named, uint32_t echo_us) {
    uint8_t datagram[sizeof(struct tt_AckNackHeader) + sizeof(uint64_t) + sizeof(struct tt_AckNackMeasureEcho)];
    memset(datagram, 0, sizeof(datagram));
    struct tt_AckNackHeader* acknack = (struct tt_AckNackHeader*)datagram;
    acknack->endpoint_id = pub.endpoint.id;
    acknack->entity_id = pub.endpoint.entity_id;
    acknack->sender_entity_id = PEER_ENTITY;
    acknack->seq_no = sim->unit;
    acknack->bitmap_words = named ? 1U : 0U;
    uint32_t words = named ? (uint32_t)sizeof(uint64_t) : 0U;
    if (named) {
        acknack->bitmap[0] = 1U;
    }
    struct tt_AckNackMeasureEcho* block =
        (struct tt_AckNackMeasureEcho*)(datagram + sizeof(struct tt_AckNackHeader) + words);
    block->measure.kind = tt_ACKNACK_MEASURE_KIND;
    block->measure.length = sizeof(struct tt_AckNackMeasureEcho);
    block->measure.q_floor_8us = tt_ACKNACK_MEASURE_NONE;
    block->echo_last_us = echo_us;
    struct tt_Header header = {.magic_value = NATIVE_MAGIC_VALUE, .version = tt_VERSION, .source = PEER_ID};
    uint32_t length = (uint32_t)(sizeof(struct tt_AckNackHeader) + words + sizeof(struct tt_AckNackMeasureEcho));
    node.pacers[0].until_ns = test_mock_now;
    EXPECT_TRUE(process_acknack(&node, &header, datagram, 0, length, PEER_IP, 8282));
}

static void r36_writer(struct r36_sim* sim, uint64_t now) {
    struct r36_flight flight;
    while (r36_pop(sim->to_writer, &sim->to_writer_n, now, &flight)) {
        r36_writer_reads(sim, flight.kind != 0U, flight.tx_us);
    }
    for (uint32_t entries = 0; entries < 64U; entries++) {
        uint64_t next = 0;
        bool has_next = false;
        if (!sched_next_time(&node, &next) || next > now) {
            break;
        }
        (void)run_due_entry(&node, now, &has_next, &next);
    }
}

static uint64_t r36_model(uint32_t lost) {
    static struct r36_sim sim;
    memset(&sim, 0, sizeof(sim));
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE_MEASURE);
    sim.unit = pub.seq_no + 1U + 30U;
    sim.lost = lost;
    publish_and_send();
    struct tt_PeerAck* ack = find_peer_ack(&pub, PEER_ID, PEER_ENTITY);
    EXPECT_TRUE(ack != NULL);
    ack->repair_srtt_ns = 55U * (uint32_t)MS_NS; // the repair timeout of the trace, ~110 ms; no RACK (the last unit)
    ack->repair_rack_rtt_ns = 0;
    ack->repair_min_arrived_ns = 0;
    sim.seen = sent_n;
    uint64_t t0 = test_mock_now;
    sim.retry_ns = t0;
    r36_reader_asks(&sim, t0, true); // the original was lost: the first request
    for (uint64_t now = t0; now < t0 + (3U * tt_SECOND) && sim.done_ns == 0; now += 100000U) {
        test_mock_now = now > test_mock_now ? now : test_mock_now;
        r36_writer(&sim, test_mock_now);
        r36_writer_sent(&sim);
        r36_reader(&sim, test_mock_now);
    }
    destroy_adaptive();
    return sim.done_ns != 0 ? (sim.done_ns - t0) / MS_NS : UINT64_MAX;
}

// F1 + F2 on the chain of N4 r7 fmtu sample 36 (four resends lost in a row; 1,099 ms on the rig, the reader naming the
// unit 103, 206 and 412 ms apart): each lost resend now costs a reorder window, a round trip and the reader's answer.
// Mutants: F1 gone, F2 gone, both gone (the chain then runs on the reader's backed-off timer).
static void test_the_n4_r7_tail_chain_model(void) {
    uint64_t one = r36_model(1U);
    uint64_t four = r36_model(4U);
    printf("r36 model: unit through %llu ms after the first request with 1 resend lost, %llu ms with 4\n",
           (unsigned long long)one, (unsigned long long)four);
    EXPECT_TRUE(one <= 150U);
    EXPECT_TRUE(four <= 450U);
}

// The head's queue allowed for the sample (ap_note_head_burst()): S2's 4 Mbit/s, 41 ms path (target 41 / 4 ms), a
// 64-datagram unpaced head (787 kbit: 197 ms of the link) in a 1 MiB sample (682 units: 2.1 s) at `t0` when `head`,
// then blocks every 20 ms reading q_ms from `from_ms` to `until_ms`. Returns the queue trips; *first_ms the first one's
// time.
static uint64_t head_queue_replay(struct ap_pacer* ap, uint64_t t0, bool head, uint64_t q_ms, uint64_t from_ms,
                                  uint64_t until_ms, uint64_t* first_ms) {
    measure_cruise(ap, t0, 4000000ULL, 4000000ULL);
    measure_block(ap, t0, 0, 3990000ULL, 25); // blocks are coming: the receiver guard drives
    if (head) {
        ap_note_head_burst(ap, t0, 64ULL * 1538ULL * 8ULL, 682ULL * 1538ULL * 8ULL);
    }
    *first_ms = 0;
    for (uint64_t ms = from_ms; ms <= until_ms; ms += 20) {
        uint64_t trips = ap->queue_trips;
        measure_block(ap, t0 + (ms * MS_NS), q_ms, 3990000ULL, 20);
        if (ap->queue_trips != trips && *first_ms == 0) {
            *first_ms = ms;
        }
    }
    return ap->queue_trips;
}

static void test_measure_head_queue_raises_the_target_for_the_sample(void) {
    // P6's pattern on S2's link: the head's own queue (26 ms against the 10 ms target) held while the rest of the
    // sample is paced at the link's rate - 600 ms here - trips nothing, and the blocks it kept under are counted;
    // without the head noted it trips at the second block.
    struct ap_pacer ap;
    uint64_t first = 0;
    const uint64_t t0 = 20U * tt_SECOND;
    EXPECT_EQ_U64(0, head_queue_replay(&ap, t0, true, 26U, 20U, 600U, &first));
    EXPECT_TRUE(!ap.draining);
    EXPECT_TRUE(ap.m_hb_skips >= 25U);
    EXPECT_EQ_U64(196U * MS_NS, ap_hb_q_ns(&ap) / MS_NS * MS_NS); // 787 kbit / 4 Mbit/s: 196.9 ms
    EXPECT_TRUE(head_queue_replay(&ap, t0, false, 26U, 20U, 600U, &first) >= 1U);
    EXPECT_EQ_U64(40, first);
    // A queue above head + target is the link's: it trips at the second block, inside the sample.
    EXPECT_TRUE(head_queue_replay(&ap, t0, true, 260U, 100U, 140U, &first) >= 1U);
    EXPECT_EQ_U64(120, first);
    EXPECT_TRUE(ap.draining);
    // After the sample's window (2.1 s + RTprop) the plain target applies again.
    uint64_t after_ms = (682ULL * 1538ULL * 8ULL * 1000ULL / 4000000ULL) + 41U + 1U;
    EXPECT_TRUE(head_queue_replay(&ap, t0, true, 26U, after_ms, after_ms + 20U, &first) >= 1U);
    EXPECT_EQ_U64(after_ms + 20U, first);
    // A queue under the target is no queue, as before: nothing counted.
    EXPECT_EQ_U64(0, head_queue_replay(&ap, t0, true, 2U, 20U, 600U, &first));
    EXPECT_EQ_U64(0, ap.m_hb_skips);
}

static void test_measure_the_head_is_noted_when_it_goes(void) {
    // The writer notes the unpaced head when a sample's train goes (train_head()): the window opens at the send.
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE_MEASURE);
    uint64_t before = test_mock_now;
    publish_and_send();
    if (node.rate[0].trains_sent != 0) {
        EXPECT_TRUE(node.rate[0].ap.m_hb_until_ns > before);
    } else {
        EXPECT_EQ_U64(0, node.rate[0].ap.m_hb_until_ns);
    }
    EXPECT_TRUE(node.rate[0].trains_sent != 0); // the link's first sample goes with a train
    destroy_adaptive();
}

// K1 (ab/wire-fp-echo-g12e, pace_charge()): on an ADAPTIVE link the context's first sends go unpaced - the bucket does
// not move - up to TT_G12E_K1_UNITS full frames on the wire, then paced as before; switched off, every send is paced.
// Mutants: K1 gone; no limit; the limit not ending the free start.
static void test_g12e_the_first_sends_go_unpaced(void) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    node.large.g12e_off = G12E_K2_OFF | G12E_K3_OFF | G12S_OFF;
    uint64_t limit = (uint64_t)TT_G12E_K1_UNITS * node.rate[0].unit_wire;
    uint64_t until = node.pacers[0].until_ns;
    pace_charge(&node, PEER_IP, 1400U, test_mock_now);
    EXPECT_EQ_U64(until, node.pacers[0].until_ns); // free: the bucket does not move
    EXPECT_EQ_U64(1, node.large.k1_free_datagrams);
    EXPECT_TRUE(node.large.k1_free_bytes > 1400U);
    for (uint32_t i = 0; i < 200U && !node.large.k1_done; i++) {
        pace_charge(&node, PEER_IP, 1400U, test_mock_now);
    }
    EXPECT_TRUE(node.large.k1_done);
    EXPECT_TRUE(node.large.k1_free_bytes <= limit);
    EXPECT_TRUE(node.large.k1_free_bytes + 1600U > limit); // all of it was used
    EXPECT_TRUE(node.large.k1_free_datagrams >= TT_G12E_K1_UNITS - 2U);
    EXPECT_TRUE(node.pacers[0].until_ns > test_mock_now); // the send that ended it was paced
    until = node.pacers[0].until_ns;
    uint64_t free_datagrams = node.large.k1_free_datagrams;
    pace_charge(&node, PEER_IP, 1400U, test_mock_now);
    EXPECT_TRUE(node.pacers[0].until_ns > until);
    EXPECT_EQ_U64(free_datagrams, node.large.k1_free_datagrams);
    destroy_adaptive();
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE); // switched off (the tests before it): paced from the first
    until = node.pacers[0].until_ns > test_mock_now ? node.pacers[0].until_ns : test_mock_now;
    pace_charge(&node, PEER_IP, 1400U, test_mock_now);
    EXPECT_TRUE(node.pacers[0].until_ns > until);
    EXPECT_EQ_U64(0, node.large.k1_free_datagrams);
    destroy_adaptive();
}

// K2 (large_resend_due()): on an ADAPTIVE link a request for a resent unit is answered once TT_G12E_K2_GAP has passed
// since its last resend, whatever G2, RACK or the timeout would hold; inside the gap it is held. Off an ADAPTIVE link
// it is held as before. Mutants: K2 gone; no gap; on any link.
static void test_g12e_the_writer_answers_without_a_hold(void) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    node.large.g12e_off =
        G12E_K1_OFF | G12E_K3_OFF | G12Q_OFF | G12S_OFF; // K2 as it was: g12q waits for the 500 ms srtt
    uint32_t first_seq = pub.seq_no + 1U;
    publish_and_send();
    node.pacers[0].until_ns = test_mock_now;
    struct tt_PeerAck* ack = find_peer_ack(&pub, PEER_ID, PEER_ENTITY);
    EXPECT_TRUE(ack != NULL);
    ack->repair_srtt_ns = 500U * (uint32_t)MS_NS; // the repair timeout: 1 s; no RACK
    ack->repair_rack_rtt_ns = 0;
    ack->repair_min_arrived_ns = 0;
    uint32_t unit = first_seq + 30U;
    uint32_t mark = sent_n;
    named_acknack(unit); // its resend
    EXPECT_EQ_U32(1, count_fragments_from(mark));
    test_mock_now += 5U * MS_NS; // inside the gap: held
    node.pacers[0].until_ns = test_mock_now;
    mark = sent_n;
    uint64_t held = node.large.resend_held;
    named_acknack(unit);
    EXPECT_EQ_U32(0, count_fragments_from(mark));
    EXPECT_EQ_U64(held + 1U, node.large.resend_held);
    EXPECT_EQ_U64(0, node.large.k2_resends);
    for (uint32_t i = 0; i < 3U; i++) { // every 10 ms after: answered each time, no hold, no back-off
        test_mock_now += 10U * MS_NS;
        node.pacers[0].until_ns = test_mock_now;
        mark = sent_n;
        named_acknack(unit);
        EXPECT_EQ_U32(1, count_fragments_from(mark));
    }
    EXPECT_EQ_U64(3, node.large.k2_resends);
    // Off an ADAPTIVE link the request is held as before.
    uint32_t plain_unit = first_seq + 50U;
    node.pacers[0].until_ns = test_mock_now;
    answer_request_for(plain_unit);
    struct large_order plain = {.active = true, .timeout = (uint32_t)(tt_SECOND >> LARGE_REPAIR_SHIFT)};
    EXPECT_TRUE(!due_after(plain_unit, 20U * MS_NS, &plain));
    EXPECT_EQ_U64(3, node.large.k2_resends);
    destroy_adaptive();
}

// K3 (large_resend()): a unit asked for again RTprop or more after its first resend goes as TT_G12E_K3_DATA_COPIES
// copies; asked for again sooner, once; switched off, once. Mutants: K3 gone; copies from the second resend whatever
// its age; the age taken from the last resend instead of the first.
static void test_g12e_a_stalled_resend_goes_as_copies(void) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    node.large.g12e_off = G12E_K1_OFF | G12Q_OFF | G12S_OFF; // K3 as it was
    uint32_t first_seq = pub.seq_no + 1U;
    publish_and_send();
    node.pacers[0].until_ns = test_mock_now;
    uint64_t rtprop = ap_rtprop_ns(&node.rate[0].ap);
    EXPECT_TRUE(rtprop > 8U * MS_NS && rtprop <= 16U * MS_NS); // 10 ms here
    uint32_t unit = first_seq + 30U;
    uint32_t mark = sent_n;
    named_acknack(unit); // its first resend
    EXPECT_EQ_U32(1, count_fragments_from(mark));
    test_mock_now += 8U * MS_NS; // the first resend younger than RTprop: once
    node.pacers[0].until_ns = test_mock_now;
    mark = sent_n;
    named_acknack(unit);
    EXPECT_EQ_U32(1, count_fragments_from(mark));
    EXPECT_EQ_U64(0, node.large.k3_data_copies);
    test_mock_now += 8U * MS_NS; // the first a round trip old, the last not: stalled
    node.pacers[0].until_ns = test_mock_now;
    mark = sent_n;
    named_acknack(unit);
    EXPECT_EQ_U32(TT_G12E_K3_DATA_COPIES, count_fragments_from(mark));
    EXPECT_EQ_U64(TT_G12E_K3_DATA_COPIES - 1U, node.large.k3_data_copies);
    destroy_adaptive();
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE); // switched off: once
    node.large.g12e_off = G12E_K1_OFF | G12E_K3_OFF | G12Q_OFF | G12S_OFF;
    first_seq = pub.seq_no + 1U;
    publish_and_send();
    node.pacers[0].until_ns = test_mock_now;
    unit = first_seq + 30U;
    named_acknack(unit);
    test_mock_now += rtprop + (20U * MS_NS);
    node.pacers[0].until_ns = test_mock_now;
    mark = sent_n;
    named_acknack(unit);
    EXPECT_EQ_U32(1, count_fragments_from(mark));
    EXPECT_EQ_U64(0, node.large.k3_data_copies);
    destroy_adaptive();
}

// g12q (g12q_k2_wait()): with the reader's repair round trip at 100 ms, K2 answers a request for a resent unit only
// once 100 ms have passed since its last resend - earlier requests are held and counted in g12q_held - then at once,
// with no back-off. An srtt under TT_G12E_K2_GAP leaves the gap as it was (held, not counted). Switched off, the gap
// alone. Mutants: g12q gone; the wait from the first resend; g12q_held counting the gap's own holds.
static void test_g12q_k2_waits_for_the_repair_round_trip(void) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    node.large.g12e_off = G12E_K1_OFF | G12E_K3_OFF | G12S_OFF; // g12s off: the srtt here is set, not folded
    uint32_t first_seq = pub.seq_no + 1U;
    publish_and_send();
    node.pacers[0].until_ns = test_mock_now;
    struct tt_PeerAck* ack = find_peer_ack(&pub, PEER_ID, PEER_ENTITY);
    EXPECT_TRUE(ack != NULL);
    ack->repair_srtt_ns = 100U * (uint32_t)MS_NS;
    ack->repair_rack_rtt_ns = 0;
    ack->repair_min_arrived_ns = 0;
    uint32_t unit = first_seq + 30U;
    uint32_t mark = sent_n;
    named_acknack(unit); // its first resend
    EXPECT_EQ_U32(1, count_fragments_from(mark));
    uint64_t steps[] = {20U * MS_NS, 50U * MS_NS}; // 20 and 70 ms after it: held by g12q
    for (uint32_t i = 0; i < 2U; i++) {
        test_mock_now += steps[i];
        node.pacers[0].until_ns = test_mock_now;
        mark = sent_n;
        named_acknack(unit);
        EXPECT_EQ_U32(0, count_fragments_from(mark));
        EXPECT_EQ_U64(i + 1U, node.large.g12q_held);
    }
    EXPECT_EQ_U64(0, node.large.k2_resends);
    test_mock_now += 40U * MS_NS; // 110 ms: answered
    node.pacers[0].until_ns = test_mock_now;
    mark = sent_n;
    named_acknack(unit);
    EXPECT_EQ_U32(1, count_fragments_from(mark));
    EXPECT_EQ_U64(1, node.large.k2_resends);
    test_mock_now += 20U * MS_NS; // the wait runs from that last resend: held again
    node.pacers[0].until_ns = test_mock_now;
    mark = sent_n;
    named_acknack(unit);
    EXPECT_EQ_U32(0, count_fragments_from(mark));
    EXPECT_EQ_U64(3, node.large.g12q_held);
    // An srtt under the gap: the gap as it was, its holds not g12q's.
    ack->repair_srtt_ns = 2U * (uint32_t)MS_NS;
    test_mock_now += 90U * MS_NS;
    node.pacers[0].until_ns = test_mock_now;
    named_acknack(unit); // answered (past both)
    test_mock_now += 4U * MS_NS;
    node.pacers[0].until_ns = test_mock_now;
    mark = sent_n;
    named_acknack(unit);
    EXPECT_EQ_U32(0, count_fragments_from(mark));
    EXPECT_EQ_U64(3, node.large.g12q_held);
    // Switched off: the gap alone, whatever the srtt.
    node.large.g12e_off |= G12Q_OFF;
    ack->repair_srtt_ns = 100U * (uint32_t)MS_NS;
    test_mock_now += 10U * MS_NS;
    node.pacers[0].until_ns = test_mock_now;
    mark = sent_n;
    named_acknack(unit);
    EXPECT_EQ_U32(1, count_fragments_from(mark));
    EXPECT_EQ_U64(3, node.large.g12q_held);
    destroy_adaptive();
}

// g12q (large_k3_stalled()): with the reader's repair round trip (100 ms) above RTprop (10 ms), a resend is stalled -
// K3's copies - only from 100 ms after the first resend; between RTprop and that it is not, and counted in g12q_held.
// Without the ACKNACK's order (a deferred repair) or switched off, RTprop as before. And end to end with K2: the
// request answered at 110 ms goes as TT_G12E_K3_DATA_COPIES copies. Mutants: g12q gone; the srtt taken where it is
// below RTprop; the age from the last resend.
static void test_g12q_k3_waits_for_the_repair_round_trip(void) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    node.large.g12e_off = G12E_K1_OFF | G12S_OFF; // g12s off: the srtt here is set, not folded
    uint32_t first_seq = pub.seq_no + 1U;
    publish_and_send();
    node.pacers[0].until_ns = test_mock_now;
    uint64_t rtprop = ap_rtprop_ns(&node.rate[0].ap);
    EXPECT_TRUE(rtprop > 8U * MS_NS && rtprop <= 16U * MS_NS);
    struct tt_PeerAck* ack = find_peer_ack(&pub, PEER_ID, PEER_ENTITY);
    EXPECT_TRUE(ack != NULL);
    ack->repair_srtt_ns = 100U * (uint32_t)MS_NS;
    ack->repair_rack_rtt_ns = 0;
    ack->repair_min_arrived_ns = 0;
    uint32_t unit = first_seq + 30U;
    uint32_t mark = sent_n;
    named_acknack(unit); // its first resend
    EXPECT_EQ_U32(1, count_fragments_from(mark));
    struct large_order order = {.active = true,
                                .adaptive = true,
                                .srtt = (uint32_t)((100U * MS_NS) >> LARGE_REPAIR_SHIFT)};
    node.large.acknack_order = &order;
    test_mock_now += rtprop + (6U * MS_NS); // past RTprop, not the srtt
    uint64_t held = node.large.g12q_held;
    EXPECT_TRUE(!large_k3_stalled(&node, &pub, unit, &repair_peer));
    EXPECT_EQ_U64(held + 1U, node.large.g12q_held);
    node.large.g12e_off |= G12Q_OFF; // switched off: RTprop
    EXPECT_TRUE(large_k3_stalled(&node, &pub, unit, &repair_peer));
    node.large.g12e_off &= ~G12Q_OFF;
    node.large.acknack_order = NULL; // no order: RTprop
    EXPECT_TRUE(large_k3_stalled(&node, &pub, unit, &repair_peer));
    node.large.acknack_order = &order;
    order.srtt = (uint32_t)((5U * MS_NS) >> LARGE_REPAIR_SHIFT); // srtt under RTprop: RTprop
    EXPECT_TRUE(large_k3_stalled(&node, &pub, unit, &repair_peer));
    order.srtt = (uint32_t)((100U * MS_NS) >> LARGE_REPAIR_SHIFT);
    test_mock_now += 100U * MS_NS; // past the srtt
    EXPECT_TRUE(large_k3_stalled(&node, &pub, unit, &repair_peer));
    node.large.acknack_order = NULL;
    EXPECT_EQ_U64(held + 1U, node.large.g12q_held);
    destroy_adaptive();
    // End to end: K2 holds the requests inside the srtt; the one past it goes as K3's copies.
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    node.large.g12e_off = G12E_K1_OFF | G12S_OFF;
    first_seq = pub.seq_no + 1U;
    publish_and_send();
    node.pacers[0].until_ns = test_mock_now;
    ack = find_peer_ack(&pub, PEER_ID, PEER_ENTITY);
    EXPECT_TRUE(ack != NULL);
    ack->repair_srtt_ns = 100U * (uint32_t)MS_NS;
    ack->repair_rack_rtt_ns = 0;
    ack->repair_min_arrived_ns = 0;
    unit = first_seq + 30U;
    named_acknack(unit);
    test_mock_now += 16U * MS_NS; // K3 alone would copy here; K2 with g12q holds it
    node.pacers[0].until_ns = test_mock_now;
    mark = sent_n;
    named_acknack(unit);
    EXPECT_EQ_U32(0, count_fragments_from(mark));
    EXPECT_EQ_U64(0, node.large.k3_data_copies);
    test_mock_now += 94U * MS_NS; // 110 ms
    node.pacers[0].until_ns = test_mock_now;
    mark = sent_n;
    named_acknack(unit);
    EXPECT_EQ_U32(TT_G12E_K3_DATA_COPIES, count_fragments_from(mark));
    EXPECT_EQ_U64(TT_G12E_K3_DATA_COPIES - 1U, node.large.k3_data_copies);
    destroy_adaptive();
}

// K2 and K3 on the reader (acknack_retry_delay(), repair_in_flight_ns(), g12e_nack_copies()): a reader of large
// samples on a context with an ADAPTIVE link retries every 10 ms with no back-off and names again what it named 10 ms
// ago; its retry goes as TT_G12E_K3_NACK_COPIES copies once the watermark's first request is older than the repair
// transit time, once before. A writer it has no large sample from, or switched off: as before. Mutants: K2 gone; the
// back-off kept; K3 before the transit time; K3 for any proxy.
static void test_g12e_the_reader_asks_again_every_10_ms(void) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    node.large.g12e_off = G12E_K1_OFF | G12S_OFF;
    struct tt_WriterProxy proxy;
    memset(&proxy, 0, sizeof(proxy));
    proxy.transit_srtt_ns = 40U * (uint32_t)MS_NS;
    proxy.transit_rttvar_ns = 2U * (uint32_t)MS_NS;
    proxy.backoff = 3;
    EXPECT_TRUE(repair_in_flight_ns(&node, &proxy) >= 48U * MS_NS); // no large sample from it: as before
    EXPECT_TRUE(acknack_retry_delay(&node, &proxy) != TT_G12E_K2_REASK_NS);
    proxy.large_arrival_ns = test_mock_now + 1U;
    EXPECT_EQ_U64(TT_G12E_K2_REASK_NS, repair_in_flight_ns(&node, &proxy));
    EXPECT_EQ_U64(TT_G12E_K2_REASK_NS, acknack_retry_delay(&node, &proxy)); // the back-off ignored
    proxy.ack_seq_no = 100U;
    proxy.probe_seq_no = 100U;
    proxy.probe_ns = test_mock_now + 1U;
    uint64_t transit = (40U + 8U) * MS_NS; // srtt + 4 rttvar
    EXPECT_EQ_U32(1, g12e_nack_copies(&node, &proxy, proxy.probe_ns + transit - MS_NS));
    EXPECT_EQ_U32(TT_G12E_K3_NACK_COPIES, g12e_nack_copies(&node, &proxy, proxy.probe_ns + transit + MS_NS));
    proxy.probe_seq_no = 99U; // the probe is another watermark's
    EXPECT_EQ_U32(1, g12e_nack_copies(&node, &proxy, proxy.probe_ns + transit + MS_NS));
    proxy.probe_seq_no = 100U;
    node.large.g12e_off = G12E_K1_OFF | G12E_K2_OFF | G12E_K3_OFF | G12S_OFF;
    EXPECT_TRUE(repair_in_flight_ns(&node, &proxy) >= 48U * MS_NS);
    EXPECT_TRUE(acknack_retry_delay(&node, &proxy) != TT_G12E_K2_REASK_NS);
    EXPECT_EQ_U32(1, g12e_nack_copies(&node, &proxy, proxy.probe_ns + transit + MS_NS));
    destroy_adaptive();
}

// Runs the context's timers for `span` of mock time.
static void run_for(uint64_t span) {
    uint64_t end = test_mock_now + span;
    uint32_t entries = 0;
    uint64_t next = 0;
    bool has_next = false;
    while (entries < 100000U && sched_next_time(&node, &next) && next <= end) {
        test_mock_now = next > test_mock_now ? next : test_mock_now;
        while (entries < 100000U && run_due_entry(&node, test_mock_now, &has_next, &next)) {
            entries++;
        }
    }
    test_mock_now = end;
}

// The send times of the HEARTBEATs naming `last` from sent_log[from] on, into at[] (up to `max`): how many.
static uint32_t heartbeats_naming(uint32_t last, uint32_t from, uint64_t* at, uint32_t max) {
    uint32_t n = 0;
    for (uint32_t i = from; i < sent_n && n < max; i++) {
        if (sent_log[i].kind == SENT_HEARTBEAT && (sent_log[i].flags & tt_HEARTBEAT_FLAG_TRAIN) == 0 &&
            sent_log[i].seq_no == last) {
            at[n++] = sent_log[i].at_ns;
        }
    }
    return n;
}

// g12f B (large_ack_chase(), g12f_chase_wait()): on an ADAPTIVE context the end-of-sample HEARTBEAT of a sample nobody
// has acknowledged goes again every TT_G12F_CHASE_NS for TT_G12F_B_FIXED_CHASES chases, then doubles as before;
// switched off, it starts at the retry interval and doubles. Mutants: B gone; no limit; the doubling kept from the
// first chase.
static void test_g12f_the_tail_is_chased_every_10_ms(void) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    node.large.g12e_off = G12E_K1_OFF | G12E_K3_OFF | G12S_OFF;
    publish_and_send();
    uint32_t last = pub.seq_no;
    sent_n = 0;
    uint64_t start = test_mock_now;
    run_for(55U * MS_NS);
    uint64_t at[64];
    uint32_t n = heartbeats_naming(last, 0, at, 64);
    EXPECT_TRUE(n >= 5U); // at 10, 20, 30, 40, 50 ms
    EXPECT_TRUE(at[0] - start <= TT_G12F_CHASE_NS);
    for (uint32_t i = 1; i < n; i++) {
        EXPECT_TRUE(at[i] - at[i - 1] <= TT_G12F_CHASE_NS);
    }
    EXPECT_EQ_U64(5, node.large.g12f_b_chases);
    EXPECT_EQ_U64(TT_G12F_CHASE_NS, pub.large_ack_wait_ns);
    run_for(600U * MS_NS); // past the fixed chases: doubling again
    EXPECT_EQ_U64(TT_G12F_B_FIXED_CHASES, node.large.g12f_b_chases);
    EXPECT_EQ_U64(TT_G12F_B_FIXED_CHASES, pub.g12f_b_chases);
    EXPECT_TRUE(pub.large_ack_wait_ns > TT_G12F_CHASE_NS);
    destroy_adaptive();
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE); // switched off: as before
    node.large.g12e_off = G12E_K1_OFF | G12E_K3_OFF | G12F_B_OFF | G12S_OFF;
    publish_and_send();
    run_for(300U * MS_NS);
    EXPECT_EQ_U64(0, node.large.g12f_b_chases);
    EXPECT_TRUE(pub.large_ack_wait_ns > 2U * TT_G12F_CHASE_NS);
    destroy_adaptive();
}

#if TT_G12K_LOG
// g12k LOG (g12k_log_unsent()): a unit a reader asks for the first time that does not go at once is counted by why.
// The link's first sample waits on its first train, so a unit past the train is not sent yet: asked for, it is counted
// not_sent. Control: a unit of the train, already sent, asked for - resent (or paced), never counted not_sent; and the
// same unit asked for again is not a first request.
static void test_g12k_log_counts_a_first_request_not_resent(void) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    uint32_t first_seq = pub.seq_no + 1U;
    uint8_t data[8] = {0};
    EXPECT_EQ_INT(tt_RET_OK, tt_Publisher_publish(&pub, (struct tt_Data*)data));
    EXPECT_EQ_U32(1, count_trains());
    uint64_t not_sent = node.large.g12k_unsent_not_sent;
    named_acknack(first_seq + 2U); // in the train: sent
    EXPECT_EQ_U64(not_sent, node.large.g12k_unsent_not_sent);
    named_acknack(first_seq + 60U); // past the train: not sent yet
    EXPECT_EQ_U64(not_sent + 1U, node.large.g12k_unsent_not_sent);
    printf("test_train: g12k LOG - not sent yet %llu, paced %llu, not queued %llu\n",
           (unsigned long long)(node.large.g12k_unsent_not_sent - not_sent),
           (unsigned long long)node.large.g12k_unsent_paced, (unsigned long long)node.large.g12k_unsent_dropped);
    run_until_sent();
    destroy_adaptive();
}
#endif

#if TT_G12J_P
// g12j P, one arm: a sample sent on a context at `rate_control` with g12e_off `off` (the B chase off, so only the end
// HEARTBEAT and its probes name the sample early), acknowledged `ack_ms` ms after its end HEARTBEAT (0: never). Which
// of the five probe times (+2, +4, +8, +16, +32 ms) had a HEARTBEAT the same as the end HEARTBEAT, as bits; and the
// count.
static uint32_t g12j_probe_bits(uint8_t rate_control, uint16_t off, uint32_t ack_ms, uint64_t* probes) {
    create_adaptive(rate_control);
    node.large.g12e_off = G12E_K1_OFF | G12E_K3_OFF | G12F_B_OFF | off | G12S_OFF;
    publish_and_send();
    uint32_t last = pub.seq_no;
    uint32_t end = UINT32_MAX;
    for (uint32_t i = 0; i < sent_n; i++) {
        if (sent_log[i].kind == SENT_HEARTBEAT && (sent_log[i].flags & tt_HEARTBEAT_FLAG_TRAIN) == 0 &&
            sent_log[i].seq_no == last) {
            end = i;
        }
    }
    EXPECT_TRUE(end != UINT32_MAX);
    struct sent beat = sent_log[end];
    uint32_t from = sent_n;
    if (ack_ms != 0) {
        run_timers_until(beat.at_ns + (ack_ms * MS_NS));
        bitmap_acknack(last + 1U, 0); // everything acknowledged
    }
    run_for(beat.at_ns + (80U * MS_NS) - test_mock_now); // past where a sixth (+64 ms) would go
    uint32_t bits = 0;
    for (uint32_t i = from; i < sent_n; i++) {
        for (uint32_t k = 0; k < TT_G12J_P_PROBES; k++) {
            if (sent_log[i].at_ns == beat.at_ns + (TT_G12J_P_FIRST_NS << k) && sent_log[i].kind == SENT_HEARTBEAT &&
                sent_log[i].seq_no == last && sent_log[i].flags == beat.flags && sent_log[i].len == beat.len) {
                bits |= 1U << k;
            }
        }
    }
    *probes = node.large.g12j_tail_probes;
    destroy_adaptive();
    return bits;
}

// g12j P (g12j_tail_probe()): on an ADAPTIVE context the end-of-sample HEARTBEAT goes again, the same, at +2, +4, +8,
// +16 and +32 ms while the sample is unacknowledged. Controls: switched off (G12J_P_OFF), not ADAPTIVE, and the sample
// acknowledged at +3 ms (the +2 probe only). Mutants: P gone; no acknowledgement check; the probes evenly 2 ms apart;
// a sixth probe; on without ADAPTIVE; the off bit ignored.
static void test_g12j_the_end_heartbeat_is_probed_at_2_4_8_16_32_ms(void) {
    uint64_t probes = 0;
    uint32_t bits = g12j_probe_bits(tt_RATE_CONTROL_ADAPTIVE, 0, 0, &probes);
    EXPECT_EQ_U32(0x1FU, bits);
    EXPECT_EQ_U64(TT_G12J_P_PROBES, probes);
    printf("test_train: g12j P on - probes at 0x%x, g12j_tail_probes %llu\n", bits, (unsigned long long)probes);
    EXPECT_EQ_U32(0, g12j_probe_bits(tt_RATE_CONTROL_ADAPTIVE, G12J_P_OFF, 0, &probes));
    EXPECT_EQ_U64(0, probes);
    EXPECT_EQ_U32(0, g12j_probe_bits(tt_RATE_CONTROL_OFF, 0, 0, &probes));
    EXPECT_EQ_U64(0, probes);
    EXPECT_EQ_U32(0x1U, g12j_probe_bits(tt_RATE_CONTROL_ADAPTIVE, 0, 3, &probes));
    EXPECT_EQ_U64(1, probes);
}
#endif

// g12f C4 (g12f_c4_tail()): switched on, right after a sample's last original its last TT_G12F_C4_UNITS units go once
// more to the reader, unasked, each as its first resend; the units before them do not. Off (the default): nothing.
// Mutants: C4 always on; the first units instead of the last; every sample's tail twice.
static void test_g12f_c4_resends_the_tail_once(void) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    node.large.g12e_off = G12E_K1_OFF | G12E_K3_OFF | G12S_OFF;
    EXPECT_EQ_U32(TT_G12F_C4_DEFAULT ? G12F_C4_ON : 0U, node.large.g12f_on);
    uint32_t first_seq = pub.seq_no + 1U;
    sent_n = 0;
    publish_and_send();
    const struct tt_LargeRecord* record = large_find(&pub, first_seq);
    EXPECT_TRUE(record != NULL);
    uint32_t count = record != NULL ? record->count : 0U;
    run_for(5U * MS_NS);
    EXPECT_EQ_U64(0, node.large.g12f_c4_resends);
    EXPECT_EQ_U32(count, count_fragments_from(0));
    destroy_adaptive();

    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    node.large.g12e_off = G12E_K1_OFF | G12E_K3_OFF | G12S_OFF;
    node.large.g12f_on = G12F_C4_ON;
    first_seq = pub.seq_no + 1U;
    sent_n = 0;
    publish_and_send();
    record = large_find(&pub, first_seq);
    EXPECT_TRUE(record != NULL);
    count = record != NULL ? record->count : 0U;
    EXPECT_TRUE(count > TT_G12F_C4_UNITS);
    EXPECT_EQ_U64(TT_G12F_C4_UNITS, node.large.g12f_c4_resends);
    run_for(50U * MS_NS); // a deferred one goes when the bucket has room
    EXPECT_EQ_U32(count + TT_G12F_C4_UNITS, count_fragments_from(0));
    uint32_t last = first_seq + count - 1U;
    for (uint32_t k = 0; k < TT_G12F_C4_UNITS; k++) {
        EXPECT_TRUE(large_repair_is(large_repair_slot(&node, last - k), &pub, last - k, PEER_ID));
    }
    EXPECT_TRUE(
        !large_repair_is(large_repair_slot(&node, last - TT_G12F_C4_UNITS), &pub, last - TT_G12F_C4_UNITS, PEER_ID));
    EXPECT_TRUE(!large_repair_is(large_repair_slot(&node, first_seq), &pub, first_seq, PEER_ID));
    EXPECT_EQ_U64(TT_G12F_C4_UNITS, node.large.g12f_c4_resends); // once per sample
    destroy_adaptive();
}

// g12f A (g12f_reask_while_sending(), acknack_retry()): a K2 reader - large samples from the writer, an ADAPTIVE link
// - is not held by the busy-writer gate; any other, or switched off (A or K2), is, as before; a writer not sending is
// not gated either way. Mutants: A gone; A for any proxy; A's switch ignored.
// The first fragment after the link's first TRAIN HEARTBEAT in sent_log, and that HEARTBEAT's index (UINT32_MAX: none).
static uint32_t after_first_train(uint32_t* heartbeat) {
    *heartbeat = UINT32_MAX;
    for (uint32_t i = 0; i < sent_n; i++) {
        if (*heartbeat == UINT32_MAX && sent_log[i].kind == SENT_HEARTBEAT &&
            (sent_log[i].flags & tt_HEARTBEAT_FLAG_TRAIN) != 0) {
            *heartbeat = i;
        } else if (*heartbeat != UINT32_MAX && sent_log[i].kind == SENT_FRAGMENT) {
            return i;
        }
    }
    return UINT32_MAX;
}

// g12g A1 (g12g_a1_go_on(), large_paced_count()): while K1's free start covers the rest of the sample, the link's first
// train is not waited for - the rest goes on at once, unpaced as K1 sends it - and the answer, when it comes, still
// sets the rate. Past what K1 covers (a 256 KiB sample, 180 units), or with A1 off, the wait stands as before.
static void test_g12g_a1_the_first_train_is_not_waited_for_while_k1_covers_the_rest(void) {
    for (int arm = 0; arm < 3; arm++) { // 0: A1, 128 KiB; 1: A1 off; 2: A1, 256 KiB
        create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
        node.large.g12e_off =
            G12E_K2_OFF | G12E_K3_OFF | G12F_A_OFF | G12F_B_OFF | G12G_A2_OFF | (arm == 1 ? G12G_A1_OFF : 0U);
        sample_len = (arm == 2 ? 256U : 128U) * 1024U;
        publish_and_send();
        uint32_t heartbeat = 0;
        uint32_t after = after_first_train(&heartbeat);
        EXPECT_TRUE(heartbeat != UINT32_MAX && after != UINT32_MAX);
        bool waited = sent_log[after].at_ns >= sent_log[0].at_ns + TRAIN_WAIT_NS - TRAIN_POLL_NS;
        EXPECT_TRUE(arm == 0 ? !waited : waited);
        EXPECT_EQ_U64(arm == 0 ? 1U : 0U, node.large.g12g_a1_unheld);
        if (arm == 0) {
            EXPECT_EQ_U64(sent_log[0].at_ns, sent_log[after].at_ns); // K1: unpaced, at once
            EXPECT_TRUE(!node.large.k1_done);
            struct tt_PeerAck* ack = find_peer_ack(&pub, PEER_ID, PEER_ENTITY);
            EXPECT_TRUE(ack != NULL && ack->train_open); // still answered: the rate for the next sample
            rate_acknack(&node, PEER_IP, PEER_ID, ack, ack->train_seq + 1U, ack->train_seq + 1U,
                         span_for(ack, 30U * MBIT));
            EXPECT_TRUE(within_pct(node.rate[0].ap.train_est_bps, 30U * MBIT, 2));
        }
        destroy_adaptive();
    }
}

// g12g A2 (g12g_a2_alone_train(), large_send_mtu()): the hybrid transport's alone sample - a reader whose loss is not
// measured yet - carries the link's first train. On a fast wired link (ETHERNET, answered as a 1 Gbit/s reader would)
// its k units leave in one batch with one send time, as any train: the reader's span is the link's, not the send calls'
// (one a call they would be spaced by the calls, and a fast link read low), and the answer reads 1 Gbit/s. The reader's
// first p rests on the same frames as without A2 - every unit an MTU unit, in order, of the same type and size, those
// after the train one a call - and the sample is still the alone one; only the TRAIN HEARTBEAT is added.
static struct sent g12g_off_log[1024];

// The fragments of sent_log against g12g_off_log's first off_n entries: the same, in type, size and order.
static uint32_t g12g_expect_same_fragments(uint32_t off_n) {
    uint32_t j = 0;
    uint32_t fragments = 0;
    for (uint32_t i = 0; i < sent_n; i++) {
        if (sent_log[i].kind != SENT_FRAGMENT) {
            continue;
        }
        while (j < off_n && g12g_off_log[j].kind != SENT_FRAGMENT) {
            j++;
        }
        EXPECT_TRUE(j < off_n);
        if (j >= off_n) {
            return fragments;
        }
        EXPECT_EQ_U32(g12g_off_log[j].type, sent_log[i].type);
        EXPECT_EQ_U32(g12g_off_log[j].len, sent_log[i].len);
        j++;
        fragments++;
    }
    while (j < off_n && g12g_off_log[j].kind != SENT_FRAGMENT) {
        j++;
    }
    EXPECT_EQ_U32(off_n, j); // no fragment of the A2-off run left over
    return fragments;
}

// sent_log's first 16 fragments in one batch at one send time, ahead of the TRAIN HEARTBEAT; every later one a call.
static void g12g_expect_train_batched(void) {
    uint32_t heartbeat = 0;
    uint32_t after = after_first_train(&heartbeat);
    EXPECT_TRUE(heartbeat != UINT32_MAX && after != UINT32_MAX);
    uint32_t seen = 0;
    int last_batch = -1;
    for (uint32_t i = 0; i < sent_n; i++) {
        if (sent_log[i].kind != SENT_FRAGMENT) {
            continue;
        }
        if (seen < 16U) {
            EXPECT_EQ_U64(sent_log[0].at_ns, sent_log[i].at_ns);
            EXPECT_TRUE(seen == 0U || last_batch == sent_log[i].batch);
            EXPECT_TRUE(i < heartbeat);
        } else {
            EXPECT_TRUE(sent_log[i].batch != last_batch); // one a call
        }
        last_batch = sent_log[i].batch;
        seen++;
    }
}

static void test_g12g_a2_the_alone_sample_carries_the_first_train(void) {
    uint32_t off_n = 0;
    for (int arm = 0; arm < 2; arm++) { // 0: A2 off (the frames before it); 1: A2
        create_adaptive_on(tt_LINK_PROFILE_ETHERNET, tt_RATE_CONTROL_ADAPTIVE, tt_LARGE_FRAGMENTATION_AUTO);
        node.large.g12e_off = G12E_K1_OFF | G12E_K2_OFF | G12E_K3_OFF | G12F_A_OFF | G12F_B_OFF | G12G_A1_OFF |
                              (arm == 0 ? G12G_A2_OFF : 0U);
        publish_and_send();
        EXPECT_TRUE(pub.large_cursor.alone[0]); // the hybrid's measuring sample still
        EXPECT_EQ_U32(arm == 0 ? 0U : 1U, count_trains());
        EXPECT_EQ_U64(arm == 0 ? 0U : 1U, node.large.g12g_a2_trains);
        if (arm == 0) {
            memcpy(g12g_off_log, sent_log, sizeof(sent_log));
            off_n = sent_n;
            destroy_adaptive();
            continue;
        }
        // The same frames, in the same order; the train's back to back, the rest one a call.
        EXPECT_EQ_U32(large_record_at(&pub, 0)->count, g12g_expect_same_fragments(off_n));
        g12g_expect_train_batched();
        struct tt_PeerAck* ack = find_peer_ack(&pub, PEER_ID, PEER_ENTITY);
        EXPECT_TRUE(ack != NULL && ack->train_open);
        EXPECT_EQ_U32(16, ack->train_k);
        EXPECT_TRUE(ack->train_wire > 1400U); // MTU units' wire size
        rate_acknack(&node, PEER_IP, PEER_ID, ack, ack->train_seq + 1U, ack->train_seq + 1U,
                     span_for(ack, 1000U * MBIT));
        EXPECT_TRUE(within_pct(node.rate[0].ap.train_est_bps, 1000U * MBIT, 2));
        destroy_adaptive();
    }
}

// g12h A (g12h_a_sample_begins(), g12h_a_seed()): a link whose first train got no usable answer - its units held, no
// span, as on the rig when a unit of it or the answer was lost (M2 g12g, 3 of 48 runs) - takes the rate the receiver
// timed as its estimate once the next sample begins, or as soon as the reading comes during it, so that sample does not
// go at the start rate. Not with the first train answered, nor a reading at or below the rate sent at (the pacer's,
// not the link's), nor with A off. The next train answered sets the estimate as the link's first would: the seed is
// not in the train history.
struct g12h_run {
    uint64_t send1_ns; // sample 1: its first fragment to its last
    uint64_t est_bps;  // the train estimate after sample 1 (and the later answer, if any)
    uint64_t seeds;
    uint64_t seeds0; // after sample 0
};

// sent_log's first fragment to its last.
static uint64_t g12h_fragments_span(void) {
    uint64_t first = UINT64_MAX;
    uint64_t last = 0;
    for (uint32_t i = 0; i < sent_n; i++) {
        if (sent_log[i].kind == SENT_FRAGMENT) {
            first = sent_log[i].at_ns < first ? sent_log[i].at_ns : first;
            last = sent_log[i].at_ns > last ? sent_log[i].at_ns : last;
        }
    }
    return first == UINT64_MAX ? 0U : last - first;
}

struct g12h_arm {
    uint8_t off;
    uint64_t first_bps; // sample 0's train answered at this rate; 0: its units held, no span
    uint64_t rx_bps;    // the rate the receiver timed
    bool mid;           // that reading comes 10 ms into sample 1 (an ACKNACK), else before it begins
    uint64_t later_bps; // sample 1's train answered after it at this rate; 0: not
    bool early;         // the reading there before sample 0 as well
};

// Two 128 KiB samples with K1 and A1 (sample 0's train not waited for).
static struct g12h_run g12h_two_samples(struct g12h_arm arm) {
    struct g12h_run run = {0};
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    node.large.g12e_off = G12E_K2_OFF | G12E_K3_OFF | G12F_A_OFF | G12F_B_OFF | G12G_A2_OFF | arm.off | G12S_OFF;
    sample_len = 128U * 1024U;
    node.rate[0].ap.m_last_rx_bps = arm.early ? arm.rx_bps : 0U;
    publish_and_send();
    run.seeds0 = node.large.g12h_a_seeds;
    struct tt_PeerAck* ack = find_peer_ack(&pub, PEER_ID, PEER_ENTITY);
    EXPECT_TRUE(ack != NULL && ack->train_open);
    uint32_t held = ack != NULL ? ack->train_seq + 1U : 0U;
    if (ack != NULL) {
        rate_acknack(&node, PEER_IP, PEER_ID, ack, held, held, arm.first_bps != 0 ? span_for(ack, arm.first_bps) : 0U);
    }
    test_mock_now += 100U * MS_NS;
    node.rate[0].ap.m_last_rx_bps = arm.mid ? 0U : arm.rx_bps;
    sent_n = 0;
    uint8_t data[8] = {0};
    EXPECT_EQ_INT(tt_RET_OK, tt_Publisher_publish(&pub, (struct tt_Data*)data));
    if (arm.mid && ack != NULL && sent_n != 0) {
        run_timers_until(sent_log[0].at_ns + (10U * MS_NS));
        node.rate[0].ap.m_last_rx_bps = arm.rx_bps;
        rate_acknack(&node, PEER_IP, PEER_ID, ack, held, held, 0U);
    }
    run_until_sent();
    run.send1_ns = g12h_fragments_span();
    if (arm.later_bps != 0 && ack != NULL && ack->train_open) {
        rate_acknack(&node, PEER_IP, PEER_ID, ack, ack->train_seq + 1U, ack->train_seq + 1U,
                     span_for(ack, arm.later_bps));
    }
    run.est_bps = node.rate[0].ap.train_est_bps;
    run.seeds = node.large.g12h_a_seeds;
    destroy_adaptive();
    return run;
}

static void test_g12h_a_a_first_train_with_no_usable_answer_leaves_no_start_rate(void) {
    struct g12h_run on = g12h_two_samples((struct g12h_arm) {.rx_bps = 30U * MBIT});
    struct g12h_run off = g12h_two_samples((struct g12h_arm) {.off = G12H_A_OFF, .rx_bps = 30U * MBIT});
    struct g12h_run mid = g12h_two_samples((struct g12h_arm) {.rx_bps = 30U * MBIT, .mid = true});
    struct g12h_run answered = g12h_two_samples((struct g12h_arm) {.first_bps = 30U * MBIT, .rx_bps = 60U * MBIT});
    struct g12h_run low = g12h_two_samples((struct g12h_arm) {.rx_bps = 500000ULL});
    struct g12h_run later = g12h_two_samples((struct g12h_arm) {.rx_bps = 30U * MBIT, .later_bps = 60U * MBIT});
    struct g12h_run early = g12h_two_samples((struct g12h_arm) {.rx_bps = 30U * MBIT, .early = true});
    EXPECT_EQ_U64(0, early.seeds0); // the first train not gone yet: no seed
    EXPECT_EQ_U64(1, early.seeds);
    EXPECT_EQ_U64(1, on.seeds);
    EXPECT_TRUE(within_pct(on.est_bps, 30U * MBIT, 2));
    EXPECT_TRUE(on.send1_ns * 2U < off.send1_ns); // 34 against 115 ms: not at the start rate
    EXPECT_EQ_U64(0, off.seeds);
    EXPECT_EQ_U64(0, off.est_bps);
    EXPECT_EQ_U64(1, mid.seeds); // the reading 10 ms into sample 1: the rest at its rate
    EXPECT_TRUE(on.send1_ns < mid.send1_ns && mid.send1_ns * 2U < off.send1_ns);
    EXPECT_EQ_U64(0, answered.seeds); // the train's own answer stands
    EXPECT_TRUE(within_pct(answered.est_bps, 30U * MBIT, 2));
    EXPECT_EQ_U64(0, low.seeds); // at or below the rate sent at: the pacer's, not the link's
    EXPECT_EQ_U64(0, low.est_bps);
    EXPECT_EQ_U64(1, later.seeds);
    EXPECT_TRUE(within_pct(later.est_bps, 60U * MBIT, 2)); // as the link's first train: no 1.5 x rise limit
}

static void test_g12f_a_k2_reader_asks_while_the_writer_sends(void) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    node.large.g12e_off = G12E_K1_OFF | G12E_K3_OFF | G12S_OFF;
    struct tt_WriterProxy proxy;
    memset(&proxy, 0, sizeof(proxy));
    EXPECT_TRUE(g12f_reask_while_sending(&node, &proxy, true)); // no large sample from it: gated
    EXPECT_TRUE(!g12f_reask_while_sending(&node, &proxy, false));
    EXPECT_EQ_U64(0, node.large.g12f_a_ungated);
    proxy.large_arrival_ns = test_mock_now + 1U;
    EXPECT_TRUE(!g12f_reask_while_sending(&node, &proxy, true)); // a K2 reader: asks
    EXPECT_EQ_U64(1, node.large.g12f_a_ungated);
    EXPECT_TRUE(!g12f_reask_while_sending(&node, &proxy, false));
    EXPECT_EQ_U64(1, node.large.g12f_a_ungated); // counted only where the gate would have held
    node.large.g12e_off = G12E_K1_OFF | G12E_K3_OFF | G12F_A_OFF | G12S_OFF;
    EXPECT_TRUE(g12f_reask_while_sending(&node, &proxy, true));
    node.large.g12e_off = G12E_K1_OFF | G12E_K2_OFF | G12E_K3_OFF | G12S_OFF;
    EXPECT_TRUE(g12f_reask_while_sending(&node, &proxy, true));
    EXPECT_EQ_U64(1, node.large.g12f_a_ungated);
    destroy_adaptive();
}

// ---- The match point ahead of the TRAIN HEARTBEAT (ab/fix-prematch-hb; WIRE_AB_2026-12-05.md section 46)
//
// A reader matched before the writer's first sample is owed its match point (tt_PeerAck.first_owed_seq_no): the match
// Heartbeat goes alone ahead of a large sample, and every HEARTBEAT that can be the reader's first contact carries it.
// On an ADAPTIVE link the first sample's first units go as a train closed by a TRAIN HEARTBEAT. With the match
// Heartbeat and the datagram holding unit 0 both lost (netem, at the start of a run), the reader - no writer proxy yet
// - drops the train's units (a continuation is not first contact), and the TRAIN HEARTBEAT was its first contact: a
// VOLATILE reader took last + 1, past the train, as its baseline, never asked for the units below it, and abandoned the
// sample (8 of 9 runs in the g12 family, fmtu, sample 0, reorder_abandoned = 75). The writer's datagrams are captured
// and replayed into a reader (process_packet(), as the hybrid suite's link does) with those two lost: its baseline must
// be the sample's unit 0. Control: nothing lost, the train's units all land. Mutant: no match point ahead of the TRAIN
// HEARTBEAT.

#define MP_MAX 64U
static uint8_t mp_bytes[MP_MAX][2048];
static uint32_t mp_len[MP_MAX];
static uint32_t mp_n;

static void mp_capture(const void* buf, size_t len) {
    capture(buf, len);
    if (mp_n < MP_MAX && len <= sizeof(mp_bytes[0])) {
        memcpy(mp_bytes[mp_n], buf, len);
        mp_len[mp_n++] = (uint32_t)len;
    }
}

static uint8_t mp_first_type(uint32_t i) {
    const uint8_t* bytes = mp_bytes[i];
    bool single = bytes[0] == tt_SINGLE_MARKER_LE || bytes[0] == tt_SINGLE_MARKER_BE;
    return single ? bytes[3] : bytes[4];
}

static int32_t mp_decode(struct tt_Data* data, const uint8_t* payload, uint32_t len, bool native) {
    (void)data;
    (void)payload;
    (void)native;
    return (int32_t)len;
}

static void mp_free(struct tt_Data* data) {
    (void)data;
}

static void mp_on_data(struct tt_Subscriber* sub, uint64_t time, uint16_t seq_no, struct tt_Data* data) {
    (void)sub;
    (void)time;
    (void)seq_no;
    (void)data;
}

static struct tt_Context mp_reader;
static struct tt_TypeSupport mp_topic;
static struct tt_Subscriber mp_sub;
static uint64_t mp_sub_storage[(size_t)512U * 1024U / sizeof(uint64_t)];

// The reader's baseline for the writer after the datagrams up to the one that closes the first train are replayed,
// the match Heartbeat ahead of the sample and unit 0's datagram lost when `lose` is set; UINT32_MAX with no proxy.
static uint32_t mp_baseline_after_train(bool lose, uint32_t* first_seq) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    sample_len = 64U * 1024U;
    struct tt_PeerAck* ack = find_peer_ack(&pub, PEER_ID, PEER_ENTITY);
    EXPECT_TRUE(ack != NULL);
    arm_match_heartbeat(&pub, ack); // matched before the first sample, as its announce would
    *first_seq = pub.seq_no + 1U;
    mp_n = 0;
    test_mock_send_hook = mp_capture;
    publish_and_send();
    test_mock_send_hook = NULL;
    // The reader: a bare context with the writer's topic, RELIABLE and VOLATILE.
    memset(&mp_reader, 0, sizeof(mp_reader));
    node_init_locks(&mp_reader);
    reset_node_state(&mp_reader);
    mp_reader.id = PEER_ID;
    mp_reader.tx_tail = sizeof(struct tt_Header);
    mp_reader.tx_size = sizeof(mp_reader.tx_buffer);
    memset(&mp_topic, 0, sizeof(mp_topic));
    mp_topic.name = topic.name;
    mp_topic.data_size = 8;
    mp_topic.data_decode = mp_decode;
    mp_topic.data_free = mp_free;
    struct tt_QosProfile reliable = {.history = {.kind = tt_QOS_HISTORY_KEEP_LAST, .depth = 2},
                                     .reliability = {.kind = tt_QOS_RELIABILITY_RELIABLE}};
    size_t storage = tt_Subscriber_storage_size(&mp_topic, &reliable);
    EXPECT_TRUE(storage <= sizeof(mp_sub_storage));
    EXPECT_EQ_INT(tt_RET_OK,
                  tt_Node_create_subscriber(tt_Context_default_node(&mp_reader), &mp_sub, &mp_topic, "train", &reliable,
                                            &(struct tt_SubscriberOptions) {.callback = mp_on_data},
                                            storage != 0 ? mp_sub_storage : NULL, storage));
    EXPECT_TRUE(mp_sub.reliable && !mp_sub.durable);
    EXPECT_EQ_INT(tt_RET_OK, tt_Context_set_large_buffers(&mp_reader, test_acquire, test_release, NULL));
    // Replay through the datagram that closes the train: the first one led by a HEARTBEAT after a fragment.
    bool fragment_seen = false;
    bool lost_match = false;
    bool lost_unit0 = false;
    bool closed = false;
    for (uint32_t i = 0; i < mp_n && !closed; i++) {
        uint8_t type = mp_first_type(i);
        bool heartbeat = type == tt_SUBMESSAGE_TYPE_HEARTBEAT;
        bool unit0 = type == tt_SUBMESSAGE_TYPE_FRAG_FIRST_L || type == tt_SUBMESSAGE_TYPE_FRAG_FIRST;
        closed = heartbeat && fragment_seen;
        fragment_seen |= !heartbeat;
        if (lose && heartbeat && !fragment_seen && !lost_match) {
            lost_match = true; // the match Heartbeat, alone ahead of the sample
            continue;
        }
        if (lose && unit0 && !lost_unit0) {
            lost_unit0 = true;
            continue;
        }
        static uint8_t copy[2048];
        memcpy(copy, mp_bytes[i], mp_len[i]);
        mp_reader.rx_tail = mp_len[i];
        process_packet(&mp_reader, copy, 0, mp_len[i], 0x0a000007U, 8282, tt_TRANSPORT_UDP);
    }
    EXPECT_TRUE(closed);
    EXPECT_TRUE(lost_match == lose && lost_unit0 == lose); // the treatment was applied
    struct tt_WriterProxy* proxy = find_writer_proxy(&mp_sub, node.id, ((struct tt_Endpoint*)&pub)->entity_id);
    uint32_t baseline = proxy != NULL ? proxy->ack_seq_no : UINT32_MAX;
    large_release_assemblies(&mp_reader);
    destroy_adaptive();
    return baseline;
}

static void test_a_train_heartbeat_carries_the_match_point(void) {
    uint32_t first_seq = 0;
    // Control: nothing lost - the match Heartbeat is the first contact and the train's units all land.
    uint32_t baseline = mp_baseline_after_train(false, &first_seq);
    EXPECT_TRUE(baseline != UINT32_MAX);
    EXPECT_TRUE(seq_delta(baseline, first_seq) > 0); // past unit 0: the train's units were received
    // The 8 runs' sequence: the match Heartbeat and unit 0 lost, the TRAIN HEARTBEAT the first contact.
    baseline = mp_baseline_after_train(true, &first_seq);
    EXPECT_EQ_U32(first_seq, baseline); // the match point, not past the train: unit 0 and the train are asked for
}

#if TT_G12M_T
// g12m T (WIRE_AB_2026-12-05.md section 68): a CRUISE pacer at 30 Mbit/s whose round went mostly on repairs, with
// `originals` new units in it.
static uint64_t g12m_t_round(struct ap_pacer* ap, bool t_on, uint32_t originals) {
    uint64_t now = 20U * tt_SECOND;
    measure_cruise(ap, now, 30U * MBIT, 30U * MBIT);
    ap->g12m_t = t_on;
    ap->units_sent = ap->round_units0 + originals;
    ap->round_sent = 40000U; // 30 of 40 kB repairs: over AP_DROP_REPAIR_PCT
    ap->round_repair = 30000U;
    ap->round_end_ns = now + (50U * MS_NS);
    struct ap_round round = {.sample_bps = 2U * MBIT, .app_limited = true};
    return ap_drop_guard(ap, &round, ap_btlbw_bps(ap));
}

static void test_g12m_t_a_samples_tail_of_repairs_is_no_loss_signal(void) {
    struct ap_pacer ap;
    // control, T off: the tail round (5 originals) trips the guard - BtlBw halved (g12k r21 adm's cuts)
    EXPECT_EQ_U64(15U * MBIT, g12m_t_round(&ap, false, 5U));
    EXPECT_EQ_U64(1, ap.drop_trips);
    EXPECT_EQ_U64(0, ap.g12m_tail_skips);
    // T on: the same round is no loss signal
    EXPECT_EQ_U64(30U * MBIT, g12m_t_round(&ap, true, 5U));
    EXPECT_EQ_U64(0, ap.drop_trips);
    EXPECT_EQ_U64(1, ap.g12m_tail_skips);
    // T on, one original short of AP_LOSS_MIN_UNITS: still the tail
    EXPECT_EQ_U64(30U * MBIT, g12m_t_round(&ap, true, AP_LOSS_MIN_UNITS - 1U));
    EXPECT_EQ_U64(1, ap.g12m_tail_skips);
    // T on, a round that carried AP_LOSS_MIN_UNITS originals and went mostly on repairs: a loss signal as before
    EXPECT_EQ_U64(15U * MBIT, g12m_t_round(&ap, true, AP_LOSS_MIN_UNITS));
    EXPECT_EQ_U64(1, ap.drop_trips);
    EXPECT_EQ_U64(0, ap.g12m_tail_skips);
    // T on, the low-delivery test is unchanged: two full rounds under half the estimate trip it
    uint64_t now = 20U * tt_SECOND;
    measure_cruise(&ap, now, 30U * MBIT, 30U * MBIT);
    ap.g12m_t = true;
    ap.round_end_ns = now + (50U * MS_NS);
    struct ap_round low = {.sample_bps = 10U * MBIT};
    EXPECT_EQ_U64(30U * MBIT, ap_drop_guard(&ap, &low, 30U * MBIT));
    EXPECT_EQ_U64(15U * MBIT, ap_drop_guard(&ap, &low, 30U * MBIT));
    EXPECT_EQ_U64(1, ap.drop_trips);
    EXPECT_EQ_U64(0, ap.g12m_tail_skips);
}
#endif

#if TT_G12M_F
// g12m F (WIRE_AB_2026-12-05.md section 68): a CRUISE pacer at 30 Mbit/s with a fresh train of 30 Mbit/s that a round
// confirmed at 28, and a full round (30 originals) that went mostly on repairs.
static void g12m_f_cut(struct ap_pacer* ap, bool f_on, uint64_t bandwidth) {
    uint64_t now = 20U * tt_SECOND;
    measure_cruise(ap, now, bandwidth, bandwidth);
    ap->g12m_f = f_on;
    ap->train_est_bps = 30U * MBIT;
    ap->train_delivered_bps = 28U * MBIT;
    ap->train_fresh_until_ns = now + AP_TRAIN_FRESH_NS;
    ap->round_end_ns = now + (50U * MS_NS);
    ap->units_sent = ap->round_units0 + 30U;
    ap->round_sent = 40000U;
    ap->round_repair = 30000U;
}

static uint64_t g12m_f_guard(struct ap_pacer* ap, uint64_t sample_bps) {
    struct ap_round round = {.sample_bps = sample_bps};
    return ap_drop_guard(ap, &round, ap_btlbw_bps(ap));
}

static void test_g12m_f_the_guards_keep_three_quarters_of_a_fresh_train(void) {
    struct ap_pacer ap;
    // control, F off: the cut goes to half the estimate; the clamp's floor is AP_TRAIN_FLOOR_PCT of 28 Mbit/s
    g12m_f_cut(&ap, false, 30U * MBIT);
    EXPECT_EQ_U64(15U * MBIT, g12m_f_guard(&ap, 2U * MBIT));
    EXPECT_EQ_U64(0, ap.g12m_floor_holds);
    EXPECT_EQ_U64(7U * MBIT, ap_clamp_rate(&ap, 1U * MBIT));
    // F on: the cut stops at 75 % of min(train, delivered) = 21 Mbit/s, and so does the clamp
    g12m_f_cut(&ap, true, 30U * MBIT);
    EXPECT_EQ_U64(21U * MBIT, g12m_f_guard(&ap, 2U * MBIT));
    EXPECT_EQ_U64(1, ap.g12m_floor_holds);
    EXPECT_EQ_U64(21U * MBIT, ap_btlbw_bps(&ap));
    EXPECT_EQ_U64(21U * MBIT, ap_clamp_rate(&ap, 1U * MBIT));
    // F on, a cut that stays above the floor is unchanged
    g12m_f_cut(&ap, true, 30U * MBIT);
    EXPECT_EQ_U64(25U * MBIT, g12m_f_guard(&ap, 25U * MBIT));
    EXPECT_EQ_U64(0, ap.g12m_floor_holds);
    // F on, an estimate already under the floor: the cut stops where it was, never above it
    g12m_f_cut(&ap, true, 18U * MBIT);
    EXPECT_EQ_U64(18U * MBIT, g12m_f_guard(&ap, 2U * MBIT));
    // F on, a queue shows (the receiver's, a drain, the writer's round trip), or the train is stale: no floor
    g12m_f_cut(&ap, true, 30U * MBIT);
    ap.m_queue = true;
    EXPECT_EQ_U64(15U * MBIT, g12m_f_guard(&ap, 2U * MBIT));
    EXPECT_EQ_U64(0, ap.g12m_floor_holds);
    g12m_f_cut(&ap, true, 30U * MBIT);
    ap.draining = true;
    EXPECT_EQ_U64(15U * MBIT, g12m_f_guard(&ap, 2U * MBIT));
    g12m_f_cut(&ap, true, 30U * MBIT);
    ap.queue_over = 1U;
    EXPECT_EQ_U64(15U * MBIT, g12m_f_guard(&ap, 2U * MBIT));
    g12m_f_cut(&ap, true, 30U * MBIT);
    ap.round_end_ns = ap.train_fresh_until_ns;
    EXPECT_EQ_U64(15U * MBIT, g12m_f_guard(&ap, 2U * MBIT));
    g12m_f_cut(&ap, true, 30U * MBIT);
    ap.train_delivered_bps = 0; // no round has confirmed the train
    EXPECT_EQ_U64(15U * MBIT, g12m_f_guard(&ap, 2U * MBIT));
    EXPECT_EQ_U64(0, ap.g12m_floor_holds);
}
#endif

#if TT_G12M_T || TT_G12M_F
// g12m's switches reach the link's estimator at a reader's report, each unless its off bit is set.
static void g12m_report(uint16_t off, bool* t_on, bool* f_on) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    node.large.g12e_off = off;
    sample_len = 128U * 1024U;
    publish_and_send();
    struct tt_PeerAck* ack = find_peer_ack(&pub, PEER_ID, PEER_ENTITY);
    EXPECT_TRUE(ack != NULL);
    EXPECT_TRUE(!node.rate[0].ap.g12m_t && !node.rate[0].ap.g12m_f); // nothing switched before a report
    if (ack != NULL) {
        rate_acknack(&node, PEER_IP, PEER_ID, ack, ack->train_seq + 1U, ack->train_seq + 1U, 0U);
    }
    *t_on = node.rate[0].ap.g12m_t;
    *f_on = node.rate[0].ap.g12m_f;
    destroy_adaptive();
}

static void test_g12m_switches_follow_the_off_bits(void) {
    bool t_on = false;
    bool f_on = false;
    g12m_report(0, &t_on, &f_on);
    EXPECT_TRUE(t_on == (TT_G12M_T != 0) && f_on == (TT_G12M_F != 0));
    g12m_report(G12M_T_OFF, &t_on, &f_on);
    EXPECT_TRUE(!t_on && f_on == (TT_G12M_F != 0));
    g12m_report(G12M_F_OFF, &t_on, &f_on);
    EXPECT_TRUE(t_on == (TT_G12M_T != 0) && !f_on);
    g12m_report(G12M_T_OFF | G12M_F_OFF, &t_on, &f_on);
    EXPECT_TRUE(!t_on && !f_on);
    // the bits fit the 16-bit word and touch no other switch
    EXPECT_EQ_U64(G12M_T_OFF | G12M_F_OFF, (uint16_t)(G12M_T_OFF | G12M_F_OFF));
    EXPECT_EQ_U64(0, (G12M_T_OFF | G12M_F_OFF) &
                         (G12E_K1_OFF | G12E_K2_OFF | G12E_K3_OFF | G12F_A_OFF | G12F_B_OFF | G12G_A1_OFF |
                          G12G_A2_OFF | G12H_A_OFF | G12I_F1_OFF | G12J_P_OFF | G12K_S1_OFF | 2048U | 4096U));
}
#endif

#if TT_G12S
// g12s (g12s_wait_of(), WIRE_AB_2026-12-05.md section 96): the repair timeout (2 x srtt) to a reader whose srtt moved
// within its own value; the link's newest round trip sample to one whose srtt has not; the timeout with no sample;
// nothing switched off or with no srtt. Mutants: the srtt instead of the timeout; staleness from the order's build;
// the sample taken while the srtt is fresh.
static void test_g12s_wait_is_the_repair_timeout_or_the_newest_round_trip(void) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    node.large.g12e_off = G12E_K1_OFF;
    struct ap_pacer* ap = &node.rate[0].ap;
    struct tt_PeerAck ack = {.repair_srtt_ns = 100U * (uint32_t)MS_NS, .g12s_srtt_n = G12S_MIN_SAMPLES};
    struct large_order order = {.adaptive = true};
    large_order_times(&ack, &order);
    uint32_t now = (uint32_t)(tt_get_ns() >> LARGE_REPAIR_SHIFT);
    ack.g12s_srtt_at = now - (order.srtt / 2U); // moved half an srtt ago: fresh
    ap->recent_rtt[0] = 300U * MS_NS;
    ap->recent_n = 1U;
    EXPECT_EQ_U32(order.timeout, g12s_wait_of(&node, ap, &ack, &order)); // 200 ms
    EXPECT_TRUE(order.timeout > 2U * order.srtt - 2U && order.timeout <= 2U * order.srtt + 2U);
    ack.g12s_srtt_at = now - order.srtt - 1U; // stale: the newest round trip
    EXPECT_EQ_U32((uint32_t)((300U * MS_NS) >> LARGE_REPAIR_SHIFT), g12s_wait_of(&node, ap, &ack, &order));
    ap->recent_n = 0; // stale, no sample: the timeout
    EXPECT_EQ_U32(order.timeout, g12s_wait_of(&node, ap, &ack, &order));
    node.large.g12e_off |= G12S_OFF;
    EXPECT_EQ_U32(0, g12s_wait_of(&node, ap, &ack, &order));
    node.large.g12e_off &= ~G12S_OFF;
    ack.repair_srtt_ns = 0;
    EXPECT_EQ_U32(0, g12s_wait_of(&node, ap, &ack, &order));
    // the srtt's time is set where a repair is timed (large_order_arrived())
    EXPECT_EQ_U64(0, G12S_OFF & (G12Q_OFF | G12M_T_OFF | G12M_F_OFF | G12E_K1_OFF | G12E_K2_OFF | G12E_K3_OFF | 32768U |
                                 65536U | 131072U));
    destroy_adaptive();
}

// g12s in K2 (g12e_resend_due()): srtt 100 ms, fresh: a request for a resent unit is held until the 200 ms timeout -
// held between 100 and 200 ms counted in g12s_held, not g12q_held - then answered. With a stale srtt the newest round
// trip (300 ms) instead. Switched off: g12q's 100 ms. Mutants: g12s gone; its holds counted as g12q's; the wait not
// from the last resend.
static void g12s_k2_case(uint32_t off, bool stale, uint64_t rtprop_ms, uint8_t samples, uint64_t answer_ms,
                         uint64_t* g12s_held, uint64_t* g12q_held) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    if (rtprop_ms != 0) { // g12s2: the link's RTprop is this (the seed, no sample; ap_rtprop_ns())
        for (uint32_t idx = 0; idx < AP_BUCKETS; idx++) {
            node.rate[0].ap.rtt.value[idx] = UINT64_MAX;
        }
        node.rate[0].ap.announce_rtt_ns = 0;
        node.rate[0].ap.seed_rtt_ns = rtprop_ms * MS_NS;
    }
    node.large.g12e_off = G12E_K1_OFF | G12E_K3_OFF | off;
    uint32_t first_seq = pub.seq_no + 1U;
    publish_and_send();
    node.pacers[0].until_ns = test_mock_now;
    struct tt_PeerAck* ack = find_peer_ack(&pub, PEER_ID, PEER_ENTITY);
    EXPECT_TRUE(ack != NULL);
    if (ack == NULL) {
        destroy_adaptive();
        return;
    }
    node.rate[0].ap.recent_rtt[0] = 300U * MS_NS;
    node.rate[0].ap.recent_n = 1U;
    ack->repair_srtt_ns = 100U * (uint32_t)MS_NS;
    ack->g12s_srtt_n = samples; // g12s3: how many round trips the srtt holds
    ack->repair_rack_rtt_ns = 0;
    ack->repair_min_arrived_ns = 0;
    uint32_t unit = first_seq + 30U;
    uint32_t mark = sent_n;
    named_acknack(unit); // its first resend
    EXPECT_EQ_U32(1, count_fragments_from(mark));
    uint64_t at_ms = 0;
    uint64_t sent_at_ms = UINT64_MAX;
    for (uint64_t step = 0; step < 34U && sent_at_ms == UINT64_MAX; step++) { // a request every 10 ms
        test_mock_now += 10U * MS_NS;
        at_ms += 10U;
        node.pacers[0].until_ns = test_mock_now;
        uint32_t now = (uint32_t)(tt_get_ns() >> LARGE_REPAIR_SHIFT);
        ack->g12s_srtt_at = stale ? now - (1U << 20) : now; // the srtt keeps moving, or has not for 1 s
        mark = sent_n;
        named_acknack(unit);
        if (count_fragments_from(mark) != 0) {
            sent_at_ms = at_ms;
        }
    }
    EXPECT_EQ_U64(answer_ms, sent_at_ms);
    *g12s_held = node.large.g12s_held;
    *g12q_held = node.large.g12q_held;
    destroy_adaptive();
}

static void test_g12s_k2_waits_for_the_repair_timeout(void) {
    uint64_t s_held = 0;
    uint64_t q_held = 0;
    g12s_k2_case(0, false, 0, G12S_MIN_SAMPLES, 200U, &s_held,
                 &q_held);     // fresh srtt: the 200 ms timeout (RTprop about 10 ms: g12s2 too)
    EXPECT_EQ_U64(10, s_held); // 100..190 ms
    EXPECT_EQ_U64(9, q_held);  // 10..90 ms (the gap's own first hold not counted)
    g12s_k2_case(0, true, 0, G12S_MIN_SAMPLES, 300U, &s_held, &q_held); // stale srtt: the newest round trip, 300 ms
    EXPECT_EQ_U64(20, s_held);
    g12s_k2_case(G12S_OFF, false, 0, G12S_MIN_SAMPLES, 100U, &s_held, &q_held); // off: g12q's srtt
    EXPECT_EQ_U64(0, s_held);
    // g12s2: an srtt of 100 ms is under 2 x a 60 ms RTprop - no queue on the path: g12q's srtt, nothing held by g12s
    g12s_k2_case(0, false, 60U, G12S_MIN_SAMPLES, 100U, &s_held, &q_held);
    EXPECT_EQ_U64(0, s_held);
    // 2 x 40 ms is under the srtt: g12s's wait. Answered at 210 ms, not 200, the same on g12s-q eaf75cdf (not g12s2's):
    // the 200 ms request still falls just short of the timeout at this RTprop.
    g12s_k2_case(0, false, 40U, G12S_MIN_SAMPLES, 210U, &s_held, &q_held);
    EXPECT_EQ_U64(11, s_held);
    // g12s3: the same fresh case with 3 round trips in the srtt - g12q's 100 ms, nothing held by g12s
    g12s_k2_case(0, false, 0, G12S_MIN_SAMPLES - 1U, 100U, &s_held, &q_held);
    EXPECT_EQ_U64(0, s_held);
}

// g12s2 (g12s_wait_of(), WIRE_AB_2026-12-05.md section 117): g12s's wait only where the srtt is at least 2 x the link's
// RTprop - at exactly 2 x the timeout, just under it nothing (g12q's wait), with a stale srtt too; no srtt (M2's case:
// the reader's repair round trip never measured) nothing at any RTprop. Mutants: the threshold gone; > for >=; the
// RTprop read from the order instead of the link; the threshold applied to the timeout instead of the srtt.
static void set_rtprop_ms(struct ap_pacer* ap, uint64_t ms) {
    for (uint32_t idx = 0; idx < AP_BUCKETS; idx++) {
        ap->rtt.value[idx] = UINT64_MAX;
    }
    ap->announce_rtt_ns = 0;
    ap->seed_rtt_ns = ms * MS_NS;
}

static void test_g12s2_long_wait_only_with_a_queue(void) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    node.large.g12e_off = G12E_K1_OFF;
    struct ap_pacer* ap = &node.rate[0].ap;
    struct tt_PeerAck ack = {.repair_srtt_ns = 100U * (uint32_t)MS_NS, .g12s_srtt_n = G12S_MIN_SAMPLES};
    struct large_order order = {.adaptive = true};
    large_order_times(&ack, &order);
    uint32_t now = (uint32_t)(tt_get_ns() >> LARGE_REPAIR_SHIFT);
    ack.g12s_srtt_at = now - (order.srtt / 2U); // fresh
    ap->recent_rtt[0] = 300U * MS_NS;
    ap->recent_n = 1U;
    set_rtprop_ms(ap, 10U); // srtt 10 x RTprop (P6's holds): the timeout
    EXPECT_EQ_U64(10U * MS_NS, ap_rtprop_ns(ap));
    EXPECT_EQ_U32(order.timeout, g12s_wait_of(&node, ap, &ack, &order));
    set_rtprop_ms(ap, 50U); // exactly 2 x: still the timeout
    EXPECT_EQ_U32(order.timeout, g12s_wait_of(&node, ap, &ack, &order));
    set_rtprop_ms(ap, 51U); // just under 2 x: none
    EXPECT_EQ_U32(0, g12s_wait_of(&node, ap, &ack, &order));
    set_rtprop_ms(ap, 70U); // 1.4 x (N4's holds): none
    EXPECT_EQ_U32(0, g12s_wait_of(&node, ap, &ack, &order));
    ack.g12s_srtt_at = now - order.srtt - 1U; // g12s3: stale - judged on the newest round trip (300 ms), over 2 x 70
    EXPECT_EQ_U32((uint32_t)((300U * MS_NS) >> LARGE_REPAIR_SHIFT), g12s_wait_of(&node, ap, &ack, &order));
    ap->recent_rtt[0] = 120U * MS_NS; // stale, srtt and newest round trip both under 2 x 70: none
    EXPECT_EQ_U32(0, g12s_wait_of(&node, ap, &ack, &order));
    ap->recent_rtt[0] = 300U * MS_NS;
    set_rtprop_ms(ap, 40U); // stale over it: the newest round trip, as g12s
    EXPECT_EQ_U32((uint32_t)((300U * MS_NS) >> LARGE_REPAIR_SHIFT), g12s_wait_of(&node, ap, &ack, &order));
    ack.repair_srtt_ns = 0; // M2: no srtt - none, whatever the RTprop
    for (uint64_t ms = 1U; ms <= 100U; ms *= 10U) {
        set_rtprop_ms(ap, ms);
        EXPECT_EQ_U32(0, g12s_wait_of(&node, ap, &ack, &order));
    }
    destroy_adaptive();
}

// g12s3 (g12s_wait_of(), WIRE_AB_2026-12-05.md section 120): no g12s wait before the srtt holds G12S_MIN_SAMPLES
// round trips - a first sample at 3 x RTprop (N4's) gives none, fresh or stale - then the timeout. Mutants: the floor
// gone; > for >=; the floor read after the threshold passes.
static void test_g12s3_no_wait_on_the_first_samples(void) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    node.large.g12e_off = G12E_K1_OFF;
    struct ap_pacer* ap = &node.rate[0].ap;
    struct tt_PeerAck ack = {.repair_srtt_ns = 90U * (uint32_t)MS_NS, .g12s_srtt_n = 1U};
    struct large_order order = {.adaptive = true};
    large_order_times(&ack, &order);
    uint32_t now = (uint32_t)(tt_get_ns() >> LARGE_REPAIR_SHIFT);
    ack.g12s_srtt_at = now - (order.srtt / 2U); // fresh
    ap->recent_rtt[0] = 300U * MS_NS;
    ap->recent_n = 1U;
    set_rtprop_ms(ap, 30U); // srtt 3 x RTprop
    for (uint8_t n = 0; n < G12S_MIN_SAMPLES; n++) {
        ack.g12s_srtt_n = n;
        EXPECT_EQ_U32(0, g12s_wait_of(&node, ap, &ack, &order));
    }
    ack.g12s_srtt_at = now - order.srtt - 1U; // stale, newest round trip 300 ms: still none
    EXPECT_EQ_U32(0, g12s_wait_of(&node, ap, &ack, &order));
    ack.g12s_srtt_at = now - (order.srtt / 2U);
    ack.g12s_srtt_n = G12S_MIN_SAMPLES; // the fourth: the timeout
    EXPECT_EQ_U32(order.timeout, g12s_wait_of(&node, ap, &ack, &order));
    ack.g12s_srtt_n = UINT8_MAX; // saturated: the same
    EXPECT_EQ_U32(order.timeout, g12s_wait_of(&node, ap, &ack, &order));
    destroy_adaptive();
}

// g12s3 (section 119, P6's dip): an srtt stuck low (30 ms, 1.5 x a 20 ms RTprop) while the link's newest round trip is
// 300 ms - fresh: none (g12q's wait); stale: judged on the newest round trip, so g12s's wait, that round trip; stale
// with a newest round trip also under 2 x RTprop: none. Mutants: the threshold back before staleness; min for max;
// the newest round trip read while fresh.
static void test_g12s3_stale_low_srtt_judged_on_the_newest_round_trip(void) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    node.large.g12e_off = G12E_K1_OFF;
    struct ap_pacer* ap = &node.rate[0].ap;
    struct tt_PeerAck ack = {.repair_srtt_ns = 30U * (uint32_t)MS_NS, .g12s_srtt_n = G12S_MIN_SAMPLES};
    struct large_order order = {.adaptive = true};
    large_order_times(&ack, &order);
    uint32_t now = (uint32_t)(tt_get_ns() >> LARGE_REPAIR_SHIFT);
    ap->recent_rtt[0] = 300U * MS_NS;
    ap->recent_n = 1U;
    set_rtprop_ms(ap, 20U);
    ack.g12s_srtt_at = now - (order.srtt / 2U); // fresh: the srtt alone, under 2 x
    EXPECT_EQ_U32(0, g12s_wait_of(&node, ap, &ack, &order));
    ack.g12s_srtt_at = now - order.srtt - 1U; // stale: max(30, 300) over 2 x 20
    EXPECT_EQ_U32((uint32_t)((300U * MS_NS) >> LARGE_REPAIR_SHIFT), g12s_wait_of(&node, ap, &ack, &order));
    ap->recent_rtt[0] = 35U * MS_NS; // stale, max(30, 35) under 2 x 20: none
    EXPECT_EQ_U32(0, g12s_wait_of(&node, ap, &ack, &order));
    ap->recent_rtt[0] = 40U * MS_NS; // exactly 2 x: the newest round trip
    EXPECT_EQ_U32((uint32_t)((40U * MS_NS) >> LARGE_REPAIR_SHIFT), g12s_wait_of(&node, ap, &ack, &order));
    ap->recent_n = 0; // stale with no sample: the srtt alone, under 2 x - none
    EXPECT_EQ_U32(0, g12s_wait_of(&node, ap, &ack, &order));
    destroy_adaptive();
}

// g12s in K3 (large_k3_stalled()): RTprop about 10 ms, srtt 100 ms, g12s wait 200 ms - not stalled at 150 ms (counted
// in g12s_held, not g12q_held), stalled at 210; an order with no g12s wait: g12q's srtt. Mutants: g12s gone; its holds
// counted as g12q's.
static void test_g12s_k3_waits_for_the_repair_timeout(void) {
    create_adaptive(tt_RATE_CONTROL_ADAPTIVE);
    node.large.g12e_off = G12E_K1_OFF;
    uint32_t first_seq = pub.seq_no + 1U;
    publish_and_send();
    node.pacers[0].until_ns = test_mock_now;
    struct tt_PeerAck* ack = find_peer_ack(&pub, PEER_ID, PEER_ENTITY);
    EXPECT_TRUE(ack != NULL);
    if (ack == NULL) {
        destroy_adaptive();
        return;
    }
    ack->repair_srtt_ns = 100U * (uint32_t)MS_NS;
    ack->repair_rack_rtt_ns = 0;
    ack->repair_min_arrived_ns = 0;
    ack->g12s_srtt_at = (uint32_t)(tt_get_ns() >> LARGE_REPAIR_SHIFT);
    uint32_t unit = first_seq + 30U;
    uint32_t mark = sent_n;
    named_acknack(unit); // its first resend
    EXPECT_EQ_U32(1, count_fragments_from(mark));
    struct large_order order = {.active = true,
                                .adaptive = true,
                                .srtt = (uint32_t)((100U * MS_NS) >> LARGE_REPAIR_SHIFT),
                                .g12s_wait = (uint32_t)((200U * MS_NS) >> LARGE_REPAIR_SHIFT)};
    node.large.acknack_order = &order;
    uint64_t q_held = node.large.g12q_held;
    test_mock_now += 150U * MS_NS; // past the srtt, not the timeout
    EXPECT_TRUE(!large_k3_stalled(&node, &pub, unit, &repair_peer));
    EXPECT_EQ_U64(1, node.large.g12s_held);
    EXPECT_EQ_U64(q_held, node.large.g12q_held);
    order.g12s_wait = 0; // none: g12q's srtt
    EXPECT_TRUE(large_k3_stalled(&node, &pub, unit, &repair_peer));
    order.g12s_wait = (uint32_t)((200U * MS_NS) >> LARGE_REPAIR_SHIFT);
    test_mock_now += 60U * MS_NS; // 210 ms
    EXPECT_TRUE(large_k3_stalled(&node, &pub, unit, &repair_peer));
    EXPECT_EQ_U64(1, node.large.g12s_held);
    node.large.acknack_order = NULL;
    destroy_adaptive();
}
#endif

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
    test_measure_negotiation();
    test_measure_off_on_plain_adaptive();
    test_measure_block_read_from_an_acknack();
    test_measure_reader_block();
    test_measure_guard_reads_the_receiver_queue();
    test_measure_btlbw_is_receiver_timed();
    test_measure_rule_a_floor();
    test_measure_rule_b_probes_a_held_low_rate();
    test_measure_climbs_back_after_a_cut();
    test_measure_climb_stops_on_a_real_drop();
    test_measure_climb_needs_room_and_a_cut();
    test_measure_climb_needs_a_deep_cut();
    test_measure_climb_n2_blockage_model();
    test_measure_falls_back_without_blocks();
    test_measure_rate_counts_the_intervals_of_a_block();
    test_measure_heartbeats_carry_their_send_time();
    test_measure_reader_echoes_the_newest_send_time();
    test_measure_echo_block_read_from_an_acknack();
    test_a_refused_repair_waits_for_room_and_goes_once();
    test_a_waiting_repair_answered_meanwhile_is_not_sent_twice();
    test_a_refused_repair_off_an_adaptive_link_is_left_to_the_reader();
    test_the_loss_timer_runs_on_the_least_repair_round_trip();
    test_the_least_arrived_round_trip_is_fed_by_arrivals_only();
    test_measure_head_queue_raises_the_target_for_the_sample();
    test_measure_the_head_is_noted_when_it_goes();
    test_an_echo_sent_after_a_resend_shows_it_lost();
    test_a_lost_resend_at_the_acknack_base_goes_again();
    test_a_resend_is_followed_by_a_stamped_heartbeat();
    test_the_n4_r7_tail_chain_model();
    test_an_unreadable_first_train_ends_its_wait();
    test_an_unanswered_first_train_ends_its_wait();
    test_a_named_unit_is_held_for_one_request_at_most();
    test_g12e_the_first_sends_go_unpaced();
    test_g12e_the_writer_answers_without_a_hold();
    test_g12e_a_stalled_resend_goes_as_copies();
    test_g12q_k2_waits_for_the_repair_round_trip();
    test_g12q_k3_waits_for_the_repair_round_trip();
    test_g12e_the_reader_asks_again_every_10_ms();
    test_g12f_the_tail_is_chased_every_10_ms();
    test_g12f_c4_resends_the_tail_once();
#if TT_G12J_P
    test_g12j_the_end_heartbeat_is_probed_at_2_4_8_16_32_ms();
#endif
#if TT_G12K_LOG
    test_g12k_log_counts_a_first_request_not_resent();
#endif
    test_g12g_a1_the_first_train_is_not_waited_for_while_k1_covers_the_rest();
    test_g12g_a2_the_alone_sample_carries_the_first_train();
    test_g12h_a_a_first_train_with_no_usable_answer_leaves_no_start_rate();
    test_g12f_a_k2_reader_asks_while_the_writer_sends();
    test_a_train_heartbeat_carries_the_match_point();
#if TT_G12M_T
    test_g12m_t_a_samples_tail_of_repairs_is_no_loss_signal();
#endif
#if TT_G12M_F
    test_g12m_f_the_guards_keep_three_quarters_of_a_fresh_train();
#endif
#if TT_G12M_T || TT_G12M_F
    test_g12m_switches_follow_the_off_bits();
#endif
#if TT_G12S
    test_g12s_wait_is_the_repair_timeout_or_the_newest_round_trip();
    test_g12s_k2_waits_for_the_repair_timeout();
    test_g12s_k3_waits_for_the_repair_timeout();
    test_g12s2_long_wait_only_with_a_queue();
    test_g12s3_no_wait_on_the_first_samples();
    test_g12s3_stale_low_srtt_judged_on_the_newest_round_trip();
#endif
    if (test_failures != 0) {
        printf("test_train: %d check(s) failed\n", test_failures);
        return 1;
    }
    printf("test_train: all tests passed\n");
    return 0;
}
