# Certification Matrix & Known Limits

In Meta G Link Direct, **"certified"** means an explicit, per-platform, per-gate evidence table ([`reports/CERTIFICATION.md`](https://github.com/RandyNorthrup/meta-g-link-direct/blob/main/reports/CERTIFICATION.md)) where every passing gate cites concrete verification and every unverified area is stated openly as a gap. No third-party certification authority is claimed, and a pass on one platform or glasses generation never certifies another.

**Current baseline:** Version **`0.5.3` (beta)**. Maintainer-tested with one pair of **Ray-Ban Meta Gen 2** glasses reporting firmware **`20.3.6`** over Bluetooth; **Ray-Ban Meta Gen 3** community-verified on **Windows 11 / OBS 32.2.2** in [Issue #4](https://github.com/RandyNorthrup/meta-g-link-direct/issues/4) (see Gen 3 table below).

---

## Per-Platform Gate Matrix

| Gate | Windows 11 x64 | Ubuntu 26.04 (Native OBS) | Linux (OBS Flatpak) | macOS (Intel x86-64) | macOS (Apple Silicon arm64) |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Requirements readiness** | Pass ([`PROJECT_BRIEF.md`](https://github.com/RandyNorthrup/meta-g-link-direct/blob/main/PROJECT_BRIEF.md)) | Pass (D26) | Pass (D26) | Pass (D27) | Pass (D27) |
| **Build & unit tests** | Pass: MSVC `/W4 /WX`, 7/7 CTest suites | Pass: `-Werror`, 6/6 suites | Pass: Flatpak SDK, `-Werror`, 6/6 suites | Pass: `-Werror`, 6/6 suites | Pass in CI: arm64 against OBS 33.0.1, 6/6 suites |
| **Software, security & CI gates** | Pass: local `package` (format, `clang-tidy`, `Cppcheck`, `jscpd`, `gitleaks`, `Semgrep`, `npm`/`OSV`, `actionlint`, `zizmor`, Pester, ASan, 28 red drills) + hosted CI (`CodeQL` 0 alerts, `Scorecard` `7.3/10`, 4 `libFuzzer` harnesses, LLVM coverage `98.89%`/`90.74%`, OpenSSF Silver `#18502` / `87%` Gold) | Shared CI gates + bit-for-bit reproducible Linux native build (`reproducible.yml`); also built on Arch Linux (OBS 33.0.1, FFmpeg 9, GCC 16: 6/6). **Gap:** `clang-tidy` not yet gated on POSIX-only files (~160 findings vs C APIs); no full Linux OBS sanitizer run | Same as native (reproducibility gate covers native Linux) | Shared CI gates. **Gap:** no `clang-tidy` on `.mm` files; no macOS sanitizer run | Same as Intel |
| **Glasses proof (Gen 2)** | **Pass:** `0.5.2` setup window (TLS 1.3 fix) completed owner change, authenticated `--link`, and return-to-phone recovery (fold arms, hold capture button until blue LED, re-add in Meta AI app) on 2026-12-21; `0.5.0` released zip proved video in `16.3–16.5 s`, audio, battery | **Pass** on `0.5.0` released bundle: handshake, owner change, video in `17.2 s`, audio, battery. **Gap:** `0.5.2`/`0.5.3` `libcurl` TLS 1.3 setup not re-run on glasses | **Pass** on `0.5.0` released bundle: own identity, video in `15.9 s`. **Gap:** as native | **Pass** on `0.5.0` released bundle: 5/5 starts, video in `14.7–36.2 s`. **Gap:** `0.5.3` native `NSURLSession` TLS 1.3 setup & Sonoma window fix ([#13](https://github.com/RandyNorthrup/meta-g-link-direct/issues/13)) CI-verified only; not yet re-run on glasses | **Not tested** (`0.5.3` fix awaiting verification in [#13](https://github.com/RandyNorthrup/meta-g-link-direct/issues/13)) |
| **Microphone source (camera off)** | **Pass:** audio in `11.6–13.5 s`, 48 kHz stereo, zero video; 7.5 min & 6.6 min clean, plus one drop at 2 min 8 s recovering in 28 s | **Pass:** audio in `14.7 s`, 2.9 min clean | **Pass:** audio in `15.6 s` (one drop at 79 s, recovered in 16 s) | **Pass** (`0.5.1` fix): 3.5 min clean | **Not tested** |
| **OBS behavior** | **Pass** on OBS `33.0.1` and `32.2.2`: non-blocking start/stop, `1.2 s` quality switching, 2 adapters + explicit missing-adapter error | **Pass** on OBS `33.0.0`: quality, audio, battery request, Wi-Fi return. **Gap:** OBS 32, keep-connected, long run | **Pass** on OBS `33.0.1`: same. **Gap:** same | **Pass** on OBS `33.0.1`: quality in `1.2–1.3 s`, audio, battery file & request, 3 min at `30.0 fps` in / `30.1` shown (1 skipped of 8,547). **Gap:** OBS 32, keep-connected | **Not tested** |
| **Installer** | **Pass:** real install on OBS `33.0.1` | **Pass:** dry-run, install, uninstall | **Pass:** Flatpak permissions granted & revoked | **Pass:** install, TCC reset, prompts. **Gap:** downloaded quarantine flag test | **Not tested** |
| **Setup window** | **Pass:** full WebView2 login & browser fallback | Opens with text & buttons. **Gap:** full in-window login (`--provision` used) | Opens from Flatpak (`640 × 760`). **Gap:** as native | Opens at `640 × 788` centered. **Gap:** full in-window login | **Not tested** |
| **Accessibility** | **Partial:** keyboard & names verified via UI Automation at 100%. **Gap:** high contrast, 150–200% scaling, Narrator by ear | **Not reviewed** | **Not reviewed** | **Not reviewed** | **Not reviewed** |
| **Latest firmware** | Firmware `20.3.6` recorded. **Gap:** verifying whether newer firmware exists requires Meta AI phone app | Same glasses | Same glasses | Same glasses | Same glasses |
| **Full-charge endurance** | **Not run.** Longest video run `3 min 14 s`; longest mic-only `7.5 min` | **Not run.** Longest run `~1.5 min` | **Not run.** Longest run `~1.5 min` | **Not run.** Longest video run `4 min` | **Not run** |

---

## Ray-Ban Meta Gen 3 (Community Verification)

Confirmed by `@1nferious` on **2026-12-22** in [Issue #4](https://github.com/RandyNorthrup/meta-g-link-direct/issues/4) using the released **`v0.5.2`** Windows zip on Windows 11 Business x64 (build 26300), OBS Studio `32.2.2` (x64), MediaTek Bluetooth Adapter, MediaTek Wi-Fi 7 MT7925, and Realtek USB 2.5GbE Ethernet:

| Area | Status on Gen 3 | Notes / Remaining Gaps |
| :--- | :---: | :--- |
| **Windows 11 + OBS 32.2.2 install & `0.5.2` setup** | **Pass** | Ownership transfer completed in OBS after the `0.5.2` TLS 1.3 fix (`0.5.1` had failed with HTTP 403) |
| **Live video & recording (including `1080 × 1920`)** | **Pass** | Video recording and `1080 × 1920` profile confirmed working well |
| **Glasses microphone audio** | **Pass** | Audio from the glasses' microphones confirmed working |
| **Thermals (extended streaming)** | **Observed limit** | Glasses warned about processor warmth after streaming for some time |
| **OBS 33, Linux (native/Flatpak), macOS** | **Not tested** | Community verification covers Windows 11 / OBS 32.2.2 only so far |
| **Remaining checklist items** | **Not yet recorded** | Standalone mic-only source (camera off), `battery.txt` / `obs-websocket`, reconnect after power cycle, 60 s FPS/latency log stats, Gen 3 firmware build, full-charge endurance, Gen 3 return-to-phone trip |

---

## Measured Performance Numbers

| Metric | Measured Result | Source Report |
| :--- | :--- | :--- |
| **Distinct frame rate in OBS (`720 × 1280`)** | `29.6` distinct frames/s (`920` unique pictures in `30.8 s`), up from `12.8 fps` before `0.3.1` pacing | [`FRAME_RATE_VERIFICATION.md`](https://github.com/RandyNorthrup/meta-g-link-direct/blob/main/reports/FRAME_RATE_VERIFICATION.md) |
| **Glass-to-OBS video latency** | `~0.4 s` (`0.36–0.45 s` in 5 measurements, including adaptive playout delay `~188–295 ms`) | [`LATENCY_AND_SYNC_VERIFICATION.md`](https://github.com/RandyNorthrup/meta-g-link-direct/blob/main/reports/LATENCY_AND_SYNC_VERIFICATION.md) |
| **Audio / Video sync** | Within `<= 1` frame in clap test (no OBS Sync Offset needed) | [`LATENCY_AND_SYNC_VERIFICATION.md`](https://github.com/RandyNorthrup/meta-g-link-direct/blob/main/reports/LATENCY_AND_SYNC_VERIFICATION.md) |
| **Startup to first video frame** | `11.8–16.5 s` (Windows), `15.6–17.2 s` (Linux), `14.7–36.2 s` (macOS due to CoreWLAN scan throttling); `~1 s` with *Keep connected* on Windows | [`CROSS_PLATFORM_VERIFICATION.md`](https://github.com/RandyNorthrup/meta-g-link-direct/blob/main/reports/CROSS_PLATFORM_VERIFICATION.md) |
| **Live quality / audio switch** | `1.2–1.6 s` inside the existing session (no Wi-Fi reconnect) | [`AUDIO_AND_OBS33_VERIFICATION.md`](https://github.com/RandyNorthrup/meta-g-link-direct/blob/main/reports/AUDIO_AND_OBS33_VERIFICATION.md) |
| **Battery drain — Video (`720 × 1280`)** | `~3–5%` per minute (`~20–30 minutes` estimated per full charge; no full-charge run yet) | [`CROSS_PLATFORM_VERIFICATION.md`](https://github.com/RandyNorthrup/meta-g-link-direct/blob/main/reports/CROSS_PLATFORM_VERIFICATION.md) |
| **Battery drain — `1080 × 1920` / `360 × 640`** | `14%` in `~3 min` at `1080 × 1920`; `9%` in `~3 min` at `360 × 640` (`24 fps`) | [`ACCESSIBILITY_AND_QUALITY_VERIFICATION.md`](https://github.com/RandyNorthrup/meta-g-link-direct/blob/main/reports/ACCESSIBILITY_AND_QUALITY_VERIFICATION.md) |
| **Battery drain — Microphone only (camera off)** | `~1.5%` per minute on Windows (`> 1 hour` estimated per full charge) | [`CERTIFICATION.md`](https://github.com/RandyNorthrup/meta-g-link-direct/blob/main/reports/CERTIFICATION.md) |
| **Automatic reconnect** | `21.5 s` after lost media session on Windows; connects automatically on power-on | [`LATENCY_AND_SYNC_VERIFICATION.md`](https://github.com/RandyNorthrup/meta-g-link-direct/blob/main/reports/LATENCY_AND_SYNC_VERIFICATION.md) |

---

## Known Limits & Open Gaps (Every Platform)

1. **Full-charge endurance not yet run:** Target is one full glasses battery charge from 100% to low-battery shutdown with zero drops or reconnects, recorded in measured minutes.
2. **Glasses trust signature not verified yet:** The computer proves its ECDSA P-256 owner key to the glasses, but does not yet verify the glasses' 512-byte RSA-4096-sized trust signature back to the computer (the exact signed-bytes check in Meta's native library is not yet known).
3. **Unexplained non-responsive glasses episodes:** Observed twice on Intel macOS (for a few minutes each, clearing on its own). Separately, `0.5.1` changed stream liveness so keepalive pauses no longer kill flowing video; no pause has occurred since to confirm in the field.
4. **Walking out of range and back untested.**
5. **Simultaneous dual Wi-Fi (glasses + online stream):** Tested each adapter carrying the glasses stream with the other idle on Windows, not yet streaming online on the second Wi-Fi adapter at the same time.
6. **OBS UI accessibility limitation:** OBS's properties view does not link labels to dropdown controls, so screen readers announce *Video quality* and *Wi-Fi adapter* using their group name (the control's tooltip description still reads aloud). High-contrast themes and `150–200%` display scaling have been code-reviewed only.
7. **No OS binary code-signing or Apple notarization:** Release archives carry keyless Sigstore `*.sigstore.json` signatures and GitHub SLSA provenance attestations since `0.5.2`, while individual executables remain unsigned/not notarized.
8. **Processor warmth during extended streaming:** A Gen 3 tester in [Issue #4](https://github.com/RandyNorthrup/meta-g-link-direct/issues/4) observed a glasses processor-warmth warning after streaming for some time (especially at higher resolutions such as 1080p); lower quality profiles reduce load.
9. **Limited hardware sample size:** Gen 2 is maintainer-tested on one pair of glasses across Windows 11, Ubuntu 26.04, and Intel macOS; Gen 3 is community-verified on one Windows 11 / OBS 32.2.2 system (`#4`). Apple Silicon Macs and Gen 3 on Linux, macOS, and OBS 33 remain unverified on hardware.
