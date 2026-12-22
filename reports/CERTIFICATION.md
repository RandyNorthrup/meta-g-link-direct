# Certification matrix

"Certified" in this project means this table: each gate from `AGENTS.md`, per platform, with its evidence or a stated gap. No outside body certifies anything, and one platform's result says nothing about another's.

Version 0.5.2, 2026-12-22. Maintainer-tested with one pair of Ray-Ban Meta Gen 2 glasses (firmware 20.3.6). Community-verified on **Ray-Ban Meta Gen 3** on Windows 11 / OBS 32.2.2 in [#4](https://github.com/RandyNorthrup/meta-g-link-direct/issues/4) (see the Gen 3 table below). Details: [`CROSS_PLATFORM_VERIFICATION.md`](CROSS_PLATFORM_VERIFICATION.md).

| Gate | Windows 11 x64 | Ubuntu 26.04, native OBS | Linux, OBS Flatpak | macOS, Intel | macOS, Apple Silicon |
|---|---|---|---|---|---|
| **Requirements readiness** | Pass ([brief](../PROJECT_BRIEF.md)) | Pass (D26) | Pass (D26) | Pass (D27) | Pass (D27) |
| **Build and unit tests** | Pass: MSVC `/W4 /WX`, 7 of 7 CTest suites | Pass: warnings as errors, 6 of 6 | Pass: built in the SDK, warnings as errors, 6 of 6 | Pass: warnings as errors, 6 of 6 | Pass in CI: arm64 build against OBS 33.0.1, 6 of 6 |
| **Other software gates** | Pass: local `package` ran format, clang-tidy, Cppcheck, jscpd, Gitleaks, Semgrep, npm/OSV audits, actionlint, zizmor, Pester, ASan and all 28 red drills; hosted CI runs CodeQL (`actions` + `c-cpp`, 0 alerts), OpenSSF Scorecard (`7.3/10`), 4 `libFuzzer` + ASan + UBSan harnesses, LLVM coverage (`98.89%` line / `90.74%` branch), and OpenSSF Best Practices Silver badge ([`#18502`](https://www.bestpractices.dev/projects/18502), `87%` Gold) | Shared CI gates + bit-for-bit reproducible Linux native build verification (`reproducible.yml`). Also built on Arch Linux with OBS 33.0.1, FFmpeg 9 and GCC 16: 6 of 6. **Gap:** clang-tidy isn't in the gate for POSIX-only sources; a first run on 11 files gave about 160 open findings, mostly strict rules against C APIs (curl, GLib, `fcntl`). No full Linux OBS sanitizer run | Same as native (reproducibility gate covers Linux native) | Shared CI gates cover the shared code. **Gap:** no clang-tidy on `.mm` files; no macOS sanitizer run | Same as Intel |
| **Glasses proof** | Pass: 0.5.2 setup window (TLS 1.3 fix) completed owner change, authenticated `--link`, and return-to-phone recovery (fold arms, hold capture button until blue LED, re-add in Meta AI app) on Gen 2 on 2026-12-21; 0.5.0 released zip proved video in 16.3–16.5 s, audio and battery (streaming path unchanged in 0.5.2) | Pass on the 0.5.0 released bundle: handshake, owner change, video in 17.2 s, audio, battery. **Gap:** 0.5.2 `libcurl` TLS 1.3 setup not re-run on glasses | Pass on the 0.5.0 released bundle: same, with its own identity, video in 15.9 s. **Gap:** as native | Pass on the 0.5.0 released bundle: 5 of 5 starts, video in 14.7–36.2 s. Earlier builds that day: 16 of 17 first try, the other recovered by itself. **Gap:** 0.5.2 `libcurl` TLS 1.3 setup not re-run on glasses | **Not tested** |
| **Microphone source, camera off** | Pass: audio in 11.6–13.5 s, 48 kHz stereo, no video received. Three runs: 7.5 and 6.6 minutes clean, and one with a drop at 2 min 8 s that recovered in 28 s | Pass: audio in 14.7 s, 2.9 minutes clean | Pass: audio in 15.6 s. One drop at 79 s, recovered in 16 s | Pass with 0.5.1's fix: 3.5 minutes clean. An earlier attempt failed for about 3 minutes; see below | **Not tested** |
| **OBS behaviour** | Pass on 33.0.1; earlier on 32.2.2. Non-blocking start and stop, quality in 1.2 s, two adapters with a missing-adapter error | Pass on 33.0.0: quality, audio, battery request, stop returns to the home network. **Gap:** OBS 32, keep-connected, long run | Pass on 33.0.1: same. **Gap:** same | Pass on 33.0.1: quality in 1.2–1.3 s, audio, battery file and request, 3 minutes at 30.0 fps from the glasses and 30.1 shown, 1 render frame skipped of 8,547. **Gap:** OBS 32, keep-connected | **Not tested** |
| **Installer** | Pass: real install on OBS 33.0.1 | Pass: dry run, install, uninstall, build-fit check not triggered | Pass: permissions added and taken back | Pass: install, permission reset and questions. **Gap:** a download with its quarantine mark | **Not tested** |
| **Setup window** | Pass: full login in WebView2, browser fallback | Opens with its text and buttons. **Gap:** a full login through the window; `--provision` was used | Opens from the Flatpak, 640 × 760. **Gap:** as native | Opens at 640 × 788, centred. **Gap:** a full login through the window | **Not tested** |
| **Accessibility** | Partial: keyboard and names through UI Automation at 100%. **Gap:** high contrast, 150–200% scaling, Narrator by ear | **Not reviewed** | **Not reviewed** | **Not reviewed** | **Not reviewed** |
| **Latest firmware** | Firmware 20.3.6 recorded. **Gap:** whether it is the latest needs the phone app | Same glasses | Same glasses | Same glasses | Same glasses |
| **Full-charge endurance** | **Not run.** Longest run 3 min 14 s | **Not run.** Longest run about 1.5 min | **Not run.** Longest run about 1.5 min | **Not run.** Longest run about 4 min | **Not run** |

**Released builds.** The Gen 2 video results above were run on 0.5.0's files from the GitHub release, downloaded and checked against their SHA-256 files; the installed plugin was compared byte for byte with the bundle's on Linux and macOS. Apple Silicon has no glasses run. The Linux microphone runs used 0.5.0. Windows and macOS have runs with 0.5.1's keepalive fix, built from the same code but not from 0.5.1's released files, which haven't yet streamed on glasses. No run has yet caught an answer pause with the fix in place, so the fix itself is unproven in the field. For 0.5.2, the Windows setup window (TLS 1.3 fix) and authenticated `--link` were verified on Gen 2 from the local build on 2026-12-21, and the released 0.5.2 Windows zip was community-verified end to end on Ray-Ban Meta Gen 3 on 2026-12-22 ([#4](https://github.com/RandyNorthrup/meta-g-link-direct/issues/4)); Linux and macOS 0.5.2 builds are verified by CI build and unit tests only.

## Ray-Ban Meta Gen 3 (community verification)

Reported by `@1nferious` on 2026-12-22 in [#4](https://github.com/RandyNorthrup/meta-g-link-direct/issues/4) using the released `v0.5.2` Windows zip on Windows 11 Business x64 (build 26300), OBS Studio `32.2.2` (x64), MediaTek Bluetooth Adapter, MediaTek Wi-Fi 7 MT7925, and Realtek USB 2.5GbE Ethernet.

| Area | Status on Gen 3 | Notes / Remaining Gaps |
|---|---|---|
| **Windows 11 + OBS 32.2.2 install & setup (`0.5.2`)** | **Pass** | Ownership transfer completed in OBS after the 0.5.2 TLS 1.3 fix (0.5.1 had failed with HTTP 403) |
| **Live video & recording (including `1080 × 1920`)** | **Pass** | Video recording and `1080 × 1920` resolution confirmed working well |
| **Glasses microphone audio** | **Pass** | Audio from the glasses' microphones confirmed working |
| **Thermals (extended streaming)** | **Observed limit** | Glasses warned about processor warmth after streaming for some time |
| **OBS 33, Linux (native/Flatpak), macOS (Intel/Apple Silicon)** | **Not tested** | Community verification covers Windows 11 / OBS 32.2.2 only so far |
| **Other checklist items** | **Not yet recorded** | Standalone microphone-only source (camera off), `battery.txt` / `obs-websocket`, reconnect after power cycle, 60 s FPS/latency log stats, Gen 3 firmware build, full-charge endurance, and Gen 3 return-to-phone trip |

## Also open, on every platform

- The glasses' own identity signature isn't verified during the handshake.
- Walking out of range and back hasn't been tried; a lost media session recovered in 21.5 s on Windows.
- A second Wi-Fi adapter that stays online during a stream hasn't been tried; each of two adapters carried the stream on Windows with the other left alone.
- CPU, memory and thermal limits over a long run, and a long-run latency percentile.
- Why the glasses sometimes stop answering for minutes at a time, seen so far on the Mac. Unexplained; see [the report](CROSS_PLATFORM_VERIFICATION.md#when-the-glasses-stop-answering).
- Individual executables aren't Authenticode code-signed or Apple-notarized (since 0.5.2, release archives carry keyless Sigstore `*.sigstore.json` bundles, `SHA256SUMS` and GitHub SLSA build-provenance attestations via `.github/workflows/release-sign.yml`; see [`SECURITY.md`](../SECURITY.md#verifying-official-releases)).
