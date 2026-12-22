<p align="center">
  <img src="../../assets/banner.svg" alt="Meta G Link Direct: Ray-Ban Meta glasses camera, live in OBS over a direct Wi-Fi link" width="100%">
</p>

<p align="center">
  <a href="https://github.com/RandyNorthrup/meta-g-link-direct/releases"><img alt="Release" src="https://img.shields.io/github/v/release/RandyNorthrup/meta-g-link-direct?include_prereleases&label=release&color=22d3ee"></a>
  <a href="https://github.com/RandyNorthrup/meta-g-link-direct/actions/workflows/quality.yml"><img alt="Checks" src="https://img.shields.io/github/actions/workflow/status/RandyNorthrup/meta-g-link-direct/quality.yml?branch=main&label=checks"></a>
  <a href="https://www.bestpractices.dev/projects/18502"><img alt="OpenSSF Best Practices" src="https://www.bestpractices.dev/projects/18502/badge"></a>
  <a href="https://scorecard.dev/viewer/?uri=github.com/RandyNorthrup/meta-g-link-direct"><img alt="OpenSSF Scorecard" src="https://api.scorecard.dev/projects/github.com/RandyNorthrup/meta-g-link-direct/badge"></a>
  <img alt="Platforms" src="https://img.shields.io/badge/platforms-Windows%20%7C%20Linux%20%7C%20macOS-0078D4">
  <img alt="OBS Studio 32 and 33" src="https://img.shields.io/badge/OBS%20Studio-32%20%7C%2033-302E31">
  <a href="https://github.com/RandyNorthrup/meta-g-link-direct/blob/main/LICENSE"><img alt="License: AGPL-3.0" src="https://img.shields.io/badge/license-AGPL--3.0-a78bfa"></a>
</p>

# Meta G Link Direct Wiki

**Meta G Link Direct** is a native **OBS Studio** plugin for **Windows 11**, **Linux**, and **macOS** that streams live first-person video (`720 × 1280` at `30 fps`, plus `1080 × 1920`, `504 × 896`, and `360 × 640`) and optional `48 kHz` stereo microphone audio directly from **Ray-Ban Meta (Gen 2 and Gen 3)** glasses over a short-range 2.4 GHz Wi-Fi network created by the glasses themselves.

There is **no phone bridge**, **no companion mobile app**, **no virtual camera driver**, **no router or hotspot reconfiguration**, and **no hosted relay or telemetry**.

<p align="center">
  <img src="../../assets/glasses-demo.webp" alt="First-person video from the glasses in OBS at 30 fps: hands typing and waving in front of a curved monitor and a laptop" width="320"><br>
  <sub>Real recording in OBS Studio (0.3.1): 30 fps paced presentation, 920 distinct pictures in 30.8 s.</sub>
</p>

