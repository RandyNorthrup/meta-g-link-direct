// SPDX-FileCopyrightText: Copyright (c) 2026 Randy Northrup
// SPDX-License-Identifier: AGPL-3.0-only
// NSURLSession implementation of mgl/http.hpp for macOS. Apple's system libcurl links an older
// LibreSSL that rejects explicit TLS 1.3 requests with CURLE_NOT_BUILT_IN (error 4); NSURLSession
// uses Apple's native TLS stack and enforces TLS 1.3 minimum directly with the system trust store.
#include "mgl/bytes.hpp"
#include "mgl/http.hpp"

#import <Foundation/Foundation.h>
#import <Security/SecProtocolTypes.h>

#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace mgl::http {
namespace {
constexpr NSTimeInterval ConnectTimeoutSeconds = 20.0;
constexpr NSTimeInterval RequestTimeoutSeconds = 60.0;

NSString* toNSString(std::string_view text) {
    if (text.empty()) {
        return @"";
    }
    return [[NSString alloc] initWithBytes:text.data()
                                    length:text.size()
                                  encoding:NSUTF8StringEncoding];
}

std::string headerValue(NSHTTPURLResponse* response, NSString* name) {
    NSString* const value = [response valueForHTTPHeaderField:name];
    return value != nil && value.UTF8String != nullptr ? std::string(value.UTF8String)
                                                       : std::string();
}
} // namespace

Reply post(std::string_view url, const std::vector<std::pair<std::string, std::string>>& headers,
           ByteView body, std::string_view user_agent) {
    Reply reply;
    if (!url.starts_with("https://")) {
        reply.transport_error = "not https";
        return reply;
    }

    @autoreleasepool {
        NSString* const url_string = toNSString(url);
        NSURL* const ns_url = url_string != nil ? [NSURL URLWithString:url_string] : nil;
        if (ns_url == nil || ![ns_url.scheme.lowercaseString isEqualToString:@"https"]) {
            reply.transport_error = "bad url";
            return reply;
        }

        NSURLSessionConfiguration* const configuration =
            NSURLSessionConfiguration.ephemeralSessionConfiguration;
        // Require TLS 1.3, matching Windows and Linux: Meta's edge rejects TLS 1.2 / mixed
        // ClientHello handshakes on /pair with HTTP 403.
        configuration.TLSMinimumSupportedProtocolVersion = tls_protocol_version_TLSv13;
        configuration.timeoutIntervalForRequest = ConnectTimeoutSeconds;
        configuration.timeoutIntervalForResource = RequestTimeoutSeconds;
        configuration.HTTPCookieAcceptPolicy = NSHTTPCookieAcceptPolicyNever;
        configuration.HTTPShouldSetCookies = NO;
        configuration.URLCache = nil;

        NSMutableURLRequest* const request = [NSMutableURLRequest requestWithURL:ns_url];
        request.HTTPMethod = @"POST";
        request.cachePolicy = NSURLRequestReloadIgnoringLocalAndRemoteCacheData;
        if (NSString* const agent = toNSString(user_agent); agent != nil) {
            [request setValue:agent forHTTPHeaderField:@"User-Agent"];
        }
        for (const auto& [name, value] : headers) {
            NSString* const field = toNSString(name);
            NSString* const field_value = toNSString(value);
            if (field != nil && field_value != nil) {
                [request setValue:field_value forHTTPHeaderField:field];
            }
        }
        request.HTTPBody =
            body.empty() ? [NSData data] : [NSData dataWithBytes:body.data() length:body.size()];

        NSURLSession* const session = [NSURLSession sessionWithConfiguration:configuration];
        dispatch_semaphore_t const done = dispatch_semaphore_create(0);
        __block NSData* response_data = nil;
        __block NSURLResponse* response_object = nil;
        __block NSError* response_error = nil;

        NSURLSessionDataTask* const task =
            [session dataTaskWithRequest:request
                       completionHandler:^(NSData* data, NSURLResponse* response, NSError* error) {
                         response_data = data;
                         response_object = response;
                         response_error = error;
                         dispatch_semaphore_signal(done);
                       }];
        [task resume];
        dispatch_semaphore_wait(done, DISPATCH_TIME_FOREVER);
        [session finishTasksAndInvalidate];

        if (response_error != nil) {
            NSString* const description = response_error.localizedDescription;
            reply.transport_error = (description != nil && description.UTF8String != nullptr)
                                        ? std::string(description.UTF8String)
                                        : "NSURLSession request failed";
            reply.status = 0;
            return reply;
        }
        if (![response_object isKindOfClass:[NSHTTPURLResponse class]]) {
            reply.transport_error = "non-HTTP response";
            reply.status = 0;
            return reply;
        }
        auto* const http_response = static_cast<NSHTTPURLResponse*>(response_object);
        const NSInteger code = http_response.statusCode;
        reply.status = code > 0 ? static_cast<unsigned>(code) : 0U;
        reply.content_type = headerValue(http_response, @"Content-Type");
        reply.server = headerValue(http_response, @"Server");
        reply.proxy_status = headerValue(http_response, @"Proxy-Status");
        if (response_data != nil && response_data.length > 0) {
            const auto* const first = static_cast<const std::uint8_t*>(response_data.bytes);
            reply.body.assign(first, first + response_data.length);
        }
    }
    return reply;
}
} // namespace mgl::http
