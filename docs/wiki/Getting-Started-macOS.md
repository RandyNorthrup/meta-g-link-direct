# Getting Started on macOS

Meta G Link Direct runs on **macOS 13.3 or newer** with **OBS Studio** installed at `/Applications/OBS.app`.

| Architecture | Release Archive | Verification Status |
| :--- | :--- | :--- |
| **Intel (`x86_64`)** | `meta-g-link-direct-<version>-macos-x86_64.tar.gz` | **Verified on glasses** (Intel Mac mini, macOS `15.7.4`, OBS `33.0.1` — video, quality switching, audio, microphone-only, battery file & obs-websocket) |
| **Apple Silicon (`arm64`)** | `meta-g-link-direct-<version>-macos-arm64.tar.gz` | **CI build & unit tests only (6/6)** — not yet tested on physical glasses; feedback welcome! |

---

## Prerequisites

- **macOS 13.3 or newer**
- **OBS Studio 33** at `/Applications/OBS.app` (OBS 32 has not been tested on macOS yet)
- **Ray-Ban Meta Gen 2** glasses, charged and out of the case
- **Ethernet recommended if streaming online:** while connected, the Mac's Wi-Fi joins the glasses' local 2.4 GHz network, which has no internet access.
- **Note on notarization:** Individual macOS binaries are ad-hoc signed and **not** Apple Developer ID notarized. The release archives are cryptographically signed with keyless Sigstore `cosign` and GitHub SLSA provenance attestations, and `./install.sh` clears the `com.apple.quarantine` attribute on the installed plugin and tools.

---

## Step 1 · Pair the Glasses in System Settings

1. **Turn off Bluetooth on your phone** and disconnect the glasses from any other computer.
2. Take the glasses out of the case, fold both arms closed, and press and hold the **capture button** for about **12 seconds** until the interior LED blinks **blue**.
3. Open **System Settings → Bluetooth**, locate **`RB Meta XXXX`**, and click **Connect** to pair them with your Mac.

---

## Step 2 · Download, Verify, and Unpack

Download the archive for your Mac's architecture and its `.sha256` file from [**Releases**](https://github.com/RandyNorthrup/meta-g-link-direct/releases):

```bash
# Verify SHA-256 checksum (use macos-arm64 on Apple Silicon)
shasum -a 256 --check meta-g-link-direct-<version>-macos-x86_64.tar.gz.sha256

# Optional: verify GitHub SLSA build-provenance attestation
gh attestation verify meta-g-link-direct-<version>-macos-x86_64.tar.gz --repo RandyNorthrup/meta-g-link-direct

# Unpack
tar -xzf meta-g-link-direct-<version>-macos-x86_64.tar.gz
cd meta-g-link-direct-<version>-macos-x86_64
```

---

## Step 3 · Install and Grant `Meta G Link Helper` Permissions

Close OBS Studio first, then run:

```bash
# Optional: preview every command before running
./install.sh --dry-run

# Install plugin, setup app, helper app, and CLI probe
./install.sh
```

### What `./install.sh` Does on macOS

1. Verifies `/Applications/OBS.app` exists.
2. Installs:
   - Plugin bundle: `~/Library/Application Support/obs-studio/plugins/meta-g-link-direct.plugin`
   - Tools & apps: `~/Library/Application Support/MetaGLinkDirect/bin/`:
     - `Meta G Link Helper.app`
     - `Meta G Link Setup.app`
     - `meta-g-link-probe`
3. Resets stale Bluetooth TCC consent for the helper (`tccutil reset BluetoothAlways io.github.RandyNorthrup.MetaGLinkDirect.Helper`) so macOS shows the permission prompt visibly instead of silently hiding it behind a new build's ad-hoc signature.
4. Removes the download quarantine attribute (`xattr -dr com.apple.quarantine`) from the installed files.
5. Launches **`Meta G Link Helper.app`** so macOS asks its two one-time permissions immediately:

### Why `Meta G Link Helper` Needs Both Bluetooth and Location

