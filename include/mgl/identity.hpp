// SPDX-FileCopyrightText: Copyright (c) 2026 Randy Northrup
// SPDX-License-Identifier: AGPL-3.0-only
// Local, user-scoped protected storage for the glasses owner identity and the Meta client tokens:
// Windows DPAPI files, the Secret Service on Linux, the login keychain on macOS. Nothing here is
// ever written to the repo, logs or diagnostics.
#ifndef MGL_IDENTITY_HPP
#define MGL_IDENTITY_HPP

#include "mgl/bytes.hpp"

#include <optional>
#include <string>

namespace mgl::identity {
struct OwnerIdentity {
    Bytes owner_private; // 96 bytes: x || y || d of the P-256 owner key
    std::string serial;  // glasses serial from the final ownership receipt
    std::string user_id; // Meta user id from the final ownership receipt
};

// true on success. The blob is sealed before it touches disk.
[[nodiscard]] bool saveOwnerIdentity(const OwnerIdentity& identity);
[[nodiscard]] std::optional<OwnerIdentity> loadOwnerIdentity();
// The system's reason this thread's last store call failed, for the log; empty when it worked or
// the store simply held nothing.
[[nodiscard]] std::string lastStorageProblem();
// Forget deletes this plugin's stored owner identity and any imported token store, nothing else.
// true if both are removed or already absent.
[[nodiscard]] bool forgetOwnerIdentity();

// Imported Meta app tokens, which override the built-in ones: an "HW|..." line and "AR|..." or
// bare "<id>|<secret>" lines, sealed as given.
[[nodiscard]] bool saveTokenBlob(const std::string& text);
[[nodiscard]] std::optional<std::string> loadTokenBlob();

// The directory this project keeps its files in (the installed tools, and on Windows the sealed
// blobs), created on demand.
[[nodiscard]] std::optional<std::string> storageDirectory();
} // namespace mgl::identity
#endif
