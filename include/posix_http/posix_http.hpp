// SPDX-License-Identifier: MIT
#pragma once

/// \file posix_http.hpp
/// Umbrella header: the version constants and each public header. It leaves out
/// the implementation headers (`detail/`). The HTTP service is emb-http's:
/// include `emb_http/emb_http.hpp` for it.

// IWYU pragma: begin_exports
#include "posix_http/posix_transport.hpp"

// IWYU pragma: end_exports

namespace posix_http {

// Semantic version of the library, mirroring project(posix_http VERSION ...).
/// Major version component.
inline constexpr int VERSION_MAJOR = 0;
/// Minor version component.
inline constexpr int VERSION_MINOR = 1;
/// Patch version component.
inline constexpr int VERSION_PATCH = 0;

}  // namespace posix_http
