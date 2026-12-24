# Using posix-http

This guide covers serving from a Linux host with `PosixTransport`. Routes,
body modes, keep-alive, timeouts and limits are emb-http's; see its [usage
guide](https://github.com/jamesfxley/emb-http/blob/v0.2.0/docs/usage-guide.md).

## Serving from a Linux host

`PosixTransport` (`posix_http/posix_http.hpp`, target `posix_http::core`)
serves over non-blocking POSIX sockets. The application owns the thread: it
calls `poll_once()` in a loop, and every handler runs inside that call. The
service owns the transport, so keep a reference to it before handing it over.

<!-- example: posix_serving -->
```cpp
#include <atomic>
#include <memory>
#include <utility>

#include "emb_http/emb_http.hpp"
#include "posix_http/posix_http.hpp"

std::atomic<bool> stop_requested{false};  // set by another thread or a signal handler

auto transport = std::make_unique<posix_http::PosixTransport>();
posix_http::PosixTransport& loop = *transport;  // the service owns the transport
auto server = std::make_unique<emb_http::HttpService>(std::move(transport));
const bool routed = server->add_route(
    "GET", "/status",
    [](const emb_http::HttpRequestView&, emb_http::HttpResponse& res) {
        static_cast<void>(res.set_body("ok"));
        return emb_http::Disposition::COMPLETE;
    });
if (!routed || !server->start(8080)) { /* the route or the port failed */ }

while (!stop_requested.load()) {
    // Sleeps for traffic, a deadline or a wake-up, at most 100 ms.
    if (loop.poll_once(100) == posix_http::PollStatus::FAILED) {
        break;
    }
}
server->stop();
```

`poll_once(timeout_ms)` waits at most the timeout, or until the nearest armed
deadline if that is sooner, then accepts connections, reads, writes and fires
expired deadlines. It returns `PollStatus::IDLE` or `ACTIVE`, `INTERRUPTED`
when a signal ended the wait (EINTR; it does not retry, so call it again),
`NOT_LISTENING` before `start()` or after `stop()`, and `FAILED` if `poll(2)`
fails or a callback called `poll_once()`. The result is `[[nodiscard]]`: a loop
that ignores `FAILED` spins without serving (AR-20). `start(0)` takes an
ephemeral port, which `bound_port()` reports.

Threading: call everything on the polling thread, including from handlers,
except `signal_completion()` and the completion lock, which any thread may use.
`HttpService::respond()` is therefore safe from a worker thread: it publishes
under the completion lock and wakes `poll_once()`, and the response is sent on
the polling thread. `signal_completion()` is also safe from a signal handler,
since it is one `write(2)` that preserves `errno`. The completion lock is a
`std::mutex`, so a handler must not call `respond()`.

The receive window is the kernel's: the transport stops reading a socket while
its unconsumed bytes reach the advertised window, so the window the peer sees
is not byte-exact (AR-16). A drain close ends when the peer closes, so a peer
that is slow to close, and not only one that is slow to read, is counted as
`timeout_drain` (`emb_http:TR-5`). The [specification](technical-specification.md)
states both.

## Version constants

The advertised version equals the version that the build system holds, and this
repository's own suite checks that (EN-06.2). A consumer checks the constants
against the major version, and below 1.0 the minor version, that it was written
for. An incompatible build then fails at compile time and not at the first
changed interface:

<!-- example: version_check -->
```cpp
static_assert(posix_http::VERSION_MAJOR == 0 && posix_http::VERSION_MINOR == 2,
              "written against posix_http 0.2");
```

The literal is the consumer's statement of what it depends on. The version
macros of the build system are a compile definition on this repository's targets
and never reach a consumer.
