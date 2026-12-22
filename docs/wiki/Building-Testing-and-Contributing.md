# Building, Testing & Contributing

This guide covers building Meta G Link Direct from source on Windows, Linux (native & Flatpak), and macOS, running every quality gate and fault-injection red drill, and contributing pull requests.

Full developer reference: [`docs/DEVELOPMENT.md`](https://github.com/RandyNorthrup/meta-g-link-direct/blob/main/docs/DEVELOPMENT.md) · Contribution rules: [`CONTRIBUTING.md`](https://github.com/RandyNorthrup/meta-g-link-direct/blob/main/CONTRIBUTING.md)

---

## Building from Source

### Windows 11 x64 (MSVC + PowerShell 7)

Verified toolchain: Visual Studio 2022 C++ (`MSVC 19.44.35222.0` with **AddressSanitizer** component), Windows SDK `10.0.26100.0`, CMake `3.31.3`, Ninja, LLVM `23.1.3` (`clang-format`, `clang-tidy`), PowerShell `7.6.6`, Python `3.14.0`, Node `24.20.0`, Pester `5.7.1`, PSScriptAnalyzer `1.25.0`, Gitleaks, Semgrep, actionlint, zizmor, OSV-Scanner, and OBS Studio `32` or `33` (`MGL_OBS_RUNTIME` if OBS is not under `%LOCALAPPDATA%\Programs\obs-studio`).

```powershell
# 1. One-time bootstrap (downloads & SHA-256 verifies OBS 32.2.2 sources, WebView2 SDK, Cppcheck into .deps/.tools)
pwsh -NoProfile -File scripts/Invoke-Project.ps1 bootstrap

# 2. Build & unit tests
pwsh -NoProfile -File scripts/Invoke-Project.ps1 build
pwsh -NoProfile -File scripts/Invoke-Project.ps1 test

# 3. Full local quality gate (build, format, lint, deadcode, security:audit, tests, live BT check, changed red drills)
pwsh -NoProfile -File scripts/Invoke-Project.ps1 quality

# 4. Separate MSVC AddressSanitizer run across all CTest suites
pwsh -NoProfile -File scripts/Invoke-Project.ps1 test:asan

# 5. Full release gate (quality + ALL 28 red drills) and Windows release zip + .sha256
pwsh -NoProfile -File scripts/Invoke-Project.ps1 package
```

### Portable Protocol Core (Linux / macOS — Clang ASan + UBSan)

Quickly verify `mgl_protocol` without installing OBS:

```bash
CC=clang CXX=clang++ cmake --preset portable
cmake --build --preset portable
ctest --preset portable
```

### Ubuntu 26.04 (Native OBS)

```bash
sudo add-apt-repository ppa:obsproject/obs-studio
sudo apt install obs-studio cmake ninja-build g++ pkg-config libavcodec-dev libavutil-dev \
    libbluetooth-dev libcurl4-openssl-dev libglib2.0-dev libgtk-3-dev libsecret-1-dev \
    libsimde-dev libwebkit2gtk-4.1-dev

cmake -S . -B out/linux -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo \
    -DMGL_BUILD_LINK=ON -DMGL_BUILD_OBS_PLUGIN=ON
cmake --build out/linux && ctest --test-dir out/linux --output-on-failure
```

### Linux OBS Flatpak (Distribution-Independent)

Build inside the official OBS Flatpak SDK so the plugin links the Flatpak runtime's exact `libobs` and FFmpeg:

```bash
flatpak install flathub com.obsproject.Studio "$(flatpak info --show-sdk com.obsproject.Studio)"
flatpak run --devel --share=network --filesystem="$PWD" \
    --command=bash com.obsproject.Studio scripts/build-flatpak.sh
```

### macOS (Intel & Apple Silicon)

Requires Xcode, CMake, Ninja, and `/Applications/OBS.app`:

```bash
bash scripts/bootstrap-macos.sh
cmake -S . -B out/macos -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo \
    -DMGL_BUILD_LINK=ON -DMGL_BUILD_OBS_PLUGIN=ON
cmake --build out/macos && ctest --test-dir out/macos --output-on-failure
```

When testing a locally rebuilt macOS plugin or helper:
1. Ad-hoc sign bundles: `codesign --force --deep --sign - <bundle>`
2. Reset Bluetooth TCC consent for a rebuilt helper so macOS prompts visibly:
   `tccutil reset BluetoothAlways io.github.RandyNorthrup.MetaGLinkDirect.Helper`

Package Linux or macOS builds into deterministic `.tar.gz` + `.sha256` bundles with `scripts/package-unix.sh`.

---

## Quality Gates & 28 Fault-Injection Red Drills

Every configured gate in `scripts/Invoke-Project.ps1` has repeatable **green → intended red → exact byte restoration → green** drills recorded in `reports/red-drills.json`:

- **`quality`** hashes each drill's declared inputs (mutated file, `Invoke-Project.ps1`, and gate config), rerunning only drills whose inputs changed since their last recorded pass and printing `UNCHANGED drill <id>` for unchanged ones.
- **`package`** and **`test:red`** unconditionally run **all 28 drills** (format, clang-tidy, Cppcheck, unused code, unsafe copy, jscpd, workflow security, script analysis, Gitleaks secret canary, npm audit, OSV scanner, ASan, parser length, private address, DataX split header, buffered partial read, SoftAP port, battery dedup, playout cadence, login state, `hardware-reply-redaction`, installer drive-letter independence, `-WhatIf` guard, native exit propagation, and more).

Run a single drill or only changed drills anytime:

```powershell
pwsh -NoProfile -File scripts/Invoke-Project.ps1 test:red -Drill changed
pwsh -NoProfile -File scripts/Invoke-Project.ps1 test:red -Drill hardware-reply-redaction
```

---

## Running `libFuzzer` Harnesses Locally (Linux / Clang)

Four `libFuzzer` + ASan + UBSan harnesses live in `tests/fuzz/` (`fuzz_framing.cpp`, `fuzz_protobuf_stream.cpp`, `fuzz_hevc_json_encoding.cpp`, `fuzz_address_playout_battery.cpp`):

```bash
cmake -S . -B out/fuzz -G Ninja \
    -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ \
    -DCMAKE_BUILD_TYPE=Debug -DMGL_BUILD_FUZZERS=ON
cmake --build out/fuzz
./out/fuzz/mgl-fuzz-framing -max_total_time=30
```

---

## Contributing & Pull Request Checklist

1. **Starter tasks:** check open [`good first issue`](https://github.com/RandyNorthrup/meta-g-link-direct/issues?q=is%3Aissue+is%3Aopen+label%3A%22good+first+issue%22) items or hardware verification gaps in [`reports/CERTIFICATION.md`](https://github.com/RandyNorthrup/meta-g-link-direct/blob/main/reports/CERTIFICATION.md) and [Issue #4](https://github.com/RandyNorthrup/meta-g-link-direct/issues/4).
2. **DCO 1.1 sign-off required:** commit with `git commit -s` to add a `Signed-off-by:` trailer certifying the [Developer Certificate of Origin 1.1](https://developercertificate.org/).
3. **SPDX license headers:** every owned source, header, script, and workflow file must include `SPDX-FileCopyrightText` and `SPDX-License-Identifier: AGPL-3.0-only` (verified in CI).
4. **Coding invariants:** C++20 for libraries/tools/tests, C17 only for `src/plugin/*.c`; explicit ownership & RAII; zero warnings (`/W4 /WX`, `-Wall -Wextra -Wpedantic -Werror`); zero `strcpy`/`strcat`/`sprintf`/`system` (`.semgrep.yml`); zero code clones (`jscpd` threshold `0`); `>= 90%` line / `>= 80%` branch coverage on `src/protocol` + `include/mgl`.
5. **All CI checks green:** `Portable parser sanitizers and development-tool security`, `Code quality, workflow security, and dependency scans`, `Platform builds` (Linux native, Linux Flatpak, macOS Intel, macOS Apple Silicon), `CodeQL`, `Fuzzing`, `Coverage`, and `Reproducible build`.
6. **Honest hardware reporting:** clearly state OS, OBS version, and glasses generation tested; never claim untested platforms or hardware as verified.

See [`GOVERNANCE.md`](https://github.com/RandyNorthrup/meta-g-link-direct/blob/main/GOVERNANCE.md), [`MAINTAINERS.md`](https://github.com/RandyNorthrup/meta-g-link-direct/blob/main/MAINTAINERS.md), and [`CODE_OF_CONDUCT.md`](https://github.com/RandyNorthrup/meta-g-link-direct/blob/main/CODE_OF_CONDUCT.md).
