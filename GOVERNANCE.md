# Project Governance

This document describes how Meta G Link Direct is governed, how technical decisions are made, how contributors become maintainers, and how project continuity is protected.

## Project Roles

### Contributors

Anyone who submits hardware test reports, bug reports, documentation improvements, security reports, or pull requests under the project's [GNU AGPL-3.0](LICENSE) license and [Developer Certificate of Origin (DCO 1.1)](CONTRIBUTING.md#developer-certificate-of-origin-dco-11).

### Reviewers

Trusted contributors with demonstrated familiarity with one or more subsystems (`src/protocol`, `src/core`, `src/windows`, `src/posix`, `src/linux`, `src/macos`, `src/plugin`, `src/setup`, or `packaging`) who triage issues, verify hardware behavior, and perform technical and security reviews on pull requests.

### Maintainers

Maintainers hold write access to the repository, review and merge pull requests, publish releases, and respond to private security advisories. Active maintainers are listed in [MAINTAINERS.md](MAINTAINERS.md).

## Decision-Making Process

- **Product contract and project rules:** Scope boundaries, privacy invariants, and non-goals are recorded in [PROJECT_BRIEF.md](PROJECT_BRIEF.md) and [AGENTS.md](AGENTS.md). Changes to project rules update the revision history in `AGENTS.md` with an explicit explanation of what changed and why.
- **Day-to-day changes** (bug fixes, hardware compatibility fixes, tests, documentation, incremental features) proceed via pull request review and passing local and CI quality gates.
- **Architectural, security-boundary, or breaking changes** require an issue describing motivation, threat-model impact, migration or phone-coexistence impact, and verification strategy, with lazy consensus among maintainers (minimum 72 hours for non-urgent breaking changes when multiple maintainers are active).
- **Security fixes** are coordinated privately through [GitHub Security Advisories](SECURITY.md) before public release.

## Code Review and Branch Protection Policy

- The `main` branch is protected against deletion and force pushes and requires passing CI checks (`Portable parser sanitizers and development-tool security`, `Code quality, workflow security, and dependency scans`, `Platform builds`, `CodeQL`, `Fuzzing`, and `Coverage`) and zero new CodeQL alerts.
- Release tags (`v*`) are protected against deletion, mutation, and force updates by the `Protect release tags` GitHub ruleset.
- Every external pull request requires at least one maintainer review before merge and follows the review standards in [CONTRIBUTING.md](CONTRIBUTING.md#pull-request-and-code-review-standards).
- Once two or more independent active maintainers are onboarded, two-person review (non-author approval) is enforced on all non-emergency pull requests into `main` to satisfy OpenSSF Best Practices Gold `two_person_review`.

## Maintainer Onboarding and Bus-Factor Policy

Meta G Link Direct is currently maintained by a single maintainer. To support long-term sustainability and continuity (`bus_factor`):

1. **Designated Emergency Continuity Custodian:** The lead maintainer maintains an off-host emergency continuity plan with a designated trusted backup custodian so repository administration, security advisory handling, and releases can continue if the lead maintainer becomes unavailable.
2. **Co-Maintainer Onboarding (`bus_factor >= 2`):** Any contributor with sustained, high-quality contributions (multiple merged pull requests, constructive code or hardware reviews, and adherence to [SECURITY.md](SECURITY.md) and [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md)) may be nominated by an existing maintainer.
3. **Access Granting:** Maintainer onboarding grants repository triage/write access, security advisory triage access, and release documentation access so no single person remains a single point of failure.
4. **Emeritus Status:** Inactive maintainers (no activity for 12+ months) may be moved to emeritus status while retaining recognition.

## Release and Versioning Policy

- Meta G Link Direct follows [Semantic Versioning 2.0.0](https://semver.org/). Releases below `1.0.0` are labeled `beta` in their title and release notes.
- Every release passes the full local Windows `package` release gate (including all 28 fault-injection red drills) and all cross-platform CI builds (`Linux native`, `Linux Flatpak`, `macOS Intel`, `macOS Apple Silicon`), updates `CMakeLists.txt`, `CHANGELOG.md`, and `reports/CERTIFICATION.md`, and publishes every platform bundle with a matching `.sha256` checksum file, `SHA256SUMS`, keyless Sigstore `*.sigstore.json` bundles, and GitHub SLSA build-provenance attestations.
- Hardware verification claims are tracked per platform and per glasses generation in [reports/CERTIFICATION.md](reports/CERTIFICATION.md); software checks and single-platform runs are never reported as cross-platform or multi-generation certification.
