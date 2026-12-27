<p align="center">
  <img src=".github/assets/kstuff-ng.svg" alt="kstuff-ng - PlayStation 5 payload" width="100%">
</p>

<p align="center">
  <a href="https://github.com/EchoStretch/kstuff-ng/releases/latest"><img src="https://img.shields.io/github/v/release/EchoStretch/kstuff-ng?style=for-the-badge&color=a78bfa&labelColor=171b2b" alt="Latest kstuff-ng release"></a>
  <a href="#compatibility"><img src="https://img.shields.io/badge/PS5-1.00_to_14.42-67e8f9?style=for-the-badge&labelColor=171b2b" alt="PS5 firmware 1.00 to 14.42 - see compatibility"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-GPL--3.0-c4b5fd?style=for-the-badge&labelColor=171b2b" alt="GPL-3.0 license"></a>
</p>

<p align="center">
  <strong>FPKG support. FSELF loading. Integrated rest-mode handling.</strong><br>
  Next-generation PS5 kstuff by EchoStretch and the community, built on sleirsgoevy's original kstuff.
</p>

<p align="center">
  <a href="https://github.com/EchoStretch/kstuff-ng/releases/latest"><strong>Download</strong></a> &nbsp; / &nbsp;
  <a href="#getting-started">Getting started</a> &nbsp; / &nbsp;
  <a href="#compatibility">Compatibility</a> &nbsp; / &nbsp;
  <a href="#building-from-source">Build</a> &nbsp; / &nbsp;
  <a href="https://github.com/EchoStretch/kstuff-ng/issues">Report an issue</a>
</p>

---

