# How It Works: Architecture & Protocol

This page explains the internal architecture, wireless protocol flow, burst-pacing design, and platform abstraction boundaries of **Meta G Link Direct**, matching the actual codebase in `src/` and `include/mgl/`.

---

## 1 · End-to-End Streaming Flow

Every streaming session runs over **two local encrypted AirShield sessions**: Bluetooth Classic RFCOMM for discovery/control/SoftAP bring-up, followed by TCP over a short-range 2.4 GHz Wi-Fi access point hosted directly by the glasses. **Zero internet or Meta servers are contacted during streaming.**

```mermaid
sequenceDiagram
    autonumber
    participant OBS as OBS Source (C17 ABI)
    participant Link as MediaSession (C++20 Core)
    participant BT as Bluetooth RFCOMM
    participant WiFi as OS Wi-Fi / Helper
    participant Glasses as Ray-Ban Meta Gen 2

    OBS->>Link: Source goes live (MediaDemand: video/audio/profile)
    Link->>BT: Open bonded Meta RFCOMM service
    BT<<->>Glasses: AirShield handshake (ECDH P-256, HKDF-SHA256, AES-256-CBC + HMAC-SHA256)
    BT->>Glasses: svc36 Trust proof (ECDSA P-256 with OS-sealed owner key)
    BT<<->>Glasses: EndLinkSetup to Session Ready
    Link->>Glasses: svc10 CreateSoftApNetwork (0x1000, 2.4 GHz, 20 MHz, fresh CSPRNG WPA2 passphrase)
    Glasses-->>Link: svc10 SoftApNetworkInfo (0x1001, IP address + TCP media port)
    Link->>WiFi: Join temporary SoftAP profile (Native Wi-Fi / NetworkManager / CoreWLAN Helper)
    WiFi<<->>Glasses: WPA2 association + DHCP lease
    Link<<->>Glasses: TCP connect and second AirShield + svc36 Trust session
    Link->>Glasses: svc28 StartApp(Livestream=3) + CompanionDeviceInit (device-status subscribe)
    Glasses-->>Link: svc28 DeviceState pushes (2005–2044 → battery %, charging state)
    Link->>Glasses: svc51350 SessionSettings + ConfigureVideo + ConfigureAudio + ControlStream(START)
    loop While Live (svc100 keepalive every 2 s)
        Glasses-->>Link: svc51350 HEVC VideoChunks (10/12) & raw AAC AudioChunks (9/11)
        Link->>Link: PlayoutClock timestamps + VideoPacer pre-decode (15 ms lead)
        Link->>OBS: FFmpeg I420 video + float-planar 48 kHz audio (buffered async mode)
    end
    OBS->>Link: No live sources left
    Link->>Glasses: ControlStream(STOP) + svc10 DestroySoftApNetwork (0x1002)
    Link->>WiFi: Leave SoftAP & delete temporary profile
```

### Why the Glasses Host the Wi-Fi Network (`CreateSoftApNetwork`)

