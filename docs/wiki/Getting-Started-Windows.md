# Getting Started on Windows

This guide walks through every step to pair, verify, install, and set up **Meta G Link Direct** on **Windows 11 x64** with **OBS Studio 32 or newer** (tested on OBS `32.2.2`, `33.0.0-rc2`, and `33.0.1`).

---

## Prerequisites

| Requirement | Details |
| :--- | :--- |
| **OS** | Windows 11 x64 (tested on Windows 11 Pro build 26200) |
| **OBS Studio** | OBS Studio **32 or newer** (standard install, per-user install, Steam install, or portable zip on any drive) |
| **Visual C++ Runtime** | Microsoft Visual C++ x64 redistributable (`msvcp140.dll`, `vcruntime140.dll`, `vcruntime140_1.dll`) — checked automatically by the installer |
| **Bluetooth** | An adapter that supports **both Bluetooth LE and Classic** (older Classic-only dongles will not discover the glasses) |
| **Wi-Fi** | Any adapter capable of joining a **2.4 GHz WPA2** network |
| **Internet while streaming** | The Wi-Fi adapter used for the glasses has **no internet** while connected. Use **Ethernet** if you stream online. (A second Wi-Fi adapter can be chosen in **Wi-Fi adapter**; each adapter carried the stream in a Windows test while the other was idle, though simultaneously streaming online on the second adapter has not yet been tested.) |
| **Glasses & account** | Ray-Ban Meta Gen 2 or Gen 3 (charged, out of the case) and your Meta account for the one-time ownership transfer |

> [!IMPORTANT]
> **Read before continuing:** One-time setup makes **this PC** the glasses' owner. The glasses accept only one owner at a time, so the **Meta AI phone app** (or another computer) loses access to them until you return them to your phone. Returning Gen 2 glasses to the Meta AI phone app is verified and straightforward: turn phone Bluetooth back on, fold both arms closed, hold the capture button on top until the interior light blinks **blue**, and re-add them in the Meta AI app (takes a couple of minutes).

---

## Step 1 · Pair the Glasses with Windows

Do this **once**, before running setup. The glasses must be paired directly with Windows Bluetooth, not only with your phone.

1. **Turn off Bluetooth on your phone** (and disconnect the glasses from any other computer — when their Bluetooth slot table is full they refuse new connections).
2. **Take the glasses out of the case** and make sure they are powered on and charged.
3. On Windows, open **Settings → Bluetooth & devices**, ensure Bluetooth is **On**, and click **Add device → Bluetooth**.
4. **Enter pairing mode on the glasses:** fold both arms closed, then press and hold the **capture button** (top-right photo/video button) for about **12 seconds** until the interior LED blinks **blue**. Release as soon as it blinks blue.
5. Select **`RB Meta XXXX`** (four characters after `RB Meta`) in Windows' device list and accept any pairing prompt.
6. Confirm **`RB Meta XXXX`** appears under *Bluetooth & devices*. Showing **"Paired"** is sufficient — it does not need to say "Connected", and you never need to click Connect manually later. Just unfold the glasses before making your OBS scene live.

**If the glasses do not appear:**
- Confirm your Bluetooth adapter supports **Bluetooth LE** (Classic-only adapters never list the glasses).
- Place the glasses back in the case, close the lid for a few seconds, take them out, and repeat pairing mode.
- If they were previously paired with this PC and setup fails, remove `RB Meta XXXX` from *Bluetooth & devices* and pair again cleanly.

---

## Step 2 · Download and Verify the Release

