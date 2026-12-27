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
> **Zha0yuE fork —— 14.xx alias FPKG 安装加速 Opt4（实验性发布）**
>
> 本分支基于上游 PR #108（`21699f1`）以及 Opt1/Opt2 和 E2 的 **768 KiB
> （`0xC0000`）** 复制窗口。Opt4 保留可写测试及全部校验，将 exec 与
> dispatch alias 的两次独立 PTE 回读合并为一次 `0x1C478` 字节只读窗口读取。
> 在一台零售 PS5 14.42 上，无诊断开销的冷启动首次安装从原版
> **22.162 秒降至 12.574 秒**（缩短 **9.588 秒，约 43.26%**，吞吐为原版
> 1.763 倍），比 E2-final 的 13.551 秒再快 **0.977 秒（7.21%）**。
> 随后连续两次带游戏 S3 唤醒均通过，无 retry，worker 报告 `status=0`、
> `verified=74`、`publications=4`；第二次唤醒从 `state=1000` 到
> `request=0x1 confirmed` 为 **10.411 秒**。512 KiB 反复导致 S3 唤醒失败，
> 已拒绝并保持 768 KiB。
>
> 测试过的二进制附在 Release
> [`accel-opt4-merged-pte`](https://github.com/Zha0yuE/kstuff-ng-accel/releases/tag/accel-opt4-merged-pte)。
> 该 Release 是正式发布（非 pre-release）以便直接下载，但其中的加速补丁仍属
> **实验性**：硬件验证仅覆盖一台零售 14.42，其他固件和更多主机的冷启动、
> 多次休眠唤醒稳定性仍需继续验证。使用前请保留可恢复的备份与启动方案。
> 具体改动、安全边界、实测证据与致谢见
> [`docs/ACCELERATION_OPT4.md`](docs/ACCELERATION_OPT4.md)。

> [!NOTE]
> **Zha0yuE fork — 14.xx alias installation acceleration Opt4 (experimental).**
>
> This fork builds on upstream PR #108 (`21699f1`), Opt1/Opt2, and E2's
> validated **768 KiB (`0xC0000`)** A53 copy window. Opt4 keeps the writable
> test and every verification intact while merging the exec and dispatch-alias
> PTE reads into one read-only `0x1C478`-byte window. On one retail PS5 14.42,
> the clean build reduced cold installation from **22.162 s to 12.574 s**
> (-9.588 s, -43.26%; 1.763x original throughput), **0.977 s (7.21%)** faster
> than E2-final's 13.551 s. Two consecutive game S3 wake cycles then passed
> without a retry; the worker reported `status=0`, `verified=74`,
> `publications=4`, and the second wake took **10.411 s** from `state=1000` to
> `request=0x1 confirmed`. 512 KiB repeatedly broke S3 wake and is rejected.
>
> The tested binary is attached to the fork release
> [`accel-opt4-merged-pte`](https://github.com/Zha0yuE/kstuff-ng-accel/releases/tag/accel-opt4-merged-pte).
> Read [`docs/ACCELERATION_OPT4.md`](docs/ACCELERATION_OPT4.md) for the exact
> changes, measurements, safety boundaries, and credits. Hardware validation
> covers one retail 14.42 console only; keep a recovery path before trying an
> experimental kernel patch.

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
2. **Download the payload for your firmware** from the [latest release](https://github.com/EchoStretch/kstuff-ng/releases/latest): **`kstuff.elf`** for 13.60 and below, or **`kstuff-14xx.elf`** for 14.xx. Each has a matching `.sha256` file.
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

The **v1.06 release declares firmware support from 1.00 to 14.42**, split across two payloads. DevKit and TestKit support was added in v1.02. Compatibility still depends on the exact firmware, console type, and available exploit/loader. Consult the selected release's notes for build-specific changes and reported testing.

| Scope | Status |
| :--- | :--- |
| **Release firmware range** | 1.00 to 14.42, as stated in the release notes. |
| **Console types** | Retail, DevKit, and TestKit paths are present. |
| **Retail 1.05, 1.10, 1.11, 1.13** | The current source disables the FPKG/resume manager on these versions because their retail ShellCore hook sites are absent. Core firmware recognition alone does not imply FPKG availability. |
| **14.xx** | 14.00, 14.10, 14.20, 14.22, 14.23, 14.40 and 14.42. Needs its own payload, `kstuff-14xx.elf`. `kstuff.elf` is for 13.60 and below; neither file works in place of the other. 14.00 and 14.10 have had the most testing. |

<details>
<summary><strong>Developer note: the optional 14.xx build switch</strong></summary>

The Makefile exposes `FPKG_FW_14_PLUS`. It enables the FPKG policy/profile tables for the 14.xx versions listed above rather than every 14.xx version, and is on by default. The 14.20 and 14.22 rows use the 14.23 MSGBUF/A53 handler placement and the alias-L2 bootstrap, and the A53 addresses are re-verified against the live dispatch table at install time. The 14.22 kernel addresses are checked against the 14.22 kernel image, but 14.22 has not been hardware-verified. See the [firmware policy](include/fpkg-firmware-policy.h) and [firmware profiles](include/fpkg-firmware-profile.h).

</details>

### 14.xx no-TF build

On 14.xx the hypervisor does not return a kernel-mode `#DB`, so the normal
debug-register / single-step paths cannot complete. 14.xx uses a no-TF
KELF/UELF path instead. It is the default, so a plain `make -j"$(nproc)"` builds a payload for 14.xx only:

- `KSTUFF_KELF_NO_TF=1` builds the KELF trap/CR0 path using `savectx`/`resumectx`
  and ret-terminated gadgets instead of TF single-step.
- `FPKG_FW_14_PLUS=1` enables the 14.xx FPKG policy/profile tables.
- `KSTUFF_FPKG_P2=1` enables the no-TF FPKG `verifyImage` path via `SblPfs:sx`
  lock-owner poisoning and return hijack; it requires `KSTUFF_KELF_NO_TF=1`.
- `KSTUFF_FSELF_P3=1` enables no-TF FSELF (fake-signed executables) via `auth sm sx`
  lock-owner poisoning; `KSTUFF_FSELF_P3_NOXO=1` keeps fake-signed modules off the
  execute-only load path.
- No-TF npdrm: the ShellCore `ioctl` hook emulates the npdrm verify/decrypt
  commands (`0xC0204E0D`/`0E`/`16`) for debug RIFs at the syscall entry, since
  the debug-register mailbox hook cannot be armed on 14.xx. It forces the fake
  license's `endTimestamp` to `INT64_MAX` so an expired entitlement no longer
  shadows it, and falls through to the native ioctl for any other RIF. This is
  automatic under `KSTUFF_KELF_NO_TF`; no separate flag.
- `KSTUFF_KLOGK` (on whenever P2 or P3 is) writes `kstuff-k:` event lines into the kernel log.

To build for 13.60 and below, turn no-TF off; the other 14.xx switches follow it:

```sh
make clean
make -j"$(nproc)" KSTUFF_KELF_NO_TF=0
```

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

The output is **`kstuff.elf`** in the repository root, built for 14.xx unless you turn no-TF off as shown above. To reproduce a specific published release, check out its tag (such as `v1.06`) and run `git submodule update --init --recursive` before `make`.

<details>
<summary><strong>Build options and maintenance</strong></summary>

| Option | Default / setup | Purpose |
| :--- | :--- | :--- |
| `PS5_PAYLOAD_SDK` | Set to your SDK installation | Selects the PS5 toolchain and target headers/libraries. |
| `KSTUFF_OBS` | `0` | Set to `1` to compile additional observation counters. |
| `KSTUFF_DIAG_SLOW` | `0` | Set to `1` when chasing a load panic: pauses after each load marker so the log gets out. Adds about 7 seconds. |
| `FPKG_FW_14_PLUS` | `1` | Enables the optional FPKG policy described above. |
| `KSTUFF_KELF_NO_TF` | `1` | 14.xx no-TF trap path. |
| `KSTUFF_FPKG_P2` | `1` | No-TF FPKG hooks (needs `KSTUFF_KELF_NO_TF=1`). |
| `KSTUFF_FSELF_P3` | `1` | No-TF FSELF hooks (needs `KSTUFF_KELF_NO_TF=1`). |
| `KSTUFF_FSELF_P3_NOXO` | `1` | Keeps fake-signed modules off the execute-only path. |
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

### Credits for this fork's acceleration work

- **EchoStretch/kstuff-ng** is the upstream project. This fork's patches are
  based on upstream `main` at `21699f1`, the merge of **PR #108** by
  **[Mart / mja00](https://github.com/mja00)**. PR #108 introduced DMA reply
  polling, early race completion on the reply header, and the settled-task
  check reused by the second patch here.
- **[Ace-Fan/kstuff-ng-14.40-accel](https://github.com/Ace-Fan/kstuff-ng-14.40-accel)**
  and its upstream
  **[Fenix46/kstuff-ng-14.xx](https://github.com/Fenix46/kstuff-ng-14.xx)**
  were reviewed as independent experimental acceleration work. They motivated
  the conservative look at redundant A53 reads and delayed waits. No code from
  those repositories is included in these two patches; in particular this fork
  does not use their shorter race window, shortened grace period, skipped
  verification, or elfldr-hold behavior.
- **AI collaboration:** the fork owner directed this work using **DeepSeek
  together with OpenAI Codex**. Codex assisted with code review, patch
  implementation, the pinned cross-build, PS5 test orchestration, log analysis,
  and documentation; DeepSeek was used alongside Codex for analysis and review.
  Final design choices and hardware testing were coordinated by the owner of
  this fork. See [`docs/ACCELERATION_14XX.md`](docs/ACCELERATION_14XX.md) for
  the full attribution and evidence.

## License

kstuff-ng is licensed under the [GNU General Public License v3.0](LICENSE). Third-party components retain their respective licenses and notices.

---

<p align="center">
  <a href="https://github.com/EchoStretch/kstuff-ng/releases/latest">Download latest</a> &nbsp; / &nbsp;
  <a href="https://github.com/EchoStretch/kstuff-ng/releases">Release history</a> &nbsp; / &nbsp;
  <a href="https://github.com/EchoStretch/kstuff-ng/issues">Report an issue</a> &nbsp; / &nbsp;
  <a href="https://github.com/sleirsgoevy/ps4jb-payloads/tree/bd-jb">Original kstuff</a>
</p>
