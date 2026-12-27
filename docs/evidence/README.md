# PS5 14.42 acceleration evidence

These are filtered kernel-log copies for the fork acceleration releases.
Lines are prefixed with the host receive timestamp (`+08:00`). `LOAD t=` values
are the payload's monotonic clock relative to payload start and are the primary
cold-install measurement.

## Opt4 combo (`accel-opt4-combo-768k`)

Files are under [`opt4-combo/`](opt4-combo/):

| File | Run | Primary result |
| --- | --- | ---: |
| `opt4-combo/combo-cold.txt` | reviewed code + `0xC0000`, fresh boot | 9.488 s |
| `opt4-combo/combo-wake1.txt` | first game rest/wake | 5.829 s state-to-confirmation |
| `opt4-combo/combo-rest-network.txt` | host TCP probes across S3 | 8084/3232 transitions |

The second consecutive wake was confirmed by unchanged kstuff PID 85 and game
PID 88; a full per-race log was not captured for that second cycle.

Earlier release evidence is retained in its historical release tags:

- `accel-opt4-merged-pte`: clean Opt4 cold 12.574 s and two consecutive game
  wakes.
- `accel-e2-768k`: clean E2 cold 13.551 s, repeated traced cold/wake cycles,
  and the rejected 512 KiB boundary experiments.
- `accel-opt2-14.42`: Opt1/Opt2 cold and wake measurements.
