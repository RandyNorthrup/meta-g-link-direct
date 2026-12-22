# Meta G Link Direct — project brief

| Field | Value |
|---|---|
| Status | Confirmed contract; public beta releases (0.3.0 adds the microphone source, the shared link, keep-connected and the setup window; 0.3.1 shows the full 30 fps in OBS; 0.3.2 fixes old sources' audio tracks and messages split inside their header; 0.4.0 passes the battery to overlays and obs-websocket, and fixes the setup window's size, focus and labels after the accessibility pass; 0.5.0 adds Linux and macOS; 0.5.1 keeps a stream running through a pause in the glasses' keepalive answers; 0.5.2 requires TLS 1.3 for Meta setup to fix proxygen-bolt HTTP 403 on `/pair`, adds redacted provisioning diagnostics and carries upstream Visor setup parity) |
| Product owner | Randy |
| Technical work | Coding agent under Randy's direction |
| Created / last updated | 2026-10-15 / 2026-12-22 |
| Decision authority | Randy for scope, acceptance, releases and support |

This brief owns the product contract. [`PLAN.md`](PLAN.md) owns delivery tasks, evidence and open gates. [`README.md`](README.md) describes what is implemented and verified.

## Product

A native OBS Studio source plugin for Windows, Linux and macOS that shows the camera of Ray-Ban Meta (Gen 2 and Gen 3) glasses live in OBS, directly over local wireless links: no phone, no relay, no screen mirroring and no virtual webcam. Video quality must be good and adjustable. Glasses audio is optional and off by default; users normally record audio from their own OBS audio device, and those who want the glasses' microphones can use them with or without the camera (D18).

Meta is contacted only during the one-time setup that makes the computer the glasses' owner. Streaming afterwards is local: Bluetooth for control, and a Wi-Fi network that the glasses host for the computer (see D15). The setup moves ownership away from the Meta AI phone app; users must be told this before it happens.

## Users and distribution

- Built for Randy first, then published for other users as beta releases on GitHub (`RandyNorthrup/meta-g-link-direct`, D17).
- Each release ships a bundle per platform with `.sha256` checksums, `SHA256SUMS`, keyless Sigstore `cosign` signature bundles (`*.sigstore.json`) and GitHub SLSA build-provenance attestations (since 0.5.2): a zip built by the `package` task for Windows (a double-click installer, the plugin, the setup tool, the license and notices), and `.tar.gz` bundles for Linux and macOS with `install.sh`. Individual executables are not Authenticode-signed or Apple-notarized, so Windows SmartScreen or macOS Gatekeeper may warn on first run.
- The installer never closes or restarts OBS and copies only this plugin's files. Uninstall removes those files; Forget deletes the stored identity.
- Support is best effort through GitHub issues (`SUPPORT.md`); vulnerabilities are reported privately (`SECURITY.md`). There is no SLA, telemetry or automatic update check. Sponsorship and donation links are optional and unlock nothing.

## Targets

| Area | Target | Status (see PLAN.md) |
|---|---|---|
| Video | 720 × 1280 portrait at a nominal 30 fps, plus at least one lower profile | All four profiles proven in OBS: 720 × 1280, 1080 × 1920 and 504 × 896 at 30 fps, 360 × 640 at its 24 fps; switching in 1.4–1.6 s; since 0.3.1 OBS shows 29.6 distinct pictures per second (12.8 before, D24) |
| Endurance | One full glasses battery charge with no drop or reconnect, recorded in measured minutes (D16) | Open on every platform; longest video run so far 4 minutes (macOS) / 3 min 14 s (Windows); longest microphone-only run 7.5 minutes (Windows) |
| Latency | 95th percentile glass-to-OBS ≤ 500 ms | About 0.4 s (0.36–0.45 s in five readings, with a 295 ms presentation delay, D24); no long-run percentile yet |
| Startup | First frame ≤ 15 s after a ready connection | About 12–13 s on Windows from the scene going live, including the Wi-Fi setup; about 15.6 s on Linux; usually 15–23 s on macOS, where the system limits network scans, up to 36 s; about 1 s with keep-connected on (D20, Windows) |
| Reconnect | ≤ 30 s after the glasses become available again | 21.5 s from a lost media session to video; connects by itself after a power-on; walking out of range untested |
| Stability | No growing media queue or memory; no OBS stall | Two-minute OBS run: flat memory, no render frames skipped by the source |
| Audio | Optional glasses audio, off by default | 48 kHz stereo AAC decoded into the OBS mixer, from the camera source or the microphone source with the camera off (D18); in sync with the video within one frame |

No 1080p, latency, battery or uptime claim is made without measurement.

## Supported environment

- Windows 11 x64 and OBS Studio 32 or newer (streamed on Windows 11 Pro build 26200 with OBS 32.2.2, 33.0.0-rc2 and 33.0.1). The plugin goes in the layouts OBS loads (D19).
- Linux x86-64 with BlueZ, NetworkManager and a Secret Service keyring (streamed on Ubuntu 26.04 with native OBS 33.0.0 and Flatpak OBS 33.0.1). The Flatpak build runs on any distribution; the native build needs the OBS and FFmpeg of the system it was built on (D26).
- macOS 13.3 or newer with OBS.app in `/Applications` (streamed on an Intel Mac mini with macOS 15.7.4 and OBS 33.0.1). Apple Silicon: automatic build and test checks only (D27).
- OBS 33 is the newest generation and is tested first; OBS 32 has been tried on Windows only.
- A Bluetooth adapter with both Bluetooth LE and Classic (the glasses pair as a dual-mode device; the session runs over Classic RFCOMM) and a Wi-Fi adapter that can join a 2.4 GHz WPA2 network.
- Ray-Ban Meta Gen 2 glasses (maintainer-tested on Windows, Linux and macOS; Bluetooth reports firmware 20.3.6; whether that is the latest firmware isn't known) and Ray-Ban Meta Gen 3 glasses (community-verified on Windows 11 build 26300 with OBS 32.2.2 and `v0.5.2` in `#4` for setup, video including 1080 × 1920, and glasses microphones; Linux, macOS, OBS 33, firmware and endurance untested on Gen 3). Other models are untested. Firmware downgrades are not a support strategy.
- One glasses connection per OBS instance, shared by every glasses source in it (D18).
- The Windows setup window needs Microsoft Edge WebView2, which Windows 11 includes; without it the window falls back to the browser and a paste box (D21). The Linux window does the same without WebKitGTK; the macOS window uses the system's WebKit.

## Experience and accessibility

- Native OBS source properties in five groups: *Video* (quality list), *Audio* (glasses-audio checkbox, or a note on the microphone source), *Glasses connection*, shared by all glasses sources (Wi-Fi adapter list, keep-connected checkbox, status and battery), *Glasses setup* (Set up glasses) and *Forget the glasses* (Forget, with its confirmation tick under it). A Tools menu entry opens them (D22). English only.
- The battery also goes to a text file in the plugin's OBS settings folder and to obs-websocket clients (D25).
- The setup window (D21) is a plain Win32 window with standard controls, system colours, Windows visual styles and per-monitor DPI scaling. It opens centred and never larger than its monitor's free area, and it keeps its focused control while another window is active.
- Keyboard access, Narrator labels, visible focus, light/dark/high-contrast themes, properties usable from 480 logical pixels wide and at 100–200% display scaling (D08). Verified through UI Automation at 100%: every control takes focus and has a name, and both UIs lay out at their narrowest. OBS names the two lists in the properties after their group, because its properties view links no label to its control (outside the plugin). High contrast and 150–200% scaling are reviewed in the code only.
- Errors are actionable and the OBS log names each connection step.
- No logos or brand assets of Meta, Ray-Ban, Apple or OBS. Product names identify compatibility only and imply no endorsement or affiliation.

## Data, security and privacy

- The owner key and any imported Meta app tokens are sealed for the current user: with Windows DPAPI under `%LOCALAPPDATA%\MetaGLinkDirect`, in the Secret Service on Linux (the OBS Flatpak: the app's own file, encrypted through the desktop's Secret portal), and in the login keychain on macOS. There is no plain-file fallback. Forget deletes them.
- Wi-Fi passwords for the glasses' network are random per session and live only in memory and in a temporary system profile that is removed when the camera stops. On macOS the system keeps one keychain item that a non-administrator can't delete, holding a finished session's password, so the network's name stays the same per computer (D27); elsewhere the name is random per session too.
- The only credentials in the repository are the Meta AI app's two public client tokens (AGENTS.md revision 3). No user tokens, owner keys, passwords, Wi-Fi passphrases, raw captures or raw media may enter the repository, logs or diagnostics.
- No telemetry, update checks or plugin-managed recordings. OBS recording stays under the user's control. Logs carry status lines only.
- The battery file and the obs-websocket vendor request hold only the battery level and charging state, stay on the PC, and are reachable only as far as the user's own obs-websocket settings allow.
- The setup window shows Meta's login in a private WebView2 session (WebKitGTK on Linux, WebKit on macOS) whose browser data is deleted when the window closes. All Meta setup HTTPS calls enforce **TLS 1.3 minimum** with OS certificate verification, strip `Proxy-Status` client-IP parameters (`e_clientaddr`) from diagnostics, and read only the login code from Meta's final redirect.
- Known gap: the PC does not yet verify the glasses' trust signature. The glasses send a 32-byte value with a 512-byte (RSA-4096-sized) signature and their certificate holds an RSA key; the exact check the Meta app performs runs in native code and is not known yet.

## Decision ledger

| ID | Decision | State | Choice | Owner | Date |
|---|---|---|---|---|---|
| D01 | Product shape | Confirmed | Native OBS source plugin with a direct glasses connection | Randy | 2026-10-15 |
| D02 | Glasses generation | Confirmed | Ray-Ban Meta Gen 2 (maintainer-tested); Ray-Ban Meta Gen 3 community-verified on Windows 11 / OBS 32.2.2 (`v0.5.2`, `#4`, 2026-12-22) | Randy | 2026-10-15 |
| D03 | Audience and priorities | Revised | Randy first, other users through public beta releases; good adjustable video; glasses audio optional; endurance per D16 | Randy | 2026-10-19 |
| D04 | Setup and credentials | Confirmed, proven | Meta authentication allowed for the one-time ownership setup; local streaming afterwards | Randy | 2026-10-15 |
| D05 | Supported machine | Revised | Windows 11 x64, OBS 32 and newer, tracking the latest OBS release; latest stable glasses firmware, build to be recorded (extended to Linux and macOS in D26, D27) | Randy | 2026-10-19 |
| D06 | Source reuse and license | Confirmed | Visor-derived AGPL-3.0 source with attribution | Randy | 2026-10-15 |
| D07 | Performance targets | Revised | The targets table above; the 120-minute minimum is replaced by D16 | Randy | 2026-10-19 |
| D08 | UI and accessibility | Confirmed, partly verified | OBS-native English controls, keyboard and Narrator, 480 px width, 100–200% scaling, no custom assets in the UI | Randy | 2026-10-15 |
| D09 | Privacy and identity | Confirmed | DPAPI-sealed local identity (extended to Linux Secret Service / Flatpak portal and macOS Keychain in D26, D27); no telemetry, update checks or media retention; Forget deletes the identity | Randy | 2026-10-15 |
| D10 | Distribution | Revised | Public GitHub releases marked Latest, labelled beta while the version is below 1.0 (GitHub's sidebar shows only a Latest release, never a pre-release): per-platform archives (Windows zip with double-click installer; Linux and macOS `.tar.gz` with `install.sh` per D26/D27), `.sha256` checksums, and keyless Sigstore `*.sigstore.json` + GitHub SLSA provenance attestations (since 0.5.2); individual binaries remain unsigned/not notarized; manual updates; no automatic OBS restart | Randy | 2026-10-19 |
| D11 | Delivery constraints | Revised | Public repository `RandyNorthrup/meta-g-link-direct`; push, tag and release once the `package` gate passes (AGENTS.md revision 5); no SLA, deadline or spending | Randy | 2026-10-19 |
| D12 | Hosted services | N/A | No hosted product service | Randy | 2026-10-15 |
| D13 | Identity source | Closed | Meta-authenticated setup replaced the optional iPhone import research; no iPhone data was accessed | Randy | 2026-10-15 |
| D14 | Adapters | Closed | The PC's original Classic-only controller could not pair the glasses. Proven with a TP-Link USB adapter (Bluetooth LE and Classic) and one USB Wi-Fi adapter | Randy | 2026-10-18 |
| D15 | Wi-Fi link role | Confirmed, proven | No router, hotspot or network changes and no phone. The glasses host a 2.4 GHz / 20 MHz network (`CreateSoftApNetwork`) and the PC joins it as a client. While streaming, the PC's Wi-Fi adapter has no internet | Randy | 2026-10-18 |
| D16 | Endurance target | Confirmed | One full glasses battery charge with no drop or reconnect, recorded in measured minutes. Replaces the 120-minute minimum because streaming appears to drain the battery in roughly 35–40 minutes (unconfirmed) | Randy | 2026-10-19 |
| D17 | Public release | Confirmed | Publish the repository and beta releases for other users (0.1.0, 0.2.0, then 0.3.0) | Randy | 2026-10-19 |
| D18 | Glasses audio | Revised, proven | Off by default. Either a setting on the camera source or a separate microphone source that works with the camera off. The glasses accept one session, so one process-wide link serves every glasses source and the glasses stream what the live sources need; with only microphone sources live the camera is off. Replaces "a setting on the camera source only" (0.2.0) because Randy asked for audio without video and the glasses proved to accept stream changes inside one session | Randy / technical verification | 2026-10-19 |
| D19 | OBS plugin location | Confirmed, proven | Find OBS on any drive and take system folders from Windows, never from a drive letter. Install to `%ProgramData%\obs-studio\plugins\meta-g-link-direct` in both layouts OBS reads there (flat for OBS 33+, `bin\64bit` for OBS 32, which OBS 33 skips), so OBS upgrades need no reinstall; a portable OBS gets its version's layout in its own folder; remove copies elsewhere. OBS 34 stops loading the old `obs-plugins` folder | Randy / technical verification | 2026-10-19 |
| D20 | Keep connected | Confirmed, proven | An opt-in setting, off by default, that connects when OBS loads and keeps the link up with the camera off, so a source starts in about a second. The battery and Wi-Fi-adapter cost is stated beside it | Randy | 2026-10-19 |
| D21 | Setup experience | Confirmed, proven | One setup window (`meta-g-link-setup.exe`, WebView2) that explains the change of owner, hosts Meta's login and finishes by itself, opened by the installer and from OBS; no console copy and paste. Replaces the console flow because Randy found it too complicated | Randy | 2026-10-19 |
| D22 | Settings access | Confirmed, proven | Every glasses source carries the shared connection and setup settings; a Tools menu entry opens them; Forget is a button behind a confirmation tick | Randy | 2026-10-19 |
| D23 | Glasses speakers and controls | Confirmed, proven (speakers) | Audio into the glasses uses OBS's own audio monitoring device (the glasses' *Headphones* Bluetooth device), documented rather than built into the plugin. Glasses-button hotkeys and a wear-sensor privacy action are parked: the touchpad never reaches this PC, only a long press of the capture button appeared on the link, and taking the glasses off sent nothing | Randy | 2026-10-19 |
| D24 | Smooth presentation | Confirmed, proven | Present every frame and block of sound at its capture time plus an adaptive delay (20–500 ms, about 190 ms measured) instead of on arrival, because the glasses' radio delivers 30 fps in bursts that OBS thinned to about 13 fps; the Meta AI app's player paces the same way. A little latency is traded for the full frame rate | Randy / technical verification | 2026-10-20 |
| D26 | Linux | Confirmed, proven | Native OBS and the OBS Flatpak, tested newest first, built against each one's own libobs and FFmpeg. A native binary can't be portable across distributions, so the Flatpak build is the portable one and the installer checks the native one before installing it. The Flatpak keeps its own identity, because libsecret there uses the portal-keyed file | Randy / technical verification | 2026-11-01 |
| D27 | macOS | Confirmed, proven on Intel | OBS declares neither Bluetooth nor Location and a plugin inherits that, so a small helper app with its own permissions holds the Bluetooth connection and joins the network. CoreWLAN cannot join a network it can't name, and macOS names networks only to apps with Location; `networksetup` waits on a password dialog. macOS keeps a keychain item per network, so the name stays fixed per computer to keep it to one item | Randy / technical verification | 2026-11-01 |
| D25 | Battery outside OBS's properties | Confirmed, proven | Both ways Randy chose: a text file (`battery.txt` in the plugin's OBS settings folder) for OBS text sources and tools such as Stream Deck plugins, and an obs-websocket vendor (`meta-g-link-direct`: request `GetBattery`, event `BatteryChanged`). Both show the battery as unknown without a link rather than its last value | Randy | 2026-10-20 |

## Research references

Upstream Visor was ported at commit [`e7077b4051b1e3e605c667aa2a010fbe41f346a0`](https://github.com/macedonga/visor/commit/e7077b4051b1e3e605c667aa2a010fbe41f346a0) (AGPL-3.0); see [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md) for the ported files.

- [Visor README](https://github.com/macedonga/visor/blob/e7077b4051b1e3e605c667aa2a010fbe41f346a0/README.md): Gen 2 testing on firmware `72387580077200100`; Meta login and ownership setup; one glasses session at a time.
- [LiveStream.kt](https://github.com/macedonga/visor/blob/e7077b4051b1e3e605c667aa2a010fbe41f346a0/core/media/src/main/kotlin/com/macedonga/visor/core/media/LiveStream.kt): stream start-up, codec configuration and frame reassembly; its 1080p option is exploratory.
- [Wifi.kt](https://github.com/macedonga/visor/blob/e7077b4051b1e3e605c667aa2a010fbe41f346a0/core/media/src/main/kotlin/com/macedonga/visor/core/media/Wifi.kt): the phone hosts a group and the glasses join it with `JoinAccessPoint`. On this project's hardware every join-an-access-point path stopped video within 8–54 s; the Meta AI app's `com.oculus.atc` classes also define `CreateSoftApNetwork`, which this project uses instead ([report](reports/WIFI_LINK_VERIFICATION.md)).
- [Visor wiki: identity and trust](https://github.com/macedonga/visor/wiki/Identity-and-trust), [Meta login and ownership](https://github.com/macedonga/visor/wiki/Meta-login-and-ownership): connection authentication uses the owner key held by the glasses; no Meta call after setup.
- [OBS source API](https://docs.obsproject.com/reference-sources): asynchronous video sources.
