# Opt4 combo: reviewed upstream acceleration + 768 KiB build override

Status: **experimental fork release**, validated on one retail PS5 running
firmware 14.42. Release tag: `accel-opt4-combo-768k`.

Release artifact: `kstuff-opt4-combo-d89dcb2-768k.elf`, 2,221,464 bytes,
SHA-256 `e923e1caef34190c61bab39b0c97abefc27abd41b9862341ea9fe727dd86f8f5`.

This fork release combines the review-corrected upstream candidate with the
Opt4-tested smaller copy window. The source keeps upstream's safe default
`KSTUFF_ALIAS_RACE_COPY_SIZE=0x171140`; this release is explicitly built with
`KSTUFF_ALIAS_RACE_COPY_SIZE=0xC0000`.

## Stack

1. **Latest upstream `d89dcb2`** - includes the unified TF/no-TF build and
   upstream #125, which removes the obsolete cache-eviction read after the
   alias-1423 gate race.
2. **Opt1 single pre-race window** - extract the stock L1/L2 checks and
   dispatch snapshot from the first unchanged-landing reply instead of issuing
   four extra full-window stock-memory reads.
3. **Review-corrected settled-task polling** - with a verified coredump task
   layout, races set state bit `0x10` through `use_polled`, validate
   `DECI5S_MAGIC` plus reply size, and use the settled-task check. If the spin
   limit expires while polling, wait through
   `alias_1423_wait_msgbuf_reply()` for a valid non-empty reply instead of
   falling into the suppressed kqueue path. Unknown task layout keeps bit
   `0x10` clear and uses the original kqueue fallback.
4. **Opt4 merged PTE readback** - run the exec and dispatch-alias races
   consecutively, then verify both PTEs from one `0x1C478` read-only window.
   The landing stays at the existing `ALIAS_1423_LANDING`; only a failed side
   is retried, and both PTEs must verify before the gate race.
5. **Fork build override** - `KSTUFF_ALIAS_RACE_COPY_SIZE=0xC0000` (768 KiB)
   reduces the A53 command-1 race copy from upstream's `0x171140`.

The writable test and its immediate checks, gate readback, worker invocation,
MDSR restore, `FINISH`, retries, and S3 resume paths are unchanged. The final
ELF contains no diagnostic trace file, trace FD, or fsync instrumentation; a
normal klog line reports `copy=0xc0000`.

## Why this is a fork-only override

Window experiments are timing-margin experiments:

| Window | Result on tested retail PS5 14.42 | Decision |
| --- | --- | --- |
| 512 KiB (`0x80000`) | Faster install, but repeatedly broke S3 wake even when the wake path used `0x171140` | Rejected |
| **768 KiB (`0xC0000`)** | Repeatedly passed cold/wake tests on the earlier E2/Opt4 base and passed this reviewed combo build | **Fork override** |
| 1 MiB (`0x100000`) | Passed consecutive wake cycles as a stability cross-check | Not selected |
| Full (`0x171140`) | Upstream-safe default; reviewed rebased build passed cold and S3 | **Upstream default** |

The persistent 512 KiB S3 failure shows that reducing the cold-install copy
window can leave a side effect visible only after resume. Because 768 KiB has
only been tested on one 14.42 console, upstream PR #117 retains `0x171140` as
its default. This fork release publishes the faster 768 KiB override for the
tested machine after the owner explicitly chose it.

## PS5 14.42 validation

### Cold install: 9.488 s

- `LOAD t=0` to `fpkg validation end`: **9.488 s**.
- Four races used `copy=0xc0000`, consumed first-attempt at 930, 968, 968,
  and 968 ms.
- `merged exec/dispatch PTE readback ok`; no retry or transport error.
- Worker: `status=0 index=74 verified=74 publications=4`.
- Compared with formal Opt4 (12.574 s): **3.086 s faster (-24.54%)**.
- Compared with the rebased review revision at its default `0x171140`
  (11.253 s): **1.765 s faster (-15.68%)**.

### First game S3 wake: passed, 5.829 s

- `state=1000` at 21:06:46.875 to `request=0x1 confirmed` at 21:06:52.704:
  **5.829 s state-to-confirmation**; app-swap settling took 1600 ms.
- Four wake races used `copy=0xc0000`, consumed first-attempt at 761, 761,
  761, and 760 ms.
- `merged exec/dispatch PTE readback ok`; worker
  `status=0 index=74 verified=74 publications=4`; `validation end rc=0`.
- Original FPKG I/O workers restored, mounts=1.
- Game `eboot.bin` PID 88 remained running at about 3.9 GiB resident.

### Second consecutive game S3 wake: survived

- The owner suspended and woke the game a second time and reported it
  restored.
