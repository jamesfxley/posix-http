// SPDX-License-Identifier: MIT
// Compile-failure probes. With PROBE undefined the file builds normally.
// Each PROBE value enables one statement that the build must refuse, because
// it discards a result that reports a failure (emb_http:AR-17, AR-20).
#include <array>
#include <cstdint>

#include "emb_http/tcp/connection_id.hpp"
#include "posix_http/posix_transport.hpp"

namespace {

// The transport is a local object, not a reference: GCC reports a discarded
// result of a virtual call only where it knows the object's type.
[[maybe_unused]] void refusal_probe() {
    posix_http::PosixTransport transport;
    [[maybe_unused]] const emb_http::tcp::ConnectionId client;
    [[maybe_unused]] const std::array<std::uint8_t, 1> data{};
#if defined(PROBE) && PROBE == 1
    transport.listen(0);
#elif defined(PROBE) && PROBE == 2
    transport.send(client, data);
#elif defined(PROBE) && PROBE == 3
    transport.poll_once(0);
#else
    static_cast<void>(transport.listen(0));
    static_cast<void>(transport.send(client, data));
    static_cast<void>(transport.poll_once(0));
#endif
}

}  // namespace
