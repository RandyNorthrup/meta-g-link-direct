# Security Policy

## Supported Versions

Security fixes are released for the current minor release line and `main`:

| Version | Supported |
| :--- | :---: |
| `0.5.x` / `main` | Yes |
| `< 0.5.0` | No (upgrade to the latest `0.5.x` release) |

## Reporting a Vulnerability

**Do not open a public GitHub issue, pull request, or discussion for a suspected security vulnerability.**

Use GitHub Private Vulnerability Reporting instead:

- **Private Advisory Portal:** https://github.com/RandyNorthrup/meta-g-link-direct/security/advisories/new (also under the repository's *Security* tab)

Please include:

1. The affected version or commit hash and platform (Windows, Linux native/Flatpak, or macOS).
2. Step-by-step reproduction instructions and the privileges required.
3. What you expected and what happened.
4. The security impact (for example, on glasses ownership, sealed owner keys, session encryption, protocol parsing, Wi-Fi credentials, or installer elevation).

Remove secrets and personal data before sending: no owner keys, tokens, Meta login addresses or codes, Wi-Fi passphrases, Bluetooth/MAC addresses, device serials, raw protocol captures, or camera footage.

Reports affecting the Bluetooth or Wi-Fi AirShield session encryption, the Meta ownership exchange, OS-sealed credential storage, bounds-checked protocol parsing of untrusted bytes from the glasses, or installer elevation receive highest priority.

## Response and Disclosure Timeline

- **Acknowledgment:** Within **48 hours** of receipt.
- **Triage and severity assessment:** Within **7 calendar days**, including reproduction status and impact assessment.
- **Remediation and coordinated disclosure:** Target fix within **30 days** for Critical/High findings and a **90-day** maximum coordinated disclosure window, published with a GitHub Security Advisory (GHSA / CVE where applicable), a `CHANGELOG.md` entry, and credit to the reporter unless anonymity is requested.

## Verifying Official Releases

Every release publishes `.sha256` checksums, a unified `SHA256SUMS` file, keyless **Sigstore `cosign` signature bundles** (`*.sigstore.json`), and **GitHub SLSA build-provenance attestations** via [`.github/workflows/release-sign.yml`](.github/workflows/release-sign.yml). Verify downloads before installing:

- **Checksum (Windows PowerShell):**
  ```powershell
  Get-FileHash .\meta-g-link-direct-<version>-windows-x64.zip -Algorithm SHA256
  ```
- **Checksum (Linux / macOS):**
  ```bash
  shasum -a 256 --check meta-g-link-direct-<version>-<platform>.tar.gz.sha256
  ```
- **GitHub Sigstore attestation:**
  ```bash
  gh attestation verify meta-g-link-direct-<version>-windows-x64.zip --repo RandyNorthrup/meta-g-link-direct
  ```
- **Sigstore `cosign` bundle:**
  ```bash
  cosign verify-blob --bundle meta-g-link-direct-<version>-windows-x64.zip.sigstore.json \
    --certificate-identity-regexp '^https://github\.com/RandyNorthrup/meta-g-link-direct/\.github/workflows/release-sign\.yml@refs/heads/main$' \
    --certificate-oidc-issuer https://token.actions.githubusercontent.com \
    meta-g-link-direct-<version>-windows-x64.zip
  ```

While release archives are cryptographically signed via Sigstore, individual executables are not yet Windows Authenticode-signed or Apple-notarized (Windows SmartScreen or macOS Gatekeeper may warn on first run).

## Security Architecture and Scope

### What Users Can Expect

- **Standard, non-custom cryptography:** All HTTPS setup traffic enforces **TLS 1.3 minimum** through the OS stack (WinHTTP on Windows, libcurl/OpenSSL on Linux, native `NSURLSession` on macOS) with full certificate verification. AirShield sessions use **ECDH P-256**, **HKDF-SHA256**, **AES-256-CBC + HMAC-SHA256** (Encrypt-then-MAC with constant-time tag checks), and **ECDSA P-256** through Windows CNG or pinned Mbed TLS 3.6 LTS. Zero weak cryptographic algorithms (no MD5, SHA-1, RC4, or TLS < 1.3).
- **OS-sealed credential storage:** Owner keys and optional imported app tokens are sealed with Windows DPAPI, Linux Secret Service (`libsecret` / Flatpak Secret portal), or macOS Login Keychain, with no plaintext fallback.
- **Hardened, bounds-checked protocol parsing:** All untrusted inputs from Bluetooth RFCOMM, Wi-Fi TCP, HEVC/AAC frames, protobuf, DataX, JSON, and Meta setup responses use explicit bounds checks and are continuously verified with ASan, UBSan, `libFuzzer`, CodeQL (`security-extended`), `clang-tidy`, `Cppcheck`, and `Semgrep`.
- **No telemetry and local-only streaming:** Meta is contacted only during one-time setup. Streaming never touches the internet. See [PRIVACY.md](PRIVACY.md).

### Known Gaps and Residual Risk

These items are already tracked and do not require a new vulnerability report:

- **Glasses trust signature verification:** The computer does not yet verify the glasses' own trust signature during the AirShield handshake.
- **Unsigned release binaries:** Release binaries are not yet Authenticode-signed or Apple-notarized (macOS binaries use ad-hoc signing so macOS can launch them).
- **Public Meta AI app client tokens:** The setup tool includes the Meta AI app's two public client tokens on purpose; they identify the app, not a user or device (see [AGENTS.md](AGENTS.md), revision 3).
- **Compromised user account or host:** Any process running as the same local user with access to the unlocked OS keyring/DPAPI session, or as administrator/root, can access secrets sealed to that user account.

## Security Documentation

- [Security Assurance Case and Threat Model](docs/security/assurance-case.md)
- [OpenSSF Best Practices and Scorecard Ledger](docs/security/openssf-best-practices.md)
- [Privacy Policy](PRIVACY.md)
- [Project Governance](GOVERNANCE.md)
