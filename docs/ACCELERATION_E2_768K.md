# E2: validated 768 KiB alias race window

Status: **experimental fork release**, validated on one retail PS5 running
firmware 14.42. Release tag: `accel-e2-768k`.

Release artifact: `kstuff-14xx-e2-final.elf`, 2,177,808 bytes, SHA-256
`4f94a873c4f72944c761cf25cdb5bd4d64b6901e76673360efd7cddd2de6d810`.

## Stack

E2-final keeps the two previously published Opt patches and changes only the
A53 command-1 race copy length:

1. **Opt1 (single pre-race window):** extract the stock L1/L2 checks and
   dispatch snapshot from the first unchanged-landing reply instead of issuing
   four redundant full-window stock-memory reads.
2. **Opt2 (settled race task):** after the race reply header proves command
   completion, use the verified settled-task check instead of the delayed
   kqueue notification.
3. **E2:** `KSTUFF_ALIAS_RACE_COPY_SIZE` defaults to **`0xC0000` (768 KiB)**.
   The upstream value is `0x171140`; E2 cuts the deliberate command-1 copy by
   52% while retaining first-attempt race margin on the tested console.

The final build contains no diagnostic trace file, trace descriptor, or fsync
markers. A normal klog line reports `copy=0xc0000` and consumed latency.

The landing address, MDSR restore, race order, 8 s limit, FINISH ioctl, all
PTE/alias/gate validation, retries, worker invocation, and S3 resume logic
are unchanged.

## Why 768 KiB rather than smaller

Window experiments are timing-margin experiments:

| Window | Cold install | S3 game wake | Decision |
| --- | ---: | --- | --- |
| 512 KiB | 11.359-12.258 s, races pass | Repeated crash before post-wake state marker, even with wake path set to full window | Rejected |
| **768 KiB** | **13.008-13.572 s** | **Passed two consecutive wake cycles; clean final also passed one final wake** | **Kept** |
| 1 MiB | 14.873 s | Passed two consecutive wake cycles | Stable fallback evidence |
| Full 0x171140 | 15.6-17.1 s | Passed multiple cycles | Upstream-safe baseline / Opt2 |

Persistent tracing proved the 512 KiB failure was not a wake-time profile
selection error: with the trace FD opened before S3, its last record was the
suspend gate confirmation and there was no wake `state=1000` marker. 768 KiB
and 1 MiB with the same tracing passed. This strongly correlates the S3
failure with an incomplete/over-short copy state, not with the trace code or
resume-side window parameter.

## Clean final PS5 14.42 validation

Artifact: `kstuff-14xx-e2-final.elf` (no trace/fsync code).

### Cold install: 13.551 s

- Fresh reboot; pldmgr/elfldr present; klogsrv attached before launch.
- Four races: `copy=0xc0000`, first-attempt consumption 969, 969, 970, 970 ms.
- Worker: `status=0 index=74 verified=74 publications=4`.
- Upstream #108 on this console: 22.162 s. E2-final saves **8.611 s
  (-38.85%)**, a **1.635x** throughput ratio.

### Game rest/wake: passed

- kstuff confirmed suspend `request=0x20` at 18:34:40.575.
- Host lost 8084 at 18:34:43.450 and 3232 at 18:34:43.850.
- 8084 returned at 18:35:14.993 (brief flap), 3232 at 18:35:15.681.
- kstuff recorded wake state=1000 at 18:35:15.633 and confirmed app resume
  `request=0x1` at 18:35:27.541: **11.908 s state-to-confirmation**.
- Four wake races used `copy=0xc0000`, consumed first-attempt at 760, 969,
  969, 968 ms; no retry.
- `validation end rc=0`; original FPKG I/O worker restored; mounts=1.
- Game `eboot.bin` PID 87 remained running at about 2.55 GiB resident.

### Diagnostic E2 repeated validation

The functionally identical E2 build with persistent trace had already passed:

- Cold boots: **13.008 s** and **13.572 s**.
- Two consecutive game wake cycles on the same boot: state-to-gate **15.031 s**
  and **14.432 s** (trace fsync adds diagnostic overhead).
- All cold and wake races used `copy=0xc0000`, all first-attempt; game process
  remained alive after both wakes.

## Validation scope and risk

- Hardware-tested only on one retail PS5, firmware 14.42.
- The alias path is shared by 14.20-14.42, but other firmwares were not tested
  with the 768 KiB window.
- 768 KiB has repeatedly passed both cold install and S3 wake, while 512 KiB
  repeatedly failed S3. Do not lower the value without the same S3 stress.
- Keep recovery media/payload. This is still an experimental kernel patch.

## Build

```sh
make clean
make -j"$(nproc)" KSTUFF_KELF_NO_TF=1
```

The default on this branch is `KSTUFF_ALIAS_RACE_COPY_SIZE=0xC0000`. To
reproduce the original full-window Opt2 build, override it with
`KSTUFF_ALIAS_RACE_COPY_SIZE=0x171140`.

## Evidence

Files under [`docs/evidence/e2-768k/`](evidence/e2-768k/):

- `e2-final-cold.txt` — clean final cold install.
- `e2-final-wake.txt` — clean final game wake.
- `e2-diagnostic-cold1.txt`, `e2-diagnostic-cold2.txt` — repeated traced cold boots.
- `e2-diagnostic-two-wake-trace.log` — persistent trace through two game wakes.
- `e2-rest1-network.txt`, `e2-rest2-network.txt` — host port transitions.

## Credits and references

- **Upstream:** [EchoStretch/kstuff-ng](https://github.com/EchoStretch/kstuff-ng)
  and its contributors. Base commit `21699f1` is **PR #108 by Mart / mja00**.
- **Independent acceleration reference:**
  [Ace-Fan/kstuff-ng-14.40-accel](https://github.com/Ace-Fan/kstuff-ng-14.40-accel)
  and [Fenix46/kstuff-ng-14.xx](https://github.com/Fenix46/kstuff-ng-14.xx)
  were reviewed for read-batching and wait-removal ideas. No code from those
  repositories is included. Their 8 KiB window/10 ms grace, skipped
  verification, and elfldr-hold are not used. E2's 768 KiB value was selected
  by this fork's 512 KiB failure and 1 MiB stability experiments.
- **AI collaboration:** the owner directed this work with **DeepSeek together
  with OpenAI Codex**. Codex assisted with review, patches, builds, PS5 test
  automation, tracing, measurements, and docs; DeepSeek was used alongside
  Codex for analysis/review. All hardware results came from the owner's PS5.

## 中文说明

E2 在 Opt1/Opt2 基础上，将 14.xx alias race 的 A53 复制窗口固定为
**768 KiB（`0xC0000`）**，并移除了所有诊断写入与 fsync。PS5 14.42 上，
干净最终版冷启动为 **13.551 秒**，相比原版 #108 的 22.162 秒缩短 8.611 秒
（38.85%）；最终版带游戏唤醒从 `state=1000` 到恢复门控确认为 **11.908 秒**。
功能相同的诊断版还通过了两次冷启动（13.008/13.572 秒）与连续两次 S3 唤醒。

512 KiB 虽然冷启动可降至 11–12 秒，但多次实验均导致后续 S3 唤醒失败；
768 KiB 与 1 MiB 均可稳定多次唤醒，因此最终保留 768 KiB。硬件验证仍只
覆盖一台零售 14.42，请保留恢复手段。

本工作由仓库所有者使用 **DeepSeek 配合 OpenAI Codex** 完成；上游与独立
参考项目的贡献和边界见英文致谢。
