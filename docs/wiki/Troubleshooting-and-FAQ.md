# Troubleshooting & FAQ

---

## Reading the OBS Plugin Log

Open **Help → Log Files → View Current Log** in OBS Studio and filter for **`[meta-g-link-direct]`**. Every connection step, state transition, and error is logged there with zero secrets or raw media.

### Understanding the 60-Second Video Stats Line

While video is streaming, the plugin logs one summary line every 60 seconds:

```text
[meta-g-link-direct] Video over the last 60 s: 30.0 fps from the glasses, 30.0 fps shown, presentation delay 188 ms, 2 late, 0 undecodable, 0 skipped.
```

| Metric | Healthy Range | What an Abnormal Value Means |
| :--- | :--- | :--- |
| **`fps from the glasses`** | `~30.0 fps` (`~24.0` on `360 × 640`) | A lower rate points at 2.4 GHz Wi-Fi congestion, distance, or antenna interference between glasses and adapter. Try `504 × 896` or `360 × 640`, or move closer. |
| **`fps shown`** | Matches `fps from the glasses` | Measures frames handed out by `VideoPacer` after HEVC decoding. |
| **`presentation delay`** | `150–300 ms` (adapts `20–500 ms`) | Adaptive playout buffer covering Wi-Fi radio burst gaps. Grows automatically if the wireless link becomes jittery. |
| **`late`** | `0–5` per minute | Frames that arrived after their scheduled playout time due to an unusually long radio burst pause. |
| **`undecodable`** | `0` | Corrupted or dropped HEVC packets before FFmpeg decode. |
| **`skipped`** | `0` | Frames dropped by the pacer due to backlog or decoder overload. |

---

## Troubleshooting by Stage

### 1 · Bluetooth Pairing

| Symptom | Fix |
| :--- | :--- |
| **`RB Meta XXXX` never appears in Bluetooth scan** | Confirm your adapter supports **Bluetooth LE** (Classic-only adapters never discover the glasses). Turn off Bluetooth on your phone, fold both arms, hold the capture button ~12 s until the inside LED blinks **blue**, then scan again. If needed, put the glasses in the closed case for a few seconds and retry. |
| **`The glasses did not accept a Bluetooth connection`** | The glasses' Bluetooth connection slots are full. Turn off Bluetooth on your phone and disconnect the glasses from any other paired PC/Mac, or put them in the case for a few seconds and take them back out. |
| **Previously paired, now setup or `--link` fails** | Remove `RB Meta XXXX` from Windows *Bluetooth & devices* / Linux `bluetoothctl remove` / macOS *System Settings → Bluetooth*, put the glasses back into blue-blink pairing mode, and pair fresh. |

### 2 · One-Time Meta Ownership Setup

