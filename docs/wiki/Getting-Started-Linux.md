# Getting Started on Linux (Native OBS & OBS Flatpak)

Meta G Link Direct ships a single Linux release archive (`meta-g-link-direct-<version>-linux-x86_64.tar.gz`) containing **both**:

1. **OBS Flatpak build (`plugin/flatpak/`)** — built inside the official OBS Flatpak SDK (`com.obsproject.Studio`), **portable across Linux distributions** (Ubuntu, Fedora, Arch, Debian, SteamOS, etc.).
2. **Native OBS build (`plugin/native/`)** — built on **Ubuntu 26.04** against the OBS Project PPA's `libobs` and FFmpeg. On other distributions, `./install.sh` checks shared-library compatibility via `ldd` and safely skips the native build if it does not match (telling you to use the Flatpak or [build from source](Building-Testing-and-Contributing.md#ubuntu-2604-native-obs)).

---

## Prerequisites

| Requirement | Details |
| :--- | :--- |
| **Architecture** | Linux x86-64 |
| **OBS Studio** | **OBS Studio 33** tested: native OBS `33.0.0` (Ubuntu 26.04) and **OBS Flatpak `33.0.1`** (`com.obsproject.Studio`). OBS 32 has not been tested on Linux yet. |
| **Bluetooth stack** | **BlueZ** (`bluetoothd` running, `org.bluez` on system D-Bus) with an adapter supporting **both Bluetooth LE and Classic** |
| **Wi-Fi stack** | **NetworkManager** (`org.freedesktop.NetworkManager` on system D-Bus) with a 2.4 GHz-capable Wi-Fi adapter |
| **Credential store** | A running **Secret Service** keyring (`org.freedesktop.secrets`), such as **GNOME Keyring** or **KWallet** |
| **Internet while streaming** | The Wi-Fi adapter joining the glasses' network has no internet while connected. Use Ethernet (or a second Wi-Fi adapter) if streaming online. |

> [!IMPORTANT]
> **Native OBS vs OBS Flatpak identities are separate.** Inside the Flatpak sandbox, `libsecret` stores secrets in the Flatpak app's own file encrypted through the XDG Secret portal, rather than in the host's main Secret Service collection. If you install and set up **both** native OBS and OBS Flatpak on the same machine, whichever one ran setup last owns the glasses.

---

## Step 1 · Pair the Glasses with BlueZ

Do this once before setup. Turn off Bluetooth on your phone and disconnect the glasses from any other computer first.

1. Fold both arms of the glasses closed, then press and hold the **capture button** for about **12 seconds** until the inside light blinks **blue**.
2. Pair **`RB Meta XXXX`** in your desktop's Bluetooth settings, **or** use `bluetoothctl` from a terminal:

```bash
bluetoothctl
scan on
# Wait for "RB Meta XXXX" and note its address (XX:XX:XX:XX:XX:XX)
pair XX:XX:XX:XX:XX:XX
trust XX:XX:XX:XX:XX:XX
scan off
quit
```

The glasses only need to be **paired and trusted** — you do not need to keep them connected manually between sessions.

---

## Step 2 · Download, Verify, and Unpack

