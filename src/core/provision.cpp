// SPDX-FileCopyrightText: Copyright (c) 2026 Randy Northrup
// SPDX-FileCopyrightText: Copyright (c) Visor contributors (macedonga/visor)
// SPDX-License-Identifier: AGPL-3.0-only
// Port of Visor core/identity token/WebLogin.kt, token/Frla.kt and provision/Provision.kt at
// e7077b4051b1e3e605c667aa2a010fbe41f346a0. See THIRD_PARTY_NOTICES.md.
#include "mgl/provision.hpp"

#include "mgl/bytes.hpp"
#include "mgl/crypto.hpp"
#include "mgl/datax.hpp"
#include "mgl/encoding.hpp"
#include "mgl/http.hpp"
#include "mgl/json.hpp"
#include "mgl/platform.hpp"
#include "mgl/protobuf.hpp"
#include "mgl/session.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace mgl::provision {
namespace {
using namespace std::chrono_literals;

constexpr std::string_view AppId = "934401142814369";
constexpr std::string_view AuthorizeUrl = "https://accounts.meta.com/oidc/";
constexpr std::string_view ExchangeUrl =
    "https://api.accounts.meta.com/native/oidc/token-exchange/";
constexpr std::string_view ArLoginUrl = "https://ar.graph.meta.com/login";
constexpr std::string_view GraphBase = "https://graph.facebook-hardware.com";
constexpr std::string_view UserAgent =
    "Dalvik/2.1.0 (Linux; U; Android 15) "
    "[FBAN/Stella;FBAV/289.0.0.25.162;FBSN/Android;FBSV/15;FBLC/en_US]";
constexpr std::string_view FormUrlEncoded = "application/x-www-form-urlencoded";
constexpr unsigned HttpErrorStatus = 400;
constexpr unsigned HttpServerError = 500;
constexpr std::size_t MaxHeaderDetailLength = 64;
constexpr std::size_t MaxErrorDetailLength = 120;
constexpr unsigned PrintableAsciiLow = 0x20;
constexpr unsigned PrintableAsciiHigh = 0x7E;

constexpr std::uint16_t IdentityService = 36;
constexpr std::uint16_t StatusInvalidUserId = 0x1042;
constexpr std::uint16_t MtIdentityRequest = 0x3000;
constexpr std::uint16_t MtIdentityResponse = 0x3001;
constexpr std::uint16_t MtSkipChallenge = 0x2000;
constexpr std::uint16_t MtSkipChallengeAck = 0x2001;
constexpr std::uint16_t MtStartChangeOwnerReq = 0x2002;
constexpr std::uint16_t MtStartChangeOwnerResp = 0x2003;
constexpr std::uint16_t MtFinishChangeOwnerReq = 0x2004;
constexpr std::uint16_t MtFinishChangeOwnerResp = 0x2005;
constexpr auto StepTimeout = 20s;
// Some glasses ack SkipChallenge and still wait for a capture-button press on StartChangeOwner.
constexpr auto StartChangeOwnerTimeout = 90s;

ByteView view(std::string_view text) {
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast) — byte view of the form text.
    return {reinterpret_cast<const std::uint8_t*>(text.data()), text.size()};
}

ByteView viewOf(const Bytes& bytes) { return {bytes.data(), bytes.size()}; }

bool httpDebug() { return platform::environmentFlag("MGL_HTTP_DEBUG"); }

std::string toString(ByteView data) { return {data.begin(), data.end()}; }

// Sanitises a response header or error field for logs and user-facing errors: trims whitespace,
// optionally stops before ';' or ',' (stripping media parameters and Proxy-Status tokens such as
// e_clientaddr), keeps printable ASCII only, and bounds the length.
std::string cleanText(std::string_view raw, bool first_token, std::size_t max_length) {
    if (first_token) {
        const auto cut = raw.find_first_of(";,");
        if (cut != std::string_view::npos) {
            raw = raw.substr(0, cut);
        }
    }
    while (!raw.empty() && (raw.front() == ' ' || raw.front() == '\t' || raw.front() == '\r' ||
                            raw.front() == '\n')) {
        raw.remove_prefix(1);
    }
    while (!raw.empty() &&
           (raw.back() == ' ' || raw.back() == '\t' || raw.back() == '\r' || raw.back() == '\n')) {
        raw.remove_suffix(1);
    }
    std::string out;
    out.reserve(std::min(raw.size(), max_length));
    for (const char ch : raw) {
        const auto byte = static_cast<unsigned char>(ch);
        if (byte >= PrintableAsciiLow && byte <= PrintableAsciiHigh) {
            out.push_back(ch);
            if (out.size() >= max_length) {
                break;
            }
        }
    }
    return out;
}

