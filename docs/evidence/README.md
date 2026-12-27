# PS5 14.42 acceleration evidence

These are filtered copies of the kernel-log lines used for the numbers in
[`../ACCELERATION_14XX.md`](../ACCELERATION_14XX.md). Lines are prefixed with
the host receive timestamp (`+08:00`). `LOAD t=` values are the payload's
monotonic `CLOCK_MONOTONIC` relative stamps and are the primary cold-install
measurement.

| File | Run | Primary result |
| --- | --- | ---: |
| `14.42-base108-cold.txt` | upstream #108, fresh boot | 22.162 s |
| `14.42-opt1-cold.txt` | single-window patch, fresh boot | 19.650 s |
| `14.42-opt2-cold.txt` | final Opt2, fresh boot | 17.129 s |
| `14.42-opt2-rest.txt` | Opt2 game rest/wake | confirmed at 16:39:40.413 |
| `14.42-opt2-rest-network.txt` | host TCP probes across the Opt2 S3 cycle | 8084/3232 transitions |
| `14.42-base108-rest-p3-summary.txt` | upstream #108 game rest/wake | 26.508 s from first wake heartbeat to P3 idle |

All builds used the same retail PS5 on firmware 14.42 and the pinned toolchain
from the repository CI. The original #108 wake comparison uses persistent
`/data/kstuff_p3.log` because its live manager lines had rolled out of the
kernel ring before collection.

## Opt4 merged PTE readback

The Opt4 release evidence is under [`opt4/`](opt4/):

| File | Run | Primary result |
| --- | --- | ---: |
| `opt4/opt4-cold.txt` | clean Opt4, fresh boot | 12.574 s |
| `opt4/opt4-wake1.txt` | first game rest/wake | passed; first-attempt races |
| `opt4/opt4-wake2.txt` | second consecutive game rest/wake | 10.411 s state-to-confirmation |
| `opt4/opt4-rest1-network.txt` | host TCP probes, first S3 cycle | 8084/3232 transitions |
| `opt4/opt4-rest2-network.txt` | host TCP probes, second S3 cycle | 8084/3232 transitions |
