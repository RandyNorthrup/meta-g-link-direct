# Security, Privacy & OpenSSF

Meta G Link Direct is engineered as a local-first, security-hardened OBS plugin with transparent threat modeling, automated supply-chain security, and an active **OpenSSF Best Practices Silver badge**.

---

## Privacy Guarantees

Full policy: [`PRIVACY.md`](https://github.com/RandyNorthrup/meta-g-link-direct/blob/main/PRIVACY.md)

- **Zero telemetry, zero analytics, zero automatic update checks, zero plugin-managed recordings.**
- **Meta is contacted ONLY during explicit one-time setup** (`accounts.meta.com`, `api.accounts.meta.com`, `ar.graph.meta.com`, `graph.facebook-hardware.com`), strictly over **TLS 1.3 minimum** with OS certificate validation. Normal OBS operation and live streaming make **zero** internet calls.
- **Ephemeral setup login:** Meta's login page runs inside an isolated private browser session (WebView2 InPrivate / WebKitGTK ephemeral / WKWebView non-persistent) deleted immediately when the setup window closes. Your Meta password never passes through plugin code.
- **OS-sealed credential storage (no plaintext fallback):**
  - Windows: DPAPI (`CryptProtectData`, current-user scope) in `%LOCALAPPDATA%\MetaGLinkDirect`
  - Linux (native): desktop Secret Service via `libsecret`
  - Linux (OBS Flatpak): desktop XDG Secret portal inside Flatpak private storage
  - macOS: user Login Keychain
- **Strict log & error redaction:** OBS logs, setup errors, and `MGL_HTTP_DEBUG` never print passwords, owner keys, access tokens, login codes, Wi-Fi passphrases, device serials, MAC addresses, raw bodies, or `Proxy-Status` client-IP parameters (`e_clientaddr`).
- **Two public client tokens:** `include/mgl/provision.hpp` embeds the Meta AI Android app's two public client tokens (`AGENTS.md` rev 3) so users do not need a manual token step. They identify the Meta AI app, not any person or device, ship in every copy of the app, and can be overridden with `--import-tokens`.

---

## Trust Boundaries & Cryptography

Full assurance case: [`docs/security/assurance-case.md`](https://github.com/RandyNorthrup/meta-g-link-direct/blob/main/docs/security/assurance-case.md)

```mermaid
flowchart LR
    Meta["Meta Setup Endpoints<br/>(HTTPS · TLS 1.3 min)"]
    Glasses["Ray-Ban Meta Glasses<br/>(BT RFCOMM + 2.4 GHz SoftAP)"]
    Parsers["Bounds-Checked C++20 Parsers<br/>(std::span · ASan · UBSan · libFuzzer)"]
    Crypto["AirShield & OS Crypto<br/>(CNG / pinned Mbed TLS 3.6.7)"]
    Store["OS Sealed Credential Store<br/>(DPAPI / libsecret / Keychain)"]
    Plugin["Unprivileged OBS Plugin<br/>(C17 ABI + C++20 Core)"]
    Helper["macOS Helper App<br/>(Private local socket)"]

    Meta -- "One-time setup<br/>TLS 1.3 + OAuth state" --> Parsers
    Glasses -- "Untrusted wireless frames" --> Parsers
    Parsers --> Crypto
    Crypto --> Plugin
    Store -- "User-sealed owner key" --> Plugin
    Plugin -- "macOS IPC" --> Helper
```

### Cryptographic Inventory (Zero Weak or Custom Algorithms)

| Purpose | Algorithm / Standard | Provider |
| :--- | :--- | :--- |
| Meta setup HTTPS | **TLS 1.3 minimum** (`WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_3` / `CURL_SSLVERSION_TLSv1_3` / `tls_protocol_version_TLSv13`) | Windows WinHTTP / Linux libcurl + OpenSSL / macOS `NSURLSession` |
| AirShield key agreement | **ECDH P-256** (`secp256r1`) | Windows CNG (`bcrypt`) / Mbed TLS 3.6.7 LTS |
| AirShield key derivation | **HKDF-SHA256** | Windows CNG / Mbed TLS 3.6.7 LTS |
| AirShield frame protection | **AES-256-CBC + HMAC-SHA256** (Encrypt-then-MAC, constant-time verify) | Windows CNG / Mbed TLS 3.6.7 LTS |
| Owner trust proof | **ECDSA P-256** (SHA-256 channel binding, canonical low-S) | Windows CNG / Mbed TLS 3.6.7 LTS |
| SoftAP passphrases & nonces | OS CSPRNG (`BCryptGenRandom` / CTR-DRBG) with unbiased rejection sampling (20 chars) | Windows CNG / Mbed TLS 3.6.7 LTS |

---

## Verifying Official Releases

Since `v0.5.2`, every published GitHub release automatically attaches `.sha256` files, a unified `SHA256SUMS`, keyless **Sigstore `cosign` bundles** (`*.sigstore.json`), and **GitHub SLSA build-provenance attestations** via [`.github/workflows/release-sign.yml`](https://github.com/RandyNorthrup/meta-g-link-direct/blob/main/.github/workflows/release-sign.yml):

```powershell
# 1. Windows SHA-256 checksum
Get-FileHash .\meta-g-link-direct-<version>-windows-x64.zip -Algorithm SHA256
```

```bash
# 1. Linux / macOS SHA-256 checksum
shasum -a 256 --check meta-g-link-direct-<version>-<platform>.tar.gz.sha256

# 2. GitHub SLSA build-provenance attestation (works on all platforms)
gh attestation verify meta-g-link-direct-<version>-windows-x64.zip --repo RandyNorthrup/meta-g-link-direct

# 3. Standalone keyless Sigstore cosign bundle verification
cosign verify-blob \
  --bundle meta-g-link-direct-<version>-windows-x64.zip.sigstore.json \
  --certificate-identity-regexp '^https://github\.com/RandyNorthrup/meta-g-link-direct/\.github/workflows/release-sign\.yml@refs/heads/main$' \
  --certificate-oidc-issuer https://token.actions.githubusercontent.com \
  meta-g-link-direct-<version>-windows-x64.zip
```

---

## OpenSSF Best Practices, Scorecard & Continuous CI Security

Full ledger: [`docs/security/openssf-best-practices.md`](https://github.com/RandyNorthrup/meta-g-link-direct/blob/main/docs/security/openssf-best-practices.md)

| Program / Workflow | Live Posture | Details |
| :--- | :---: | :--- |
| **OpenSSF Best Practices** | **Silver (`#18502`)** | **Passing `100%` · Silver `100%` · Gold `87%`** (`287%` tiered) — [live badge page](https://www.bestpractices.dev/projects/18502). Remaining 3 Gold criteria (`bus_factor >= 2`, `contributors_unassociated >= 2`, `two_person_review`) and `secure_2FA` (`SHOULD`) are single-maintainer structural limits marked honestly as Unmet. |
| **OpenSSF Scorecard** | **`7.3 / 10`** | [Live Scorecard report](https://scorecard.dev/viewer/?uri=github.com/RandyNorthrup/meta-g-link-direct) (`10/10` on `Binary-Artifacts`, `CI-Tests`, `Dangerous-Workflow`, `Dependency-Update-Tool`, `Fuzzing`, `License`, `Pinned-Dependencies`, `Security-Policy`, `Token-Permissions`, `Vulnerabilities`; `Branch-Protection 8/10`; `CII-Best-Practices 7/10`). |
| **CodeQL (`codeql.yml`)** | **`0` open alerts** | `actions` + `c-cpp` (`security-extended` query suite) on every push, PR, and weekly schedule. |
| **Fuzzing (`fuzz.yml`)** | **4 harnesses green** | `libFuzzer` + ASan + UBSan (`tests/fuzz/`) covering SDU, DataX, `BufferedTransport`, protobuf, stream control, HEVC, JSON, encoding, addresses, `PlayoutClock`, and `battery::Publisher`. |
| **Coverage (`coverage.yml`)** | **`98.89%` / `90.74%`** | Clang/LLVM source-based coverage (`1,696 / 1,715` lines, `666 / 734` branches across `src/protocol` + `include/mgl`), enforced in CI at `>= 90%` line / `>= 80%` branch. |
| **Reproducible Builds (`reproducible.yml`)** | **Bit-for-bit verified** | Verifies identical SHA-256 digests for Linux native `meta-g-link-direct.so`, `meta-g-link-probe`, `meta-g-link-setup`, and `.tar.gz` across independent source/build directory depths and timestamps (`-ffile-prefix-map`, `-Wl,--build-id=none`, `SOURCE_DATE_EPOCH`, sorted `tar`, `gzip -n`). |
| **Quality & Supply Chain (`quality.yml`)** | **Green on `main`** | Top-level `permissions: {}`, 40-char pinned action SHAs, `@sha256:` containers, `actionlint` + `shellcheck`, `zizmor --pedantic`, `osv-scanner`, `npm audit`, `gitleaks` (dir + full history), `jscpd` (`0` clones), `clang-format`, SPDX header check across all owned files, and Dependabot with 7-day cooldown. |
| **Branch & Tag Rulesets** | **Enforced** | `Protect main` (PR + `CODEOWNERS`, 10 required status checks, CodeQL gate, no force push/delete) and `Protect release tags` (`refs/tags/v*`). |

---

## Reporting a Vulnerability

**Never open a public GitHub issue for a security vulnerability.**

Use GitHub Private Vulnerability Reporting:
- **Portal:** https://github.com/RandyNorthrup/meta-g-link-direct/security/advisories/new
- **Response SLAs (`SECURITY.md`):** acknowledgment within **48 hours**, triage & severity within **7 calendar days**, remediation target **30 days** (Critical/High) with a **90-day** maximum coordinated disclosure window.