// Formats the safe response metadata of a non-JSON reply: status, byte size, media type, server
// name and Proxy-Status error token (parameters stripped).
std::string describeNonJsonReply(const http::Reply& reply) {
    std::string out = "HTTP " + std::to_string(reply.status);
    if (reply.body.empty()) {
        out += ", empty body";
    } else {
        out += ", " + std::to_string(reply.body.size()) + " bytes";
    }
    if (const auto ct = cleanText(reply.content_type, true, MaxHeaderDetailLength); !ct.empty()) {
        out += ", content-type " + ct;
    }
    if (const auto srv = cleanText(reply.server, false, MaxHeaderDetailLength); !srv.empty()) {
        out += ", server " + srv;
    }
    if (const auto ps = cleanText(reply.proxy_status, true, MaxHeaderDetailLength); !ps.empty()) {
        out += ", proxy-status " + ps;
    }
    return out;
}

// Formats Meta's JSON error object: its message plus code, subcode and user text when present.
std::string describeMetaError(const json::Value& err, unsigned status) {
    std::string out = err.stringAt("message").value_or("Meta HTTP " + std::to_string(status));
    constexpr std::array<std::string_view, 4> ExtraKeys{
        "code",
        "error_subcode",
        "error_user_title",
        "error_user_msg",
    };
    std::string extras;
    for (const auto key : ExtraKeys) {
        const auto* field = err.at(key);
        if (field == nullptr ||
            (field->kind() != json::Kind::String && field->kind() != json::Kind::Number &&
             field->kind() != json::Kind::Bool)) {
            continue;
        }
        const auto value = cleanText(field->string(), false, MaxErrorDetailLength);
        if (value.empty()) {
            continue;
        }
        if (!extras.empty()) {
            extras += ", ";
        }
        extras += std::string(key) + " " + value;
    }
    if (!extras.empty()) {
        out += " (" + extras + ")";
    }
    return out;
}

void debugLine(const std::string& line) {
    (void)std::fputs(line.c_str(), stderr);
    (void)std::fputc('\n', stderr);
}

// Debug traces name request fields and reply keys/headers but never print values: request bodies
// carry app and user tokens, and replies carry ownership receipts and account ids. Trace writes
// are best effort; a failed stderr write does not affect the request.
void debugRequest(std::string_view url,
                  const std::vector<std::pair<std::string, std::string>>& fields) {
    std::string line = "[post] " + std::string(url) + " fields:";
    for (const auto& field : fields) {
        line += ' ';
        line += field.first;
    }
    debugLine(line);
}

void debugReply(std::string_view label, const http::Reply& reply) {
    std::string line = std::string(label) + " " + describeNonJsonReply(reply);
    if (!reply.transport_error.empty()) {
        line +=
            " transport_error: " + cleanText(reply.transport_error, false, MaxErrorDetailLength);
    }
    const auto parsed = json::parse(toString(reply.body));
    if (parsed && parsed->kind() == json::Kind::Object) {
        line += " keys:";
        for (const auto& member : parsed->object()) {
            line += ' ';
            line += member.first;
        }
        if (const auto* err = parsed->at("error")) {
            line += " error: " + describeMetaError(*err, reply.status);
        }
    }
    debugLine(line);
}

std::string randomState() {
    std::array<std::uint8_t, 16> raw{};
    crypto::randomBytes(raw);
    // base64url without padding, as secrets.token_urlsafe.
    const auto text = encoding::base64Encode(ByteView(raw.data(), raw.size()));
    std::string out;
    for (const char ch : text) {
        if (ch == '+') {
            out.push_back('-');
        } else if (ch == '/') {
            out.push_back('_');
        } else if (ch != '=') {
            out.push_back(ch);
        }
    }
    return out;
}

// An ownership receipt as carried over svc36: {1: signature, 2: JSON body}.
struct Receipt {
    Bytes signature;
    Bytes body_json;
    [[nodiscard]] Bytes encode() const {
        Bytes out;
        proto::appendBytesField(out, 1, signature);
        proto::appendBytesField(out, 2, body_json);
        return out;
    }
};