Download `meta-g-link-direct-<version>-linux-x86_64.tar.gz` and its `.sha256` file from [**Releases**](https://github.com/RandyNorthrup/meta-g-link-direct/releases):

```bash
# Verify SHA-256 checksum
shasum -a 256 --check meta-g-link-direct-<version>-linux-x86_64.tar.gz.sha256

# Optional: verify GitHub SLSA build-provenance attestation
gh attestation verify meta-g-link-direct-<version>-linux-x86_64.tar.gz --repo RandyNorthrup/meta-g-link-direct

# Unpack
tar -xzf meta-g-link-direct-<version>-linux-x86_64.tar.gz
cd meta-g-link-direct-<version>-linux-x86_64
```

---

## Step 3 · Install with `./install.sh`

Close OBS Studio first (`./install.sh` never closes or restarts OBS), then run:

```bash
# Optional: preview every action without modifying files or Flatpak overrides
./install.sh --dry-run

# Install into every compatible OBS found on this system (native and/or Flatpak)
./install.sh
```

### What `./install.sh` Installs

| Target | Plugin Location | Tools Location (`meta-g-link-probe`, `meta-g-link-setup`) |
| :--- | :--- | :--- |
| **Native OBS** | `${XDG_CONFIG_HOME:-$HOME/.config}/obs-studio/plugins/meta-g-link-direct/bin/64bit/meta-g-link-direct.so` | `${XDG_DATA_HOME:-$HOME/.local/share}/MetaGLinkDirect/bin/` |
| **OBS Flatpak** | `~/.var/app/com.obsproject.Studio/config/obs-studio/plugins/meta-g-link-direct/bin/64bit/meta-g-link-direct.so` | `~/.var/app/com.obsproject.Studio/data/MetaGLinkDirect/bin/` |

### Flatpak Permissions Granted

For `com.obsproject.Studio`, `./install.sh` runs one user-scoped `flatpak override`:

```bash
flatpak override --user \
  --allow=bluetooth \
  --system-talk-name=org.bluez \
  --system-talk-name=org.freedesktop.NetworkManager \
  --talk-name=org.freedesktop.secrets \
  com.obsproject.Studio
```

- `--allow=bluetooth` + `org.bluez`: allows RFCOMM Bluetooth sockets and bonded device lookup.
- `org.freedesktop.NetworkManager`: allows creating and cleaning up the temporary 2.4 GHz Wi-Fi connection to the glasses.
- `org.freedesktop.secrets`: allows sealing/reading the glasses owner key via the desktop keyring/portal.

Running `./install.sh --uninstall` revokes **only** these four overrides while leaving all of your other Flatpak overrides intact.

---

## Step 4 · Run One-Time Ownership Setup

Run the setup window from the unpacked release folder:

```bash
./install.sh --setup
```

Or open OBS Studio, add a glasses source (or select **Tools → Ray-Ban Meta Glasses (Direct)**), and click **Set up glasses…**.

- **Native Linux (with WebKitGTK):** the GTK setup window (`meta-g-link-setup`) hosts Meta's login directly inside an ephemeral WebKitGTK session (`webkit_website_data_manager_new_ephemeral`) that leaves no cookies or cache behind.
- **OBS Flatpak (or systems without WebKitGTK):** the OBS Flatpak runtime does not ship WebKitGTK, so `meta-g-link-setup` automatically presents the **browser fallback screen** — click **Open the login in your browser**, sign in to Meta, copy the full redirect URL, paste it into **Address after the login:**, and click **Continue** within a minute or two.
- **Headless / terminal alternative:** you can also complete ownership transfer with `meta-g-link-probe --auth-url` and `meta-g-link-probe --provision` (see [CLI & Diagnostics Reference](CLI-and-Diagnostics-Reference.md)).

> [!NOTE]
> **Locked keyring after automatic login:** If your desktop logs in automatically without unlocking GNOME Keyring / KWallet, the desktop will prompt for your keyring password on first access. If you cancel that prompt, OBS logs `The stored glasses identity could not be read` instead of falsely claiming setup is missing.

---

## Step 5 · Use in OBS Studio

1. Launch OBS (native `obs` or `flatpak run com.obsproject.Studio`).
2. Click **`+`** under **Sources** and add **`Ray-Ban Meta Glasses (Direct)`** or **`Ray-Ban Meta Glasses Microphone (Direct)`**.
3. Make the scene live. Video typically begins in **~15.6–17.2 seconds** (`30 fps`, live quality switching in `~1.2 s`). When no glasses source is live, NetworkManager removes the temporary profile and returns your Wi-Fi adapter to your normal network.

---

## Uninstalling and Forgetting

```bash
# Removes plugin binaries, tools, and the 4 Flatpak overrides; keeps stored identity
./install.sh --uninstall
```

To delete the stored owner key as well, click **Forget these glasses** in OBS source properties first, or run `meta-g-link-probe --forget` (for Flatpak: `flatpak run --command="$HOME/.var/app/com.obsproject.Studio/data/MetaGLinkDirect/bin/meta-g-link-probe" com.obsproject.Studio --forget`).
