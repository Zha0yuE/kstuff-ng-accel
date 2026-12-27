# Opt4: merged exec/dispatch PTE readback

Status: **experimental fork release**, validated on one retail PS5 running
firmware 14.42. Release tag: `accel-opt4-merged-pte`.

Release artifact: `kstuff-14xx-opt4-mergedpte.elf`, 2,177,808 bytes, SHA-256
`f806164f16f962ee3befdeb3c904f5722e6e42c9cf219fef54801aa143b42c22`.

## Stack

Opt4 builds on clean E2-final and keeps every earlier optimization:

1. **Opt1 (single pre-race window):** extract the stock L1/L2 checks and
   dispatch snapshot from the first unchanged-landing reply.
2. **Opt2 (settled race task):** after the race reply header proves command
   completion, use the verified settled-task check instead of the delayed
   kqueue notification.
3. **E2 (validated 768 KiB window):** `KSTUFF_ALIAS_RACE_COPY_SIZE` defaults to
   `0xC0000`. The upstream #108 value is `0x171140`.
4. **Opt4 (merged PTE readback):** verify the exec and dispatch PTEs from one
   read-only window instead of two independent full-landing reads.

The final build contains no diagnostic trace file, trace descriptor, or fsync
markers. A normal klog line reports `copy=0xc0000` and consumed latency.

## Opt4 change

- The writable-test race and its immediate PTE plus writable-alias content
  verification are unchanged.
- The exec and dispatch-alias races now run consecutively.
- Their two independent PTE reads are replaced with one `0x1C478`
  (115,832-byte) window read from `0x102E40` through `0x11F2B8`.
- The exec PTE and dispatch PTE are parsed from that single reply. Only the
  side that failed is retried, up to three attempts.
- Both PTEs must verify before the gate race, so an unverified executable
  alias is never installed into the gate.
- The cache-eviction read, gate content readback, worker invocation, MDSR
  restore, `FINISH`, all original retries, and S3 logic remain intact.

The merged readback is read-only. It does not change the race copy timing or
modify page tables.

## PS5 14.42 validation

### Cold install: 12.574 s

- `LOAD t=0` to `fpkg validation end`: **12.574 s**.
- Four races used `copy=0xc0000`, first-attempt consumption at 970, 968, 969,
  and 969 ms.
- `merged exec/dispatch PTE readback ok` logged once; no retry log.
- Worker: `status=0 index=74 verified=74 publications=4`.
- Clean E2-final on the same console: 13.551 s. Opt4 saves **0.977 s
  (7.21% of E2 time)**.
- Upstream #108 on this console: 22.162 s. Opt4 saves **9.588 s (43.26%)**,
  a **1.763x** throughput ratio.

### Game rest/wake: two consecutive passes

First cycle:

- Four wake races used `copy=0xc0000`, consumed first-attempt at 761, 968,
  968, and 968 ms.
- `merged exec/dispatch PTE readback ok`; no retry.
- `validation end rc=0`; original FPKG I/O workers restored; mounts=1;
  `request=0x1 confirmed`.
- Game `eboot.bin` PID 87 remained running. Live klog reattached slightly
  after wake began, so no exact first-cycle state-to-gate time is claimed.

Second consecutive cycle:

- Suspend confirmed at 18:46:44.557; host lost 8084 at 18:46:47.492 and 3232
  at 18:46:47.908.
- 8084 returned at 18:47:16.955; live klog reattached at 18:47:17.449.
- `state=1000` at 18:47:17.477 to app-resume confirmation at 18:47:27.888:
  **10.411 s state-to-confirmation**.
- Wake races used `copy=0xc0000`, consumed first-attempt at 761, 760, 761,
  and 761 ms.
- `validation end rc=0`; worker restored; `request=0x1 confirmed`; game PID 87
  remained running at about 4.99 GiB resident.

## Comparison

| Build | Cold install | S3 validation |
| --- | ---: | --- |
| Upstream #108 | 22.162 s | one pass |
| Opt2 | 17.129 s | multiple passes |
| E2-final 768 KiB clean | 13.551 s | passed |
| **Opt4 + merged PTE read** | **12.574 s** | **passed two consecutive game wakes** |

## Validation scope and risk

- Hardware-tested only on one retail PS5, firmware 14.42.
- Opt4 passed one cold install and two consecutive game wake cycles without a
  retry. Repeat cold-boot stress before treating it as broadly validated.
- The alias path is shared by 14.20-14.42, but other firmwares were not tested.
- Keep the validated 768 KiB copy size. 512 KiB installed faster but repeatedly
  broke S3 wake, including builds whose wake path used the full window.
- Keep recovery media/payload. This is still an experimental kernel patch.

## Build

```sh
make clean
make -j"$(nproc)" KSTUFF_KELF_NO_TF=1
```

The default is `KSTUFF_ALIAS_RACE_COPY_SIZE=0xC0000`. To reproduce the
original full-window Opt2 build, override it with
`KSTUFF_ALIAS_RACE_COPY_SIZE=0x171140`.

## Evidence

Files under [`docs/evidence/opt4/`](evidence/opt4/):

- `opt4-cold.txt` - clean cold install.
- `opt4-wake1.txt`, `opt4-wake2.txt` - two consecutive game wake cycles.
- `opt4-rest1-network.txt`, `opt4-rest2-network.txt` - host port transitions.

Earlier 768 KiB and 512 KiB boundary evidence remains under
[`docs/evidence/e2-768k/`](evidence/e2-768k/) and
[`docs/ACCELERATION_E2_768K.md`](ACCELERATION_E2_768K.md).

## Credits and references

- **Upstream:** [EchoStretch/kstuff-ng](https://github.com/EchoStretch/kstuff-ng)
  and its contributors. Base commit `21699f1` is **PR #108 by Mart / mja00**.
- **Independent acceleration reference:**
  [Ace-Fan/kstuff-ng-14.40-accel](https://github.com/Ace-Fan/kstuff-ng-14.40-accel)
  and [Fenix46/kstuff-ng-14.xx](https://github.com/Fenix46/kstuff-ng-14.xx)
  were reviewed for read-batching and wait-removal ideas. No code from those
  repositories is included. Their 8 KiB window/10 ms grace, skipped
  verification, and elfldr-hold are not used.
- **AI collaboration:** the owner directed this work with **DeepSeek together
  with OpenAI Codex**. Codex assisted with analysis, review, patches, builds,
  PS5 test automation, measurements, and documentation; DeepSeek was used
  alongside Codex for analysis and review. All hardware results came from the
  owner's PS5.

## 中文说明

Opt4 在干净 E2-final（Opt1 + Opt2 + 768 KiB）的基础上，将 exec 与
dispatch alias 的两次独立 PTE 回读合并为一次 `0x1C478` 字节只读窗口读取。
可写测试及立即校验、MDSR 恢复、gate 顺序、重试和 worker 校验全部保留。

PS5 14.42 上，干净冷启动从 E2-final 的 13.551 秒降至 **12.574 秒**，
相对原版 #108 的 22.162 秒缩短 **9.588 秒（43.26%）**；随后连续两次
带游戏 S3 唤醒均通过，无 retry，worker 报告 `status=0`、`verified=74`、
`publications=4`。硬件验证仍仅覆盖一台零售 14.42，请保留恢复手段。

本工作由仓库所有者使用 **DeepSeek 配合 OpenAI Codex** 完成。
