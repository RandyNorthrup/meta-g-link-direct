# OpenSSF Best Practices (Passing · Silver · Gold) and Scorecard Ledger

This document maps **Meta G Link Direct** honestly against the [OpenSSF Best Practices Badge](https://www.bestpractices.dev/) criteria (Passing, Silver, Gold) and the [OpenSSF Scorecard](https://scorecard.dev/) automated supply-chain security checks.

Every criterion below is backed by direct, verifiable repository evidence. Criteria that require multiple independent human maintainers or actions not yet completed are explicitly marked **Unmet**.

---

## OpenSSF Scorecard Checks

Published continuously via [`.github/workflows/scorecard.yml`](../../.github/workflows/scorecard.yml) to GitHub Code Scanning SARIF and [`scorecard.dev`](https://scorecard.dev/viewer/?uri=github.com/RandyNorthrup/meta-g-link-direct) (live score **`7.3 / 10`** on `main`):

| Scorecard Check | Score / Posture | Evidence |
| :--- | :---: | :--- |
| `Binary-Artifacts` | `10/10` | Zero compiled binaries tracked in git; all binaries and platform bundles are built from source |
| `Branch-Protection` | `8/10` | `Protect main` ruleset (`deletion`, `non_fast_forward`, pull request review + `CODEOWNERS` + dismiss stale reviews + last-push approval + conversation resolution, 10 required CI status checks, CodeQL scanning rule) + `Protect release tags` (`refs/tags/v*`) |
| `CI-Tests` | `10/10` | Continuous CI across [`.github/workflows/quality.yml`](../../.github/workflows/quality.yml), [`.github/workflows/platforms.yml`](../../.github/workflows/platforms.yml), [`.github/workflows/fuzz.yml`](../../.github/workflows/fuzz.yml), and [`.github/workflows/coverage.yml`](../../.github/workflows/coverage.yml) |
| `CII-Best-Practices` | `7/10` (**Silver**) | Live **Silver** badge ([project #18502](https://www.bestpractices.dev/projects/18502): Passing `100%`, Silver `100%`, Gold `87%`, `287%` tiered) linked from [`README.md`](../../README.md) |
| `Code-Review` | `0/10` (single maintainer) | PR review workflow, [`.github/CODEOWNERS`](../../.github/CODEOWNERS), and checklist in [`CONTRIBUTING.md`](../../CONTRIBUTING.md#pull-request-and-code-review-standards); two-person review activates with a second maintainer |
| `Dangerous-Workflow` | `10/10` | Zero findings under `actionlint` (with `shellcheck`) and `zizmor --no-progress --pedantic` in CI and local `lint:workflow` (with `workflow-security` fault-injection red drill) |
| `Dependency-Update-Tool` | `10/10` | [`.github/dependabot.yml`](../../.github/dependabot.yml) covering `npm` and `github-actions` weekly with 7-day cooldown |
| `Fuzzing` | `10/10` | Four `libFuzzer` harnesses (`LLVMFuzzerTestOneInput`) in [`tests/fuzz/`](../../tests/fuzz/) executed with ASan + UBSan via [`.github/workflows/fuzz.yml`](../../.github/workflows/fuzz.yml) |
| `License` | `10/10` | Standard OSI-approved GNU AGPL-3.0 [`LICENSE`](../../LICENSE) |
| `Maintained` | `0/10` (< 90d repo) | Active development and releases (`0.1.0`–`0.5.2`); Scorecard requires repository age `>= 90` days |
| `Packaging` | `-1` (N/A) | Cross-platform release bundles packaged via `scripts/Invoke-Project.ps1 package`, `scripts/package-unix.sh`, and [`.github/workflows/platforms.yml`](../../.github/workflows/platforms.yml) |
| `Pinned-Dependencies` | `10/10` | 40-char commit SHAs on all GitHub Actions, `@sha256:` pinned containers, SHA-256 verified downloads (`dependencies.lock.json`, `gitleaks`, `actionlint`, `zizmor`, `osv-scanner`, OBS macOS DMGs), and `package-lock.json` |
| `SAST` | `7/10` (`0` alerts) | Explicit pinned [`.github/workflows/codeql.yml`](../../.github/workflows/codeql.yml) (`actions` + `c-cpp`, `security-extended`, `0` open alerts), plus local `clang-tidy`, `Cppcheck`, `Semgrep`, `PSScriptAnalyzer`, and CI `zizmor`/`actionlint` |
| `Security-Policy` | `10/10` | [`SECURITY.md`](../../SECURITY.md) with active GitHub Private Vulnerability Reporting and 48h/7d/30–90d response SLAs |
| `Signed-Releases` | `1/10` (rising) | Keyless Sigstore `cosign` bundles (`*.sigstore.json`), `SHA256SUMS`, and GitHub SLSA provenance attestations via [`.github/workflows/release-sign.yml`](../../.github/workflows/release-sign.yml) (live on `v0.5.2`; rises over the next 4 signed releases) |
| `Token-Permissions` | `10/10` | Top-level `permissions: {}` on every workflow with minimal documented per-job permissions |
| `Vulnerabilities` | `10/10` | `osv-scanner` and `npm audit --audit-level=moderate` clean in CI and local `security:audit` (with `dependency-npm` and `dependency-osv` fault-injection red drills) |

---

## OpenSSF Best Practices Criteria

### Passing (100%)

- **Basics:** Clear project description in [`README.md`](../../README.md), OSI-approved GNU AGPL-3.0 [`LICENSE`](../../LICENSE), public issue tracker and [`SUPPORT.md`](../../SUPPORT.md), [`CONTRIBUTING.md`](../../CONTRIBUTING.md), user & developer documentation (`README.md`, [`docs/DEVELOPMENT.md`](../DEVELOPMENT.md), [`PRIVACY.md`](../../PRIVACY.md)), HTTPS-only GitHub hosting, English documentation, actively maintained.
- **Change Control:** Public Git repository on GitHub with interim commits, SemVer 2.0.0 versioning (`CMakeLists.txt`), `vX.Y.Z` tags, Keep-a-Changelog [`CHANGELOG.md`](../../CHANGELOG.md), release notes identifying security fixes.
- **Reporting:** Public issue tracker, private vulnerability reporting via GitHub Security Advisories documented in [`SECURITY.md`](../../SECURITY.md) with 48h acknowledgment and <= 7d triage SLAs.
- **Quality:** Automated cross-platform CMake/Ninja builds (`windows`, `portable`, `linux-native`, `linux-flatpak`, `macos`), CTest + Pester automated test suites running continuously in CI and locally, strict compiler warnings as errors (`/W4 /WX /analyze`, `-Wall -Wextra -Wpedantic -Werror`), test policy for new features and bug fixes in [`CONTRIBUTING.md`](../../CONTRIBUTING.md).
- **Security:** Standard platform/pinned cryptography only (Windows CNG, Mbed TLS 3.6 LTS, WinHTTP / Linux libcurl / macOS `NSURLSession` with TLS 1.3 minimum), zero weak algorithms, OS-sealed credential storage (DPAPI, Secret Service, Keychain), zero known unpatched CVEs (`osv-scanner`, `npm audit`), zero leaked secrets (`gitleaks`), private security disclosure process.
- **Analysis:** Multiple static analysis tools (`CodeQL`, `clang-tidy`, `Cppcheck`, `Semgrep`, `PSScriptAnalyzer`, `actionlint`, `zizmor`, `jscpd`) and dynamic memory-safety analysis (`ASan`, `UBSan`, `libFuzzer`) run before every release and continuously on `main`.

### Silver (100%)

- **Governance & Process:** [`GOVERNANCE.md`](../../GOVERNANCE.md), [`MAINTAINERS.md`](../../MAINTAINERS.md), [`CODE_OF_CONDUCT.md`](../../CODE_OF_CONDUCT.md), DCO 1.1 `Signed-off-by:` in [`CONTRIBUTING.md`](../../CONTRIBUTING.md), coding & security standards in [`CONTRIBUTING.md`](../../CONTRIBUTING.md) and [`AGENTS.md`](../../AGENTS.md), and planned milestones / non-goals in [`PROJECT_BRIEF.md`](../../PROJECT_BRIEF.md) and [`PLAN.md`](../../PLAN.md).
- **Documentation & Accessibility:** Documented installation/uninstall/forget flows on Windows, Linux, and macOS (`README.md`), explicit external CLI & obs-websocket interfaces (`docs/DEVELOPMENT.md`, `README.md`), explicit security expectations & known gaps (`SECURITY.md`), and keyboard/screen-reader accessibility acceptance criteria (`PROJECT_BRIEF.md`, `reports/ACCESSIBILITY_AND_QUALITY_VERIFICATION.md`).
- **Security Assurance & Dependencies:** Formal 7-boundary threat model, cryptographic inventory, and December 2026 security review record in [`docs/security/assurance-case.md`](assurance-case.md); pinned dependencies (`dependencies.lock.json`, `package-lock.json`, `THIRD_PARTY_NOTICES.md`) verified by SHA-256 and scanned by `osv-scanner` and `npm audit`.
- **Testing & Analysis:** Continuous ASan + UBSan + `libFuzzer` on untrusted protocol/parser boundaries, LLVM line and branch coverage (`coverage.yml`), and 28 automated fault-injection red drills (`scripts/Invoke-Project.ps1`, `reports/red-drills.json`).

### Gold (Live `87%` — `20 / 23` Criteria Met on [Project #18502](https://www.bestpractices.dev/projects/18502))

| Gold Criterion | Status | Evidence / Honest Gap |
| :--- | :---: | :--- |
| `achieve_silver` | **Met** | OpenSSF Best Practices Silver badge (`100%`) earned on [project #18502](https://www.bestpractices.dev/projects/18502) |
| `copyright_per_file` | **Met** | `SPDX-FileCopyrightText` header in 100% of owned source, header, script, and workflow files (verified in CI `quality.yml`) |
| `license_per_file` | **Met** | `SPDX-License-Identifier: AGPL-3.0-only` header in 100% of owned source, header, script, and workflow files (verified in CI `quality.yml`) |
| `repo_distributed` | **Met** | Distributed Git repository hosted on GitHub |
| `small_tasks` | **Met** | Open starter issues labeled `good first issue`, linked from [`CONTRIBUTING.md`](../../CONTRIBUTING.md) |
| `require_2FA` | **Met** | GitHub enforces 2FA for repository maintainers |
| `code_review_standards` | **Met** | Documented PR and code-review checklist in [`CONTRIBUTING.md`](../../CONTRIBUTING.md#pull-request-and-code-review-standards) |
| `test_invocation` | **Met** | Standard invocations (`cmake --preset portable && ctest --preset portable`, `scripts/Invoke-Project.ps1 quality`) documented in [`CONTRIBUTING.md`](../../CONTRIBUTING.md) and [`docs/DEVELOPMENT.md`](../DEVELOPMENT.md) |
| `test_continuous_integration` | **Met** | Multi-workflow GitHub Actions CI (`quality.yml`, `platforms.yml`, `codeql.yml`, `fuzz.yml`, `coverage.yml`, `scorecard.yml`) on push and PR |
| `test_statement_coverage90` | **Met (`98.89%`)** | **`1,696 / 1,715` lines (`98.89%`)** across `src/protocol` + `include/mgl` verified by [`.github/workflows/coverage.yml`](../../.github/workflows/coverage.yml) (`llvm-cov`, enforced at `>= 90%` in CI) |
| `test_branch_coverage80` | **Met (`90.74%`)** | **`666 / 734` branches (`90.74%`)** across `src/protocol` + `include/mgl` verified by [`.github/workflows/coverage.yml`](../../.github/workflows/coverage.yml) (`llvm-cov --show-branch-summary`, enforced at `>= 80%` in CI) |
| `crypto_used_network` / `crypto_tls12` | **Met** | TLS 1.3 minimum enforced on all HTTPS setup traffic (`WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_3` on Windows, `CURL_SSLVERSION_TLSv1_3` on Linux, `NSURLSession` `tls_protocol_version_TLSv13` on macOS); local streaming uses ECDH P-256 + HKDF-SHA256 + AES-256-CBC + HMAC-SHA256 over Bluetooth and WPA2 Wi-Fi |
| `hardened_site` | **Met** | Project site and downloads hosted exclusively on GitHub over HTTPS with HSTS, CSP, `X-Content-Type-Options`, and `X-Frame-Options` |
| `security_review` | **Met** | December 2026 7-boundary security review recorded in [`docs/security/assurance-case.md`](assurance-case.md#6-security-review-record-december-2026) |
| `hardening` | **Met** | MSVC `/GS /guard:cf /DYNAMICBASE /NXCOMPAT /HIGHENTROPYVA`; GCC/Clang `-fstack-protector-strong`, hidden plugin symbol visibility, Linux `-z relro -z now -z noexecstack` |
| `dynamic_analysis` / `dynamic_analysis_enable_assertions` | **Met** | Clang `ASan + UBSan` (`-fno-sanitize-recover=all`), MSVC `ASan` (`test:asan`), and 4 `libFuzzer` targets in [`tests/fuzz/`](../../tests/fuzz/) running in Debug/assertion-enabled builds |
| `build_reproducible` | **Met** | Deterministic Linux native builds (`-ffile-prefix-map`, `-Wl,--build-id=none`, `SOURCE_DATE_EPOCH`, sorted `tar`, `gzip -n`) verified bit-for-bit identical across two independent source/build directory depths and different timestamps by [`.github/workflows/reproducible.yml`](../../.github/workflows/reproducible.yml) (run `50959506226`) |
| `bus_factor` (`>= 2` maintainers) | **Unmet (Single Maintainer)** | Emergency continuity plan and co-maintainer onboarding path documented in [`GOVERNANCE.md`](../../GOVERNANCE.md) and [`MAINTAINERS.md`](../../MAINTAINERS.md); requires onboarding a second independent maintainer |
| `contributors_unassociated` (`>= 2`) | **Unmet (Single Maintainer)** | Open contributor guidelines and `good first issue` tasks ready; requires a second unassociated significant contributor |
| `two_person_review` (`>= 50%` PRs) | **Unmet (Single Maintainer)** | Policy ready in [`GOVERNANCE.md`](../../GOVERNANCE.md); activates when a second independent maintainer joins |
| `secure_2FA` (`SHOULD`) | **Unmet (`SHOULD`)** | Hardware/cryptographic-only 2FA enforcement tracked for multi-maintainer onboarding |