// Reads "<key>_ownership_receipt" (string or object) and "receipt_signature" (base64) from a
// Meta hardware reply.
std::optional<Receipt> parseReceipt(const json::Value& reply, std::string_view receipt_key,
                                    std::string& error) {
    if (const auto* err = reply.at("error")) {
        error = err->stringAt("message").value_or("Meta returned an error");
        return std::nullopt;
    }
    const auto* body = reply.at(receipt_key);
    const auto signature = reply.stringAt("receipt_signature");
    if (body == nullptr || !signature) {
        error = "missing receipt or signature";
        return std::nullopt;
    }
    Receipt receipt;
    receipt.signature = encoding::base64Decode(*signature);
    if (body->isString()) {
        const auto& text = body->string();
        receipt.body_json.assign(text.begin(), text.end());
    } else {
        const auto dumped = json::pythonDumps(*body);
        receipt.body_json.assign(dumped.begin(), dumped.end());
    }
    return receipt;
}

std::vector<std::pair<std::string, std::string>> commonFields(const std::string& hw_token,
                                                              const std::string& arae) {
    // user_access_token is the AR-universe user token from the ar.graph login; the glasses'
    // hardware service expects the "ar" universe here.
    return {
        {"access_token", hw_token},
        {"user_access_token", arae},
        {"user_token_universe", "ar"},
        {"pair_protocol_version", "4"},
    };
}

http::Reply sendForm(std::string_view url,
                     const std::vector<std::pair<std::string, std::string>>& fields,
                     bool gzip_body) {
    const auto encoded = encoding::formUrlEncode(fields);
    if (httpDebug()) {
        debugRequest(url, fields);
    }
    const auto body =
        gzip_body ? encoding::gzip(view(encoded)) : Bytes(encoded.begin(), encoded.end());
    std::vector<std::pair<std::string, std::string>> headers{
        {"Content-Type", std::string(FormUrlEncoded)},
    };
    if (gzip_body) {
        headers.emplace_back("Content-Encoding", "gzip");
    }
    auto reply = http::post(url, headers, body, UserAgent);
    if (httpDebug()) {
        debugReply("[reply]", reply);
    }
    return reply;
}

// A Meta form reply as JSON, or nullopt with the reason: no answer, a body that is not JSON, or an
// HTTP error status (with Meta's own message when the body carries one).
std::optional<json::Value> readJsonReply(unsigned status, std::string_view body,
                                         std::string_view transport_error, std::string& error) {
    if (status == 0) {
        error = "network error contacting Meta";
        if (const auto detail = cleanText(transport_error, false, MaxErrorDetailLength);
            !detail.empty()) {
            error += " (" + detail + ")";
        }
        return std::nullopt;
    }
    auto parsed = json::parse(body);
    if (!parsed) {
        error = "Meta returned a non-JSON body (HTTP " + std::to_string(status) + ")";
        return std::nullopt;
    }
    if (status >= HttpErrorStatus) {
        if (const auto* err = parsed->at("error")) {
            error = err->stringAt("message").value_or("Meta HTTP " + std::to_string(status));
        } else {
            error = "Meta HTTP " + std::to_string(status);
        }
        return std::nullopt;
    }
    return parsed;
}

// Await one svc36 message of the given type; fills payload. Returns false on timeout or a status
// frame (which sets glasses_status).
bool awaitType(GlassesSession& session, std::uint16_t type, std::chrono::seconds timeout,
               Bytes& payload, std::uint16_t& glasses_status, std::string& error) {
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (std::chrono::steady_clock::now() < deadline) {
        const auto remaining = std::chrono::duration_cast<std::chrono::milliseconds>(
            deadline - std::chrono::steady_clock::now());
        auto message = session.receiveRaw(remaining);
        if (!message) {
            error = "the glasses stopped answering";
            return false;
        }
        if (message->service != IdentityService && message->service != 0) {
            continue; // not identity traffic
        }
        if (message->has_error) {
            glasses_status = message->error;
            if (message->error != datax::StatusSuccess) {
                error = message->error == StatusInvalidUserId
                            ? "these glasses belong to another Meta account (status 0x1042)"
                            : std::format("the glasses rejected the step (status 0x{:04x})",
                                          message->error);
                return false;
            }
            continue;
        }
        if (message->type == type) {
            payload = std::move(message->payload);
            return true;
        }
    }
    error = "timed out waiting for the glasses";
    return false;
}