1. Download `meta-g-link-direct-<version>-windows-x64.zip` and its `.sha256` file from the [**Latest Release**](https://github.com/RandyNorthrup/meta-g-link-direct/releases).
2. *(Recommended)* Verify integrity and cryptographic provenance before extracting:

```powershell
# Check SHA-256 against the .sha256 file
Get-FileHash .\meta-g-link-direct-<version>-windows-x64.zip -Algorithm SHA256

# Optional: verify GitHub SLSA build-provenance attestation (requires GitHub CLI `gh`)
gh attestation verify .\meta-g-link-direct-<version>-windows-x64.zip --repo RandyNorthrup/meta-g-link-direct
```

See [Security, Privacy & OpenSSF](Security-Privacy-and-OpenSSF.md#verifying-official-releases) for `cosign verify-blob` verification as well.

---

## Step 3 · Install the Plugin

1. **Close OBS Studio** (the installer waits for OBS to close and never force-kills an active session).
2. Extract the zip file to a normal folder.
3. Double-click **`Install.cmd`**.
   - Individual executables are not Windows Authenticode-signed, so SmartScreen may show *"Windows protected your PC"*. Click **More info → Run anyway** after verifying the download above.

<p align="center">
  <img src="../../assets/installer.png" alt="Windows Install.cmd output showing OBS detection, ProgramData installation, setup tool installation, and the one-time setup prompt" width="760">
</p>

### What `Install.cmd` Does

1. **Locates OBS Studio automatically on any drive** by checking (in order): running `obs64.exe` processes, OBS registry keys (`HKLM`/`HKCU`), `Program Files\obs-studio`, `%LOCALAPPDATA%\Programs\obs-studio`, and every Steam library listed in `libraryfolders.vdf`.
   - If you have multiple OBS installations or a portable copy in a custom path, pass `-ObsPath`:
     ```powershell
     .\Install.cmd -ObsPath "D:\Apps\obs-studio"
     ```
2. **Checks compatibility:** verifies OBS **32 or newer**, OBS's required FFmpeg DLLs (`avcodec-62.dll`, `avutil-60.dll`), and the Microsoft Visual C++ x64 runtime.
3. **Installs the plugin in the recommended dual OBS layout:**
   - **Standard OBS installs:** copies to `%ProgramData%\obs-studio\plugins\meta-g-link-direct` in **both** layouts — flat `meta-g-link-direct.dll` (loaded by OBS 33+) and `bin\64bit\meta-g-link-direct.dll` (loaded by OBS 32; OBS 33 skips the second copy). Upgrading from OBS 32 to 33 requires no reinstall, and both versions can share the same PC. Any legacy `obs-plugins\64bit` copy from `0.1.0` (which OBS 34 drops) is cleaned up automatically.
   - **Portable OBS installs** (`obs_portable_mode.txt` or `portable_mode.txt` present): installs directly inside `<obs>\plugins\meta-g-link-direct` using the layout matching that OBS version.
   - Requests UAC administrator elevation **only** for the file-copy step when the destination folder is protected.
4. **Installs user tools** to `%LOCALAPPDATA%\MetaGLinkDirect\bin`:
   - `meta-g-link-setup.exe` (graphical setup window)
   - `meta-g-link-probe.exe` (CLI setup, stream test, and Bluetooth diagnostics)
5. **Optional token override:** if you place a `meta-tokens.txt` next to `Install.cmd` (or pass `-TokenFile`), it seals those tokens into DPAPI over the built-in Meta AI app client tokens. Most users do **not** need a token file.
6. **Dry-run support:** preview every action without changing files:
   ```powershell
   powershell -NoProfile -ExecutionPolicy Bypass -File .\Install-MetaGLinkDirect.ps1 -WhatIf
   ```

---

## Step 4 · Run One-Time Ownership Setup

When `Install.cmd` asks:

```text
Set up the glasses for this PC now? This changes their owner. [y/N]:
```

Type **`y`** and press Enter. (You can also run setup later from OBS via **Set up glasses…** in any glasses source's Properties, or by running `.\Install.cmd -Setup`.)

<p align="center">
  <img src="../../assets/setup-window.png" alt="Windows setup window explaining the change of owner, prerequisites, and Continue/Cancel buttons" width="480">
</p>

1. Review the ownership notice and checklist, then click **Continue** (clicking **Cancel** exits with code `8` and changes nothing).
2. **Sign in to Meta inside the window:**
   - The window opens Meta's login page inside an ephemeral, private **Microsoft Edge WebView2** session whose temporary profile is deleted automatically when the window closes.
   - Your password goes directly to Meta; the setup tool reads only the final redirect's one-time OAuth authorization code and verifies its random `state` parameter.
3. **Wait for ownership transfer:** keep the glasses powered on, unfolded, and nearby. The progress bar runs while the tool exchanges the code over **TLS 1.3** and transfers ownership over Bluetooth (`svc36`). Some glasses/firmware may wait up to 90 seconds for a capture-button press during `StartChangeOwner`.
4. When the window shows **Done**, click **Close**. Your owner key is now sealed with Windows DPAPI under `%LOCALAPPDATA%\MetaGLinkDirect`.

### Browser Fallback (When WebView2 Is Unavailable)

If Microsoft Edge WebView2 is missing or cannot initialize on your PC, the setup window automatically switches to its built-in browser fallback screen:

<p align="center">
  <img src="../../assets/setup-browser-fallback.png" alt="Setup window browser fallback screen with Open the login in your browser button and Address after the login input box" width="480">
</p>

1. Click **Open the login in your browser** and complete your Meta sign-in.
2. Copy the **entire final URL** from your browser's address bar.
3. Paste it into **Address after the login:** and click **Continue** **within a minute or two** (Meta returns HTTP 500 if a login code sits unused for too long or is submitted twice).

---

## Step 5 · Add the Glasses in OBS Studio

1. Open **OBS Studio**.
2. In the **Sources** dock, click **`+`** and select:
   - **`Ray-Ban Meta Glasses (Direct)`** for live video (with optional microphones), or
   - **`Ray-Ban Meta Glasses Microphone (Direct)`** for the glasses' microphones alone (camera and LED stay off).
   - *(Shortcut)* Selecting **Tools → Ray-Ban Meta Glasses (Direct)** opens your existing glasses source's properties — or adds a camera source to the current scene first if none exists yet.
3. Switch to that scene (in **Studio Mode**, transition it to **Program**). The first frame typically arrives in **12–15 seconds** while the glasses start their 2.4 GHz Wi-Fi network and Windows joins it.

Continue to [OBS Sources & Settings](OBS-Sources-and-Settings.md) for every setting, quality profile, and overlay option.

---

## Uninstalling and Forgetting

- **Uninstall plugin & tools:** close OBS and double-click **`Uninstall.cmd`** (or run `.\Install.cmd -Uninstall`). This removes the plugin from OBS and the binaries from `%LOCALAPPDATA%\MetaGLinkDirect\bin`, while preserving your sealed identity so reinstalls do not require re-pairing.
- **Forget stored identity:** in any glasses source's properties, tick the confirmation box and click **Forget these glasses** — or run:
  ```powershell
  & "$env:LOCALAPPDATA\MetaGLinkDirect\bin\meta-g-link-probe.exe" --forget
  ```
  If you already uninstalled the tools, simply delete `%LOCALAPPDATA%\MetaGLinkDirect`.
