# Privacy Policy

Meta G Link Direct is a local-first OBS Studio plugin. It collects no analytics, sends no telemetry, runs no automatic update checks, and creates no plugin-managed recordings.

## Network Activity

- **During one-time setup only:** The setup window (`meta-g-link-setup`) and probe (`meta-g-link-probe`) contact Meta's authentication and hardware-pairing endpoints (`accounts.meta.com`, `api.accounts.meta.com`, `ar.graph.meta.com`, `graph.facebook-hardware.com`) over **TLS 1.3** with OS certificate verification to complete your Meta sign-in and transfer the glasses' ownership key to your computer.
- **During streaming and normal OBS use:** The plugin makes **no** Meta or internet network calls. Video and audio flow solely over a local Bluetooth RFCOMM control link and the short-range 2.4 GHz Wi-Fi network created directly by the glasses.

## Credentials and Local Storage

- **Owner key and optional imported app tokens:** Sealed to your user account using the operating system's credential protection with no plaintext fallback:
  - **Windows:** DPAPI (`CryptProtectData`, current-user scope) under `%LOCALAPPDATA%\MetaGLinkDirect`.
  - **Linux (native):** Desktop Secret Service keyring via `libsecret`.
  - **Linux (OBS Flatpak):** Encrypted through the desktop XDG Secret portal inside the Flatpak app's private storage.
  - **macOS:** User login keychain (`SecItemAdd`).
- **Meta login session:** Displayed in a private, ephemeral browser profile (WebView2, WebKitGTK, or WebKit) whose browser data is deleted when the setup window closes. Your password is entered directly on Meta's login page and is never read or stored by the plugin.
- **Session Wi-Fi credentials:** A fresh 20-character passphrase is generated from the OS CSPRNG for every streaming session and transmitted only to the glasses (over the encrypted AirShield Bluetooth session) and to the local Wi-Fi stack (on macOS, over a private local socket to Meta G Link Helper).
- **Public app client tokens:** The setup binaries include the Meta AI app's two public client tokens (see [AGENTS.md](AGENTS.md), revision 3). They identify the client application, never a user or device.

## Microphones, Camera, and Location Permission

- **Camera and microphones:** Activated only when an OBS glasses source is live (or when *Keep connected while OBS is open* is enabled, which keeps the link up with the camera and microphones off until a source goes live). Microphones stay off on the camera source unless *Include the glasses' microphones in this source* is checked.
- **macOS Location permission:** macOS hides Wi-Fi network names (SSIDs) from apps without Location permission. Meta G Link Helper requests Location solely to discover and join the glasses' local Wi-Fi network and never reads or transmits your geographic location.

## Logs and Diagnostics

- OBS log lines (`[meta-g-link-direct]`) and setup errors record lifecycle stages, status codes, byte lengths, and sanitized headers only.
- The plugin never prints or logs passwords, owner private keys, access tokens, login codes, Wi-Fi passphrases, device serials, raw protocol captures, raw media, or `Proxy-Status` client-IP parameters (`e_clientaddr`).
- `battery.txt` (in OBS's local plugin config folder) and the `meta-g-link-direct` obs-websocket vendor events stay strictly on your local computer.

## Deleting Stored Data

- Select **Forget these glasses** in any glasses source's OBS properties (or run `meta-g-link-probe --forget`) to delete this computer's stored owner key and imported tokens.
- Run `Uninstall.cmd` (Windows) or `./install.sh --uninstall` (Linux/macOS) to remove the plugin and setup tools.
