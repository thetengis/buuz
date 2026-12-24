// SPDX-License-Identifier: MIT OR Apache-2.0
// Reads the reply of the GitHub "latest release" API. The version logic is
// shared with Windows: it lives in the Rust library (`buuz_update_newer_tag`).
// This file does no network call, so the tests can run it.

import Foundation

enum UpdateState: Equatable {
    case idle, checking, upToDate, newer(String), failed
}

enum UpdateCheck {
    /// `status` is the HTTP status, nil if the request failed. A 404 means
    /// that there is no public release yet. That is "up to date", not an error.
    static func result(status: Int?, body: Data?, current: String) -> UpdateState {
        switch status {
        case 404: return .upToDate
        case 200:
            guard let body = body else { return .failed }
            if let tag = newerTag(json: body, current: current) { return .newer(tag) }
            return .upToDate
        default: return .failed
        }
    }

    static func newerTag(json: Data, current: String) -> String? {
        var out = [UInt8](repeating: 0, count: 64)
        let cur = Array(current.utf8)
        let n = json.withUnsafeBytes { raw -> Int in
            let j = raw.bindMemory(to: UInt8.self)
            return Int(buuz_update_newer_tag(j.baseAddress, j.count, cur, cur.count, &out, out.count))
        }
        return n > 0 ? String(decoding: out[0..<n], as: UTF8.self) : nil
    }
}
