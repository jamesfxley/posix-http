# posix-http Technical Specification

**Status:** Normative.

Section numbers match emb-http's specification, so gaps in the numbering are
deliberate. An AR number here can name another requirement in emb-http, as
AR-15 does; the prefix `emb_http:` tells them apart.

This specification defines the requirements of the POSIX transport adapter,
`PosixTransport`. The portable core it serves, including the HTTP parser,
router, response writer, keep-alive and timeout policy and statistics, is
[emb-http](https://github.com/jamesfxley/emb-http). Its
[specification at `v0.2.0`](https://github.com/jamesfxley/emb-http/blob/v0.2.0/docs/technical-specification.md)
owns the requirements this repository conforms to under the IDs they carry
there. This document cites them as `emb_http:<ID>` (EN-02.8) and does not
define them again; an unqualified ID is this repository's.

posix-http owns AR-8, AR-15, AR-16, AR-20 and AR-21 (§4), its scope and host
transport statement (§1) and its platform constraints (§2). It states, for each emb-http
requirement the transport meets, what the transport does (§4) and what
establishes it (§12), and which emb-http obligations on adapters it does not
yet meet (§12). [architecture.md](architecture.md) describes the
implementation.

---

## 1. Scope and targets

| | |
|---|---|
| Host transport | `PosixTransport` (`posix_http::tcp`) serves from a Linux host over non-blocking POSIX sockets, driven by the application's own thread through `poll_once()`. It carries emb-http's `ITcpTransport` contract and the host tests of §12. |
| Core | emb-http at the revision `CMakeLists.txt` pins, `v0.2.0`. Its public API is `namespace emb_http` under the `emb_http/` header prefix. |
| Profile | emb-http's `EMB_HTTP_PROFILE`, set by the consumer. This repository declares none. |
| Protocol | The HTTP/1.1 server subset of emb-http's §9; HTTP/1.0 clients are supported. |
| Out of scope | Hosts other than Linux (FW-5); firmware and lwIP transports, which another repository holds; TLS/HTTPS; HTTP/2+; client-side HTTP; wall-clock time. |

The public API of this repository is the target `posix_http::tcp` and the
umbrella target `posix_http::core`, in `namespace posix_http` under the
`posix_http/` header prefix, and follows
[EN-06.1](../infra/standard/engineering/06-release-and-versioning.md).
`posix_http::strict` is an internal export the package's link closure needs.
The `posix_http::detail` namespace and the headers under `posix_http/detail/`
are not public API. A consumer includes the
core's headers from `emb_http/` and links `emb_http::` targets itself.

## 2. Platform constraints and assumptions

1. **Linux.** The transport creates its sockets and pipe with `accept4()`,
   `pipe2()` and the `SOCK_NONBLOCK` and `SOCK_CLOEXEC` flags. On another host
   the configure states that no transport is built.
2. **The application owns the thread.** The transport depends on the
   application calling `poll_once()` in a loop (AR-20).
3. **The kernel's window.** The receive window the peer sees is the kernel's,
   not a byte-exact one (AR-16).
4. **Dependencies.** emb-http and, through it, emb-util. No other library.

## 4. Architecture requirements (AR)

posix-http defines five requirements. Every other AR ID is emb-http's; what
the transport does for each it meets is in the table that follows them.

| ID | Requirement |
|---|---|
| **AR-8** | **Nagle disabled** (`TCP_NODELAY`) on every accepted connection. A socket that cannot take the option is refused. |
| **AR-15** | **The transport sizes each write to what the kernel accepts, and keeps the rest.** `PosixTransport` offers the kernel the ring's unsent bytes, accepts a `send()` larger than the ring in part, retains what the kernel does not take, and raises `on_writable()` after a send without waiting out the poll timeout and never while the ring has no space. No accepted byte is dropped (`emb_http:AR-5`). |
| **AR-16** | **The transport turns the receive credit the core returns into its socket's reading.** Credit returns only for consumed bytes (`emb_http:AR-6`). `PosixTransport` stops reading a socket while its unconsumed bytes reach `ADVERTISED_RX_WINDOW` and reads again when `consume()` brings them below it, so no more than one window is ever delivered unconsumed and a partial consume reopens only the bytes it returns. The window the peer sees is the kernel's, and the kernel buffer may absorb more than one window before the peer blocks. A reset is still noticed while reading is held off. |
| **AR-20** | **The application's thread drives the transport, and each poll reports its outcome.** `PosixTransport` starts no thread. Every callback runs on the thread that calls the transport: inside `poll_once()`, or, for `on_disconnect()`, inside a `close_client()` or `close_server()` call that ends the connection at once. Only `signal_completion()`, `lock_completions()` and `unlock_completions()` may be called from another thread. `poll_once()` returns a `PollStatus`: `IDLE` when it found nothing to do, `ACTIVE` when it handled something, `INTERRUPTED` when a signal ended the wait, `NOT_LISTENING` when no listener is open, and `FAILED` when `poll(2)` failed or a callback called it. The result is `[[nodiscard]]`. |
| **AR-21** | **The installed package is complete.** `find_package(posix_http)` finds the package and emb-http with it, and its headers, targets and version constants serve a consumer without this repository's sources. |

### What the transport adds to emb-http's requirements

| ID | What the transport does |
|---|---|
| `emb_http:AR-1` | The transport allocates nothing in steady state: accepting, receiving, echoing, arming timeouts, signalling and tearing a connection down leave net heap growth at zero (§12). |
| `emb_http:AR-2` | The transport copies into its ring and writes through. |
| `emb_http:AR-4` | Connection handles are the core's `{slot index, generation}` IDs, never a file descriptor. |
| `emb_http:AR-7` | The clock is `std::chrono::steady_clock` (`CLOCK_MONOTONIC`) in milliseconds, truncated to 32 bits. |
| `emb_http:AR-9` | `signal_completion()` wakes `poll_once()` from any thread and from a signal handler. The completion lock is a `std::mutex`, so `respond()` is not signal-handler safe, only `signal_completion()` is. |
| `emb_http:AR-17` | `listen()` returns false when the call did not start a listener, also when the transport already listens, and `send()` returns the bytes it accepted. Both results are `[[nodiscard]]` on `PosixTransport` too, because an override does not inherit the attribute. |

## 7. Boundary enforcement (BR)

emb-http owns `emb_http:BR-1` to `emb_http:BR-14`, with their limits, statuses
and configuration constants (its §7). The transport adds only the connection
cap: it refuses the connection beyond `MAX_CONNECTIONS` at the TCP layer, with
a reset and no HTTP response (`emb_http:BR-6`, `emb_http:RR-3`).

## 8. Timing and timeout requirements (TR)

emb-http owns `emb_http:TR-1` to `emb_http:TR-6`, with their values and
precision (its §8). The transport has no worker: `poll_once()` sleeps until the
nearest deadline and scans when it wakes, so a deadline is late only by what
the application's loop spends outside `poll_once()`.

A drain close completes when the ring is flushed to the kernel,
`shutdown(SHUT_WR)` sends FIN, and the peer's FIN arrives, with what the peer
still sends read and discarded; the close is reported as `server_closed`. A
peer that does not close within the linger is reset and counted as
`timeout_drain`. A peer that reads promptly but closes late is therefore
counted as a drain timeout (`emb_http:TR-5`).

## 10. Observability requirements (OR)

emb-http owns `emb_http:OR-1` to `emb_http:OR-4` (its §10). The transport
counts what only it can see: `refusals_slot_full` when a connection is
refused, and the disconnect reasons it classifies (`peer_closed`,
`peer_reset`, `server_closed` and the timeouts).

## 12. Traceability matrix

Host-side tests are named by their CTest target. The target the rows below cite
is `posix_http_tcp_tests` (the transport over loopback sockets with a real peer
socket, in `tests/`). The three `posix_http_refuses_discarded_*` cases are
CTest tests that a source does not compile. The `consumer` gate cases are cited
by name.

The POSIX tests do not cover the `EINTR` return of `poll_once()`, a failure of
`poll(2)`, the IPv4-only fallback of `PosixTransport::listen()` or its failure
when `getsockname()` fails, and they cannot observe `TCP_NODELAY` (AR-8). Those
are review-only, as is the transport's handling of a kernel that refuses
`accept4()` for want of memory.

Requirement IDs are cited in the code and tests that implement and exercise
them; review checks these citations (EN-02.1). The first five rows are this
repository's requirements. Every other row is an emb-http requirement at
`v0.2.0`, cited `emb_http:<ID>` (EN-02.8), and lists only the evidence this
repository holds; emb-http's own matrix lists the core's tests.

| Req | Test(s) | Pass criterion |
|---|---|---|
| AR-8 | `PosixTransport` sets `TCP_NODELAY` in `accept_pending()` (review) | **Review.** The peer cannot observe the option on the accepted socket, so the transport has no test; a socket that cannot take it is refused. |
| AR-15 | `posix_http_tcp_tests` — `SendAcceptsPartiallyAndResumesOnWritable`, `AcceptedBytesSurviveAPeerThatStopsReading`, `OnWritableFollowsASendWithoutWaitingOutTheTimeout`, `OnWritableIsNotRaisedWhileTheRingIsFull` | Over loopback sockets: a send larger than the ring is accepted in part and resumes on `on_writable`; with the peer reading nothing, every accepted byte still arrives in order once it reads. `PosixTransport` raises `on_writable()` after a send without waiting out the poll timeout, and never while the ring has no space. |
| AR-16 | `posix_http_tcp_tests` — `ReceiveWindowIsHeldWhileBytesAreUnconsumed`, `PartialConsumeReopensOnlyTheConsumedBytes`, `PeerResetIsSeenWhileTheWindowIsHeld` | Over loopback sockets: unconsumed bytes stop delivery at exactly `ADVERTISED_RX_WINDOW` while the peer's own send blocks; `consume()` resumes delivery and the peer sends again; a partial consume reopens only what it returns; a reset is still noticed while reading is held off. |
| AR-20 | `posix_http_tcp_tests` — `PollOnceBeforeListenReportsNotListening`, `PollOnceReturnsIdleAtTheTimeoutWithNothingToDo`, `SignalFromAnotherThreadWakesPollOnce`, `PollOnceFromACallbackReturnsFailed`, `PollOnceFromADisconnectInCloseServerReturnsFailed`, `CloseClientOnAResetConnectionReportsBeforeItReturns`, `CloseServerTearsEveryConnectionDownAsServerClosed`; CTest `posix_http_refuses_discarded_poll_once`; review | `poll_once()` returns `NOT_LISTENING` before `listen()` and after `close_server()`, `IDLE` at its timeout, `ACTIVE` when a wake-up ends the wait, and `FAILED` when a callback calls it, inside `poll_once()`, `close_client()` or `close_server()`. Outside a callback, `on_disconnect()` has run for each connection when `close_server()` returns, and for a connection that the peer has reset when `close_client()` returns. A call that discards the result does not compile under `-Werror`. **Review:** the transport starts no thread, `INTERRUPTED`, and a failure of `poll(2)`. |
| AR-21 | The `consumer` gate, cases `default` and `p8-rp2350` in `house.toml` | A relocated consumer finds the package, compiles its headers under strict warnings, and its version constants equal the version of the package it found. It links `posix_http::core` and `posix_http::tcp`, listens on an ephemeral port, polls once and starts the core's service on `PosixTransport`. |
| `emb_http:AR-1` | `posix_http_tcp_tests` — `SteadyStateLeavesNoNetHeapGrowth` | `PosixTransport` accepting, receiving, echoing, arming timeouts, signalling and tearing a connection down leaves net heap growth at zero, read through emb-util's net-heap watermark. The watermark cannot see an allocation that is freed again before it is read, and a sanitiser replaces the allocator it reads, so the case skips there. The core's own cases are emb-http's. |
| `emb_http:AR-2` | Review of the TX path | The transport copies each accepted byte once into its ring and sends from it. Review-only: no runtime copy counter exists. The RX and body-copy paths are emb-http's. |
| `emb_http:AR-4` | `posix_http_tcp_tests` — `StaleIdsAreInert`, `AReusedSlotStartsClean` | `PosixTransport` ignores every operation on a stale id, including after its slot is reused with a new generation. A slot reused by a later connection starts with an empty ring and no unconsumed bytes. The slot table's own tests are emb-http's. |
| `emb_http:AR-7` | `posix_http_tcp_tests` — `DeadlinesHoldAcrossTheClockWrap`, `PollOnceWakesForTheNearestDeadline`, `ExpiredDeadlinesFireInTheCallThatAWakeUpEnds` | `poll_once()` crosses the 2³² ms wrap without firing a deadline early or late and wakes for a deadline well before its own timeout. An expired deadline fires in the call that a wake-up ends. The wrap arithmetic itself (`ms_until_next()`, `TimeReachedTest`) is tested in emb-http. |
| `emb_http:AR-9` | `posix_http_tcp_tests` — `SignalFromAnotherThreadWakesPollOnce`, `SignalCompletionNeverBlocksAndCoalesces`, `CompletionLockExcludesOtherThreads`, `SignalCompletionIsSafeFromASignalHandler`, `ADeferredResponseCompletedFromAnotherThreadIsSent` | `signal_completion()` from another thread wakes `poll_once()` and `on_poll()` runs on the polling thread; 200,000 signals neither block nor cost more than one `on_poll()`; the completion lock excludes two threads (ThreadSanitizer clean); the call preserves `errno` from a signal handler; a deferred `respond()` from another thread is sent over real sockets. |
| `emb_http:AR-17` | `posix_http_tcp_tests` — `ListenReportsTheEphemeralPortItBound`, `ListenFailsForAPortInUse`, `SendAcceptsPartiallyAndResumesOnWritable`; CTest `posix_http_refuses_discarded_listen`, `posix_http_refuses_discarded_send` | A second `listen()` and one on a port in use return false; `send()` returns the bytes it accepted. A call on a `PosixTransport` object that discards either result does not compile under `-Werror`. Clang also refuses the call through a reference or a pointer; GCC does not report it there, because the call is virtual. |
| `emb_http:RR-3` | `posix_http_tcp_tests` — `ASlotShortageRefusesTheExtraConnection` | With every slot taken the connection past the cap is accepted and closed with RST, `on_refused()` fires once, and the others are unaffected. |
| `emb_http:BR-1..BR-11` | `posix_http_tcp_tests` — `ASlotShortageRefusesTheExtraConnection` (`emb_http:BR-6`) | `emb_http:BR-6` is the connection cap: the connection past the cap is accepted and closed with a reset, and no HTTP bytes follow. The other boundary rules are emb-http's parser and headers tests. |
| `emb_http:TR-1` | `posix_http_tcp_tests` — `EachTimeoutKindTearsDownWithItsReason` | On the POSIX transport the deadline fires at its time and not before, with the reason of its kind, on a test-owned clock. |
| `emb_http:TR-2` | `posix_http_tcp_tests` — `EachTimeoutKindTearsDownWithItsReason` | As `emb_http:TR-1`. emb-http's band tests cover the service's deadline. |
| `emb_http:TR-3` | `posix_http_tcp_tests` — `EachTimeoutKindTearsDownWithItsReason` | As `emb_http:TR-1`. |
| `emb_http:TR-4` | `posix_http_tcp_tests` — `EachTimeoutKindTearsDownWithItsReason` | As `emb_http:TR-1`. |
| `emb_http:TR-5` | `posix_http_tcp_tests` — `CloseClientDeliversQueuedBytesThenCloses`, `DrainLingerExpiryTearsDownWithTimeoutDrain`, `ArmTimeoutIgnoresDrain`, `ConnectionCloseDrainsThenClosesAsServerClosed`, `BytesSentDuringADrainAreReadAndDiscarded`, `DrainTimeoutResetsThePeer`, `DrainTimeoutWithAnEmptyRingResetsThePeer` | Bytes queued in the ring all reach the peer before FIN, the close completes as `server_closed` when the peer closes, and a peer that never closes is reset when the linger expires, counted as `timeout_drain`. The sink hears nothing sent during a drain, and a linger that expires with bytes still queued resets the peer. |
| `emb_http:TR-6` | `posix_http_tcp_tests` — `EachTimeoutKindTearsDownWithItsReason` | As `emb_http:TR-1`. |
| `emb_http:OR-1` | `posix_http_tcp_tests` — `PeerCloseReportsPeerClosed`, `PeerResetReportsPeerReset`, `SendToAResetPeerFailsTheConnectionAsPeerReset`, `SendToAClosedPeerIsPeerResetAndRaisesNoSigpipe`, `AResetWhileBytesAreQueuedReportsPeerReset`, `CloseClientOnAResetConnectionReportsBeforeItReturns`, `CloseServerTearsEveryConnectionDownAsServerClosed` | `PosixTransport` reports `peer_closed`, `peer_reset` and `server_closed` for the matching causes. A write that finds the peer gone, by reset or by close, is `peer_reset` and raises no `SIGPIPE`. A `close_client()` on a connection that the peer has reset is `peer_reset`. |
| `emb_http:AR-5`, `emb_http:AR-6` | AR-15, AR-16 | How the transport sizes each write and turns consumed bytes into reading is AR-15's and AR-16's row. |

### Obligations on adapters that this repository does not yet meet

emb-http `v0.2.0` asks every adapter to implement the abstract
`emb_http::bench::IPlatform`, so that its one bench library and driver measure
the adapter under the same names (`emb_http:AR-14`), and to report the
durations of its lock holds through `IPlatform::lock_hold_stats()`
(`emb_http:AR-3`), including the receive timing of `emb_http:PR-2`. It also
asks each adapter's specification to state the targets emb-http leaves to the
adapter: `emb_http:PR-1` and `emb_http:PR-3` to `emb_http:PR-7`. This
repository has no `IPlatform` for `PosixTransport`, so it meets none of these:
it reports no lock-hold durations or receive timing, and the targets of
`emb_http:PR-1` and `emb_http:PR-3` to `emb_http:PR-7` are undeclared.

emb-http's bench cases run against an adapter, so the requirements they
verify are unverified here until the bench runs on this transport:
`emb_http:PR-8` (a download larger than the ring), `emb_http:PR-9` (which
applies only once `/info` reports `retransmission_timeout_ms`),
`emb_http:RR-1`, `emb_http:RR-2` and `emb_http:RR-4` to `emb_http:RR-6`, and
the adapter-supplied fields of `emb_http:OR-2` (`alloc_failures`) and
`emb_http:OR-4` (`transport_connection_capacity`,
`retransmission_timeout_ms` and the adapter's own entries). The work is FW-7
in [future-work.md](future-work.md).

The other emb-http requirements, `emb_http:AR-11`, `emb_http:AR-13`,
`emb_http:AR-15`, `emb_http:AR-18`, `emb_http:AR-19`, `emb_http:BR-12` to
`emb_http:BR-14`, `emb_http:NR-1` to `emb_http:NR-10` and `emb_http:OR-3`,
belong wholly to the core or to the bench library. This repository adds nothing
to them.
