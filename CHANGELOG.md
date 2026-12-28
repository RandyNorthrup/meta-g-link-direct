# Changelog

All notable changes are recorded here. The project follows [semantic versioning](https://semver.org/); versions below 1.0 are beta releases.

## [0.5.3] - 2026-12-28 (beta)

### Fixed

- **macOS Meta setup failed with `network error contacting Meta` on `0.5.2`** ([#13](https://github.com/RandyNorthrup/meta-g-link-direct/issues/13)). Apple's system `libcurl` links an older LibreSSL that rejects explicit TLS 1.3 (`CURLOPT_SSLVERSION = CURL_SSLVERSION_TLSv1_3`) with `CURLE_NOT_BUILT_IN` (`curl` error 4). macOS now uses Apple's native `NSURLSession` (`src/macos/http_nsurlsession.mm`, ephemeral session with `tls_protocol_version_TLSv13`) instead of system `libcurl`, keeping `libcurl` for Linux only (and checking `CURLOPT_SSLVERSION` return status there).
- **macOS setup window (`Meta G Link Setup.app`) did not register mouse clicks on macOS Sonoma** ([#13](https://github.com/RandyNorthrup/meta-g-link-direct/issues/13)). Rebuilt the AppKit layout in `src/setup/main_macos.mm` without the nested spacer `NSStackView`, pinned the header stack top-aligned with required vertical hugging and clipped `_loginArea` on macOS 14+, pinned `WKWebView` with Auto Layout constraints, enabled consistent layer-backing, installed a standard App/Edit menu bar (`Cmd+Q/X/C/V/A`), and updated window activation to macOS 14+ `[NSApp activate]`.

### Added

- **Full GitHub Wiki and documentation audit**: published the multi-page [GitHub Wiki](https://github.com/RandyNorthrup/meta-g-link-direct/wiki) (mirrored in `docs/wiki/`) with step-by-step platform setup guides, OBS source & overlay walkthroughs with screenshots, architecture/protocol diagrams, CLI diagnostics reference, troubleshooting, certification matrix, and security/OpenSSF documentation; audited and synchronized `README.md`, `PROJECT_BRIEF.md`, `PLAN.md`, `docs/DEVELOPMENT.md`, `reports/CERTIFICATION.md`, `PRIVACY.md`, `GOVERNANCE.md`, `CONTRIBUTING.md`, `SUPPORT.md`, `docs/security/assurance-case.md`, `packaging/README*.txt`, `.github/ISSUE_TEMPLATE/`, `assets/banner.svg`, and `dependencies.lock.json`.
- **CI/CD security, fuzzing, and coverage workflows on `main`**:
  - Explicit pinned **CodeQL** workflow (`.github/workflows/codeql.yml`) scanning `actions` and `c-cpp` with `security-extended` queries.
  - **OpenSSF Scorecard** workflow (`.github/workflows/scorecard.yml`) publishing supply-chain posture to GitHub Code Scanning and `scorecard.dev`.
  - **Continuous libFuzzer + ASan + UBSan** workflow (`.github/workflows/fuzz.yml`) exercising 4 harnesses in `tests/fuzz/` across SDU framing, DataX, `BufferedTransport`, protobuf, stream control, HEVC, JSON, encoding, Bluetooth addresses, `PlayoutClock`, and `battery::Publisher`.
  - **LLVM line and branch coverage** workflow (`.github/workflows/coverage.yml`) measuring `src/protocol` and `include/mgl` with `llvm-cov --show-branch-summary` (enforced at `>= 90%` line and `>= 80%` branch; currently `98.89%` line / `90.74%` branch).
  - **Keyless Sigstore release signing and SLSA provenance** workflow (`.github/workflows/release-sign.yml`) attaching `*.sigstore.json` bundles, `SHA256SUMS`, and GitHub build-provenance attestations to releases.
  - **Bit-for-bit reproducible Linux build** workflow (`.github/workflows/reproducible.yml`) verifying identical SHA-256 outputs (`meta-g-link-direct.so`, `meta-g-link-probe`, `meta-g-link-setup`, and `.tar.gz`) across independent source/build directory depths and timestamps using `-ffile-prefix-map`, `-Wl,--build-id=none`, `SOURCE_DATE_EPOCH`, sorted `tar`, and `gzip -n`.
  - Expanded `.github/workflows/quality.yml` with pinned `actionlint`, `zizmor --pedantic`, `osv-scanner`, SPDX header enforcement, and `clang-format --dry-run --Werror`.
- **Governance, security, and OpenSSF Best Practices documentation**: `CODE_OF_CONDUCT.md`, `GOVERNANCE.md`, `MAINTAINERS.md`, `PRIVACY.md`, `.github/CODEOWNERS`, `docs/security/assurance-case.md`, `docs/security/openssf-best-practices.md`, expanded `SECURITY.md` (with 48h/7d/30–90d SLAs) and `CONTRIBUTING.md` (with DCO 1.1 and PR review checklist), and per-file `SPDX-FileCopyrightText` and `SPDX-License-Identifier` headers across all owned source, script, and workflow files.

### Changed

- **Compiler and linker hardening**: added `/GS`, `/guard:cf`, `/DYNAMICBASE`, `/NXCOMPAT`, and `/HIGHENTROPYVA` on Windows non-ASan targets, and `-fstack-protector-strong` plus Linux ELF `-z relro -z now -z noexecstack` on POSIX targets.
- Tightened top-level `permissions: {}` with minimal documented per-job permissions across every GitHub Actions workflow.
- **Transport-error diagnostics in Meta setup:** `readTokenExchange`, `arLogin`, and `MGL_HTTP_DEBUG` now surface sanitized `transport_error` details when `status == 0` instead of collapsing all transport failures into a generic *network error contacting Meta* message.
- Updated development tooling (`jscpd` `5.4.1` → `5.4.4`, `actions/setup-node` `7.1.0` → `7.2.0`).

### Verified

- **Ray-Ban Meta Gen 3 on Windows 11 (`v0.5.2`, OBS Studio 32.2.2):** community-verified by `@1nferious` in [#4](https://github.com/RandyNorthrup/meta-g-link-direct/issues/4) (Windows 11 Business x64 build 26300, MediaTek Bluetooth + Wi-Fi 7 MT7925) — one-time ownership setup completed in OBS, video recording including `1080 × 1920` worked well, and glasses microphone audio worked; a processor-warmth warning from the glasses was noted during extended streaming. Linux, macOS, and OBS 33 remain untested on Gen 3.
- **Return to Meta AI phone app (Ray-Ban Meta Gen 2):** confirmed straightforward recovery back to the phone after PC ownership — fold both arms closed, hold the top capture button until the interior LED blinks blue (pairing mode), and re-add the glasses in the Meta AI app (takes a couple of minutes).

## [0.5.2] - 2026-12-21 (beta)

### Fixed

- **Meta ownership transfer (`POST https://graph.facebook-hardware.com/pair`) failed with an empty HTTP 403 (`text/plain`, `Server: proxygen-bolt`)** ([#4](https://github.com/RandyNorthrup/meta-g-link-direct/issues/4)). Meta's edge started rejecting WinHTTP's default TLS 1.2 / mixed ClientHello on `/pair`, even while `/pair_request` and the `meta.com` login calls still succeeded. Both the Windows (`WinHTTP`) and POSIX (`libcurl`) HTTP clients now require TLS 1.3 for Meta setup calls. Reproduced on Windows 11 with Ray-Ban Meta Gen 2 before the fix (`HTTP 403`, empty `text/plain`, `proxygen-bolt`) and verified after (`HTTP 200`, `final_ownership_receipt`, `SETUP_EXIT=0`, authenticated `--link` ready).
- **The Windows build script now asks `vswhere` for a Visual Studio installation that includes AddressSanitizer (`Microsoft.VisualStudio.Component.VC.ASAN`)**, so installing newer Build Tools without ASan does not break `test:asan`.

### Changed

- **Ownership-change failures now name the exact step and safe response metadata** ([#4](https://github.com/RandyNorthrup/meta-g-link-direct/issues/4)). Failures from Meta's hardware service now state whether they stopped at `pair_request` or `pair`, the HTTP status, body length, media type, `Server` header, leading `Proxy-Status` token (parameters such as `e_clientaddr` stripped), Meta's error code and subcode when JSON is returned, and the byte sizes of what the glasses sent (no keys, tokens, serials or raw bodies). A new red drill (`hardware-reply-redaction`, 28 in total) guards the `Proxy-Status` redaction.
- **Ownership-change parity with upstream Visor**: forwards `IdentityResponse` field 5 (`secondary_cert`) when present, reports an empty device certificate with its field 3 registration package size before calling Meta, explains svc36 `0x1042` as glasses owned by another Meta account, and waits up to 90 s on `StartChangeOwner` for glasses that still require a button press.
- **Setup explains Meta's HTTP 500 at login** ([#7](https://github.com/RandyNorthrup/meta-g-link-direct/issues/7)). When Meta refuses the login code, it answers HTTP 500 with no reason, and setup said *Meta returned a non-JSON body (HTTP 500)*. It now says Meta refused the login before the glasses were contacted, and what to try. Meta gives this answer to a code sent twice, to a code sent 10 minutes after the login and to a made-up one; a real code still worked 2 minutes after the login.
- **The paste-the-address screen asks for the address within a minute or two**, because Meta refuses a login code that has waited too long. This screen appears only when the login cannot be shown inside the setup window.

## [0.5.1] - 2026-11-01 (beta)

### Fixed

- **A pause in the glasses' keepalive answers no longer ends a stream that may still be running.** A streaming session now ends only when its media stops, after the same 8 seconds, and logs each pause. Sessions had been ending with *The glasses stopped answering over Wi-Fi* on Windows, Linux and macOS, recovering by themselves in under 30 seconds. Whether this cures all of them isn't known yet: runs since the change had no pause to test it.
- **macOS: the helper looks for the glasses' network again after a refused join**, instead of retrying a scan result that could no longer work.
- The log now says when the plugin is reading the stored identity, so a source held up by a keychain question is explained.

### Verified

- **The microphone source with the camera off** on Windows, native Linux, the Linux Flatpak and an Intel Mac: 48 kHz stereo, audio in 12–16 s, no video received.
- **The 0.5.0 release files** on the glasses: Windows, native Linux, the Flatpak and an Intel Mac each streamed video with quality changes and audio.

### Measured

- **Battery with only the microphones**: about 1.5% a minute on Windows, about a third of video, so more than an hour from a full charge. This closes a question open since 0.3.0. Battery with video widens to 3–5% a minute.

### Corrected

- 0.5.0's notes said OBS reads the macOS keychain with no prompt. After each setup macOS asks once for OBS.
- 0.5.0's report blamed a low battery for the failed Mac runs. The same failure came back at about 45%, so the cause is unknown.
- A macOS run reported as clean in 0.5.0's report held two reconnects, found later in its log.

## [0.5.0] - 2026-11-01 (beta)

Linux and macOS join Windows. What has and hasn't been checked on each platform is in [`reports/CERTIFICATION.md`](reports/CERTIFICATION.md); how, in [`reports/CROSS_PLATFORM_VERIFICATION.md`](reports/CROSS_PLATFORM_VERIFICATION.md).

### Added

- **Linux**: native OBS and the OBS Flatpak. Bluetooth through BlueZ, a temporary NetworkManager connection for the glasses' network, the identity in the Secret Service, Meta setup over libcurl and a GTK setup window with the login inside it where WebKitGTK is present. Streamed in native OBS 33.0.0 and Flatpak OBS 33.0.1 on Ubuntu 26.04: video in about 15.6 s, 30 fps, quality changes in about 1.2 s, glasses audio, battery. The release's Flatpak build runs on any distribution; its native build needs Ubuntu 26.04's OBS and FFmpeg, and the installer checks that before installing.
- **macOS**: `Meta G Link Helper`, a small app that holds what OBS can't: Bluetooth and Location, each behind its own macOS question. Streamed in OBS 33.0.1 on an Intel Mac mini with macOS 15: usually 15–23 s to video, 29.9 fps, glasses audio, battery. The identity is in the login keychain. Apple Silicon has automatic build and test checks only; no glasses have been tried on one.
- `install.sh` for Linux and macOS, with `--setup`, `--uninstall` and `--dry-run`, and `.tar.gz` bundles with SHA-256 files.
- A CI workflow (`platforms.yml`) that builds, tests and packs on Ubuntu 26.04, in the newest OBS Flatpak, and on Apple Silicon and Intel Macs.
- Tests for the transport buffer (`buffered-transport`), the crypto providers against published vectors (`crypto-provider`) and the login-address check (`setup-login`), with two new red drills (`buffered-partial-read`, `login-state`; 27 in total).

### Changed

- The portable session, setup and media code moved from `src/windows` to `src/core`; each platform supplies its transport, identity store, Wi-Fi, HTTP and crypto. Windows was checked again on the glasses after the move: video in 11.8 s.
- Messages say "this computer" instead of "this PC".
- The media connection's log now gives the reason for each failed attempt, and a keyring or keychain refusal is logged as such instead of as a missing identity.
- LLVM 23.1.3 for formatting and analysis.
- The setup windows now share the check of the login's final address and the worker that runs the change of owner, instead of a copy each.

### Verified

- **Two Wi-Fi adapters on Windows with OBS 33.0.1**: each adapter carried the stream with the other left alone, and a chosen adapter that is missing gives an explicit error with no fallback to the other.
- The final OBS 33 releases: 33.0.1 on Windows, macOS and the Flatpak, 33.0.0 on native Linux.

### Measured

- **Battery**: about 3–5% a minute at 720 × 1280 (62% to 45% in 3 min 33 s; 33% to 25% in about 2 minutes; 88% to 77% in 3 min 23 s), so about 20–30 minutes from a full charge. This replaces the earlier unconfirmed 35–40 minutes. No full-charge run has been made.
- The glasses' Bluetooth information reports firmware 20.3.6.

## [0.4.0] - 2026-10-20 (beta)

### Added

- **The glasses' battery for overlays and stream controllers.** While the glasses are connected, the plugin keeps `battery.txt` in its OBS settings folder (`plugin_config\meta-g-link-direct`) up to date with `87%`, `87% charging`, or nothing while the battery is unknown. It replaces the file in one step, so readers never see half a value. An OBS **Text (GDI+)** source with *Read from file* shows it on screen, and any tool that shows a text file can use it too. Verified in OBS 33.0.0-rc2: a text source showed "66%" while the glasses streamed, and the file was empty again after the scene left.
- **obs-websocket vendor `meta-g-link-direct`**: the request `GetBattery` returns `{"available": true, "percent": 87, "charging": false}` or `{"available": false}`, and the event `BatteryChanged` carries the same data on every change. Verified with obs-websocket 5.7.6: `{"available": false}` while idle, four `BatteryChanged` events from 68% down to 65% while streaming, then `{"available": false}` when the scene left. The API header comes from the pinned OBS 32.2.2 sources.
- A new red drill (`battery-change`, 25 in total) proves that the tests fail if a battery reading is published again without a change.

### Changed

- **Forget the glasses** is now a group of its own under *Glasses setup*, and its confirmation tick sits under the **Forget these glasses** button. Randy asked for both. Each group shows its own result line.
- README: a new properties screenshot without the preview, and a section on showing the battery.

### Fixed

- **The setup window could open taller than a laptop screen.** It opened 640 × 760 logical pixels at the cascade position, so at 150% scaling on a 1080p screen (1,140 physical pixels tall) its Continue and Cancel buttons fell below the bottom edge. It now opens centred on its monitor, and its opening and minimum sizes are cut down to the monitor's free area.
- **The setup window lost its keyboard focus when you switched away and back.** It came back with the focus on the window itself, so nothing showed focus and Tab started over. It now returns to the control that had the focus (checked through UI Automation: 0.3.2 came back on the window, 0.4.0 on the address box).
- **The browser fallback's address box was named after the whole instructions paragraph** for screen readers, and Tab reached it before the browser button above it. The box now has its own label, *Address after the login:*, which screen readers use as its name; Tab follows the screen from top to bottom, and the screen opens with the focus on its first step, **Open the login in your browser**.
- **A checkbox label was cut off at 480 pixels wide.** In OBS's properties at the narrowest width the brief requires, *Keep the glasses connected while OBS is open* showed as "…while OBS is ope". It is now **Keep connected while OBS is open** and fits beside its help icon.

### Verified

- **The setup window without WebView2.** With WebView2 pointed at a folder that doesn't exist, Continue leads to the browser screen: **Open the login in your browser**, the address box, Continue and Cancel. Cancel exits with code 8 and leaves no browser folder behind. Nothing was uninstalled.
- **Keyboard and screen-reader pass** on the properties and the setup window, through Windows UI Automation: every control takes keyboard focus and has a name; tooltips reach screen readers as descriptions; the setup window works with Tab, Shift+Tab, Enter and Esc; both lay out without overlap at their narrowest (the properties at 480 pixels, the setup window at its 480 × 520 minimum). OBS names the *Video quality* and *Wi-Fi adapter* lists after their group, because its properties view never links a label to its control; that is outside the plugin. High contrast and 150–200% scaling were reviewed in the code (system colours, standard controls, per-monitor DPI) but not tried on a display.
- **All four quality profiles in OBS.** 1080 × 1920 streamed for 3 min 14 s at 30.0 fps from the glasses and 29.9–30.1 fps shown (presentation delay 198–295 ms, 1–3 late frames a minute, none undecodable or skipped). 360 × 640 streamed for 3 minutes at 24.0 fps, the rate that profile asks the glasses for, and took effect 1.6 s after the change. An earlier one-minute run of each gave the same rates.
- **Battery drain by profile, from the glasses' own reports:** 92% to 78% in about 3 minutes at 1080 × 1920, then 78% to 69% in about 3 minutes at 360 × 640. The glasses report their battery every 10–20 seconds while connected.

See [the accessibility and quality report](reports/ACCESSIBILITY_AND_QUALITY_VERIFICATION.md).

## [0.3.2] - 2026-10-20 (beta)

### Fixed

- **Glasses audio was never recorded or streamed from camera sources created with 0.1.0.** The camera source had no audio in 0.1.0, so OBS saved it with every audio track switched off and restores that on each load: glasses audio moved the mixer meter but reached no recording or stream. When OBS loads such a source, the plugin now turns on OBS's default tracks once and logs it; later track choices are kept. Verified in OBS 33.0.0-rc2 on a source from 0.1.0.
- **A frame boundary inside a message header garbled the stream.** The glasses pack messages into encrypted frames without regard to message boundaries. When a frame ended inside a message's header, the decoder lost its place until it happened to realign: the log filled with messages of nonsense types and the video nearly froze (4.5 pictures per second for several seconds in one recording). The decoder now carries the start of a header into the next frame. A new test splits a message stream at every byte position (194 of 637 positions failed before the fix), and a new red drill (24 in total) guards it. The decoder followed Visor's splitter at the revision this project ported; Visor's current splitter treats the frames as one stream in the same way.

### Measured

- **Glass-to-OBS latency: about 0.4 s** (0.36–0.45 s in five readings of an on-screen timer the glasses filmed), within the 0.5 s target. About 0.3 s of it is the playout delay of that run.
- **Audio/video sync: within one frame** (about ±33 ms) in a clap test, so no Sync Offset is needed.
- **Reconnecting:** after the glasses are powered on, the plugin connects them itself, without pressing Connect in Windows, and Windows' audio devices for the glasses come up with it. After a lost media session, video returned 21.5 s later.

See [the latency and sync report](reports/LATENCY_AND_SYNC_VERIFICATION.md).

## [0.3.1] - 2026-10-20 (beta)

### Fixed

- **OBS showed the glasses' video at about 13 fps instead of 30**, at every quality setting. The glasses encode a true 30 fps, but their radio delivers the frames in bursts: four or five at once, then 110–160 ms of nothing, whatever the bitrate and whatever Wi-Fi setting was tried on the PC or the glasses. The plugin handed each frame to OBS as it arrived, in OBS's unbuffered mode, which keeps only the newest frame per rendered frame and dropped most of every burst. The plugin now presents each frame at its own capture cadence after a short delay that covers the bursts, as the Meta AI app's own player does. That delay adapts to the link, between 20 and 500 ms, and was 188 ms in the test. Audio uses the same clock, so the two stay in step. Measured in OBS 33.0.0-rc2: 12.8 distinct glasses pictures per second in a recording before, 29.6 after. See [the frame-rate report](reports/FRAME_RATE_VERIFICATION.md).
- Video and audio units the decoders reject are now counted and logged; they were silently dropped before.

### Added

- Once a minute while video flows, the OBS log reports the frame rate received from the glasses and shown, the presentation delay, late frames, and undecodable or skipped frames, for example "Video over the last 60 s: 30.0 fps from the glasses, 30.0 fps shown, presentation delay 188 ms, 2 late, 0 undecodable, 0 skipped."

- README: a new 30 fps clip recorded in OBS with 0.3.1 (920 distinct pictures in 30.8 s), and the full 30-second clip as an MP4, both with the audio removed.
- README: **Hear OBS in your glasses**. OBS's audio monitor can use the glasses' speakers (the *Headphones* Bluetooth device) while their camera streams. Verified in OBS 33.0.0-rc2 with 0.3.0: a *Monitor Only* source played steadily in the glasses, not from the PC speakers, while OBS held 30 fps with 0 of 2,689 frames skipped; a plain player's tone stayed continuous and the stream check got its full 30 fps. Media apps playing through the glasses are paused by the glasses while their camera streams. No plugin change.

### Changed

- CI: `actions/checkout` 7.0.1 and `actions/setup-node` 7.1.0 (Dependabot #1 and #2), still pinned by commit SHA; both SHAs match the official release tags. The `workflow-security` red drill now unpins whichever commit `actions/checkout` is pinned to, instead of one hard-coded SHA, so a pin bump no longer leaves it without a target (it refused to run after #1, as designed).
- A new red drill (`playout-cadence`, 23 in total) proves that the tests fail if frames are presented on arrival again.

### Known issues

- The presentation delay adds about 0.2 s of latency; glass-to-OBS latency and audio/video sync have not been measured.

## [0.3.0] - 2026-10-19 (beta)

### Added

- **Microphone source "Ray-Ban Meta Glasses Microphone (Direct)"**: the glasses' microphones (48 kHz stereo) as an OBS audio source of their own, usable without the camera. While only microphone sources are live, the glasses stream audio alone and the camera and its light stay off (seen on the glasses). Verified in OBS 33.0.0-rc2: with the glasses connected and the camera off, audio flowed 0.5 s after the scene switch (mixer peak −26.7 dBFS); switching from a camera scene to a microphone-only scene, the stream changed to audio alone in 1.5 s (peak −12.9 dBFS), with no video requested.
- **Keep the glasses connected while OBS is open** (off by default): the glasses connect when OBS loads and stay connected with the camera off, so a glasses source going live starts in about a second instead of about 13 (measured in OBS 33.0.0-rc2: video 0.9 s and microphone audio 0.5 s after the scene switch). It uses the glasses' battery and keeps the chosen Wi-Fi adapter on the glasses' network, with no internet, until OBS closes.
- **Setup window** `meta-g-link-setup.exe`: explains the change of owner, shows Meta's login inside the window (Microsoft Edge WebView2, private mode, its browser data deleted afterwards), notices the end of the login by itself and makes this PC the owner. Nothing is copied or pasted. Without WebView2 it opens the login in the browser and offers a box for the final address. The installer and the new **Set up glasses…** button in OBS open it.
- **Glasses settings in OBS**: every glasses source's properties group the settings into *Video*, *Audio*, *Glasses connection* (shared by all glasses sources: Wi-Fi adapter, keep connected, status) and *Glasses setup* (Set up glasses…, and Forget these glasses behind a confirmation tick). Shared settings are saved in the plugin's own configuration and copied to every glasses source. **Tools → Ray-Ban Meta Glasses (Direct)** opens them, adding a camera source to the current scene first if there is none.
- **Battery level**: the status shows the glasses' battery percentage and whether they are charging, from the glasses' device-status reports, and the OBS log records each change (for example "Glasses battery: 57%, not charging (3.73 V, 30.2 C)").

### Changed

- **One connection for all glasses sources.** The plugin keeps one link to the glasses for the whole OBS process and asks it for what the live sources need. Several glasses sources can be live at once; they show the same video, and the camera source that went live first sets the quality. Quality and audio changes now apply inside the running session (stream stop, new configuration, start) instead of at the next start; changing the Wi-Fi adapter reconnects. Measured in OBS 33.0.0-rc2: 720 × 1280 → 504 × 896 in 1.4 s, audio on in 1.0 s, back to 720 × 1280 in 1.4 s, with no reconnect. 504 × 896 is now verified in OBS too.
- The camera starts sooner. The media connection now opens as soon as this PC has its address on the glasses' network, instead of after a fixed 1.5 s pause, and retries on a short, growing delay. The Wi-Fi join is checked every 100 ms instead of every 500 ms. Measured with the stream check: the media connection took 1.0 s after the join, down from 2.7 s. In OBS the first frame now comes about 13 s after the scene goes live.
- The OBS log shows how long each connection step took, for example "Joined the glasses' Wi-Fi network after 8.7 s (associated in 3273 ms, address in 737 ms)". A start from the connected, camera-off state reports its own time.
- The installer opens the setup window instead of asking for the login address in its console, and no longer asks for a typed confirmation: the window's first page explains the change and offers Continue or Cancel. `meta-g-link-probe.exe --provision` and the window share one implementation of the ownership change.
- `quality` reruns only the red drills whose inputs (the file the drill mutates, the task runner and the gate's configuration) changed since their recorded pass, and lists the others as unchanged; `package` and `test:red` still run all of them. `reports/red-drills.json` records each drill's inputs and their SHA-256. A new drill (22 in total) proves that a changed input forces a rerun.
- UTF-8 and UTF-16 conversion for Windows calls lives in one place (`win_text`) instead of five copies.
- The README shows a short clip from the glasses and screenshots of the setup window and the OBS properties.

### Fixed

- The Wi-Fi join could count an address the adapter still held from its previous network as the glasses' address. The media connection then aimed at the wrong network and waited about 21 s for each attempt. The join now waits for a DHCP address on the glasses' subnet, and each TCP connection attempt gives up after 3 s.

### Known issues

- Battery use with only the microphone source live has not been measured.
- The PC still does not verify the glasses' trust signature. The glasses sign with RSA-4096, and the exact verification the Meta app performs is not known yet.
- Audio and video sync has not been measured; OBS's *Sync Offset* can adjust it.
- OBS 33 is verified with release candidate 33.0.0-rc2; the final 33.0 release has not been tested yet.

## [0.2.0] - 2026-10-19 (beta)

### Added

- **Optional glasses audio**: a *Glasses microphone audio* setting (off by default) sends the glasses' microphones to OBS as the source's audio, 48 kHz stereo. The source now appears in the OBS audio mixer, silent while the setting is off. The glasses send raw AAC-LC with no AudioSpecificConfig, so the decoder is configured from the requested format; a configuration the glasses do send replaces it. If the glasses refuse audio, the camera continues with video only. Verified in OBS 32.2.2: decoded at 48 kHz stereo, peak −15 dBFS on OBS's mixer meter, 0 render frames skipped in 2,973.
- **OBS 33 support**: OBS 33 loads third-party plugins from a new folder layout and OBS 34 stops loading the old `obs-plugins` folder. Verified with OBS 33.0.0-rc2 installed on the development PC: the plugin loaded from the new layout, the Wi-Fi adapter list worked, and video and audio streamed (30 fps, mixer peak −29.7 dBFS, no render frames skipped while streaming). Its FFmpeg (`avcodec-62`, `avutil-60`) matches this build.
- The installer finds OBS on any drive: besides the OBS installer's registry entry, Program Files and the per-user Programs folder, it now checks a running OBS (for one extracted anywhere) and every Steam library folder, and says which one it uses when it finds several. Verified with a portable OBS 33 on a mapped drive letter: found while running, installed into, and loaded the plugin.
- `CONTRIBUTING.md`, `SECURITY.md` (private vulnerability reporting is now on) and `SUPPORT.md`; README sections for help, contributing and support; sponsor and donate links.
- Download and star badges in the README.

### Changed

- The installer takes ProgramData, Program Files and the user's local application data folder from Windows rather than from environment variables, so it follows the folders Windows and OBS actually use on any drive.
- The installer puts the plugin in `%ProgramData%\obs-studio\plugins\meta-g-link-direct`, the location OBS recommends, in both layouts OBS reads there: the flat layout that OBS 33 and later load, and `bin\64bit` for OBS 32, which OBS 33 skips. Upgrading OBS needs no reinstall, and OBS 32 and 33 can share a PC. A portable OBS gets the layout of its version inside its own folder. The installer removes copies an earlier install left elsewhere, including 0.1.0's copy in the old `obs-plugins` folder. It accepts OBS 32 and newer and notes when a version is newer than the ones this build was checked with. Uninstall also removes the ProgramData copy when OBS itself is gone.
- `MediaSession` takes one `MediaOptions` value (video profile, audio, Wi-Fi adapter). Video and audio share one parser for the glasses' timed access units, and both decoders share FFmpeg handle wrappers.
- The README no longer uses emoji.
- Releases are published as regular GitHub releases marked Latest, labelled beta, so the repository page lists them; 0.1.0 was relabelled the same way.

### Known issues

- Audio and video sync has not been measured; OBS's *Sync Offset* can adjust it.
- OBS 33 is verified with release candidate 33.0.0-rc2; the final 33.0 release has not been tested yet.

## [0.1.0] - 2026-10-19 (beta)

First public build. Tested on one Windows 11 PC (OBS 32.2.2) with one pair of Ray-Ban Meta Gen 2 glasses.

### Added

- **OBS source "Ray-Ban Meta Glasses (Direct)"**: live 720 × 1280 HEVC video at 30 fps, decoded with the FFmpeg libraries that ship with OBS. It starts when its scene goes live and stops when the scene leaves the program output. The properties offer a quality list, a Wi-Fi adapter choice (Automatic, or a named adapter; an unplugged choice fails with a log line instead of switching adapters) and a status line. Verified in OBS 32.2.2: two minutes at 30 fps; across start, stream and stop OBS skipped 1 render frame in 9,794, and that skip happened before the scene went live.
- **Direct link with no phone and no network changes**: an encrypted Bluetooth session (AirShield) authenticates with the owner key; the glasses then host their own 2.4 GHz / 20 MHz Wi-Fi network (svc10 `CreateSoftApNetwork`), the PC joins it with a temporary Windows Wi-Fi profile, and video arrives over a second encrypted session on TCP. Verified on hardware: about 179 s of video with no stall in a test harness and about 104 s in the shipped media session, back-to-back stop/start cycles, and a 4.1 s network join.
- **One-time Meta setup** that makes the PC the glasses' owner (Meta login, ownership exchange). The owner key is sealed with Windows DPAPI. The Meta AI app's two public client tokens are built in; `--import-tokens` overrides them if Meta rotates them.
- **Installer**: a release zip with `Install.cmd` and `Uninstall.cmd`. It finds OBS, requires version 32.x with its FFmpeg libraries and the Visual C++ runtime, waits for OBS to be closed (it never closes OBS), copies the plugin (elevating only that step when OBS is in a protected folder such as Program Files) and the setup tool, and offers the setup. Uninstall elevates the same way and still removes the setup tool when OBS is already gone.
- **Setup tool** `meta-g-link-probe.exe`: `--provision`, `--link`, a 60-second `--stream` check, `--forget`, and Bluetooth radio diagnostics.
- **Robustness**: if the glasses refuse this PC's owner key (another PC or the phone took them over), the source stops with *Failed* and a log line asking for the setup again instead of retrying forever (not yet exercised with glasses owned elsewhere). Start and stop never block OBS's video thread; teardown runs in the background and module unload waits for it. One source drives the glasses at a time (others show *Waiting*). The worker reconnects with a 2–15 s backoff, catches every exception at its thread boundary, reports *Streaming* only once frames arrive, sends a keepalive and logs the glasses' stream-stop reasons.
- **Quality gates**: MSVC `/W4 /WX`, strict clang-tidy, Cppcheck, jscpd, Gitleaks, Semgrep, npm audit and OSV-Scanner, four CTest suites (including 68 protocol cases) and Pester suites, and 20 green → red → restored drills (21 from 0.2.0, which adds installer tests).

### Changed

- The glasses host the Wi-Fi network instead of joining one. With the glasses joining an access point (a Windows hotspot pinned to 2.4 GHz, or a dual-band home router), video stopped 8–54 s into every run regardless of bitrate, adapter channel-width setting, audio or Bluetooth setting. See [the Wi-Fi link report](reports/WIFI_LINK_VERIFICATION.md).
- The endurance target is now one full glasses battery charge with no drop or reconnect, measured in minutes, instead of 120 minutes, because streaming appears to drain the battery in roughly 35–40 minutes.

### Fixed

- A reconnect crashed in C++/WinRT activation; the factory cache is now cleared before the apartment closes.
- A wedged Windows Wi-Fi call could hang the worker; WinRT waits are bounded.
- The Wi-Fi passphrase generator ignored a random-number failure and could yield a weak passphrase; it now uses the system CSPRNG and stops on failure.
- An exception on the media worker thread would have terminated OBS.
- The HEVC SPS parser could shift a 32-bit value by 32 bits on malformed input.
- `datax::Decoder` left a fragment length uninitialized.
- JSON parsing is limited to 128 nesting levels.
- A decoder that fails to open is reported instead of ignored.

### Known issues

- Battery: one reading suggests about 35–40 minutes of streaming per charge (unconfirmed).
- While the camera runs, its Wi-Fi adapter is on the glasses' network, which has no internet. Keeping a second Wi-Fi adapter online at the same time is untested.
- Only 720 × 1280 is verified; the other quality profiles are untested. Glasses audio is not implemented (added in 0.2.0).
- Reconnection after a real dropped link is implemented but not yet exercised on hardware.
- The PC does not yet verify the glasses' trust signature.
- Keyboard, Narrator, theme and scaling checks of the source properties have not been done.
- The binaries are not code-signed, so SmartScreen may warn.

[Unreleased]: https://github.com/RandyNorthrup/meta-g-link-direct/compare/v0.5.3...HEAD
[0.5.3]: https://github.com/RandyNorthrup/meta-g-link-direct/releases/tag/v0.5.3
[0.5.2]: https://github.com/RandyNorthrup/meta-g-link-direct/releases/tag/v0.5.2
[0.5.1]: https://github.com/RandyNorthrup/meta-g-link-direct/releases/tag/v0.5.1
[0.5.0]: https://github.com/RandyNorthrup/meta-g-link-direct/releases/tag/v0.5.0
[0.4.0]: https://github.com/RandyNorthrup/meta-g-link-direct/releases/tag/v0.4.0
[0.3.2]: https://github.com/RandyNorthrup/meta-g-link-direct/releases/tag/v0.3.2
[0.3.1]: https://github.com/RandyNorthrup/meta-g-link-direct/releases/tag/v0.3.1
[0.3.0]: https://github.com/RandyNorthrup/meta-g-link-direct/releases/tag/v0.3.0
[0.2.0]: https://github.com/RandyNorthrup/meta-g-link-direct/releases/tag/v0.2.0
[0.1.0]: https://github.com/RandyNorthrup/meta-g-link-direct/releases/tag/v0.1.0
