# OBS Sources & Settings

Meta G Link Direct adds **two native OBS sources** and **one Tools menu shortcut**, all sharing a single underlying connection to the glasses.

---

## Finding the Plugin in OBS Studio

### Adding a Source

In OBS's **Sources** dock, click **`+`** and choose either:

| Source Name | Internal Source ID | Purpose | Camera & LED |
| :--- | :--- | :--- | :--- |
| **`Ray-Ban Meta Glasses (Direct)`** | `meta_g_link_camera` | Live portrait HEVC video, with optional `48 kHz` stereo glasses microphones | **On** while live |
| **`Ray-Ban Meta Glasses Microphone (Direct)`** | `meta_g_link_microphone` | `48 kHz` stereo glasses microphones **only** | **Off** while no camera source is live |

> [!TIP]
> **Studio Mode:** A glasses source activates only when its scene is live in **Program** (not while sitting in **Preview**). Switching away from all live scenes containing a glasses source cleanly disconnects the glasses and releases your Wi-Fi adapter (unless *Keep connected while OBS is open* is turned on).

### Quick Access via the `Tools` Menu

Select **Tools → Ray-Ban Meta Glasses (Direct)** from OBS's top menu bar:

<p align="center">
  <img src="../../assets/obs-tools-menu.png" alt="OBS Tools menu showing the Ray-Ban Meta Glasses (Direct) shortcut" width="240">
</p>

- If your scene collection already contains a glasses source (camera or microphone), this shortcut opens its **Properties** window directly.
- If your scene collection does **not** have a glasses source yet, it adds a **`Ray-Ban Meta Glasses (Direct)`** camera source to your current scene and opens its **Properties** window.

---

## Camera Source Properties (`Ray-Ban Meta Glasses (Direct)`)

All controls are organized into five accessible, screen-reader-labeled groups:

<p align="center">
  <img src="../../assets/obs-properties.png" alt="Full OBS Properties window for Ray-Ban Meta Glasses (Direct) showing Video, Audio, Glasses connection, Glasses setup, and Forget the glasses groups" width="540">
</p>

### 1 · Video

Choose the portrait resolution, bitrate, and frame rate requested from the glasses. Changes apply **live in 1–1.5 seconds** without dropping Bluetooth or Wi-Fi:

<p align="center">
  <img src="../../assets/obs-video-quality.png" alt="Video quality dropdown showing all four profiles: 720 x 1280 (recommended), 1080 x 1920 (experimental), 504 x 896, and 360 x 640" width="540">
</p>

| Dropdown Label | Setting Key | Resolution | Target Bitrate | Frame Rate | Notes |
| :--- | :--- | :---: | :---: | :---: | :--- |
| **`720 x 1280 (recommended)`** | `q720` | `720 × 1280` | `4.0 Mbps` | `30 fps` | Default; proven target profile across Windows, Linux, and macOS |
| **`1080 x 1920 (experimental)`** | `q1080` | `1080 × 1920` | `4.0 Mbps` | `30 fps` | Verified on Gen 2 (3 min 14 s, `29.9–30.1 fps`, ~14% battery in 3 min) and community-verified on Gen 3 (Windows 11 / OBS 32.2.2, `#4`). Extended high-res streaming can trigger a processor-warmth warning on the glasses |
| **`504 x 896`** | `q504` | `504 × 896` | `1.5 Mbps` | `30 fps` | Eases congestion on weaker 2.4 GHz environments |
| **`360 x 640`** | `q360` | `360 × 640` | `600 kbps` | `24 fps` | Minimum bandwidth profile; verified 3 min at `24.0 fps` (~9% battery in 3 min) |

### 2 · Audio

- **`Include the glasses' microphones in this source`** (`glasses_audio`): **off by default**, so your desk microphone remains your primary audio device.
  - Because the camera source registers `OBS_SOURCE_AUDIO`, it always appears in OBS's **Audio Mixer**, staying completely silent while this box is unchecked.
  - Turning it on (or off) applies **live in ~1–1.5 seconds** without reconnecting.
  - **Upgrade note from `0.1.0`:** Camera sources created in `0.1.0` (before audio existed) were saved by OBS with all audio mixer tracks disabled (`mixers = 0`). Since `0.3.2`, the plugin automatically restores OBS's default tracks 1–6 (`0x3F`) **once** on first load of a `0.1.0` camera source while respecting any track choices you make afterward.

### 3 · Glasses Connection (Shared by All Glasses Sources)

Because the glasses accept only **one** wireless session at a time, connection settings are stored centrally in `link.json` inside OBS's plugin config folder and **mirrored automatically across every glasses camera and microphone source** in your scene collection. Changing either setting in one source immediately updates every other glasses source.

