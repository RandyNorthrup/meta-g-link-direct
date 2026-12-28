# Security Assurance Case and Threat Model

This document presents the security assurance case, trust boundaries, cryptographic inventory, continuous verification matrix, and security review record for **Meta G Link Direct**, aligned with the OpenSSF Best Practices Badge (Passing, Silver, and Gold `assurance_case` and `security_review` criteria).

## 1. Security Objectives and Top-Level Claims

Meta G Link Direct connects Ray-Ban Meta smart glasses directly to OBS Studio over local Bluetooth RFCOMM and a short-range glasses-hosted 2.4 GHz Wi-Fi network without a phone bridge, media relay, virtual camera driver, or hosted backend.

| ID | Security Claim | Enforcement Mechanism |
| :--- | :--- | :--- |
| **C1** | **Memory-Safe, Bounds-Checked Untrusted Input Parsing** | All protocol parsers (`sdu`, `protobuf`, `datax`, `stream`, `hevc`, `json`, `encoding`, `address`, `buffered_transport`) use `std::span` views, explicit bounds and depth checks (e.g., JSON nesting limit 128, 14-bit DataX length cap, strict protobuf truncation/group rejection), compiled with `/W4 /WX` (`/analyze` on C files) or `-Wall -Wextra -Wpedantic -Werror`, hardened with stack protectors and ASLR/DEP/RELRO, and verified continuously under ASan, UBSan, and `libFuzzer`. |
| **C2** | **Standard Cryptography and TLS 1.3 Minimum** | Zero custom cryptographic primitives. Setup HTTPS enforces **TLS 1.3 minimum** (`WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_3` on Windows, `CURL_SSLVERSION_TLSv1_3` on Linux, `NSURLSession` `tls_protocol_version_TLSv13` on macOS) with OS certificate validation. AirShield session crypto uses **ECDH P-256**, **HKDF-SHA256**, **AES-256-CBC + HMAC-SHA256** (Encrypt-then-MAC with constant-time tag verification before decryption), and **ECDSA P-256** (canonical low-S) over Windows CNG (`bcrypt`) or pinned Mbed TLS 3.6 LTS (`dependencies.lock.json`). |
| **C3** | **OS-Sealed Credential Storage and Strict Redaction** | Owner keys and optional imported app tokens are sealed to the current user via Windows DPAPI, Linux Secret Service (`libsecret` / Flatpak XDG Secret portal), or macOS Login Keychain, with no plaintext fallback. Setup error messages, `MGL_HTTP_DEBUG` traces, and OBS logs strictly redact credentials, tokens, login codes, Wi-Fi passphrases, serials, raw bodies, and `Proxy-Status` client-IP parameters (`e_clientaddr`). |
| **C4** | **Least-Privilege Runtime and Process Separation** | The OBS plugin runs entirely as the unprivileged user with no shell execution (`system`/`std::system` banned by `.semgrep.yml`). One-time Meta sign-in runs in a short-lived ephemeral private webview whose profile is deleted on close. On macOS, Bluetooth and CoreWLAN permissions are isolated in `Meta G Link Helper` communicating over a private user-owned local socket. |
| **C5** | **Local-Only Streaming and Zero Telemetry** | Meta endpoints are contacted solely during explicit one-time setup. Normal OBS operation and media streaming make zero internet calls, emit no telemetry or update checks, and record no plugin-managed media. |
| **C6** | **Pinned, Integrity-Checked Supply Chain and Automated Gates** | Every downloadable build dependency (`obs`, `webview2`, `mbedtls`, `cppcheck`) is SHA-256 verified in `dependencies.lock.json`; every GitHub Action is pinned to a 40-char commit SHA; containers are pinned by `@sha256:`; every workflow enforces `permissions: {}` at top level and passes `actionlint`, `zizmor --pedantic`, `CodeQL`, `Scorecard`, `gitleaks`, `osv-scanner`, `npm audit`, and 28 fault-injection red drills. |

---

## 2. Trust Boundaries and Attack Surfaces