// One svc36 request/reply step of the change-owner exchange. On failure result.error carries the
// glasses' or transport's reason, or fallback_error when neither gave one.
bool identityStep(GlassesSession& session, std::uint16_t request_type, ByteView request,
                  std::uint16_t reply_type, Bytes& payload, ProvisionResult& result,
                  std::string_view fallback_error, std::chrono::seconds timeout = StepTimeout) {
    if (session.sendOnService(IdentityService, request_type, request) &&
        awaitType(session, reply_type, timeout, payload, result.glasses_status, result.error)) {
        return true;
    }
    if (result.error.empty()) {
        result.error = fallback_error;
    }
    return false;
}
} // namespace

Authorize authorizeRequest() {
    const auto state = randomState();
    const std::vector<std::pair<std::string, std::string>> query{
        {"app_id", std::string(AppId)},
        {"scope", "openid"},
        {"response_type", "code"},
        {"redirect_uri", std::string(LoginRedirectUri)},
        {"state", state},
    };
    return {
        .url = std::string(AuthorizeUrl) + "?" + encoding::formUrlEncode(query),
        .state = state,
    };
}

ExchangeReply readTokenExchange(unsigned status, std::string_view body,
                                std::string_view transport_error) {
    ExchangeReply result;
    // Meta answers a code it will not exchange with HTTP 500 and the plain text "Internal Server
    // Error", not a JSON error. A code already exchanged once gets exactly this answer, and so
    // do a code exchanged 10 minutes after its login and a made-up one, so it does not say why.
    if (status == HttpServerError && !json::parse(body)) {
        result.error = std::string(RefusedLoginCode);
        return result;
    }
    const auto parsed = readJsonReply(status, body, transport_error, result.error);
    if (!parsed) {
        return result;
    }
    auto token = parsed->stringAt("access_token");
    // user_id comes back as a JSON number, so require only its presence, not a string.
    if (!token || token->empty() || parsed->at("user_id") == nullptr) {
        result.error = "token-exchange returned no access_token/user_id (the code may be stale)";
        return result;
    }
    result.frla = std::move(token);
    return result;
}

std::optional<DeviceIdentity> parseDeviceIdentity(ByteView payload, std::string& error) {
    const auto parsed = proto::Message::parse(payload);
    if (!parsed) {
        error = "unreadable identity response";
        return std::nullopt;
    }
    DeviceIdentity out;
    if (const auto reg = parsed->bytes(3)) {
        out.registration.assign(reg->begin(), reg->end());
    }
    if (const auto secondary = parsed->bytes(5)) {
        out.secondary_cert.assign(secondary->begin(), secondary->end());
    }
    const auto cert = parsed->bytes(1);
    if (!cert || cert->empty()) {
        error = out.registration.empty()
                    ? "identity response missing certificate"
                    : std::format("the glasses sent no device certificate (registration package "
                                  "{} bytes); set them up once in the Meta AI app first",
                                  out.registration.size());
        return std::nullopt;
    }
    const auto serial_bytes = parsed->bytes(2);
    if (!serial_bytes || serial_bytes->empty()) {
        error = "identity response missing serial";
        return std::nullopt;
    }
    out.cert.assign(cert->begin(), cert->end());
    out.serial = toString(*serial_bytes);
    return out;
}

std::optional<json::Value> readHardwareReply(std::string_view endpoint, const http::Reply& reply,
                                             std::string_view sent_summary, std::string& error) {
    const std::string prefix = std::string(endpoint) + ": ";
    const std::string suffix =
        sent_summary.empty() ? std::string() : "; " + std::string(sent_summary);
    if (reply.status == 0) {
        error = prefix + "network error contacting Meta";
        if (!reply.transport_error.empty()) {
            error += " (" + cleanText(reply.transport_error, false, MaxErrorDetailLength) + ")";
        }
        error += suffix;
        return std::nullopt;
    }
    auto parsed = json::parse(toString(reply.body));
    if (!parsed) {
        error =
            prefix + "Meta returned a non-JSON body (" + describeNonJsonReply(reply) + ")" + suffix;
        return std::nullopt;
    }
    if (const auto* err = parsed->at("error")) {
        error = prefix + describeMetaError(*err, reply.status) + suffix;
        return std::nullopt;
    }
    if (reply.status >= HttpErrorStatus) {
        error = prefix + "Meta HTTP " + std::to_string(reply.status) + suffix;
        return std::nullopt;
    }
    return parsed;
}