- **`Wi-Fi adapter`** (`wifi_adapter`):
  - **`Automatic (first adapter)`** (default): uses the first available Wi-Fi interface.
  - **Specific adapter by name:** lets you dedicate a second Wi-Fi adapter (e.g., a USB Wi-Fi dongle) to the glasses so you don't tie up another adapter. *(Two-adapter selection has been tested on Windows with the other adapter idle; running a live internet stream on the second Wi-Fi adapter simultaneously has not been tested yet.)*
  - **Strict failure guarantee:** if your selected adapter is unplugged or unavailable, the plugin logs an explicit error and **never** silently falls back to another adapter. Changing the adapter triggers a clean reconnect.
- **`Keep connected while OBS is open`** (`keep_ready`): **off by default**.
  - When **off**, the glasses connect only when a glasses source goes live (~12–15 s on Windows, ~15.6 s on Linux, 15–36 s on macOS) and disconnect immediately when no glasses source is live.
  - When **on**, OBS connects to the glasses at startup and holds the Wi-Fi link open with the **camera and microphones off**, so going live starts video in **~1 second**.
  - **Trade-off:** consumes glasses battery continuously while OBS is open, and keeps the selected Wi-Fi adapter parked on the offline glasses network until OBS closes.
- **Live Status Line:** readable by both sighted users and screen readers (shows the state at the moment Properties opened):

| Status Text | Meaning |
| :--- | :--- |
| `Idle. The glasses connect when a glasses source is in the live scene.` | No source is live and *Keep connected* is off. |
| `Waiting: another part of OBS is using the glasses.` | A previous session is finishing teardown before the new session begins. |
| `Connecting to the glasses...` | Running Bluetooth RFCOMM handshake, starting SoftAP, joining Wi-Fi, or opening TCP session. |
| `Connected, camera off. A glasses source starts in about a second when its scene goes live.` | *Keep connected* is active and ready. |
| `Streaming from the glasses.` | Live HEVC video and/or AAC audio is flowing into OBS. |
| `Connection lost; reconnecting...` | Link dropped; automatic retry loop is running. |
| `Paused while the glasses setup window is open.` | You clicked **Set up glasses…**; link resumes automatically when setup closes. |
| `Stopped: this computer is not set up as the glasses' owner, or the link could not start...` | Fatal condition (missing identity, refused owner key, or unrecoverable adapter error). Check the OBS log and re-run **Set up glasses…** if another device took ownership. |
| `Stopped.` | Link stopped cleanly. |

- **Glasses Battery Line:** appears automatically directly under the status line once connected and the glasses send their first `svc28` battery report (e.g., `Glasses battery: 87%` or `Glasses battery: 87%, charging`).

### 4 · Glasses Setup

- **`Set up glasses…`**: launches `meta-g-link-setup` directly from OBS. While the setup window is open, the active glasses link pauses cleanly so setup has exclusive access to Bluetooth. When the setup window closes with exit code `0`, OBS automatically reconnects using the new stored identity.

### 5 · Forget the Glasses

Kept in its own separated group to prevent accidental clicks:

- Tick **`I understand this computer then needs the setup again`** to enable **`Forget these glasses`**.
- Clicking **`Forget these glasses`** deletes this computer's stored owner key and any imported Meta app tokens, displays the outcome inline for sighted and screen-reader users, and resets the confirmation box to unchecked automatically.

---

## Microphone Source Properties (`Ray-Ban Meta Glasses Microphone (Direct)`)

Use this source when you want the glasses' **`48 kHz` stereo microphones** in a scene (or across scenes) **without turning on the camera or the camera LED**:

<p align="center">
  <img src="../../assets/obs-mic-properties.png" alt="OBS Properties window for Ray-Ban Meta Glasses Microphone (Direct) showing microphone-only note, shared Glasses connection, Glasses setup, and Forget the glasses groups" width="540">
</p>

- Because it has no video output, there is no *Video* or *Audio* toggle group — just an explanatory note and the same shared **Glasses connection**, **Glasses setup**, and **Forget the glasses** groups.
- **Battery savings:** verified on Windows at roughly **1.5% battery per minute** (~one-third the draw of 720p video, so over an hour from a full charge) with zero video frames sent by the glasses.

---

## Multiple Glasses Sources at Once

You can put glasses sources in multiple scenes — or even put **both** a Camera source and a Microphone source live in the same scene simultaneously:

- **One shared link:** all sources register with one process-wide `Link` coordinator (`src/plugin/glasses_link.cpp`) that computes the combined `MediaDemand` (`video`, `audio`, `keep_ready`, quality profile, Wi-Fi adapter).
- **Zero duplicate decoding:** HEVC video and AAC audio are decoded once and fanned out to every live source requesting that medium.
- **Quality arbitration:** if multiple camera sources are live at the same time with different quality settings, the **camera source that went live first** controls the requested quality profile.
- **Seamless transitions:** moving from a Microphone-only scene to a Camera scene (or toggling camera audio) reconfigures the stream **inside the existing Wi-Fi session** in **1–1.5 seconds**, rather than tearing down Bluetooth and Wi-Fi.
