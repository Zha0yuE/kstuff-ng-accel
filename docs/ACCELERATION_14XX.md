# Conservative acceleration for the 14.xx alias FPKG path

Status: **experimental fork patch set**, validated on one retail PS5 running
firmware 14.42. The code lives on top of upstream PR #108, commit
`21699f1ecd9a8ac7e02a5579195bf3cf62719436`.

> This document records the earlier **Opt2** release. The latest fork release
> is E2 with the validated 768 KiB window; see
> [`ACCELERATION_E2_768K.md`](ACCELERATION_E2_768K.md).

The tested payload is attached to the fork release
[`accel-opt2-14.42`](https://github.com/Zha0yuE/kstuff-ng-accel/releases/tag/accel-opt2-14.42):

| Asset | SHA-256 |
| --- | --- |
| `kstuff-14xx-FASTEST.elf` (same bytes as `kstuff-14xx-opt2-racepoll.elf`) | `5afa3bf5587654ddb051789ef08436bd3a86e67ad35fb30633e7fba9d9af24eb` |

## What changed

### 1. Reuse one stock-memory A53 window before the races

Commit: `05c355d` (`perf(fpkg): reuse one stock alias window before 14xx races`).

Upstream #108 first reads the A53 L1 entry at `0x100008` with landing
`0x19E000`. That request already makes the A53 dump 647,160 bytes of stock
memory into the DMA reply. The same range contains the three L2 descriptors
used for the stock checks and the complete dispatch snapshot.

The patch reads one 128,088-byte prefix from that existing reply, extracts the
five values, and deletes the four additional full-window requests. It changes
no A53 source, destination, landing, or MDSR window. The removed copy volume is
2,425,768 bytes per install, along with four request/reply cycles and four
coredump-idle waits.

### 2. Poll the settled task after the race reply header

Commit: `3af6876` (`perf(fpkg): poll settled task after alias race reply`).

The A53 writes its reply header last, after every command in the raced request
has run. Upstream #108 already relies on that ordering to end the builder-word
spin. Its polled GET_MSGBUF path then uses `wait_coredump_task_idle()` instead
of the delayed kqueue notification, but the race path still waited on kqueue.

The patch reuses `wait_coredump_task_idle()` after a race reply header is seen,
but only when `coredump_task_layout_known()` confirms the verified task layout.
If the header was not observed, the layout is unknown, or the task does not
settle, the original kqueue path or failure behavior remains in force.

The four race operations and their order, builder-word writes, 8-second limit,
MDSR restore, FINISH ioctl, PTE/alias/gate verification, retries, worker call,
and all resume code are unchanged.

## PS5 14.42 measurements

Measurements were made on the fork owner's retail console. Every cold-install
run started from a fresh reboot with pldmgr and elfldr online, autoload aborted,
and klogsrv attached before kstuff. All runs returned `worker status=0`,
`index=74`, `verified=74`, `publications=4` with no race retry.

| Build | Cold install: `LOAD t=0` -> `fpkg validation end` | Change vs upstream #108 |
| --- | ---: | ---: |
| Upstream #108 (`21699f1`) | **22.162 s** | baseline |
| Opt1: single pre-race window | **19.650 s** | -2.512 s (-11.33%) |
| Opt2: Opt1 + settled race task polling | **17.129 s** | **-5.033 s (-22.71%)** |

Opt2 / original throughput ratio: 22.162 / 17.129 = 1.294x.

Upstream #108 printed four extra pre-race reply stamps at 2721, 3377, 4027,
and 4591 ms after `LOAD t=0`; they disappear after Opt1. In the original race
path, builder-word consumption to `race finished` was about 1.04 s. With Opt2
the new `a53 alias race reply complete` stamp is followed by 158-160 ms of
task settling and cleanup, and `race finished` follows. These two independent
effects account for the 5.033 s total reduction.

### Rest-mode / game-resume verification

The whole suite was also exercised with a running game and a real S3 rest/wake
cycle. The common cross-run endpoint is persistent `/data/kstuff_p3.log`:
first post-wake P3 heartbeat to P3 returning to `sleep`.

| Build | Wake recovery at common P3 endpoint | Change vs upstream #108 |
| --- | ---: | ---: |
| Upstream #108 | **26.51 s** | baseline |
| Opt1 | about 20.3 s | about -6.2 s |
| Opt2 | about 18.16 s | about -8.35 s (-31.5%) |

For the full Opt2 run, live host-timestamped klog showed: first control port
reachable after wake -> 14.337 s -> `fpkg-resume: request=0x1 confirmed`; first
race start -> confirmed was 12.825 s. ShellUI set `MainOnStandbyFinished`
32 ms later. The game process remained running after wake.

The upstream #108 wake run passed with the game still running, but its live
manager lines had rolled out of the kernel ring before collection. Its number
therefore uses the persistent-P3 endpoint that is available for all three
builds; exact gate-confirmation time is not claimed for that run.

## Scope and safety boundary

- Hardware-tested only on **retail PS5 firmware 14.42**.
- The modified code is the alias FPKG installer used by 14.20-14.42. Other
  firmware paths and the pre-14 build are not intentionally changed.
- The optimization does not reduce the race window or timeout, remove a
  verification, skip a retry, cache stale state, or reuse A53 state across S3.
- Keep an alternate payload and recovery path. This remains an experimental
  kernel patch and broader multi-console/cold-boot testing is still valuable.

## Build

The repository CI recipe (pinned PS5 Payload SDK `dfcd88c`, SQLite 3.46.1,
and recursive crypto submodules) builds the standard 14.xx payload:

```sh
make clean
make -j"$(nproc)" KSTUFF_KELF_NO_TF=1
```

The tested ELF was built in Debian 13.5/WSL2 with Clang/LLD 18.1.8 and the
same SDK and SQLite inputs as `.github/workflows/build.yml`.

## Evidence

Filtered, host-timestamped test logs are under [`docs/evidence/`](evidence/):

- `14.42-base108-cold.txt` — upstream #108 cold install.
- `14.42-opt1-cold.txt` — single-window build cold install.
- `14.42-opt2-cold.txt` — final Opt2 cold install.
- `14.42-opt2-rest.txt` — Opt2 wake/reinstall lines captured live.
- `14.42-opt2-rest-network.txt` — host-observed port transitions across S3.

Raw logs remain in the development workspace; the files above retain only the
kstuff timing lines needed to audit the reported numbers.

## Credits and references

- **Upstream:** [EchoStretch/kstuff-ng](https://github.com/EchoStretch/kstuff-ng)
  and all authors listed in its README. The fork is based on upstream
  `21699f1`, **PR #108 by Mart / mja00**, which introduced the DMA polling,
  reply-header completion proof, and settled-task helper used here.
- **Independent acceleration reference:**
  [Ace-Fan/kstuff-ng-14.40-accel](https://github.com/Ace-Fan/kstuff-ng-14.40-accel),
  itself based on
  [Fenix46/kstuff-ng-14.xx](https://github.com/Fenix46/kstuff-ng-14.xx).
  These were reviewed for their experiments with read-copy volume and delayed
  completion waits, and were used as an external comparison point. **No code
  from those repositories is copied into this patch set.** This fork
  deliberately keeps upstream #108's larger race window, full verification,
  and loader-independent startup path.
- **AI collaboration:** the fork owner directed implementation and testing
  with **DeepSeek working alongside OpenAI Codex**. Codex assisted with code
  analysis, the two focused patches, cross-building, PS5 test automation,
  measurements, and documentation. DeepSeek was used together with Codex by
  the owner for analysis/review. The owner made the final release decisions
  and ran the tests on their console.

## 中文说明

本分支的加速建立在上游 EchoStretch/kstuff-ng 的 PR #108（作者 Mart /
mja00，合并提交 `21699f1`）之上，保留其 DMA 轮询、竞争时序和完整校验。

主要参考：EchoStretch/kstuff-ng 上游作者与贡献者；Ace-Fan 的
kstuff-ng-14.40-accel 以及其上游 Fenix46/kstuff-ng-14.xx。Ace-Fan 的实验
帮助我们确定了“减少重复 A53 读取/等待”的保守方向，但本分支没有复制其代码，
也没有采用缩短竞争窗口、跳过校验或占用 elfldr 端口等激进改动。

本分支在仓库所有者协调下使用了 **DeepSeek 配合 OpenAI Codex**：Codex 参与
代码分析、补丁实现、交叉编译、PS5 测试自动化、日志分析和文档整理；DeepSeek
与 Codex 配合用于分析复核。所有实机数据均来自仓库所有者的 PS5 14.42，最终
设计与发布由仓库所有者决定。
