# Fenix46 latest-main acceleration combo

Status: **experimental fork release with hardware validation pending**.
Release tag: `accel-fenix-combo-6d3ac508`.

## Artifacts

| Artifact | Window | Size | SHA-256 |
| --- | ---: | ---: | --- |
| `kstuff-fenix-combo-6d3ac508-safe.elf` | `0x171140` (default) | 2,094,152 bytes | `1abbba775c75996489205df2fc9f386f0f246c32bba1db950ec6ddada734caef` |
| `kstuff-fenix-combo-6d3ac508-768k.elf` | `0xC0000` override | 2,094,152 bytes | `d4ec0d3c80afdebf4013dbdb8fd9b1298de97a0e367ef995a08d40d2757ddc1a` |

Both binaries identify as `ElKerninoStuff 0.1.7` and contain the native
14.23/14.40/14.42 firmware-switch check.

## Base and integration

The fork is based on
[`Fenix46/kstuff-ng-14.xx` main `6d3ac508`](https://github.com/Fenix46/kstuff-ng-14.xx/commit/6d3ac5082730aa30804d1cfd0820c267aa285277)
(post-`v0.1.7` main). This base supplies:

- PS4 DLC/add-on RIF persistence through the runtime ShellCore signature scan;
- Rest Mode, resume, shutdown/reboot lifecycle guards and post-S3 A53 reinstall;
- single-pass ShellCore scan with PML1 cache and boot/DB overlap;
- current A53 pre-read, merged PTE verification, worker reply polling, fast-notify
  and cgroup task checks;
- Fenix's static/Python tests, log analyzer and diagnostic build options.

The Zha0yuE fork integration is deliberately small and focused:

- add `KSTUFF_ALIAS_RACE_COPY_SIZE` to the Makefile, compiler flags and
  `BUILD_CONFIG`;
- default it to the full loaded-image size `0x171140`;
- replace Fenix main's adaptive `0x20000 -> 0x60000 -> 0x171140` retry ladder
  with one explicit copy window for all race attempts;
- keep the existing merged/trimmed readbacks and polling code from Fenix main;
- compile two binaries: safe default `0x171140` and explicit `0xC0000`.

The adaptive ladder is intentionally not enabled by default. Earlier window
experiments showed that 512 KiB-class copies can install successfully yet leave
persistent state that breaks a later S3 wake, even when the wake path itself
uses a larger window. Starting with `0x20000` or `0x60000` would repeat that risk.

## Verification completed

- Both `0x171140` and `0xC0000` configurations compile cleanly with the pinned
  PS5 Payload SDK, SQLite and crypto submodules.
- Fenix's 29 Python/static tests pass after updating the window invariant test.
- The C ShellCore scanner unit test passes under ASan/UBSan.
- The patched ELF passes Fenix's `scripts/patch_fw_1423.py` check.
- Release and build hashes match the files above.

## Hardware validation pending

**No cold-install or S3 wake test has been completed for this Fenix-based
combo.** The build was created while the console was offline, and the console
was subsequently restored to the previously tested upstream/PR #117 safe build.

Do not transfer validation claims from the earlier EchoStretch-based Opt4/E2
releases to this binary. In particular, the `0xC0000` artifact is an explicit
machine-specific experiment: use `kstuff-fenix-combo-6d3ac508-safe.elf` first,
keep klogsrv streaming, start with cold install, then test repeated game S3
wake cycles before considering `0xC0000`. Keep a tested recovery payload.

## Build

Safe-default build (recommended for first hardware tests):

```sh
make clean
make -j"$(nproc)" KSTUFF_OBS=0
```

Explicit 768 KiB build:

```sh
make clean
make -j"$(nproc)" KSTUFF_OBS=0 KSTUFF_ALIAS_RACE_COPY_SIZE=0xC0000
```

The fork integration itself is attached to the release as
`fenix-combo-integration.patch`.

## Credits and references

- **Feature base:** [Fenix46/kstuff-ng-14.xx](https://github.com/Fenix46/kstuff-ng-14.xx):
  Fenix46 and BreadJS maintainers, Miinnn98 for the large stabilization/test
  batch, mtalhakrc for no-TF NPDRM ioctl emulation, and all contributors.
- **Upstream lineage:** EchoStretch/kstuff-ng and contributors; PR #108 by
  Mart / mja00; PR #117 review by Pharaoh2k.
- **Acceleration references:**
  [Ace-Fan/kstuff-ng-14.40-accel](https://github.com/Ace-Fan/kstuff-ng-14.40-accel)
  and Fenix46/EchoStretch work were reviewed for read batching and polling
  direction. No Ace-Fan 8 KiB/skip-verification/elfldr-hold code is used.
- **AI collaboration:** the owner directed this work with **DeepSeek together
  with OpenAI Codex**. Codex assisted with analysis, merge implementation,
  builds, test updates and documentation.

## 中文说明

本版本以 Fenix46 最新 `main`（`6d3ac508`）为功能底座，融合了此前
`KSTUFF_ALIAS_RACE_COPY_SIZE` 可配置窗口改动，移除了 Fenix main 默认先尝试
`0x20000/0x60000` 的激进策略，避免小窗口成功后在后续 S3 唤醒留下隐患。

源码默认是 `0x171140`；Release 同时提供安全默认版与显式 `0xC0000` 实验版。
两者均已编译成功，Fenix 的 29 项主机测试与 C 扫描器 ASan/UBSan 测试通过，
但**尚未在 PS5 上实机验证**。在完成冷启动和连续休眠唤醒测试前，请优先使用
安全默认版并保留恢复手段；此前其他分支的测试成绩不代表本融合版。

本工作由仓库所有者使用 **DeepSeek 配合 OpenAI Codex** 完成。
