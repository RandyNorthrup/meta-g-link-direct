// SPDX-FileCopyrightText: Copyright (c) 2026 Randy Northrup
// SPDX-License-Identifier: AGPL-3.0-only
#include "mgl/battery.hpp"
#include "mgl/playout.hpp"
#include "mgl/stream.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>

namespace {
std::uint32_t readU32(const std::uint8_t* ptr) {
    return static_cast<std::uint32_t>(ptr[0]) | (static_cast<std::uint32_t>(ptr[1]) << 8U) |
           (static_cast<std::uint32_t>(ptr[2]) << 16U) |
           (static_cast<std::uint32_t>(ptr[3]) << 24U);
}
} // namespace

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    mgl::playout::PlayoutClock clock;
    std::int64_t arrival_us = 10'000'000;
    for (std::size_t offset = 0; offset + 8 <= size; offset += 8) {
        const auto capture_us = static_cast<std::uint64_t>(readU32(data + offset));
        const auto arrival_step =
            static_cast<std::int64_t>(readU32(data + offset + 4) % 5'000'000U);
        arrival_us += arrival_step;
        (void)clock.presentAt(capture_us, arrival_us);
    }
    (void)clock.delayUs();
    (void)clock.lateUnits();
    (void)clock.restarts();

    mgl::battery::Publisher publisher;
    std::size_t notifications = 0;
    publisher.setListener([&notifications](const std::optional<mgl::battery::Reading>& reading) {
        (void)mgl::battery::overlayText(reading);
        ++notifications;
    });
    for (std::size_t offset = 0; offset + 2 <= size; offset += 2) {
        const std::uint8_t raw_percent = data[offset];
        const std::uint8_t raw_charge = data[offset + 1];
        publisher.refresh([raw_percent, raw_charge]() -> std::optional<mgl::battery::Reading> {
            if (raw_percent > 100U) {
                return std::nullopt;
            }
            const mgl::stream::BatteryState state{
                .percent = raw_percent,
                .charge_state = static_cast<std::uint32_t>(raw_charge % 5U),
            };
            return mgl::battery::readingOf(state);
        });
    }
    publisher.setListener({});
    (void)notifications;
    return 0;
}