Earlier prototypes tested having the glasses *join* an external Wi-Fi network (a Windows Mobile Hotspot or a home router via `JoinAccessPoint`). On both topologies, video consistently stalled within 60 seconds, and Mobile Hotspot mutated user Windows network settings. Asking the glasses to host their own 2.4 GHz / 20 MHz access point via `svc10 CreateSoftApNetwork` (`0x1000`) proved stable across Windows, Linux, and macOS with zero router or hotspot changes. See [`reports/WIFI_LINK_VERIFICATION.md`](https://github.com/RandyNorthrup/meta-g-link-direct/blob/main/reports/WIFI_LINK_VERIFICATION.md).

---

## 2 · Codebase & Platform Architecture

Protocol parsing and session orchestration stay strictly portable (`src/protocol/`, `src/core/`), completely isolated from OS APIs and OBS headers:

```mermaid
flowchart TB
    subgraph OBS["OBS Plugin Layer (src/plugin/)"]
        CABI["C17 OBS ABI Boundary<br/>module.c · source.c · link_settings.c · battery_status.c"]
        Link["C++20 Process-Wide Link<br/>glasses_link.cpp · video_pacer.cpp<br/>hevc_decoder.cpp · aac_decoder.cpp"]
        CABI --> Link
    end

    subgraph Tools["Standalone Tools"]
        Setup["Setup Window (src/setup/)<br/>Win32+WebView2 · GTK+WebKitGTK · AppKit+WKWebView"]
        Probe["CLI Probe (src/probe/)<br/>meta-g-link-probe"]
    end

    subgraph Core["Portable C++20 Core (src/core/)"]
        Session["session.cpp · media_session.cpp<br/>provision.cpp · setup.cpp · identity.cpp"]
    end

    subgraph Proto["Portable Protocol & Timing (src/protocol/)"]
        Parsers["sdu · buffered_transport · datax · airshield<br/>protobuf · stream · hevc · json · encoding<br/>address · playout · battery"]
    end

    subgraph Backends["Platform Backends"]
        Win["Windows (src/windows/)<br/>CNG · DPAPI · WinHTTP (TLS 1.3)<br/>WinRT/Winsock RFCOMM · Native Wi-Fi"]
        Posix["Shared POSIX (src/posix/)<br/>Pinned Mbed TLS 3.6.7 (hidden symbols)<br/>FdTransport · TCP"]
        Lin["Linux (src/linux/ + src/posix/)<br/>BlueZ RFCOMM · NetworkManager<br/>Secret Service / Flatpak Portal · libcurl (TLS 1.3)"]
        Mac["macOS (src/macos/)<br/>NSURLSession (TLS 1.3) · Login Keychain<br/>Meta G Link Helper (CoreBluetooth + CoreWLAN)"]
    end

    Link --> Session
    Setup --> Session
    Probe --> Session
    Session --> Parsers
    Session --> Win
    Session --> Posix
    Posix --> Lin
    Posix --> Mac
```

### Why Four Plugin Files Use C17 (`src/plugin/*.c`)

On Windows, OBS's public header `util_uint64.h` requires the MSVC `_udiv128` intrinsic, which `clang` / `clang-cl` does not implement ([LLVM issue #59168](https://github.com/llvm/llvm-project/issues/59168)). Keeping all `#include <obs-module.h>` calls strictly inside four small C17 files (`module.c`, `source.c`, `link_settings.c`, `battery_status.c`) behind the narrow C header `src/plugin/glasses_link.h` lets:
- MSVC compile both C17 (`/W4 /WX /analyze`) and C++20 (`/W4 /WX`) cleanly without spoofing macros or inventing a fake OBS ABI,
- `clang-tidy` analyze 100% of owned C++20 code cleanly, and
- `Cppcheck` + `clang-format` check all four C files.

On Linux and macOS, Mbed TLS 3.6.7 LTS is linked statically with `C_VISIBILITY_PRESET hidden` and `--exclude-libs,ALL` (and CI verifies via `nm -D` that zero `mbedtls_*` symbols are exported into the OBS process).

---

## 3 · Wire Protocol Details

Protocol framing and session flow follow [Visor](https://github.com/macedonga/visor) (`e7077b4051b1e3e605c667aa2a010fbe41f346a0`, AGPL-3.0) ported cleanly to bounds-checked C++20, combined with `svc10` SoftAP messages from Meta AI's `com.oculus.atc` definitions (implemented independently; zero Meta code or binaries included):

| Layer / Service | Identifier | Responsibility |
| :--- | :--- | :--- |
| **SDU Prefix** | `MaximumSduSize = 16,387 B` | Explicit length-prefix framing over RFCOMM/TCP (`src/protocol/sdu.cpp`, `buffered_transport.cpp`) |
| **AirShield** | ECDH P-256 + HKDF-SHA256 + AES-256-CBC + HMAC-SHA256 | Encrypt-then-MAC with constant-time HMAC check before decryption. Every plaintext frame ends with `1–16` pad bytes equal to `(0xC0 + pad_count)` |
| **DataX** | 4-byte header + 14-bit payload length | Multiplexes channels & services over AirShield. Because glasses pack frames across message boundaries, `datax::Decoder` reassembles messages split mid-payload **and** mid-header (`datax-frame-boundary` red drill) |
| **svc10 (ATC LinkManager2)** | `0x1000`–`0x1003` | `CreateSoftApNetwork` (`0x1000`), `SoftApNetworkInfo` (`0x1001`), `DestroySoftApNetwork` (`0x1002`), `DestroySoftApNetworkResult` (`0x1003`) |
| **svc28 (App Manager & Status)** | `1000`, `2000`–`2001`, `2005`–`2044` | `CompanionDeviceInit` (`1000`), `StartApp` (`2000`, `AppLivestream = 3`), `DeviceState` pushes (`2005`–`2044`, including battery level, charge state, temperature, millivolts) |
| **svc36 (Identity & Ownership)** | `0x2000`–`0x2005`, `0x3000`–`0x3001`, Trust | Owner key ECDSA P-256 trust challenge during session setup, and one-time ownership transfer (`IdentityRequest/Response`, `SkipChallenge`, `StartChangeOwner` with 90 s button-wait timeout, `FinishChangeOwner`) |
| **svc100 (Peer Build Info)** | `1` / `3` | `MtPeerAppInfo` / `MtPeerDeviceInfo` sent every 2 s as the Wi-Fi link keepalive. Since `0.5.1`, an active media stream drops only if media stalls for 8 s (logging any keepalive pause instead of killing a working stream) |
| **svc51350 (Media Stream)** | `1`, `3`–`13`, `19`, `21`, `22`, `27` | `SessionSettings` (`27`), `ConfigureAudio` (`3`/`4`), `ConfigureVideo` (`5`/`6`), `ControlStream` (`7`/`8`: START/STOP), `AudioChunk`/`End` (`9`/`11`), `VideoChunk`/`End` (`10`/`12`), `ControlStreamStopped` (`13`), `SystemHealth` (`21`) |

### Timed Media Access Units

- Every reassembled HEVC video frame and AAC audio frame begins with an **8-byte little-endian presentation timestamp** (`stream::splitTimedUnit`).
- Gen 2 glasses send raw **AAC-LC** access units (`48 kHz`, stereo, `96 kbps`) **without** an out-of-band `AudioSpecificConfig`, so `MediaSession` synthesizes the matching ISO/IEC 14496-3 `AudioSpecificConfig` (`stream::requestedAudioSpecificConfig()`) to initialize FFmpeg's AAC decoder.

---

## 4 · Shared Demand-Driven Link (`MediaDemand`)

```mermaid
flowchart LR
    S1["Camera Source A<br/>(Live, 720p, audio=off)"] --> Coord["Process-Wide Link Coordinator<br/>(src/plugin/glasses_link.cpp)"]
    S2["Microphone Source B<br/>(Live, audio=on)"] --> Coord
    S3["Camera Source C<br/>(Inactive scene)"] -. ignored .-> Coord
    Coord -->|"Aggregated MediaDemand:<br/>video=true, audio=true, q720"| MS["Single MediaSession"]
    MS -->|HEVC decoded once| S1
    MS -->|AAC decoded once| S2
```

- When active sources change what they need (e.g., switching from Microphone-only to Camera, changing quality from `720p` to `504p`, or toggling glasses audio), `MediaSession` sends `ControlStream(STOP)` → `ConfigureVideo` / `ConfigureAudio` → `ControlStream(START)` **inside the existing TCP/Wi-Fi session**, completing in **1–1.5 seconds**.
- Setting `enabled = false` in `ConfigureVideoStreamRequest` instructs Gen 2 glasses to stream microphones alone while leaving the camera sensor and recording LED off.

---

## 5 · Burst Delivery & Smooth 30 fps Pacing (`PlayoutClock` + `VideoPacer`)

The glasses encode a genuine 30 fps HEVC stream, but their low-power Wi-Fi radio delivers packets in **bursts of 4–5 frames followed by a ~150 ms gap**.

Before `0.3.1`, handing frames immediately to OBS in unbuffered mode caused OBS to drop most of each burst, showing only **~12.8 distinct frames per second**. Since `0.3.1`:

1. **`mgl::playout::PlayoutClock`** (`src/protocol/playout.cpp`) maps each frame's and audio block's glasses capture timestamp onto the local monotonic clock plus an **adaptive playout delay (`20 ms` – `500 ms`, ~190 ms typical)** that expands gently when burst jitter grows and contracts slowly on clean links.
2. **`VideoPacer`** (`src/plugin/video_pacer.cpp`) holds queued HEVC units and decodes each picture on its dedicated thread **15 ms before it is due** using OBS's own FFmpeg `avcodec` (`I420`).
3. **`source.c`** converts each presentation offset into OBS's `os_gettime_ns()` clock and delivers frames using OBS's **buffered async video mode**.

Result verified in OBS recordings: **12.8 → 29.6 distinct frames per second**, ~0.4 s total glass-to-OBS latency (`0.36–0.45 s`), and **≤ 1-frame audio/video sync**. See [`reports/FRAME_RATE_VERIFICATION.md`](https://github.com/RandyNorthrup/meta-g-link-direct/blob/main/reports/FRAME_RATE_VERIFICATION.md) and [`reports/LATENCY_AND_SYNC_VERIFICATION.md`](https://github.com/RandyNorthrup/meta-g-link-direct/blob/main/reports/LATENCY_AND_SYNC_VERIFICATION.md).