```mermaid
flowchart LR
    Meta["Meta Setup Endpoints\n(HTTPS / TLS 1.3 only)"]
    Glasses["Ray-Ban Meta Glasses\n(Bluetooth RFCOMM +\n2.4 GHz SoftAP TCP)"]
    Parsers["Bounds-Checked C++20 Parsers\n(SDU, DataX, Protobuf, JSON,\nHEVC, Stream; ASan/UBSan/libFuzzer)"]
    Crypto["AirShield & OS Crypto\n(CNG / pinned Mbed TLS 3.6\nECDH P-256, AES-256-CBC, HMAC-SHA256)"]
    Store["OS Sealed Credential Store\n(DPAPI / libsecret / Keychain)"]
    Plugin["Unprivileged OBS Plugin\n(C17 ABI + C++20 MediaSession\n+ OBS FFmpeg decode)"]
    Helper["macOS Helper App\n(Private local socket;\nBluetooth + CoreWLAN only)"]

    Meta -- "One-time setup\nTLS 1.3 + OAuth state" --> Parsers
    Glasses -- "Untrusted wireless frames" --> Parsers
    Parsers --> Crypto
    Crypto --> Plugin
    Store -- "User-sealed owner key" --> Plugin
    Plugin -- "macOS Wi-Fi/RFCOMM IPC" --> Helper
```

### Boundary Analysis

1. **Untrusted Wireless Frames (Bluetooth RFCOMM & Glasses Wi-Fi TCP):**
   - *Threats:* Malformed SDU prefixes, oversized DataX headers, split-frame boundary truncation, deeply nested or truncated protobufs, malformed HEVC SPS bitstreams, negative/overflowing timestamps, memory corruption.
   - *Controls:* `mgl_protocol` validates every length before slicing (`std::span`), rejects invalid prefixes/protobuf groups/truncation explicitly rather than skipping, caps SDU size (`MaximumSduSize = 16387`), verifies AirShield HMAC-SHA256 in constant time before decrypting, and is tested under ASan, UBSan, and 4 `libFuzzer` harnesses.
2. **Meta Setup HTTPS and OAuth Redirect Boundary:**
   - *Threats:* TLS downgrade / MITM, OAuth CSRF / code injection from a foreign login tab, leaked secrets or client IP addresses (`Proxy-Status: e_clientaddr`) in error dialogs or debug logs, persistent browser cookies.
   - *Controls:* TLS 1.3 enforced on WinHTTP (Windows), libcurl (Linux), and native `NSURLSession` (macOS) with OS certificate validation; cryptographic random OAuth `state` parameter validated strictly (`login-state` red drill); private ephemeral WebView profile deleted on window close; `readHardwareReply` strips `Proxy-Status` and `Content-Type` parameters and emits only status codes, byte lengths, and Meta error fields (`hardware-reply-redaction` red drill).
3. **Glasses-Hosted Wi-Fi Link:**
   - *Threats:* Unauthorized peer joining the glasses' SoftAP, credential reuse across sessions, lingering Wi-Fi profiles, routing hijack of the host's internet adapter.
   - *Controls:* Fresh 20-character WPA2 passphrase generated via OS CSPRNG with unbiased rejection sampling (`mgl::crypto::randomText`) per session; temporary Wi-Fi profile/NetworkManager connection removed on disconnect; explicit adapter selection respects user choice and refuses silent fallback to another adapter if unplugged; no host network reconfiguration as a setup side effect.
4. **Sealed Identity Storage:**
   - *Threats:* Plaintext owner key exposure on disk, secret leakage in logs or crash dumps, cross-user access.
   - *Controls:* Encrypted solely via OS user-bound protection (DPAPI, Secret Service / XDG Secret portal, Login Keychain); zero plaintext fallback; forget action deletes stored identity cleanly; `gitleaks` scans working tree and complete Git history.
5. **OBS Plugin C17 ABI and FFmpeg Media Decode:**
   - *Threats:* Symbol collision between static Mbed TLS and OBS's own TLS/crypto libraries, invalid FFmpeg bitstream decode, C ABI misuse or memory leaks on source lifecycle.
   - *Controls:* All C files (`src/plugin/*.c`) compiled at `/W4 /WX /analyze` (Windows) or `-Wall -Wextra -Wpedantic -Werror` (Linux/macOS); Linux/macOS hide all non-OBS symbols (`C_VISIBILITY_PRESET hidden`, `--exclude-libs,ALL`, `-z,defs`) and CI verifies `nm -D` exports zero `mbedtls` symbols; FFmpeg handles wrapped in RAII (`ffmpeg_handles.hpp`).
6. **Installer and Platform Helper Boundary:**
   - *Threats:* Arbitrary path writes, hardcoded drive letters, unintended elevation, macOS IPC spoofing.
   - *Controls:* Windows installer resolves all paths via `Get-KnownFolder` (verified by `installer-drive-letter` drill), supports `-WhatIf` dry runs (verified by `whatif-guard` drill), requests elevation only when target directories require it, and never restarts an active OBS process; macOS helper communicates over a per-user private socket and ad-hoc signs bundles for local execution.
