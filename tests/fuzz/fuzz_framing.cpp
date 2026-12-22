// SPDX-FileCopyrightText: Copyright (c) 2026 Randy Northrup
// SPDX-License-Identifier: AGPL-3.0-only
#include "mgl/buffered_transport.hpp"
#include "mgl/bytes.hpp"
#include "mgl/datax.hpp"
#include "mgl/sdu.hpp"
#include "mgl/transport.hpp"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace {
class FuzzTransport final : public mgl::BufferedTransport {
  public:
    explicit FuzzTransport(std::span<const std::uint8_t> bytes) : bytes_(bytes) {}

    [[nodiscard]] bool send(mgl::ByteView /*frame*/) override { return true; }
    void close() override {}

  protected:
    [[nodiscard]] mgl::TransportStatus fill(std::chrono::milliseconds /*timeout*/) override {
        if (offset_ >= bytes_.size()) {
            return mgl::TransportStatus::Closed;
        }
        const std::size_t step = std::min<std::size_t>(
            bytes_.size() - offset_, static_cast<std::size_t>((bytes_[offset_] & 0x1FU) + 1U));
        keep(bytes_.subspan(offset_, step));
        offset_ += step;
        return mgl::TransportStatus::Ok;
    }

  private:
    std::span<const std::uint8_t> bytes_;
    std::size_t offset_ = 0;
};
} // namespace

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    const mgl::ByteView view(data, size);
    const auto plain_prefix = mgl::inspectFramePrefix(view, mgl::LinkPhase::Plaintext);
    const auto enc_prefix = mgl::inspectFramePrefix(view, mgl::LinkPhase::Encrypted);
    (void)plain_prefix;
    (void)enc_prefix;

    const auto parsed_header = mgl::datax::parseHeader(view);
    (void)parsed_header;
    const auto unpadded = mgl::datax::withoutPad(view);
    (void)unpadded;

    mgl::datax::Decoder decoder;
    std::vector<mgl::datax::Message> messages;
    std::size_t pos = 0;
    while (pos < view.size()) {
        const std::size_t chunk = std::min<std::size_t>(
            view.size() - pos, static_cast<std::size_t>((view[pos] & 0x3FU) + 1U));
        if (!decoder.decode(view.subspan(pos, chunk), messages)) {
            break;
        }
        pos += chunk;
    }

    FuzzTransport transport(view);
    const auto phase = (size > 0 && (view.front() & 1U) != 0U) ? mgl::LinkPhase::Encrypted
                                                               : mgl::LinkPhase::Plaintext;
    for (int frames = 0; frames < 16; ++frames) {
        const auto sdu = transport.receive(phase, std::chrono::milliseconds(10));
        if (sdu.status != mgl::TransportStatus::Ok) {
            break;
        }
    }
    return 0;
}
