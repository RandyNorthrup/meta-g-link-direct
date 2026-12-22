# Audio, Speakers & Battery Overlays

This guide covers everything audio- and overlay-related: capturing the glasses' microphones, monitoring OBS audio back into the glasses' built-in speakers, showing live glasses battery on screen via `battery.txt`, and automating alerts through **obs-websocket**.

---

## 1 · Capturing the Glasses' Microphones

The glasses stream **`48 kHz` stereo AAC-LC (`96 kbps`)** over the same encrypted Wi-Fi link as video.

You have two ways to enable them (both are off by default):

1. **Inside the Camera source (`Ray-Ban Meta Glasses (Direct)`):** open Properties and tick **`Include the glasses' microphones in this source`**. The source's mixer bar activates within 1–1.5 seconds.
2. **Without video (`Ray-Ban Meta Glasses Microphone (Direct)`):** add the dedicated microphone source. When no camera source is live, the glasses keep their camera and recording LED **off**, cutting battery drain to roughly **~1.5% per minute** (measured on Windows; about a third of 720p video).

### A/V Synchronization & Mixer Tracks

- **No Sync Offset needed:** both video frames and audio blocks carry hardware presentation timestamps paced on the same `PlayoutClock` (`src/protocol/playout.cpp`). In clap tests in OBS, video and glasses audio matched within **≤ 1 frame**.
- **Audio mixer moves, but recording/stream has no glasses audio?** Open **Edit → Advanced Audio Properties** and check the **Tracks** checkboxes for your glasses source. (Camera sources originally saved by `0.1.0` are repaired automatically to tracks 1–6 once on load since `0.3.2`.)

---

## 2 · Hearing OBS Audio in the Glasses' Speakers

The glasses' open-ear speakers appear to the OS as a standard Bluetooth audio output, so OBS can route alerts, chat TTS, music beds, or game audio straight into your ears while the glasses camera is streaming. This uses OBS's built-in **Audio Monitoring** (the plugin itself does not touch your audio output settings).

*Tested on Windows 11:*

1. In OBS, open **Settings → Audio → Advanced → Monitoring Device**.
2. Select **`Headphones (RB Meta …)`**.
   - **Important:** choose **`Headphones`**, **not** `Headset (… Hands-Free)`. The Hands-Free profile drops to low-bandwidth mono phone-call quality and can conflict with Bluetooth microphone routing.
3. In OBS's **Audio Mixer**, click the gear icon → **Advanced Audio Properties**.
4. For any source you want to hear in your glasses, set **Audio Monitoring** to:
   - **`Monitor Only (mute output)`** — only you hear it in your glasses.
   - **`Monitor and Output`** — both you and your stream/recording hear it.

### Two Things to Expect

- **Why Spotify / YouTube pause during streaming:** while the camera streams, the glasses firmware periodically sends Bluetooth AVRCP pause commands to Windows, causing media players routed to the glasses to pause. **OBS's audio monitor ignores those commands** and plays continuously without affecting the 30 fps video stream.
- **Bluetooth latency:** standard Bluetooth audio carries a short delay. That is completely fine for stream alerts, TTS, and background music, but distracting if you monitor your own live voice.

---

## 3 · Showing Glasses Battery on Screen (`battery.txt`)

