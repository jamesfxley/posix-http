// SPDX-License-Identifier: MIT
#pragma once

/// \file support.hpp
/// What the PosixTransport tests share: a transport whose clock the test can
/// own, a checked poll, and a bounded polling loop.

#include <chrono>
#include <cstdint>

#include <gtest/gtest.h>

#include "posix_http/posix_transport.hpp"

namespace posix_http::tcp_test {

/// A PosixTransport that reads the real monotonic clock until a test takes
/// over the clock, after which time moves only when the test advances it. The
/// override is the transport's own clock hook, so no test-only API exists on
/// the transport.
class ClockedTransport final : public PosixTransport {
   public:
    /// Replace the clock with `now_ms`; it stays still until advance().
    void use_fake_clock(std::uint32_t now_ms) noexcept {
        fake_ = true;
        now_ms_ = now_ms;
    }

    /// Move the fake clock forward, wrapping at 32 bits as the real one does.
    void advance(std::uint32_t ms) noexcept { now_ms_ += ms; }

   protected:
    [[nodiscard]] std::uint32_t clock_ms() const override {
        return fake_ ? now_ms_ : PosixTransport::clock_ms();
    }

   private:
    bool fake_ = false;
    std::uint32_t now_ms_ = 0;
};

/// Call poll_once() where the test reads the outcome elsewhere. The test fails
/// if the call did not poll; in a forked child the failure is not reported.
inline void poll(PosixTransport& transport, std::uint32_t timeout_ms) {
    const PollStatus status = transport.poll_once(timeout_ms);
    EXPECT_NE(status, PollStatus::FAILED);
    EXPECT_NE(status, PollStatus::NOT_LISTENING);
}

/// How long a test waits for something that must happen. It is an upper bound
/// for a failing run; a passing run returns as soon as the condition holds.
inline constexpr std::chrono::seconds WAIT_LIMIT{10};

/// Call poll_once() on `transport` until `done()` is true or WAIT_LIMIT
/// passes. `done` may do work, such as reading a peer. Returns whether it
/// became true.
template <typename Done>
bool pump_until(PosixTransport& transport, const Done& done) {
    const auto deadline = std::chrono::steady_clock::now() + WAIT_LIMIT;
    while (!done()) {
        if (std::chrono::steady_clock::now() >= deadline) {
            return false;
        }
        poll(transport, 5);
    }
    return true;
}

}  // namespace posix_http::tcp_test