| Symptom / Exact Error | Cause & Fix |
| :--- | :--- |
| **`Meta refused the login before the glasses were contacted` (HTTP 500)** | Meta returns an opaque HTTP 500 when a login authorization code is submitted **twice**, is malformed, or waited too long (tested: works at 2 minutes, refused at 10 minutes). Click **Try again**, sign in fresh, and if using the browser fallback paste the redirect URL **within a minute or two**. |
| **`pair: Meta returned a non-JSON body (HTTP 403, ..., server proxygen-bolt)`** | Fixed in **`v0.5.2`** (Windows/Linux) and **`v0.5.3`** (macOS via native `NSURLSession`) by enforcing **TLS 1.3 minimum** on all Meta setup requests. Upgrade to `v0.5.3` or newer. |
| **macOS `v0.5.2`: `Meta did not accept the login (network error contacting Meta)` or unresponsive mouse clicks in setup window** | Fixed in **`v0.5.3`** ([#13](https://github.com/RandyNorthrup/meta-g-link-direct/issues/13)): macOS system `libcurl` (LibreSSL) rejected explicit TLS 1.3 with `curl` error 4; macOS now uses native `NSURLSession` (`tls_protocol_version_TLSv13`) and rebuilt AppKit layout/activation for macOS Sonoma. Upgrade to `v0.5.3` or newer. |
| **`The change of owner stopped: pair_request: ...` or `pair: ...`** | The `0.5.2` error names the exact Meta step (`pair_request` vs `pair`), HTTP status, byte count, sanitized headers, Meta error code/subcode, and payload byte sizes. Ensure you are signed into the **same Meta account** that owns the glasses. |
| **Error mentions svc36 `0x1042` / wrong owner** | The glasses rejected the user ID because they are registered to a **different Meta account**. Sign in with the Meta account that paired them in the Meta AI app, or factory-reset the glasses first. |
| **Setup pauses up to 90 seconds on `StartChangeOwner`** | Some glasses/firmware acknowledge `SkipChallenge` yet still wait for a physical **capture-button press** on the glasses to confirm ownership transfer. Press the capture button briefly if prompted or waiting. |
| **Setup window says WebView2 is unavailable (Windows)** | Use the built-in **Open the login in your browser** fallback screen (paste the full redirect URL within 1–2 minutes), or install the Microsoft Edge WebView2 Runtime. |
| **Setup succeeded in native OBS, now Flatpak OBS fails (Linux)** | Native OBS and OBS Flatpak keep **two separate sealed identities**. Whichever one ran setup last owns the glasses. |

### 3 · Connecting & Streaming in OBS

| Symptom / Log Message | Cause & Fix |
| :--- | :--- |
| **Status `Failed`: `No stored glasses identity` or `The glasses did not accept this computer as their owner`** | Run **Set up glasses…** in the source's properties (or `Install.cmd -Setup` / `./install.sh --setup`). The second message means another computer or the Meta AI phone app took ownership since you last ran setup. |
| **`The stored glasses identity could not be read`** | Your OS keyring or keychain refused access (locked after auto-login, or you clicked Cancel on its password prompt). Unlock GNOME Keyring / KWallet or macOS Login Keychain, then re-activate the scene. |
| **macOS: stuck on `Connecting`, last log line is `Reading the stored glasses identity`** | macOS is waiting on a **Keychain password prompt** behind OBS so OBS can read the key stored by `Meta G Link Setup`. Enter your macOS password and click **Always Allow**. |
| **macOS: `This computer could not join the glasses' Wi-Fi network: the system did not allow it`** | Enable **Location Services** for **Meta G Link Helper** under **System Settings → Privacy & Security → Location Services** (required by macOS for `CoreWLAN` to see network SSIDs; GPS location is never read). |
| **`This computer could not join the glasses' Wi-Fi network` (`adapter ... is not available`)** | Either Wi-Fi is off / airplane mode is on, or the specific adapter selected in **Wi-Fi adapter** was unplugged. The plugin never silently falls back to another adapter — plug it back in or select another adapter in source Properties. |
| **`The glasses did not start their Wi-Fi network`** | The glasses' Wi-Fi radio may still be tearing down a prior session (~15 s timeout). OBS retries automatically; power-cycle the glasses if it repeats. |
| **`The glasses' media port did not answer`** | The computer joined the glasses' SoftAP, but the glasses' TCP media server did not respond. OBS retries automatically; in macOS testing this cleared on its own within a few minutes. Power-cycling the glasses clears it immediately. |
| **Status shows `Waiting: another part of OBS is using the glasses`** | A prior session is completing clean Wi-Fi/SoftAP teardown (up to 10 s). The source starts automatically once teardown finishes. |
| **Stuck on `Connecting` or `Reconnecting`** | Confirm the glasses are awake (out of the case, arms unfolded), charged, within range, and your phone's Bluetooth is off. |

### 4 · Audio & Networking

| Symptom | Cause & Fix |
| :--- | :--- |
| **Internet drops whenever the camera scene is live** | While connected, the Wi-Fi adapter hosting the glasses' link is on the glasses' local 2.4 GHz network, which has no internet. Use **Ethernet** for your internet connection while streaming, or dedicate a second Wi-Fi adapter via **Wi-Fi adapter** *(note: on Windows, each of two adapters carried the stream with the other idle; simultaneous online streaming on the second Wi-Fi adapter has not yet been tested)*. |
| **Internet stays offline whenever OBS is open** | **`Keep connected while OBS is open`** is checked in source Properties. Uncheck it so the glasses connect only while a glasses scene is live. |
| **Glasses mic moves the OBS mixer bar, but recordings/streams are silent** | Open **Edit → Advanced Audio Properties** and ensure at least one **Track** (e.g., Track 1) is enabled for the glasses source. |
| **Spotify / YouTube keeps pausing when playing through glasses speakers** | The glasses firmware sends Bluetooth pause commands while streaming. Route audio through **OBS Audio Monitoring** (`Headphones (RB Meta ...)`), which ignores those pause commands. |
| **OBS crashed mid-stream** | The glasses close their Wi-Fi SoftAP automatically within ~15 seconds. If a leftover `mgl-…` Wi-Fi profile remains in your OS Wi-Fi settings, delete it manually. |

---

## Frequently Asked Questions (FAQ)

### Can I test the camera outside OBS?
Yes. Close OBS (or make sure no glasses source is live) and run the 60-second standalone probe:
```powershell
# Windows
& "$env:LOCALAPPDATA\MetaGLinkDirect\bin\meta-g-link-probe.exe" --stream
```
```bash
# Linux (native)
~/.local/share/MetaGLinkDirect/bin/meta-g-link-probe --stream

# macOS
~/Library/Application\ Support/MetaGLinkDirect/bin/meta-g-link-probe --stream
```

### How do I give the glasses back to the Meta AI phone app?
Verified on **Ray-Ban Meta Gen 2** (takes a couple of minutes):

1. *(Optional)* Select **Forget these glasses** in OBS source properties so this computer no longer attempts to connect.
2. Turn Bluetooth back on on your phone.
3. Fold both arms of the glasses closed, then press and hold the **capture button on top** until the interior LED blinks **blue** (pairing mode).
4. Open the **Meta AI** phone app and add the glasses again there.

### Does Meta G Link Direct work with Ray-Ban Meta Gen 3?
**Yes, on Windows 11 with OBS Studio 32.2.2 (`v0.5.2`).** Community tester `@1nferious` confirmed in [**Issue #4**](https://github.com/RandyNorthrup/meta-g-link-direct/issues/4) that `v0.5.2` (with the TLS 1.3 setup fix) completed ownership transfer in OBS, recorded live video (including `1080 × 1920`), and captured audio from the glasses' microphones. Note that extended video streaming can trigger a processor-warmth warning on the glasses. Linux, macOS, and OBS 33 have not yet been tested on Gen 3 — reports on those platforms are welcome!

### How do I file a helpful (and safe!) bug report?
Open a report at [**Issues → New Issue**](https://github.com/RandyNorthrup/meta-g-link-direct/issues/new/choose) and include:
- Plugin version, OBS version, OS & install type (Windows standard/portable/Steam, Linux native/Flatpak, macOS Intel/Apple Silicon)
- Glasses generation & firmware (if known) and Bluetooth/Wi-Fi adapter models
- The `[meta-g-link-direct]` lines from **Help → Log Files**

**NEVER paste:** Bluetooth or MAC addresses, Wi-Fi network names or passwords, Meta login redirect URLs or codes, access tokens, or anything from `%LOCALAPPDATA%\MetaGLinkDirect`, Secret Service, or macOS Keychain.