While connected, the glasses push `svc28` device-status battery updates every **10–20 seconds**. Meta G Link Direct writes the current reading atomically (via OBS's `os_quick_write_utf8_file_safe`, retrying up to 3 times at 20 ms intervals so readers never observe a half-written file) to **`battery.txt`** inside OBS's plugin configuration folder.

### Exact `battery.txt` Paths

| Platform | Path |
| :--- | :--- |
| **Windows (standard OBS)** | `%APPDATA%\obs-studio\plugin_config\meta-g-link-direct\battery.txt` |
| **Windows (portable OBS)** | `<obs-folder>\config\obs-studio\plugin_config\meta-g-link-direct\battery.txt` |
| **Linux (native OBS)** | `~/.config/obs-studio/plugin_config/meta-g-link-direct/battery.txt` |
| **Linux (OBS Flatpak)** | `~/.var/app/com.obsproject.Studio/config/obs-studio/plugin_config/meta-g-link-direct/battery.txt` |
| **macOS** | `~/Library/Application Support/obs-studio/plugin_config/meta-g-link-direct/battery.txt` |

### Exact File Contents

| Glasses State | Contents of `battery.txt` |
| :--- | :--- |
| Connected, discharging (e.g., 87%) | `87%` |
| Connected, charging (e.g., 87%) | `87% charging` |
| Disconnected / idle / reconnecting / before first report / OBS exit | *(empty file — `0` bytes, never shows a stale percentage)* |

### Setting Up an OBS Text Overlay

1. In OBS **Sources**, click **`+`** and add **Text (GDI+)** on Windows (or **Text (FreeType 2)** on Linux and macOS).
2. Tick **`Read from file`**.
3. Click **Browse** and select `battery.txt` from the path table above (on Windows, you can paste `%APPDATA%\obs-studio\plugin_config\meta-g-link-direct\battery.txt` directly into the file dialog's File name box).
4. Customize font, color, and outline. If you want a static prefix like `Glasses:`, add a separate text label beside it — that way when the glasses disconnect, the percentage simply disappears cleanly.

### Using `battery.txt` with a Stream Deck

Any Stream Deck plugin capable of displaying a text file's contents can point directly at `battery.txt`. For example, BarRaider's *Text File Tools* provides a **Regex Display** action where the pattern `\d+%` displays only the percentage number. *(Note: this project has not directly tested third-party Stream Deck plugins.)*

---

## 4 · `obs-websocket` Vendor API (`meta-g-link-direct`)

Meta G Link Direct registers an official **obs-websocket v5** vendor named **`meta-g-link-direct`** (`src/plugin/battery_status.c`, built against OBS's pinned `obs-websocket-api.h`). If `obs-websocket` is disabled or unavailable, the plugin logs an informational note and continues updating `battery.txt` normally.

### Request: `GetBattery`

Call via obs-websocket `CallVendorRequest`:

```json
{
  "vendorName": "meta-g-link-direct",
  "requestType": "GetBattery",
  "requestData": {}
}
```

**Response when connected and known:**

```json
{
  "available": true,
  "percent": 87,
  "charging": false
}
```

**Response when disconnected or unknown:**

```json
{
  "available": false
}
```

### Event: `BatteryChanged`

Emitted automatically as an obs-websocket `VendorEvent` whenever `available`, `percent`, or `charging` actually changes (guarded against duplicate identical emissions by unit tests and the `battery-change` red drill):

```json
{
  "vendorName": "meta-g-link-direct",
  "eventType": "BatteryChanged",
  "eventData": {
    "available": true,
    "percent": 65,
    "charging": false
  }
}
```

When the glasses disconnect or OBS exits, `BatteryChanged` fires once with `{"available": false}`.

### Example Automation Ideas

- **Streamer.bot:** add an **OBS Raw / Vendor Event** trigger listening for vendor `meta-g-link-direct`, event `BatteryChanged`. Check `%eventData.available% == true` and `%eventData.percent% <= 20` to play a low-battery sound alert into your glasses speakers or switch to a fallback webcam before the glasses shut down.
- **Python (`obsws-python`) example:**

```python
import obsws_python as obs

client = obs.ReqClient(host="localhost", port=4455, password="your-obs-websocket-password")
resp = client.send("CallVendorRequest", {
    "vendorName": "meta-g-link-direct",
    "requestType": "GetBattery",
    "requestData": {},
})
print(resp.response_data)
# {'available': True, 'percent': 87, 'charging': False}
```

> [!NOTE]
> `battery.txt` and the `meta-g-link-direct` obs-websocket vendor stay strictly local on your computer. Access to obs-websocket is governed entirely by your own OBS WebSocket Server settings and password (**Tools → WebSocket Server Settings**).