> [!WARNING]
> **Beta status & honest scope.** Maintainer-tested with one pair of **Ray-Ban Meta Gen 2** glasses (firmware `20.3.6`) on one Windows 11 PC, one Ubuntu 26.04 laptop (native + Flatpak), and one Intel Mac mini. **Ray-Ban Meta Gen 3** is community-verified on **Windows 11 + OBS 32.2.2** (`v0.5.2`, [Issue #4](https://github.com/RandyNorthrup/meta-g-link-direct/issues/4) — setup, video recording including 1080p, and glasses microphones; Linux, macOS, and OBS 33 are not yet tested on Gen 3). **Apple Silicon Macs** are verified by CI builds/tests only (not tested on glasses). One-time setup transfers glasses ownership to your computer, disconnecting the Meta AI phone app until you return them to your phone.

---

## Quick Navigation

| Section | Guide | What You Will Find |
| :--- | :--- | :--- |
| **Install & Pair** | [Getting Started: Windows](Getting-Started-Windows.md) | Bluetooth LE pairing, `Install.cmd`, OBS 32/33 dual layout, WebView2 setup window & browser fallback |
| **Install & Pair** | [Getting Started: Linux](Getting-Started-Linux.md) | Native Ubuntu 26.04 vs distribution-independent OBS Flatpak, BlueZ, NetworkManager, Secret Service & Flatpak overrides |
| **Install & Pair** | [Getting Started: macOS](Getting-Started-macOS.md) | Intel vs Apple Silicon status, `Meta G Link Helper` (Bluetooth + Location), Login Keychain prompt, quarantine handling |
| **OBS Workflow** | [OBS Sources & Settings](OBS-Sources-and-Settings.md) | Screenshots of every OBS dialog: Camera vs Microphone source, 4 quality profiles, shared connection settings, Studio Mode, Forget |
| **Audio & Overlays** | [Audio, Speakers & Battery Overlays](Audio-Speakers-and-Battery-Overlays.md) | Glasses mics, hearing OBS alerts through glasses speakers, `battery.txt` overlays, and `obs-websocket` vendor API (`GetBattery` / `BatteryChanged`) |
| **Internals** | [How It Works: Architecture & Protocol](How-It-Works-Architecture-and-Protocol.md) | Sequence & module diagrams: AirShield crypto, DataX framing, svc10 SoftAP, shared `MediaDemand`, `PlayoutClock`, and C17 OBS ABI isolation |
| **Tools & Flags** | [CLI & Diagnostics Reference](CLI-and-Diagnostics-Reference.md) | Every `meta-g-link-probe` command, `meta-g-link-setup` exit codes, `MGL_HTTP_DEBUG`, and installer flags |
| **Help** | [Troubleshooting & FAQ](Troubleshooting-and-FAQ.md) | Reading `[meta-g-link-direct]` logs, `0.5.2` setup errors, Wi-Fi/internet coexistence, crash recovery, uninstall & forget |
| **Verification** | [Certification Matrix & Known Limits](Certification-Matrix-and-Known-Limits.md) | Honest per-platform, per-gate evidence table, measured battery/latency numbers, and every open gap |
| **Trust** | [Security, Privacy & OpenSSF](Security-Privacy-and-OpenSSF.md) | Threat model, TLS 1.3 & AirShield crypto inventory, Sigstore/SLSA release verification, OpenSSF Silver `#18502` & Scorecard `7.3/10` |
| **Developers** | [Building, Testing & Contributing](Building-Testing-and-Contributing.md) | Building on Windows/Linux/Flatpak/macOS, `quality` & `package` gates, ASan/UBSan/libFuzzer, 28 red drills, DCO 1.1 & starter issues |

---

## Platform & Hardware Support Summary

| Platform | OBS Tested | Glasses Video & Audio | Setup Window | Notes |
| :--- | :--- | :--- | :--- | :--- |
| **Windows 11 x64** | OBS 32.2.2, 33.0.0-rc2, **33.0.1** | Verified (Gen 2) | Verified (WebView2 + fallback) | `0.5.2` TLS 1.3 ownership change & `--link` verified on Gen 2 |
| **Linux (Ubuntu 26.04 native)** | **OBS 33.0.0** | Verified (Gen 2, 0.5.0 bundle) | Opens (GTK + WebKitGTK); `--provision` verified | Native release binary requires Ubuntu 26.04 OBS & FFmpeg |
| **Linux (OBS Flatpak)** | **OBS 33.0.1** | Verified (Gen 2, 0.5.0 bundle) | Opens (GTK browser fallback); `--provision` verified | Portable across Linux distributions; keeps its own Secret portal identity |
| **macOS (Intel x86-64)** | **OBS 33.0.1** (macOS 15.7.4) | Verified (Gen 2, 0.5.0 bundle) | Opens (WKWebView); `--provision` verified | Uses `Meta G Link Helper` (Bluetooth + Location) |
| **macOS (Apple Silicon arm64)** | OBS 33.0.1 (CI build only) | **Not tested on glasses** | **Not tested on glasses** | Automated CI build & 6/6 unit test suites pass |
| **Ray-Ban Meta Gen 3** | **OBS 32.2.2** (Windows 11) | **Community-verified (Windows, `v0.5.2`, [#4](https://github.com/RandyNorthrup/meta-g-link-direct/issues/4))** | **Verified** (in OBS) | Setup, video incl. 1080p, and glasses mic confirmed; processor warmth warning noted during extended streaming; Linux, macOS & OBS 33 untested |

For every individual gate and open gap, see [Certification Matrix & Known Limits](Certification-Matrix-and-Known-Limits.md).

---

## Core Design Rules

- **Direct local streaming:** Meta servers are contacted **only** during the explicit one-time ownership setup over TLS 1.3. Normal OBS streaming makes zero internet calls.
- **No silent fallbacks or fake success:** Missing Wi-Fi adapters, locked keyrings, refused owner keys, and malformed protocol frames fail explicitly and log actionable messages.
- **Zero interference with OBS or networking:** Installers never close or restart an active OBS session and never rewrite home router or hotspot settings.
- **Privacy by default:** Owner keys are sealed with Windows DPAPI, Linux Secret Service / Flatpak Secret portal, or macOS Login Keychain. No telemetry, automatic update checks, or plugin-managed recordings.