- kstuff PID 85 and game PID 88 were unchanged with the game still resident
  at about 3.9 GiB, ruling out a reboot or crash recovery.
- The detailed collector had been stopped after the first cycle, so no exact
  second-cycle timing or per-race log is claimed.

## Comparison

| Build | Copy window | Cold install | Traced wake |
| --- | ---: | ---: | ---: |
| Upstream #108 baseline | `0x171140` | 22.162 s | P3-idle metric only |
| E2-final | `0xC0000` | 13.551 s | 11.908 s |
| Formal Opt4 release | `0xC0000` | 12.574 s | 10.411 s (second wake) |
| Reviewed rebase, safe default | `0x171140` | 11.253 s | 13.450 s |
| **Reviewed rebase + Opt4 override** | **`0xC0000`** | **9.488 s** | **5.829 s** |

## Validation scope and risk

- Hardware-tested only on one retail PS5, firmware 14.42.
- This build passed one clean cold install, one fully logged game wake, and
  one additional game wake confirmed by unchanged kstuff/game PIDs.
- Repeat cold-boot and wake stress before treating the timings as broadly
  representative or using the 768 KiB window on other firmwares.
- Keep the original Opt4 binary and a recovery method. This remains an
  experimental kernel patch.

## Build

From the latest reviewed source:

```sh
make clean
make -j"$(nproc)" KSTUFF_OBS=0 KSTUFF_ALIAS_RACE_COPY_SIZE=0xC0000
```

Omitting `KSTUFF_ALIAS_RACE_COPY_SIZE` builds the upstream-safe `0x171140`
default.

## Evidence

Files under [`docs/evidence/opt4-combo/`](evidence/opt4-combo/):

- `combo-cold.txt` - clean cold install.
- `combo-wake1.txt` - fully logged first game S3 wake.
- `combo-rest-network.txt` - host TCP transitions across the S3 cycle.

Earlier release evidence remains under `docs/evidence/opt4/` and
`docs/evidence/e2-768k/` in the older release tags.

## Credits and references

- **Upstream:** [EchoStretch/kstuff-ng](https://github.com/EchoStretch/kstuff-ng)
  and its contributors. Base commit for PR #108 is by **Mart / mja00**.
- **Review:** [PR #117](https://github.com/EchoStretch/kstuff-ng/pull/117)
  review by **Pharaoh2k** identified the state-bit `0x10`/settled-task race,
  reply-magic/fallback requirements, the need to keep `0x171140` as upstream
  default, and reuse of the existing landing.
- **Independent acceleration references:**
  [Ace-Fan/kstuff-ng-14.40-accel](https://github.com/Ace-Fan/kstuff-ng-14.40-accel)
  and [Fenix46/kstuff-ng-14.xx](https://github.com/Fenix46/kstuff-ng-14.xx)
  were reviewed only for read-batching and wait-removal ideas. No code from
  those repositories is included. Their 8 KiB window/10 ms grace, skipped
  verification, and elfldr-hold are not used.
- **AI collaboration:** the owner directed this work with **DeepSeek together
  with OpenAI Codex**. Codex assisted with analysis, review, patches, builds,
  PS5 test automation, logs, measurements, and documentation; DeepSeek was
  used alongside Codex for analysis and review. All hardware results came
  from the owner's PS5.

## 中文说明

本版本将最新上游 `d89dcb2`、Pharaoh2k 对 PR #117 的审阅修正和 Opt4 已验证的
**768 KiB（`0xC0000`）** 复制窗口组合在一起。源码默认仍保持上游安全的
`0x171140`，本 Release 是仓库所有者为这台零售 PS5 14.42 显式启用
`KSTUFF_ALIAS_RACE_COPY_SIZE=0xC0000` 编译的实验构建。

实测冷启动为 **9.488 秒**，比正式 Opt4 的 12.574 秒快 **3.086 秒
（24.54%）**，比审阅默认版的 11.253 秒快 **1.765 秒（15.68%）**。
首次带游戏 S3 唤醒从 `state=1000` 到 `request=0x1 confirmed` 为
**5.829 秒**；两次唤醒均全部首次通过，无 retry、超时或传输错误。
第二次唤醒未保留完整逐 race 日志，但 kstuff 与游戏 PID 均未变化，确认未崩溃、
未重启且游戏保持运行。

512 KiB 虽然更快，但多次实验都会破坏后续 S3 唤醒，因此继续拒绝；768 KiB 目前
只在一台 14.42 上验证，属于本 fork 的显式覆盖选项，不改变上游 PR 的安全默认。
请保留原 Opt4 备份和恢复手段。

上游与参考项目贡献见英文致谢。本工作由仓库所有者使用 **DeepSeek 配合 OpenAI
Codex** 完成。
