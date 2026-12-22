// SPDX-FileCopyrightText: Copyright (c) 2026 Randy Northrup
// SPDX-License-Identifier: AGPL-3.0-only
#include "mgl/address.hpp"
#include "mgl/bytes.hpp"
#include "mgl/encoding.hpp"
#include "mgl/json.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    const std::string text(reinterpret_cast<const char*>(data), size);
    const std::string_view text_view(text);
    const mgl::ByteView bytes(data, size);

    if (const auto parsed = mgl::json::parse(text_view)) {
        (void)parsed->stringAt("code");
        (void)parsed->at("error");
        const auto dumped = mgl::json::pythonDumps(*parsed);
        (void)mgl::json::parse(dumped);
    }

    const auto decoded = mgl::encoding::base64Decode(text_view);
    (void)mgl::encoding::base64Encode(decoded);
    (void)mgl::encoding::queryParameter(text_view, "code");
    (void)mgl::encoding::queryParameter(text_view, "state");
    (void)mgl::encoding::quotePlus(text_view);
    if (size <= 4096) {
        (void)mgl::encoding::gzip(bytes);
    }
    (void)mgl::parseBluetoothAddress(text_view);
    return 0;
}