namespace {
std::optional<std::string> exchangeCode(const std::string& code, std::string& error) {
    const std::vector<std::pair<std::string, std::string>> fields{
        {"mt_app_id", std::string(AppId)},
        {"oidc_auth_code", code},
        {"redirect_uri", std::string(LoginRedirectUri)},
    };
    const auto reply = sendForm(ExchangeUrl, fields, false);
    auto exchanged = readTokenExchange(reply.status, toString(reply.body), reply.transport_error);
    if (!exchanged.frla) {
        error = std::move(exchanged.error);
    }
    return std::move(exchanged.frla);
}

// FRLA -> AR-universe user token via ar.graph.meta.com/login. The AR app token (caller-supplied,
// not embedded) is the OAuth bearer; the FRLA is the only body credential.
std::optional<std::string> arLogin(const std::string& frla, const std::string& ar_app_token,
                                   std::string& error) {
    const std::vector<std::pair<std::string, std::string>> fields{
        {"frl_access_token", frla},          {"format", "json"},
        {"device_id", "meta-g-link-direct"}, {"generate_session_cookies", "1"},
        {"generate_analytics_claim", "1"},
    };
    const auto encoded = encoding::formUrlEncode(fields);
    const std::vector<std::pair<std::string, std::string>> headers{
        {"Authorization", std::string("OAuth ") + ar_app_token},
        {"Content-Type", std::string(FormUrlEncoded)},
    };
    const auto reply = http::post(ArLoginUrl, headers, view(encoded), UserAgent);
    if (httpDebug()) {
        debugReply("[ar-login]", reply);
    }
    if (reply.status == 0) {
        error = "network error contacting ar.graph";
        if (const auto detail = cleanText(reply.transport_error, false, MaxErrorDetailLength);
            !detail.empty()) {
            error += " (" + detail + ")";
        }
        return std::nullopt;
    }
    const auto parsed = json::parse(toString(reply.body));
    if (!parsed) {
        error = "AR login returned a non-JSON body (HTTP " + std::to_string(reply.status) + ")";
        return std::nullopt;
    }
    if (const auto* err = parsed->at("error")) {
        error = err->stringAt("message").value_or("AR login error");
        return std::nullopt;
    }
    auto token = parsed->stringAt("access_token");
    if (!token || token->empty()) {
        error = "AR login returned no access_token";
        return std::nullopt;
    }
    return token; // the ARAe
}
} // namespace

AuthResult authenticate(const std::string& auth_code,
                        const std::vector<std::string>& ar_app_tokens) {
    AuthResult result;
    if (ar_app_tokens.empty()) {
        result.error = "no AR app token to log in with (expected an \"AR|<id>|<secret>\" token)";
        return result;
    }
    std::string error;
    const auto frla = exchangeCode(auth_code, error);
    if (!frla) {
        result.error = error;
        return result;
    }
    // One of the AR app tokens must be accepted by ar.graph; try each in order until the login
    // returns an ARAe. The last failure's reason is reported if none works.
    const auto accepted = std::ranges::find_if(ar_app_tokens, [&](const std::string& ar_app_token) {
        auto arae = arLogin(*frla, ar_app_token, error);
        if (arae) {
            result.token = std::move(*arae);
        }
        return arae.has_value();
    });
    if (accepted == ar_app_tokens.end()) {
        result.error = error.empty() ? "Meta accepted none of the AR app tokens" : error;
    }
    return result;
}