OBS Studio itself does not declare Bluetooth or Location usage entitlements in its `Info.plist`, and plugins inherit the host app's permissions. `Meta G Link Helper` is a small background helper app that talks to the plugin over a private per-user local Unix socket and holds only those two permissions:

- **Bluetooth:** required to open the RFCOMM Bluetooth connection to the glasses.
- **Location:** macOS hides Wi-Fi network names (SSIDs) from `CoreWLAN` unless an app has Location permission, and `CoreWLAN` cannot join the glasses' local network without seeing its name. **The helper never reads or transmits your geographic location.**

Allow **both** prompts. To change either decision later, open **System Settings → Privacy & Security → Bluetooth** or **Location Services**.

---

## Step 4 · Run One-Time Ownership Setup

Run:

```bash
./install.sh --setup
```

Or open OBS Studio, open **Tools → Ray-Ban Meta Glasses (Direct)** (or add a glasses source), and click **Set up glasses…**.

1. **`Meta G Link Setup.app`** explains that this Mac becomes the glasses' owner (disconnecting the Meta AI phone app until re-added there).
2. Click **Continue** and sign in with your Meta account inside the embedded private `WKWebView` (non-persistent data store — cookies and cache vanish when the window closes).
3. Keep the glasses awake and nearby until the window reports **Done**. Your owner key is stored in your **macOS Login Keychain**.

> [!IMPORTANT]
> **Watch for the Login Keychain prompt on your first OBS connection after setup!**
> After each ownership setup, the first time OBS connects to the glasses, macOS pops up a Keychain access prompt asking for your login password so OBS can read the owner key created by `Meta G Link Setup`. Enter your macOS password and click **Always Allow**.
>
> OBS waits until you answer that prompt — if a source stays stuck on *Connecting* and the last line in the OBS log is `Reading the stored glasses identity`, look behind OBS for the macOS Keychain dialog!

---

## Step 5 · Use in OBS Studio

1. Open **OBS Studio**.
2. Add **`Ray-Ban Meta Glasses (Direct)`** (camera) or **`Ray-Ban Meta Glasses Microphone (Direct)`** (audio only, camera and LED off) to a scene and make the scene live.
3. **Startup timing on macOS:** usually **15–23 seconds**, occasionally up to **~36 seconds** because macOS throttles how often an app can scan for Wi-Fi networks (`CoreWLAN` scan rate limit).

---

## macOS-Specific Details to Know

- **Single `mgl-…` System Keychain entry:** macOS records every joined Wi-Fi network in the System Keychain, and non-administrators cannot delete that item automatically. To avoid accumulating dozens of old entries, Meta G Link Direct reuses **one fixed network name (`mgl-…`) per Mac** while still generating a **fresh random 20-character WPA2 password** for every session. When streaming stops, `Meta G Link Helper` removes the network from your preferred/known networks list; only that single keychain entry (holding an already-expired session password) remains.
- **Unexplained occasional non-responsive glasses (observed on macOS):** in testing on an Intel Mac mini, twice for a few minutes at a time the Mac joined the glasses' Wi-Fi network but the glasses' media port barely answered (`The glasses' media port did not answer`). It cleared on its own within minutes; power-cycling the glasses resolves it immediately if it persists.
- **CLI probe Keychain prompt:** running `~/Library/Application Support/MetaGLinkDirect/bin/meta-g-link-probe --stream` directly from Terminal prompts once for Keychain access because the Keychain item initially trusts OBS and `Meta G Link Setup`.

---

## Uninstalling and Forgetting

```bash
# Removes the plugin, Meta G Link Helper, Meta G Link Setup, and meta-g-link-probe; keeps your stored Keychain identity
./install.sh --uninstall
```

To delete the stored glasses identity as well, tick the confirmation and click **Forget these glasses** inside OBS before uninstalling (or run `~/Library/Application Support/MetaGLinkDirect/bin/meta-g-link-probe --forget`).
