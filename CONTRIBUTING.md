# Contributing

Thanks for helping. Hardware test reports, bug reports, security reports, documentation fixes, and focused pull requests are all welcome.

Please note that this project follows the [Code of Conduct](CODE_OF_CONDUCT.md). By participating, you agree to uphold it.

## Finding Something to Work On

- **Hardware and compatibility reports:** [reports/CERTIFICATION.md](reports/CERTIFICATION.md) lists every open gap across Windows, Linux (native and Flatpak), macOS (Intel and Apple Silicon), OBS versions, and glasses generations (Ray-Ban Meta Gen 3 is community-verified on Windows 11 / OBS 32.2.2 in [Issue #4](https://github.com/RandyNorthrup/meta-g-link-direct/issues/4); Linux, macOS, and OBS 33 reports on Gen 3 are still welcome). Follow [SUPPORT.md](SUPPORT.md) for what to include and what never to paste.
- **Starter tasks:** Open tasks sized for new contributors are labeled [`good first issue`](https://github.com/RandyNorthrup/meta-g-link-direct/issues?q=is%3Aissue+is%3Aopen+label%3A%22good+first+issue%22).

## Before You Write Code

- For anything larger than a small bug fix, open an issue first so the design and threat-model impact can be agreed.
- Read the product contract in [PROJECT_BRIEF.md](PROJECT_BRIEF.md) and the project rules in [AGENTS.md](AGENTS.md). Core invariants: no phone bridge, media relay, virtual camera driver, or hosted backend; no telemetry or automatic update checks; nothing that reconfigures the user's network or restarts an active OBS session as a side effect.
- Contributions are licensed under the [GNU AGPL-3.0](LICENSE). Keep upstream attribution intact and record any third-party code or protocol sources in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
- Do not add Meta code or binaries, raw protocol captures, raw camera footage, or any user key, token, password, or private address. The only exception is the two public Meta AI app client tokens documented in `AGENTS.md` revision 3.

## Developer Certificate of Origin (DCO 1.1)

Every commit must certify that you have the right to submit the work under the project's license by adding a `Signed-off-by:` trailer (`git commit -s`):

```text
Signed-off-by: Your Name <you@example.com>
```

By signing off a commit, you certify the [Developer Certificate of Origin 1.1](https://developercertificate.org/).

## Coding and Security Standards

- **Languages:** C++20 for all libraries, tools, and tests; C17 only for the small OBS ABI entry point (`src/plugin/*.c`). Keep portable protocol and session logic (`src/protocol/`, `src/core/`) separate from platform backends (`src/windows/`, `src/posix/`, `src/linux/`, `src/macos/`).
- **Safety and ownership:** Use explicit ownership, RAII, bounds-checked parsing, named constants, and explicit error/incomplete/success states. Never use unbounded string copies (`strcpy`, `strcat`, `sprintf`) or shell execution (`system`, `std::system`) in native code; both are enforced by `.semgrep.yml` and compiler/static-analysis gates.
- **Cryptography and secrets:** Never implement custom cryptographic primitives or downgrade TLS below TLS 1.3. Never print or log credentials, owner keys, tokens, login codes, Wi-Fi passphrases, device serials, or `Proxy-Status` client-IP parameters.
- **SPDX headers:** Every owned source, header, script, and workflow file carries `SPDX-FileCopyrightText` and `SPDX-License-Identifier: AGPL-3.0-only` headers (preserving upstream Visor attribution where applicable).
- **Formatting and warnings:** Zero compiler warnings (`/W4 /WX` with `/analyze` on Windows C files; `-Wall -Wextra -Wpedantic -Werror` on Linux/macOS), formatted with `.clang-format`, clean under `.clang-tidy`, `Cppcheck`, `PSScriptAnalyzer`, `actionlint`, `zizmor --pedantic`, and zero copy-paste clones (`jscpd` threshold `0`).

## Building, Testing, and Coverage

[docs/DEVELOPMENT.md](docs/DEVELOPMENT.md) documents the full toolchain and commands on Windows, Linux, and macOS.

- **Windows (full local gate in PowerShell 7):**
  ```powershell
  pwsh -NoProfile -File scripts/Invoke-Project.ps1 bootstrap   # once
  pwsh -NoProfile -File scripts/Invoke-Project.ps1 quality
  ```
  `quality` runs build, `clang-format`, `clang-tidy`, `PSScriptAnalyzer`, `actionlint`, `zizmor`, `Cppcheck`, `jscpd`, `gitleaks`, `semgrep`, `npm audit`, `osv-scanner`, all CTest and Pester suites, `test:live`, and changed red drills. `test:asan` runs every CTest suite under AddressSanitizer.
- **Linux / portable core (ASan + UBSan):**
  ```bash
  CC=clang CXX=clang++ cmake --preset portable
  cmake --build --preset portable
  ctest --preset portable
  ```
- **Test policy:** Every new feature or bug fix must include automated tests covering both the success path and malformed/error paths. Security-relevant and parser changes must keep `mgl_protocol` coverage above its CI floor (90% line / 80% branch) and pass all `libFuzzer` targets without sanitizer findings. If you cannot run a hardware-specific gate locally (such as `test:live` without a Bluetooth radio), state which gate and why in the pull request rather than skipping it silently.

## Pull Request and Code Review Standards

Every pull request is reviewed against this checklist before merge:

1. **Focused scope:** One logical change per pull request, with DCO `Signed-off-by:` on every commit.
2. **All CI checks green:** `Portable parser sanitizers and development-tool security`, `Code quality, workflow security, and dependency scans`, `Platform builds` (Linux native, Linux Flatpak, macOS Intel, macOS Apple Silicon), `CodeQL`, `Fuzzing`, `Coverage`, and `Reproducible build` must pass with zero new security alerts.
3. **Tests and regression proof:** New behavior and failure paths have unit tests; security or gate-relevant changes include or update a red drill where applicable.
4. **No secret or privacy regressions:** Changes to HTTP, logging, setup, or storage preserve strict redaction and local-only streaming invariants.
5. **Documentation updated:** Relevant docs (`README.md`, `docs/DEVELOPMENT.md`, `SECURITY.md`, `reports/CERTIFICATION.md`) and `CHANGELOG.md` (*Unreleased*) reflect the change accurately.
6. **Honest hardware claims:** State exactly which OS, OBS version, and glasses generation you tested on; never mark untested platforms or hardware as verified.
