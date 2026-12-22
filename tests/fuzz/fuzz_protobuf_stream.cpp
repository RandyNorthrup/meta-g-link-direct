// SPDX-FileCopyrightText: Copyright (c) 2026 Randy Northrup
// SPDX-License-Identifier: AGPL-3.0-only
#include "mgl/bytes.hpp"
#include "mgl/hevc.hpp"
#include "mgl/protobuf.hpp"
#include "mgl/stream.hpp"

#include <cstddef>
#include <cstdint>

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    const mgl::ByteView view(data, size);
    if (const auto message = mgl::proto::Message::parse(view)) {
        for (std::uint32_t field = 1; field <= 10; ++field) {
            (void)message->varint(field);
            (void)message->bytes(field);
            (void)message->repeatedBytes(field);
        }
    }

    if (const auto soft_ap = mgl::stream::parseSoftApNetworkInfo(view)) {
        (void)soft_ap->ok();
    }
    (void)mgl::stream::parseStreamAnswer(view);
    if (const auto reason = mgl::stream::parseStreamStopped(view)) {
        (void)mgl::stream::stopReasonText(*reason);
    }
    if (const auto battery = mgl::stream::parseBatteryState(view)) {
        (void)battery->charging();
    }
    (void)mgl::stream::parseHealthEvent(view);
    (void)mgl::stream::parseCodecConfig(view);
    (void)mgl::stream::splitTimedUnit(view);

    (void)mgl::hevc::nalTypes(view);
    (void)mgl::hevc::hasKeyframe(view);
    (void)mgl::hevc::spsDimensions(view);
    return 0;
}