ProvisionResult runChangeOwner(GlassesSession& session, const crypto::OwnerKey& owner,
                               const std::string& hw_token, const std::string& user_token) {
    ProvisionResult result;
    Bytes payload;

    result.stage = ProvisionStage::Identity;
    if (!identityStep(session, MtIdentityRequest, {}, MtIdentityResponse, payload, result,
                      "could not ask the glasses who they are")) {
        return result;
    }
    const auto identity = parseDeviceIdentity(viewOf(payload), result.error);
    if (!identity) {
        return result;
    }
    if (httpDebug()) {
        debugLine(std::format(
            "[provision] identity: cert={} B, serial={} chars, reg={} B, secondary_cert={} B",
            identity->cert.size(), identity->serial.size(), identity->registration.size(),
            identity->secondary_cert.size()));
    }

    result.stage = ProvisionStage::SkipChallenge;
    if (!identityStep(session, MtSkipChallenge, {}, MtSkipChallengeAck, payload, result,
                      "the glasses did not answer the skip-challenge")) {
        return result;
    }
    const auto challenge = proto::Message::parse(payload);
    const auto nonce = challenge ? challenge->bytes(1) : std::nullopt;
    if (!nonce) {
        result.error = "skip-challenge ack had no nonce";
        return result;
    }
    if (httpDebug()) {
        debugLine(std::format("[provision] skip_challenge: nonce={} B", nonce->size()));
    }

    result.stage = ProvisionStage::PairRequest;
    json::Object additional;
    additional.emplace_back("device_nonce",
                            json::Value::makeString(encoding::base64Encode(*nonce)));
    additional.emplace_back("app_pubkey",
                            json::Value::makeString(encoding::base64Encode(
                                ByteView(owner.publicKey().data(), owner.publicKey().size()))));
    additional.emplace_back(
        "secondary_cert",
        json::Value::makeString(identity->secondary_cert.empty()
                                    ? std::string()
                                    : encoding::base64Encode(viewOf(identity->secondary_cert))));
    auto pair_fields = commonFields(hw_token, user_token);
    pair_fields.emplace_back("device_cert", encoding::base64Encode(viewOf(identity->cert)));
    pair_fields.emplace_back("serial_number", identity->serial);
    pair_fields.emplace_back("additional_data",
                             json::pythonDumps(json::Value::makeObject(std::move(additional))));
    const auto pair_request_sent =
        std::format("sent cert {} B, serial {} chars, nonce {} B, key {} B, secondary_cert {} B",
                    identity->cert.size(), identity->serial.size(), nonce->size(),
                    owner.publicKey().size(), identity->secondary_cert.size());
    const auto pending_http =
        sendForm(GraphBase.data() + std::string("/pair_request"), pair_fields, false);
    auto pending_reply =
        readHardwareReply("pair_request", pending_http, pair_request_sent, result.error);
    if (!pending_reply) {
        return result;
    }
    const auto pending = parseReceipt(*pending_reply, "pending_ownership_receipt", result.error);
    if (!pending) {
        return result;
    }

    result.stage = ProvisionStage::StartChangeOwner;
    if (!identityStep(session, MtStartChangeOwnerReq, pending->encode(), MtStartChangeOwnerResp,
                      payload, result, "the glasses did not accept the pending receipt",
                      StartChangeOwnerTimeout)) {
        return result;
    }
    const auto device_pending = proto::Message::parse(payload);
    const auto device_sig = device_pending ? device_pending->bytes(1) : std::nullopt;
    const auto device_body = device_pending ? device_pending->bytes(2) : std::nullopt;
    if (!device_sig || !device_body) {
        result.error = "device pending receipt was malformed";
        return result;
    }
    if (httpDebug()) {
        debugLine(std::format("[provision] start_change_owner: receipt={} B, sig={} B",
                              device_body->size(), device_sig->size()));
    }

    result.stage = ProvisionStage::Pair;
    auto final_fields = commonFields(hw_token, user_token);
    final_fields.emplace_back("device_pending_ownership_receipt", toString(*device_body));
    final_fields.emplace_back("device_pending_ownership_receipt_signature",
                              encoding::base64Encode(*device_sig));
    const auto pair_sent =
        std::format("sent receipt {} B, sig {} B", device_body->size(), device_sig->size());
    const auto final_http = sendForm(GraphBase.data() + std::string("/pair"), final_fields, false);
    auto final_reply = readHardwareReply("pair", final_http, pair_sent, result.error);
    if (!final_reply) {
        return result;
    }
    const auto final_receipt = parseReceipt(*final_reply, "final_ownership_receipt", result.error);
    if (!final_receipt) {
        return result;
    }

    result.stage = ProvisionStage::FinishChangeOwner;
    if (!identityStep(session, MtFinishChangeOwnerReq, final_receipt->encode(),
                      MtFinishChangeOwnerResp, payload, result,
                      "the glasses did not acknowledge the final receipt")) {
        return result;
    }

    // The final receipt body names the serial and user id.
    if (const auto body = json::parse(toString(final_receipt->body_json))) {
        result.serial = body->stringAt("serial").value_or(identity->serial);
        result.user_id = body->stringAt("user_id").value_or("");
    } else {
        result.serial = identity->serial;
    }
    result.stage = ProvisionStage::Done;
    result.ok = true;
    return result;
}
} // namespace mgl::provision
