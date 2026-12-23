// SPDX-License-Identifier: MIT
#include <atomic>
#include <memory>
#include <utility>

#include "emb_http/emb_http.hpp"
#include "posix_http/tcp/posix_transport.hpp"

namespace doc_examples {
void posix_serving() {
#include "posix_serving.inc"
}
}  // namespace doc_examples
