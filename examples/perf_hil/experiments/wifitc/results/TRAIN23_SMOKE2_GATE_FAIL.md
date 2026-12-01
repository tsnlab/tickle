
## 4. N4 1 MiB AUTO: the train stop confirmed as the earlier cause
A run of samples with probe-up rounds (`ph=1`) and no train estimate in force is the train stop. In the table, "probe-up windows" are the 4 s windows that had such rounds.

| build, N4 1 MiB | trains sent / applied | re-trains sent / answered | skips (train / re-train) | probe-up windows (s) | retransmissions | drop trips | p50 |
|---|---|---|---|---|---|---|---|
| d52145db AUTO | - / 31 | - | - | **28-104, continuous** | 2,043 | 59 | 797 |
| 813a6058 AUTO | 44 / 56 | 46 / 27 | 0 / 0 | 0-4, 64-68, 96-100, 116-120, 136-140, 176-180 | 3,290 | 79 | 651 |
| 813a6058 fmtu | 45 / 77 | 61 / 42 | 0 / 0 | 52-60 | 1,950 | 73 | 696 |

- **d52145db AUTO:** probe-up rounds without a break from 28 s to 104 s, i.e. about 19 windows. That is the 16-sample stop, so the earlier N4 failure had the same cause as P3. d52145db's bench did not print the 2.3.0 counters, hence the dashes.
- **813a6058:** no stop on either arm (`train_skips` 0), and p50 is better than 519fd93f.
- **But AUTO's retransmissions rose:** 3,290 against 2,043. Only 27 of its 46 re-trains were answered, so after each unanswered one the next sample runs without a train estimate. The held-back 52d75e0f, which keeps a train's estimate in force across that sample, targets exactly this.
