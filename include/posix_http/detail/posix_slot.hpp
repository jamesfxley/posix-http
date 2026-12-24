// SPDX-License-Identifier: MIT
#pragma once

/// \file posix_slot.hpp
/// Implementation detail of PosixTransport: the state it keeps for each
/// connection.

#include <cstddef>

#include "emb_http/config/sizing.hpp"
#include "emb_http/tcp/tcp_transport.hpp"
#include "emb_http/util/tx_ring.hpp"

namespace posix_http::detail {

/// Per-connection state of PosixTransport.
struct PosixSlot {
    /// The connected socket, or -1 when the slot is free.
    int fd = -1;
    /// Whether close_client() was called and the close waits to drain.
    bool close_pending = false;
    /// Whether shutdown(SHUT_WR) has sent our FIN after the last queued byte.
    bool write_shutdown = false;
    /// Whether the peer's FIN arrived while a close was pending.
    bool peer_closed = false;
    /// Whether the writer is owed an on_writable() once ring space is free.
    bool writable_due = false;
    /// Whether a socket error was found outside poll_once(), with its reason
    /// in `failure`; the next poll_once() tears the connection down.
    bool failed = false;
    /// The disconnect reason reported when `failed` is set.
    emb_http::DisconnectReason failure = emb_http::DisconnectReason::ABORTED;
    /// Bytes delivered through on_receive() and not yet returned by consume().
    std::size_t unconsumed = 0;
    /// Outbound bytes accepted by send() and not yet written to the socket.
    emb_http::TxRing<emb_http::TX_RING_CAPACITY> tx{};
};

}  // namespace posix_http::detail