> [!NOTE]
> **Zha0yuE fork —— 14.xx alias FPKG 安装加速 Opt4 组合版（实验性发布）**
>
> 本版本基于最新上游 `d89dcb2`（统一 TF/no-TF 构建，并包含 #125 删除旧缓存
> 驱逐读取），合并 Opt1 单窗口预读、Opt2 经 Pharaoh2k 审阅修正的任务空闲
> 轮询，以及 Opt4 用现有 landing 完成的 exec/dispatch 合并 PTE 回读。源码默认
> 保持上游安全的 **`0x171140`** 复制窗口；本 fork Release 在零售 PS5 14.42
> 上显式以 **`KSTUFF_ALIAS_RACE_COPY_SIZE=0xC0000`（768 KiB）** 编译。
>
> 14.42 实测冷启动从正式 Opt4 的 **12.574 秒降至 9.488 秒**（快 3.086 秒，
> 约 24.54%），比审阅默认版 `0x171140` 的 11.253 秒再快 1.765 秒（15.68%）。
> 首次带游戏 S3 唤醒从 `state=1000` 到 `request=0x1 confirmed` 为 **5.829 秒**，
> 冷启动与唤醒所有 race 均首次通过，`copy=0xc0000`，无 retry 或传输错误；第二次
> 连续唤醒后 kstuff 与游戏 PID 均未变化，确认未崩溃、未重启且游戏保持运行。
>
> 二进制附在 Release
> [`accel-opt4-combo-768k`](https://github.com/Zha0yuE/kstuff-ng-accel/releases/tag/accel-opt4-combo-768k)。
> 该 Release 使用正式发布状态便于直接下载，但补丁仍属**实验性**：768 KiB 仅在
> 一台零售 14.42 上验证，512 KiB 会破坏 S3 唤醒且已拒绝；其他固件和更多冷启动/
> 唤醒压力测试仍需继续验证。上游 PR #117 保持 `0x171140` 安全默认，请保留原
> Opt4 备份和恢复手段。详见
> [`docs/ACCELERATION_OPT4_COMBO.md`](docs/ACCELERATION_OPT4_COMBO.md)。

> [!NOTE]
> **Zha0yuE fork — Opt4 combo acceleration for 14.xx alias FPKG install (experimental).**
>
> This release builds on current upstream `d89dcb2` (unified TF/no-TF build,
> including #125's removal of the obsolete cache-eviction read) and combines
> Opt1's single stock pre-race window, review-corrected settled-task polling,
> and Opt4's merged exec/dispatch PTE readback using the existing landing. The
> source keeps upstream's safe **`0x171140`** default; this fork release is
> explicitly compiled for the tested retail PS5 14.42 with
> **`KSTUFF_ALIAS_RACE_COPY_SIZE=0xC0000` (768 KiB)**.
>
> Measured cold install is **9.488 s**, versus **12.574 s** for the formal Opt4
> release (-3.086 s, about -24.54%) and **11.253 s** for the reviewed
> upstream-default build (-1.765 s, -15.68%). The first game S3 wake took
> **5.829 s** from `state=1000` to `request=0x1 confirmed`; all cold and wake
> races passed first-attempt with `copy=0xc0000`, without retry or transport
> error. After a second consecutive wake, kstuff and game PIDs were unchanged,
> confirming no crash, reboot, or game termination.
>
> The binary is attached to
> [`accel-opt4-combo-768k`](https://github.com/Zha0yuE/kstuff-ng-accel/releases/tag/accel-opt4-combo-768k).
> The normal release flag is for direct download; the patch remains
> **experimental**. The 768 KiB window is validated on one retail 14.42 only;
> 512 KiB repeatedly broke S3 wake and is rejected. Upstream PR #117 retains
> the safe `0x171140` default. Keep the original Opt4 backup and a recovery
> path. See [`docs/ACCELERATION_OPT4_COMBO.md`](docs/ACCELERATION_OPT4_COMBO.md).

**[kstuff-ng](https://github.com/EchoStretch/kstuff-ng)** is the next-generation PlayStation 5 kstuff payload, built on **[sleirsgoevy's original kstuff](https://github.com/sleirsgoevy/ps4jb-payloads/tree/bd-jb)** in the `bd-jb` branch of `ps4jb-payloads`. See the [release history](https://github.com/EchoStretch/kstuff-ng/releases) for published builds and release notes.

## What it does

kstuff-ng provides kernel and shell patches for **fake packages (FPKGs)** and **fake-signed executables (FSELFs)** on the PlayStation 5. It includes package and executable handling, NPDRM license handling, PFS cryptography, and the system integration needed to keep these components working together.

| Component | Role |
| :--- | :--- |
| **FPKG support** | Installs firmware-specific FPKG patches, with bootstrap retries and readiness checks. |
| **FSELF loading** | Handles fake-signed executables and libraries through the kstuff hooks. |
| **Rest-mode handling** | Coordinates suspend/resume, restores retained FPKG state, and revalidates patch readiness. |
| **Shell integration** | Applies ShellCore patches, watches ShellUI for patching and retries, and updates application database DRM entries. |
| **Crypto** | Uses BearSSL and Intel ISA-L Crypto in the PFS and executable-handling paths. |

> [!IMPORTANT]
> kstuff-ng requires an existing exploit and a compatible payload loader that supplies the PS5 Payload SDK arguments and kernel read/write primitives. Loading this ELF is a step in an established jailbreak setup; the ELF does not provide the initial exploit.

## Getting started

1. **Check compatibility.** Confirm your console firmware and loader are suitable for the release you intend to use.
2. **Download the payload** from the [latest release](https://github.com/EchoStretch/kstuff-ng/releases/latest): **`kstuff.elf`** (with its matching `.sha256` file). This unified build covers both 13.60 and below (TF) and 14.xx (no-TF) using runtime firmware selection.
3. **Load the payload.** Use your existing exploit's compatible ELF-loading workflow to launch the downloaded ELF.
4. **Wait for FPKG readiness.** Allow patch installation to finish before launching an FPKG. The success notification begins with **`FPKG patch installed successfully`** and can include the successful attempt numbers.

The welcome notification appears earlier in initialization. For FPKG use, wait for the separate FPKG success notification.

### Recommended payload order

The [v1.06 release notes](https://github.com/EchoStretch/kstuff-ng/releases/tag/v1.06) recommend this order for loading speed when using these payloads:

```text
kstuff-ng  ->  shadowmountplus  ->  nanodns  ->  ftpsrv
```

This is a startup-order recommendation for that combination, not a list of build dependencies.

<details>
<summary><strong>Verify your download on Windows</strong></summary>

Open PowerShell in the folder containing your download:

```powershell
(Get-FileHash .\kstuff.elf -Algorithm SHA256).Hash
```

Compare the calculated hash with the first field in the accompanying `kstuff.elf.sha256` file from the same release. Letter case does not matter.

</details>

## Compatibility

The **unified build declares firmware support from 1.00 to 14.42** in a single `kstuff.elf` payload (previously split into `kstuff.elf` and `kstuff-14xx.elf` in v1.06). DevKit and TestKit support was added in v1.02. Compatibility still depends on the exact firmware, console type, and available exploit/loader. Consult the selected release's notes for build-specific changes and reported testing.

| Scope | Status |
| :--- | :--- |
| **Release firmware range** | 1.00 to 14.42. |
| **Console types** | Retail, DevKit, and TestKit paths are present. |
| **Retail 1.05, 1.10, 1.11, 1.13** | The current source disables the FPKG/resume manager on these versions because their retail ShellCore hook sites are absent. Core firmware recognition alone does not imply FPKG availability. |
| **14.xx** | 14.00, 14.10, 14.20, 14.22, 14.23, 14.40 and 14.42. Selected automatically at runtime by the single unified `kstuff.elf` payload. 14.00 and 14.10 have had the most testing. |

<details>
<summary><strong>Developer note: 14.xx FPKG tables</strong></summary>

The 14.xx FPKG policy/profile tables are always compiled in for the 14.xx versions listed above (no separate `FPKG_FW_14_PLUS` switch). The 14.20 and 14.22 rows use the 14.23 MSGBUF/A53 handler placement and the alias-L2 bootstrap, and the A53 addresses are re-verified against the live dispatch table at install time. The 14.22 kernel addresses are checked against the 14.22 kernel image, but 14.22 has not been hardware-verified. See the [firmware policy](include/fpkg-firmware-policy.h) and [firmware profiles](include/fpkg-firmware-profile.h).

</details>

### 14.xx no-TF runtime path

On 14.xx the hypervisor does not return a kernel-mode `#DB`, so the normal
debug-register / single-step paths cannot complete. A plain `make -j"$(nproc)"`
embeds both the TF KELF blob (`src/kelf`) and the no-TF KELF blob
(`src/kelf_notf`) into one `kstuff.elf` and selects the right path at runtime
(`FWVER >= 0x1400`):

- **No-TF KELF/UELF:** uses `savectx`/`resumectx` and ret-terminated gadgets
  instead of TF single-step.
- **FPKG P2:** handles the no-TF FPKG `verifyImage` path via `SblPfs:sx`
  lock-owner poisoning and return hijack.
- **FSELF P3:** handles no-TF FSELF (fake-signed executables) via `auth sm sx`
  lock-owner poisoning; `KSTUFF_FSELF_P3_NOXO=1` keeps fake-signed modules off the
  execute-only load path.
- **No-TF ASLR disable (14.22-14.42):** hooks `SYS_execve` and uses
  `"application lock"` poisoning plus return-address hijack to force `0x400000`
  base for `ET_SCE_DYNEXEC` images without debug registers.
- **No-TF npdrm:** the ShellCore `ioctl` hook emulates the npdrm verify/decrypt
  commands (`0xC0204E0D`/`0E`/`16`) for debug RIFs at syscall entry, since the
  debug-register mailbox hook cannot be armed on 14.xx. It forces the fake
  license's `endTimestamp` to `INT64_MAX` so an expired entitlement no longer
  shadows it, and falls through to the native ioctl for any other RIF.
- `KSTUFF_KLOGK` (default `1`) writes `kstuff-k:` event lines into the kernel log
  on 14.xx.

No-TF mode replaces the hardware debug-register hooks with lock-owner poisoning
and syscall-entry emulation. The crypto `#GP` hooks are still armed, via the
ret-terminated CR0 chain. PS4 and PS5 FPKGs have been launched, closed and
resumed from rest mode on a retail 14.00 console.

## v1.06 highlights

The [v1.06 release notes](https://github.com/EchoStretch/kstuff-ng/releases/tag/v1.06) report:

- Support for 14.00 to 14.42 in a separate payload, `kstuff-14xx.elf`, covering PS4 and PS5 FPKGs, FSELFs and licensed games.
- Waking from rest mode on 14.xx with a game or FPKG left open.
- A fix for 14.xx console hangs when a game's unmount bypassed the usual key cleanup.
- Trophy errors no longer stop games from launching on 14.xx, and expired licenses no longer block launches there, except on 14.20 and 14.22.
- A fix for the PS5 PKG Installer patch address on 11.40 retail.

See the [release history](https://github.com/EchoStretch/kstuff-ng/releases) for earlier changes and downloads.

## Building from source

The repository's [build workflow](.github/workflows/build.yml) is the reference build recipe. It uses **Ubuntu 24.04**, the **PS5 Payload SDK**, **SQLite 3.46.1 compiled for PS5**, and the pinned crypto submodules.

### Prepare the toolchain

Install the tools used by CI in an Ubuntu environment with Git available:

```sh
sudo apt-get update
sudo apt-get install -y --no-install-recommends \
  build-essential binutils clang-18 lld-18 llvm-18 nasm yasm unzip
```

Build the [PS5 Payload SDK](https://github.com/ps5-payload-dev/sdk) from the commit pinned as `SDK_COMMIT` in the [build workflow](.github/workflows/build.yml). The latest SDK release (v0.50) lacks support for firmware 14.23 and later:

```sh
export PATH="/usr/lib/llvm-18/bin:$PATH"
export PS5_PAYLOAD_SDK="$HOME/ps5-payload-sdk"
git clone https://github.com/ps5-payload-dev/sdk.git ps5-payload-sdk-src
git -C ps5-payload-sdk-src checkout --detach <SDK_COMMIT>
make -C ps5-payload-sdk-src DESTDIR="$PS5_PAYLOAD_SDK" -j"$(nproc)" install
```

Then follow the workflow's **Build SQLite 3.46.1 for PS5** step to install `sqlite3.h` and the PS5 `libsqlite3.a` into that SDK before building.

### Clone and build

With the SDK and SQLite prepared:

```sh
git clone --recurse-submodules https://github.com/EchoStretch/kstuff-ng.git
cd kstuff-ng
make -j"$(nproc)"
```

The output is **`kstuff.elf`** in the repository root, covering both 13.60 and below (TF) and 14.xx (no-TF) at runtime. To reproduce a specific published release, check out its tag (such as `v1.06`) and run `git submodule update --init --recursive` before `make`.

<details>
<summary><strong>Build options and maintenance</strong></summary>

| Option | Default / setup | Purpose |
| :--- | :--- | :--- |
| `PS5_PAYLOAD_SDK` | Set to your SDK installation | Selects the PS5 toolchain and target headers/libraries. |
| `KSTUFF_OBS` | `0` | Set to `1` to compile additional observation counters. |
| `KSTUFF_KLOGK` | `1` | Enables `kstuff-k:` kernel log output on 14.xx. |
| `KSTUFF_P3_FILE_LOG` | `0` | Set to `1` to mirror 14.xx P3 diagnostic relay lines to `/data/kstuff_p3.log`. |
| `KSTUFF_DIAG_SLOW` | `0` | Set to `1` when chasing a load panic: pauses after each load marker so the log gets out. Adds about 7 seconds. |
| `KSTUFF_FSELF_P3_NOXO` | `1` | Keeps fake-signed modules off the execute-only path on 14.xx. |
| `FPKG_A53_LD` | SDK `clang -fuse-ld=lld -Wl,--image-base=0` | Linker for the A53 FPKG worker. |
| `FPKG_RESUME_TIMEOUT_US` | `60000000` | Sets the compiled FPKG resume timeout in microseconds. |

```sh
# Initialize missing crypto submodules.
make modules

# Build with observation counters.
make -j"$(nproc)" KSTUFF_OBS=1

# Remove generated build outputs.
make clean
```

The NG build uses the root Makefile. The older kstuff-lite build script and debug-reader instructions do not apply to this repository.

</details>

## Troubleshooting

| Message or symptom | What to check |
| :--- | :--- |
| **`ps5-kstuff is already loaded`** | The payload detected an existing kstuff instance and refused to initialize again. Check whether your startup workflow already loads it. |
| **`your firmware is not supported`** | Check the release range and exact firmware/console combination. The message can identify the core or ShellCore stage. |
| **`FPKG patch installation failed. FPKG is disabled.`** | FPKG readiness was not established. Save the accompanying `kstuff-ng: fpkg:` logs and report the installation stage and result. |
| **`app.db patch failed`** | Capture the SQLite error text along with the payload version and the preceding initialization logs. |
| **Problems after rest mode** | Include whether the failure occurred during suspend, resume, or the next app launch, and attach the `kstuff-ng: fpkg-resume:` logs if available. |

For [bug reports](https://github.com/EchoStretch/kstuff-ng/issues), include the **release tag or commit**, **firmware**, **console type**, **exploit/loader**, **payload order**, reproducible steps, and relevant logs. Identify whether you used a prebuilt release or a custom build, and list any changed build options.

## Credits

**[sleirsgoevy](https://github.com/sleirsgoevy)** created the original kstuff work. The project points to [ps4jb-payloads, bd-jb branch](https://github.com/sleirsgoevy/ps4jb-payloads/tree/bd-jb) as its original source.

The NG release credits **[EchoStretch](https://github.com/EchoStretch)** for the new design, **[AsakuraFuuko](https://github.com/AsakuraFuuko)** for the FPKG method for firmware 12.00 to 13.60, and **[drakmor](https://github.com/drakmor)** for its integration and code cleanup.

Thanks also to **[Mart](https://github.com/mja00)**, **[ArkSama](https://github.com/ArkSama)**, **[zecoxao](https://github.com/zecoxao)**, **[flatz](https://github.com/flatz)**, **[idlesauce](https://github.com/idlesauce)**, **[buzzer-re](https://github.com/buzzer-re)**, **[Al-Azif](https://github.com/Al-Azif)**, **[Pharaoh2k](https://github.com/Pharaoh2k)**, and everyone who has contributed code, testing, and fixes. See the [release history](https://github.com/EchoStretch/kstuff-ng/releases) for contribution details.

Related work: [kstuff-lite](https://github.com/EchoStretch/kstuff-lite). Crypto dependencies: [BearSSL](https://www.bearssl.org/) and [Intel ISA-L Crypto](https://github.com/intel/isa-l_crypto).

## License

kstuff-ng is licensed under the [GNU General Public License v3.0](LICENSE). Third-party components retain their respective licenses and notices.

---

<p align="center">
  <a href="https://github.com/EchoStretch/kstuff-ng/releases/latest">Download latest</a> &nbsp; / &nbsp;
  <a href="https://github.com/EchoStretch/kstuff-ng/releases">Release history</a> &nbsp; / &nbsp;
  <a href="https://github.com/EchoStretch/kstuff-ng/issues">Report an issue</a> &nbsp; / &nbsp;
  <a href="https://github.com/sleirsgoevy/ps4jb-payloads/tree/bd-jb">Original kstuff</a>
</p>
