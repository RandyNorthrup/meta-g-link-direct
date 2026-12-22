# CLI & Diagnostics Reference

Meta G Link Direct installs two standalone tools alongside the OBS plugin (`meta-g-link-setup` and `meta-g-link-probe`), plus cross-platform installers. Every command below is verified against the actual source in `src/probe/`, `src/setup/`, and `scripts/`.

---

## Binary Locations

| Platform | Tools Directory |
| :--- | :--- |
| **Windows** | `%LOCALAPPDATA%\MetaGLinkDirect\bin\` (`meta-g-link-setup.exe`, `meta-g-link-probe.exe`) |
| **Linux (native OBS)** | `${XDG_DATA_HOME:-$HOME/.local/share}/MetaGLinkDirect/bin/` (`meta-g-link-setup`, `meta-g-link-probe`) |
| **Linux (OBS Flatpak)** | `~/.var/app/com.obsproject.Studio/data/MetaGLinkDirect/bin/` (invoke via `flatpak run --command=... com.obsproject.Studio`) |
| **macOS** | `~/Library/Application Support/MetaGLinkDirect/bin/` (`Meta G Link Helper.app`, `Meta G Link Setup.app`, `meta-g-link-probe`) |

---

## 1 · `meta-g-link-probe`

Running `meta-g-link-probe` with **no arguments** reports local wireless radio capability counts in JSON (zero MAC addresses, device names, or private identifiers):

```json
{
  "wifi_interfaces": 1,
  "wifi_connected_interfaces": 1,
  "bluetooth_radio": true,
  "wifi_error": 0,
  "bluetooth_error": 0,
  "bluetooth_features_error": 0,
  "bluetooth_features_valid": true,
  "bluetooth_le_supported": true,
  "bluetooth_classic_supported": true,
  "bluetooth_hci_version": 13,
  "bluetooth_lmp_version": 13,
  "glasses_connection_tested": false
}
```

### Setup & Streaming Commands

| Flag | What It Does | Contacts Meta? |
| :--- | :--- | :---: |
| `--auth-url` | Prints the Meta OAuth login URL (with a fresh cryptographic `state` parameter) used by `--provision` | Yes (browser) |
| `--provision` | Reads the Meta login redirect URL or code from `stdin`, exchanges it over **TLS 1.3**, and transfers glasses ownership to this computer (Meta AI phone app loses the glasses) | **Yes** |
| `--import-tokens` | Reads custom Meta app client tokens from `stdin` and seals them into the OS credential store, overriding the built-in Meta AI app client tokens | No |
| `--link` | Opens an authenticated Bluetooth AirShield + `svc36` trust session using the stored owner key and reports the exact stage reached | No |
| `--stream` | Runs the exact same media path as the OBS source for **60 seconds** of live video; prints status lines to `stderr` and a frame summary to `stdout`. Close OBS (or ensure no glasses source is live) before running | No |
| `--forget` | Deletes this computer's stored glasses identity and any imported Meta app tokens | No |

### Bluetooth Radio Diagnostics

All diagnostic commands make **no Meta login**, record **no private identifiers**, and change **no network settings** (only `--pair-classic` opens the interactive Windows pairing picker):

| Flag | Scope | What It Does |
| :--- | :--- | :--- |
| `--handshake` | All platforms | Connects to the bonded Meta RFCOMM service and runs the AirShield handshake **only** (no owner key, no trust proof, no ownership change); reports stage reached |
| `--discover` | Windows | Active 10-second Bluetooth LE scan; outputs aggregate count report only |
| `--discover-classic` | Windows | Classic Bluetooth inquiry (5.12 s) and cached Meta RFCOMM service lookup (5 s deadline) |
| `--connect-classic` | Windows | Requires exactly one paired Meta RFCOMM service; opens and closes the socket with no frames sent |
| `--discover-classic-live` | Windows | Uncached Meta SDP query against inquiry peers (20.48 s inquiry, up to 8 peers, 20 s query budget) |
| `--connect-classic-live` | Windows | Uncached SDP lookup followed by one paired Meta RFCOMM socket check |
| `--pair-classic` | Windows | Opens Windows' explicit Bluetooth pairing picker, waits for user confirmation or Cancel, then runs an uncached socket check |
| `--direct-classic-uuid` | Windows | Reads a private Bluetooth address from `stdin`; runs a single unpaired RFCOMM UUID transport probe (no application writes or fallback) |
| `--direct-classic-channel7` | Windows | Reads a private Bluetooth address from `stdin`; compares the documented 12-byte Gen 2 channel-7 candidate header without pairing |
| `--help` | All platforms | Prints full command and exit-code usage |

### `meta-g-link-probe` Exit Codes

| Exit Code | Meaning |
| :---: | :--- |
| `0` | Completed successfully |
| `1` | Unexpected error in a setup/stream command |
| `2` | Required wireless hardware missing |
| `3` | OS API or probe failure |
| `4` | Report I/O error |
| `5` | Invalid command-line arguments or Bluetooth address |
| `6` | No Meta candidate or paired Meta RFCOMM service found |
| `7` | Ambiguous — more than one Meta service matched |

---

## 2 · `meta-g-link-setup` (Graphical Setup Window)

Launched automatically by `Install.cmd` / `install.sh --setup` or by clicking **Set up glasses…** in OBS source properties.

- **Embedded private login:**
  - Windows: Microsoft Edge WebView2 (`IsInPrivateModeEnabled = TRUE`, per-run temp profile deleted on close)
  - Linux (native): GTK 3 + WebKitGTK ephemeral data manager
  - macOS: AppKit + `WKWebView` non-persistent data store
- **Browser fallback:** triggered automatically when WebView2 (Windows) or WebKitGTK (Linux / OBS Flatpak) is unavailable; opens the system browser and accepts the pasted redirect URL (must be pasted within 1–2 minutes before Meta expires the code).
- **Accessibility:** opens centered and constrained to the monitor's work area (`480 × 520` minimum, `640 × 760` start), preserves keyboard focus across window switches (`WM_ACTIVATE`), supports Tab / Shift+Tab / Enter / Esc, and exposes labeled controls to screen readers.

### `meta-g-link-setup` Exit Codes

| Exit Code | Meaning |
| :---: | :--- |
| `0` | Ownership transfer succeeded and owner key was sealed |
| `3` | Setup failed (exact failing step and safe response metadata shown in the window) |
| `8` | User cancelled (no ownership or identity changes written) |

---

## 3 · Safe Setup HTTP Tracing (`MGL_HTTP_DEBUG`)

When troubleshooting Meta setup failures (for example, testing **Ray-Ban Meta Gen 3** in [Issue #4](https://github.com/RandyNorthrup/meta-g-link-direct/issues/4)), set **`MGL_HTTP_DEBUG=1`** before running `meta-g-link-probe --provision` or `meta-g-link-setup`:

```powershell
# Windows PowerShell
$env:MGL_HTTP_DEBUG = "1"
& "$env:LOCALAPPDATA\MetaGLinkDirect\bin\meta-g-link-probe.exe" --provision
Remove-Item Env:\MGL_HTTP_DEBUG
```

```bash
# Linux / macOS
MGL_HTTP_DEBUG=1 ~/.local/share/MetaGLinkDirect/bin/meta-g-link-probe --provision
```

**What `MGL_HTTP_DEBUG` prints (safe to share):**
- Endpoint URL (path only, never query secrets) and form field **names**
- HTTP status code and response body byte length
- Safe sanitized response headers: `Content-Type` (media parameters stripped), `Server`, and the leading `Proxy-Status` error token (all parameters including `e_clientaddr` client IP stripped)
- Top-level JSON reply **keys** and Meta error fields (`message`, `code`, `error_subcode`, `error_user_title`, `error_user_msg`)
- Byte sizes of device payloads (`cert`, `secondary_cert`, `registration`, `receipt`, `sig`)

**What `MGL_HTTP_DEBUG` NEVER prints:** passwords, access tokens, login codes, owner private keys, receipts, certificates, device serials, MAC addresses, or raw HTTP response bodies. (Enforced by unit tests and the `hardware-reply-redaction` fault-injection red drill.)

---

## 4 · Installer Flags Reference

### Windows (`Install.cmd` / `Install-MetaGLinkDirect.ps1`)

| Option | Behavior |
| :--- | :--- |
| *(none)* | Auto-detect OBS (running, registry, Program Files, `%LOCALAPPDATA%\Programs`, all Steam libraries), verify OBS >= 32 + FFmpeg + VC++ runtime, install dual layout to `%ProgramData%\obs-studio\plugins\meta-g-link-direct` (or portable folder), install tools, prompt for setup |
| `-ObsPath "<folder>"` | Use an explicit OBS root folder (the folder containing `bin\64bit\obs64.exe`) on any drive |
| `-TokenFile "<path>"` | Import a custom Meta app token file into DPAPI over the built-in public client tokens |
| `-Setup` | Open `meta-g-link-setup.exe` immediately after installing without prompting `[y/N]` |
| `-Uninstall` | Remove plugin and setup tools (also invoked by double-clicking `Uninstall.cmd`); preserves sealed identity |
| `-WhatIf` | Dry-run: print every action without modifying files or triggering UAC |

### Linux & macOS (`./install.sh`)

| Option | Behavior |
| :--- | :--- |
| *(none)* | Install into every compatible OBS found (Linux native + OBS Flatpak with the 4 required overrides; macOS `/Applications/OBS.app` + helper quarantine clear + Bluetooth TCC reset) |
| `--setup` | Launch the setup window (`meta-g-link-setup` / `Meta G Link Setup.app`) right after installing |
| `--uninstall` | Remove plugin binaries, tools, helper apps, and (on Linux Flatpak) the 4 Flatpak overrides; preserves stored identity |
| `--dry-run` | Print every shell command that would run without executing any changes |
