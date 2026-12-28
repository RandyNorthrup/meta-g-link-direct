// SPDX-FileCopyrightText: Copyright (c) 2026 Randy Northrup
// SPDX-License-Identifier: AGPL-3.0-only
// The check every setup window makes on the address a login ended on, and how setup reads Meta's
// answer to the login code.
#include "mgl/bytes.hpp"
#include "mgl/http.hpp"
#include "mgl/protobuf.hpp"
#include "mgl/provision.hpp"
#include "mgl/setup.hpp"
#include "mgl/wifi_station.hpp"

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {
void check(bool ok, const char* name) {
    if (!ok) {
        throw std::runtime_error(std::string(name) + ": failed");
    }
}

constexpr const char* Redirect = "https://accounts.meta.com/native/oidc/redirect/metaai";

void testLoginAddress() {
    const std::string base(Redirect);
    const auto good = mgl::setup::readLoginAddress(base + "?code=abc&state=ours", "ours");
    check(good.code == "abc" && good.problem.empty(), "the login's own address gives its code");

    const auto other = mgl::setup::readLoginAddress(base + "?code=abc&state=theirs", "ours");
    check(!other.code.has_value(), "another login's address gives no code");
    check(other.problem.find("different login") != std::string::npos,
          "another login's address says so");

    const auto empty = mgl::setup::readLoginAddress(base + "?state=ours", "ours");
    check(!empty.code.has_value(), "an address without a code gives none");
    check(empty.problem.find("did not return a code") != std::string::npos,
          "an address without a code says so");

    const auto pasted = mgl::setup::readLoginAddress(base + "?code=abc", "ours");
    check(pasted.code == "abc", "an address without a state still gives its code");
}

// Meta's answers to a token exchange, as observed on 2026-11-17: a fresh code gives JSON with
// access_token and user_id; the same code sent again gives HTTP 500 with a plain-text body.
void testTokenExchangeReply() {
    using mgl::provision::readTokenExchange;
    constexpr unsigned Ok = 200;
    constexpr unsigned BadRequest = 400;
    constexpr unsigned ServerError = 500;
    const auto fresh = readTokenExchange(Ok, R"({"access_token":"t","user_id":1})");
    check(fresh.frla == "t" && fresh.error.empty(), "a fresh code's reply gives its token");

    const auto reused = readTokenExchange(ServerError, "Internal Server Error");
    check(!reused.frla.has_value(), "a refused code gives no token");
    check(reused.error == mgl::provision::RefusedLoginCode, "a refused code says it was refused");

    const auto json_error =
        readTokenExchange(BadRequest, R"({"error":{"message":"Invalid code"}})");
    check(json_error.error == "Invalid code", "a JSON error keeps Meta's own message");

    const auto server_json = readTokenExchange(ServerError, R"({"error":{"message":"Try later"}})");
    check(server_json.error == "Try later", "a JSON 500 keeps Meta's own message");

    const auto empty = readTokenExchange(Ok, R"({"user_id":1})");
    check(!empty.frla.has_value() && empty.error.find("no access_token") != std::string::npos,
          "a reply without a token says so");

    const auto offline = readTokenExchange(0, "");
    check(offline.error.find("network error") != std::string::npos, "no answer says so");

    const auto offline_detail = readTokenExchange(0, "", "TLS handshake failed\r\n");
    check(offline_detail.error.find("TLS handshake failed") != std::string::npos &&
              offline_detail.error.find('\r') == std::string::npos,
          "token-exchange transport error is surfaced and sanitized");
}

void testHttpRejectsPlaintext() {
    const auto reply = mgl::http::post("http://example.com", {}, {}, "mgl-test");
    check(reply.status == 0 && reply.transport_error == "not https",
          "HTTP client rejects non-HTTPS URLs before opening a connection");
}

void testDeviceIdentity() {
    using mgl::provision::parseDeviceIdentity;
    std::string error;

    // Normal response carrying a certificate, serial and optional secondary certificate (field 5).
    mgl::Bytes with_secondary;
    const std::array<std::uint8_t, 4> cert{0x30, 0x82, 0x01, 0x00};
    const std::array<std::uint8_t, 3> secondary{0xAA, 0xBB, 0xCC};
    mgl::proto::appendBytesField(with_secondary, 1, cert);
    mgl::proto::appendStringField(with_secondary, 2, "SERIAL123");
    mgl::proto::appendBytesField(with_secondary, 5, secondary);
    const auto parsed = parseDeviceIdentity(with_secondary, error);
    check(parsed && error.empty() && parsed->cert.size() == 4 && parsed->serial == "SERIAL123" &&
              parsed->secondary_cert.size() == 3,
          "certificate, serial and secondary certificate are preserved");

    // Unregistered glasses may send no device certificate and a registration package in field 3.
    mgl::Bytes unregistered;
    const std::array<std::uint8_t, 5> registration{1, 2, 3, 4, 5};
    mgl::proto::appendBytesField(unregistered, 1, {});
    mgl::proto::appendStringField(unregistered, 2, "SERIAL123");
    mgl::proto::appendBytesField(unregistered, 3, registration);
    error.clear();
    check(!parseDeviceIdentity(unregistered, error).has_value(),
          "empty certificate is rejected before calling Meta");
    check(error.find("registration package 5 bytes") != std::string::npos,
          "empty certificate reports the registration package size");

    // Missing serial is rejected.
    mgl::Bytes no_serial;
    mgl::proto::appendBytesField(no_serial, 1, cert);
    error.clear();
    check(!parseDeviceIdentity(no_serial, error).has_value() &&
              error.find("missing serial") != std::string::npos,
          "missing serial says so");

    // Truncated protobuf is rejected.
    const std::array<std::uint8_t, 3> truncated{0x0A, 0x10, 0x01};
    error.clear();
    check(!parseDeviceIdentity(truncated, error).has_value() &&
              error.find("unreadable identity") != std::string::npos,
          "truncated identity response says so");
}

mgl::http::Reply makeReply(unsigned status, std::string_view body,
                           std::string_view transport_error = {},
                           std::string_view content_type = {}, std::string_view server = {},
                           std::string_view proxy_status = {}) {
    return {
        .status = status,
        .body = {body.begin(), body.end()},
        .transport_error = std::string(transport_error),
        .content_type = std::string(content_type),
        .server = std::string(server),
        .proxy_status = std::string(proxy_status),
    };
}

void testHardwareReply() {
    using mgl::provision::readHardwareReply;
    constexpr unsigned Ok = 200;
    constexpr unsigned BadRequest = 400;
    constexpr unsigned Forbidden = 403;
    std::string error;

    // Edge HTTP 403 with empty text/plain body and Meta Proxy-Status parameters: keep only the
    // leading Proxy-Status token and redact e_clientaddr / e_proxy.
    const auto edge_403 =
        makeReply(Forbidden, {}, {}, "text/plain; charset=utf-8", "proxygen-bolt",
                  R"(http_request_error; e_clientaddr="SECRET_IP"; e_proxy="SECRET_PROXY")");
    check(!readHardwareReply("pair", edge_403, "sent receipt 400 B, sig 512 B", error).has_value(),
          "non-JSON 403 fails");
    check(error.starts_with("pair:") && error.find("HTTP 403") != std::string::npos &&
              error.find("empty body") != std::string::npos &&
              error.find("content-type text/plain") != std::string::npos &&
              error.find("server proxygen-bolt") != std::string::npos &&
              error.find("proxy-status http_request_error") != std::string::npos &&
              error.find("sent receipt 400 B, sig 512 B") != std::string::npos,
          "non-JSON 403 reports endpoint, safe headers and sent sizes");
    check(error.find("SECRET_IP") == std::string::npos &&
              error.find("SECRET_PROXY") == std::string::npos &&
              error.find("charset") == std::string::npos,
          "non-JSON 403 strips Proxy-Status and Content-Type parameters");

    // Non-empty HTML block page from a firewall or proxy reports byte count without body text.
    const auto proxy_403 =
        makeReply(Forbidden, "<html>deny</html>", {}, "text/html; charset=utf-8", "corp-proxy");
    error.clear();
    check(!readHardwareReply("pair_request", proxy_403, "sent cert 900 B", error).has_value(),
          "HTML 403 fails");
    check(error.starts_with("pair_request:") && error.find("17 bytes") != std::string::npos &&
              error.find("content-type text/html") != std::string::npos &&
              error.find("server corp-proxy") != std::string::npos &&
              error.find("<html>") == std::string::npos,
          "HTML 403 reports length and headers without raw body text");

    // Structured Meta JSON error keeps message, code, subcode and user text, not fbtrace_id.
    const auto json_400 = makeReply(
        BadRequest, R"({"error":{"message":"Invalid parameter","code":100,"error_subcode":3335002,)"
                    R"("error_user_title":"Invalid Serial","error_user_msg":"Unrecognized",)"
                    R"("fbtrace_id":"TRACE123"}})");
    error.clear();
    check(!readHardwareReply("pair_request", json_400, "sent serial 14 chars", error).has_value(),
          "JSON 400 fails");
    check(error.find("Invalid parameter") != std::string::npos &&
              error.find("code 100") != std::string::npos &&
              error.find("error_subcode 3335002") != std::string::npos &&
              error.find("error_user_title Invalid Serial") != std::string::npos &&
              error.find("sent serial 14 chars") != std::string::npos &&
              error.find("TRACE123") == std::string::npos,
          "JSON error keeps code, subcode, user text and sent sizes");

    // HTTP 200 carrying an error object still fails cleanly.
    const auto json_200_error = makeReply(Ok, R"({"error":{"message":"Denied","code":190}})");
    error.clear();
    check(!readHardwareReply("pair", json_200_error, {}, error).has_value() &&
              error.find("Denied") != std::string::npos &&
              error.find("code 190") != std::string::npos,
          "HTTP 200 error object is rejected with its code");

    // Valid HTTP 200 JSON succeeds.
    const auto good =
        makeReply(Ok, R"({"pending_ownership_receipt":"{}","receipt_signature":"AA=="})");
    error.clear();
    check(readHardwareReply("pair_request", good, {}, error).has_value() && error.empty(),
          "valid JSON reply succeeds");

    // Network failure includes transport error.
    const auto offline = makeReply(0, {}, "WinHttpSendRequest failed");
    error.clear();
    check(!readHardwareReply("pair_request", offline, {}, error).has_value() &&
              error.find("WinHttpSendRequest failed") != std::string::npos,
          "network failure keeps the transport error");
}

void testAdapterPresence() {
    check(!mgl::wifiAdapterPresent("no-such-adapter"), "an adapter nobody has is not present");
    for (const auto& adapter : mgl::listWifiAdapters()) {
        check(mgl::wifiAdapterPresent(adapter.id), "a listed adapter is present");
    }
}
} // namespace

int main() {
    try {
        testLoginAddress();
        testTokenExchangeReply();
        testHttpRejectsPlaintext();
        testDeviceIdentity();
        testHardwareReply();
        testAdapterPresence();
        std::cout << "setup cases passed\n";
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        constexpr int DiagnosticWriteFailed = 4;
        if (std::fputs(error.what(), stderr) == EOF || std::fputc('\n', stderr) == EOF) {
            return DiagnosticWriteFailed;
        }
        return EXIT_FAILURE;
    }
}