7. **Build and CI/CD Supply Chain:**
   - *Threats:* Compromised third-party action tags, unverified dependency downloads, excessive workflow token privileges, unreviewed pushes to `main` or release tags.
   - *Controls:* All GitHub Actions pinned by 40-char commit SHAs; container images pinned by `@sha256:`; all external archives/tools verified by SHA-256; top-level `permissions: {}` on every workflow; `actionlint`, `zizmor --pedantic`, `CodeQL` (`actions` + `c-cpp` `security-extended`), `OpenSSF Scorecard`, `osv-scanner`, `npm audit`, and `Dependabot` with 7-day cooldown; tag protection on `v*` and branch protection on `main`.

---

## 3. Cryptographic Inventory and Agility

| Purpose | Algorithm / Protocol | Provider | Weak Algorithms |
| :--- | :--- | :--- | :--- |
| Meta setup HTTPS transport | TLS 1.3 minimum (`WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_3` / `CURL_SSLVERSION_TLSv1_3` / `tls_protocol_version_TLSv13`) | Windows WinHTTP / Linux libcurl + OpenSSL / macOS native `NSURLSession` | None (TLS < 1.3 rejected) |
| AirShield key agreement | ECDH over NIST P-256 (`secp256r1`) | Windows CNG (`bcrypt`) / Mbed TLS 3.6.7 LTS | None |
| AirShield key derivation | HKDF-SHA256 | Windows CNG / Mbed TLS 3.6.7 LTS | None |
| AirShield frame protection | AES-256-CBC + HMAC-SHA256 (Encrypt-then-MAC, constant-time verify) | Windows CNG / Mbed TLS 3.6.7 LTS | None |
| Owner trust proof | ECDSA P-256 (SHA-256 channel binding, canonical low-S) | Windows CNG / Mbed TLS 3.6.7 LTS | None |
| Session Wi-Fi passphrase & nonces | OS CSPRNG (`BCryptGenRandom` / Mbed TLS CTR-DRBG) + rejection sampling | Windows CNG / Mbed TLS 3.6.7 LTS | None |
| Identity sealing at rest | DPAPI (Windows), Secret Service / XDG portal (Linux), Keychain (macOS) | Operating system | None |

**Crypto agility:** Cryptographic operations are isolated behind `include/mgl/crypto.hpp` with swappable platform backends (`src/windows/crypto.cpp`, `src/posix/crypto_mbedtls.cpp`). Transport TLS cipher negotiation delegates entirely to OS/OpenSSL libraries updated by the OS vendor. The AirShield suite is fixed by the Ray-Ban Meta glasses firmware protocol; no deprecated or weak algorithms (MD5, SHA-1, DES, RC4, ECB) are used anywhere in the project.

---

## 4. Known Gaps and Residual Risks

1. **Glasses trust signature not yet verified:** During the AirShield handshake, the PC proves its owner key to the glasses, but does not yet verify the glasses' certificate/signature back to the PC. Tracked openly in `SECURITY.md` and `README.md`.
2. **No OS binary code-signing or notarization yet:** Release archives ship with `.sha256` checksums, `SHA256SUMS`, keyless Sigstore `cosign` signature bundles (`*.sigstore.json`), and GitHub SLSA build-provenance attestations (`.github/workflows/release-sign.yml`), but individual executables are not yet Authenticode-signed or Apple Developer ID notarized.
3. **Single-maintainer operational bus factor:** Currently maintained by one human maintainer with an emergency continuity plan documented in `GOVERNANCE.md`.

---

## 5. Continuous Verification Matrix

