# posix-http Architecture

This guide describes the POSIX transport. The portable core, meaning the HTTP
service, parser, slot table, deadline scheduler, `TxRing`, sizing
configuration and `FakeTcpTransport`, is documented in
[emb-http's architecture](https://github.com/jamesfxley/emb-http/blob/v0.2.0/docs/architecture.md).
Requirement IDs of this repository refer to the
[technical specification](technical-specification.md); `emb_http:` IDs are
emb-http's at v0.2.0 (EN-02.8).

```
             handlers (your code)
                    │
   ┌────────────────▼─────────────────────┐
   │ emb_http::HttpService                │  routing · parsing · responses ·
   │                                      │  keep-alive · timeouts · statistics
   └────────────────┬─────────────────────┘
                    │  emb_http::tcp::ITcpTransport
   ┌────────────────▼─────────────────────┐
   │ emb_http::tcp::TransportBase         │  ConnectionId · SlotTable ·
   │                                      │  TimeoutScheduler
   ├──────────────────────────────────────┤
   │ PosixTransport    src/               │  Linux host: POSIX sockets,
   │                                      │  poll(2) + self-pipe, app thread
   └──────────────────────────────────────┘
```

`PosixTransport` derives from emb-http's `TransportBase` and implements
`ITcpTransport`. The core owns slot counts, buffer sizes, header caps and
parser limits; this repository's target links `emb_http::config`, so the
transport and the service share one layout, which the consumer's
`EMB_HTTP_PROFILE` selects. The transport has no other library dependency.

## Connection identity and slots

`emb_http::ConnectionId` packs an 8-bit slot, 16-bit generation and 8-bit tag
(`emb_http:AR-4`). `SlotTable` stores fixed connection slots and advances the
generation on release. The transport slot holds the socket, a `TxRing` and
drain-close state; file descriptors do not cross the public interface. A
connection beyond `MAX_CONNECTIONS` is accepted and closed with a reset before
HTTP state is created (`emb_http:RR-3`), and `on_refused` increments
`refusals_slot_full`. Every operation on a stale id is ignored, including
after its slot is reused with a new generation.

## POSIX transport

`PosixTransport` (`src/`) implements `ITcpTransport` over sockets on
a Linux host. It starts no thread. The application calls `poll_once()`, which
builds a `poll(2)` set on the stack from the wake-up pipe, the listener and the
live slots, sleeps until the nearest deadline or the caller's timeout, then
services what is ready under a `CallbackScope` per unit of work. Callbacks run
there. Called outside a callback, `close_server()` also reports each disconnect
before it returns, and `close_client()` does so when it ends the connection at
once; a drain close is reported by a later `poll_once()` (AR-20).

- Slots hold the socket, the TX ring and the unconsumed-byte count. The ring
  keeps bytes the kernel has not yet taken; a successful `send(2)` releases
  them at once, because the kernel owns them from then. The ring's own bounds
  are emb-http's.
- `send()` copies into the ring, writes through at once, and sets a flag so
  that `poll_once()` raises `on_writable()` when ring space is free. A write
  error found inside `send()` marks the slot failed instead of tearing it down,
  so no disconnect callback can run inside `send()`; the next `poll_once()`
  reports it.
- Every accepted socket is non-blocking and close-on-exec, and takes
  `TCP_NODELAY` (AR-8). A socket that cannot take the option is refused.
- The RX window is the slot's unconsumed-byte count (AR-16). One buffer shared
  by all slots serves every read, since `on_receive()` borrows its span.
- A drain close is `shutdown(SHUT_WR)` after the ring empties, then reading
  and discarding until the peer's FIN (`emb_http:TR-5`).
- `signal_completion()` writes one byte to a non-blocking self-pipe. `poll_once()`
  drains the pipe before `on_poll()`, so a completion published before its
  signal is either seen by that `on_poll()` or leaves a byte for the next call
  (`emb_http:AR-9`). The completion lock is a `std::mutex`.
- The clock is a `TransportBase` hook, so host tests replace it to move
  time without sleeping.

## Connection teardown

Peer FIN, peer RST, timeouts, drained close and `close_server()` all reach
`TransportBase::teardown()`. It disarms the deadline, closes the socket,
advances the slot generation and reports a typed disconnect reason. A write
that finds the peer gone, by reset or by close, is reported as `peer_reset`
and raises no `SIGPIPE`. A `close_client()` that finds the connection reset is
reported as `peer_reset` too. The transport closes a socket with queued bytes
only after the ring has drained, except on a timeout, which resets the peer.

## RX path

```
socket ──► on_receive ──► service RX assembly buffer ──► parser
                                   │
                   consume(n) after the parser takes n bytes
                                   │
                        reading resumes below the window
```

The transport stops reading a socket while its unconsumed bytes reach
`ADVERTISED_RX_WINDOW` and reads again when the service's `consume()` brings
them below it (AR-16, `emb_http:AR-6`). The service's buffer covers the
advertised window: 2×MSS by default or 4×MSS for P8-RP2350, so a full window
always fits and no delivered byte is dropped. The window the peer sees is the
kernel's, not a byte-exact one.

## TX path

`send()` returns accepted bytes. A short return stalls the writer until
`on_writable` reports room; the writer's states belong to emb-http
(`emb_http:AR-5`). The transport copies into its ring and offers the kernel
the ring's unsent bytes (AR-15, `emb_http:AR-2`). A body larger than the ring
streams in bounded storage (`emb_http:AR-5`); emb-http's bench case for it,
`emb_http:PR-8`, is not run here (§12).

## Timeouts

`poll_once()` sleeps until the nearest armed deadline and scans when it wakes;
no worker runs. A deadline is late only by what the application's loop spends
outside `poll_once()`. Signed-difference arithmetic in the core handles the
32-bit millisecond wrap (`emb_http:AR-7`). The service arms the deadline for
each connection phase; the phases and their defaults are emb-http's
(`emb_http:TR-1` to `emb_http:TR-6`). The transport arms `emb_http:TR-5`'s
drain linger itself in `close_client()`.

## Allocation

The service, transport, routes and handler wiring allocate before `start()`.
The transport allocates nothing after start-up; a host test reads net heap
growth through emb-util's `HeapWatermark` (`emb_util:MR-1`) over a full
connection life (`emb_http:AR-1`). Copied `set_body()` is the core's bounded
exception.

## Test coverage

| Concern | Host-tested (GoogleTest) |
|---|---|
| POSIX transport (`PosixTransport`) over loopback sockets with a real peer | `posix_http_tcp_tests` |
| The version constants against the CMake version | `posix_http_core_tests`, and a `static_assert` in the library |
| Discarded results of `listen()`, `send()` and `poll_once()` | `posix_http_refuses_discarded_listen`, `posix_http_refuses_discarded_send`, `posix_http_refuses_discarded_poll_once`: each passes when its source does not compile |
| Documentation examples | `posix_http_doc_examples`, compiled without linking |
| Installed package | the `consumer` gate, once per profile |
| Portable core | emb-http's own tests |

No test covers the `EINTR` return of `poll_once()`, a failure of `poll(2)`, the
IPv4-only fallback of `PosixTransport::listen()` or its failure when
`getsockname()` fails, and a peer cannot observe `TCP_NODELAY`. Those are
review-only, as is the transport's handling of a kernel that refuses
`accept4()` for want of memory.

## Scope exclusions

TLS, HTTP/2+, client-side HTTP, WebSockets and wall-clock time are outside
scope. HTTP/2 changes framing, a client reverses connection ownership, and
WebSockets outlive a request. This repository holds no firmware transport; the
lwIP transports for the Raspberry Pi Pico 2 W are in pico-http.