| Verification Layer | Tooling / Configuration | Cadence |
| :--- | :--- | :--- |
| **Compiler warnings & hardening** | MSVC `/W4 /WX /analyze /GS /guard:cf /DYNAMICBASE /NXCOMPAT /HIGHENTROPYVA`; GCC/Clang `-Wall -Wextra -Wpedantic -Werror -fstack-protector-strong -D_FORTIFY_SOURCE=2` + Linux `-Wl,-z,relro,-z,now` | Every push, PR & local build |
| **C/C++ SAST & Dead Code** | `CodeQL` (`c-cpp` + `actions`, `security-extended`), `clang-tidy` (strict preset, warnings as errors), `Cppcheck` (`--enable=all --check-level=exhaustive`), `Semgrep` (`.semgrep.yml`), `jscpd` (`threshold: 0`) | Every push, PR, weekly & local `quality` |
| **Workflow & Script Linting** | `actionlint`, `zizmor --pedantic`, `PSScriptAnalyzer` | Every push, PR & local `quality` |
| **Secrets & Supply Chain** | `gitleaks` (dir + full git history), `osv-scanner`, `npm audit --audit-level=moderate`, `OpenSSF Scorecard`, `Dependabot` (7-day cooldown) | Every push, PR, weekly & local `quality` |
| **Dynamic Analysis (Sanitizers)** | Clang `ASan + UBSan` (`-fno-sanitize-recover=all`) in CI; MSVC `ASan` locally (`test:asan`) | Every push, PR & local release |
| **Continuous Fuzzing** | 4 `libFuzzer` + ASan + UBSan harnesses (`tests/fuzz/`) covering SDU, DataX, BufferedTransport, Protobuf, Stream, HEVC, JSON, Encoding, Address, Playout, and Battery | Every push, PR & weekly |
| **Coverage Measurement** | Clang/LLVM source-based line & branch coverage (`llvm-cov report --show-branch-summary`) on `src/protocol` + `include/mgl` (`98.89%` line / `90.74%` branch; enforced `>= 90% / >= 80%`) | Every push, PR & weekly |
| **Reproducible Builds** | Bit-for-bit identical Linux native binaries & `.tar.gz` across independent path depths & timestamps (`.github/workflows/reproducible.yml`) | Every push, PR & weekly |
| **Release Signing & Provenance** | Keyless Sigstore `cosign` (`*.sigstore.json`), `SHA256SUMS`, and GitHub SLSA build-provenance attestations (`.github/workflows/release-sign.yml`) | Every published release |
| **Fault-Injection Red Drills** | 28 green → red → exact-restoration → green drills (`scripts/Invoke-Project.ps1`, `reports/red-drills.json`) | Changed drills on `quality`; all 28 on `package` |

---

## 6. Security Review Record (December 2026)

- **Review Date:** December 21, 2026 (completed for `0.5.2` and CI/OpenSSF hardening on `main`).
- **Reviewer:** Lead Maintainer (`@RandyNorthrup`), supported by automated SAST, DAST, fuzzing, and supply-chain verification (`CodeQL` `security-extended`, `Semgrep`, `clang-tidy`, `Cppcheck`, `zizmor --pedantic`, `gitleaks`, `osv-scanner`, `npm audit`, `ASan`/`UBSan`, and `libFuzzer`).
- **Scope Reviewed:** All seven trust boundaries in Section 2, including the `0.5.2` HTTP/TLS 1.3 setup path (`src/windows/http.cpp`, `src/posix/http_curl.cpp`, `src/core/provision.cpp`), AirShield/DataX/protobuf/stream/HEVC/JSON parsers (`src/protocol/`), OS credential stores (`src/windows/identity.cpp`, `src/linux/identity_secret_service.cpp`, `src/macos/identity_keychain.mm`), macOS helper IPC (`src/macos/`), OBS plugin C17 ABI (`src/plugin/`), and CI/CD workflows (`.github/workflows/`).
- **Key Remediations Completed:**
  - Enforced **TLS 1.3 minimum** on all Meta setup HTTPS requests across Windows WinHTTP and POSIX libcurl, resolving the Meta edge `proxygen-bolt` HTTP 403 while hardening transport security against TLS 1.2 downgrade.
  - Added strict redaction of `Proxy-Status` parameters (preventing `e_clientaddr` IP leakage) and `Content-Type` parameters in setup diagnostics, backed by unit tests and the `hardware-reply-redaction` fault-injection red drill.
  - Added compiler/linker hardening flags (`-fstack-protector-strong`, `-D_FORTIFY_SOURCE=2`, `-Wl,-z,relro,-z,now` on Linux; `/GS`, `/guard:cf`, `/DYNAMICBASE`, `/NXCOMPAT`, `/HIGHENTROPYVA` on Windows non-ASan builds).
  - Enabled explicit pinned `CodeQL` (`actions` + `c-cpp`, `security-extended`), `OpenSSF Scorecard`, `libFuzzer` continuous fuzzing (`tests/fuzz/`), Clang/LLVM line & branch coverage, and full CI quality/SAST/SCA checks on `main`, with `Protect main` and `Protect release tags` GitHub rulesets.
- **Outcome:** Zero open Critical, High, or Medium vulnerabilities across all automated scanners; known residual gaps documented transparently in Section 4 and `SECURITY.md`. Next full review scheduled for `0.6.0` (or immediately upon any trust-boundary or glasses-authentication change).
