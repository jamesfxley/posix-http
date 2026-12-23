# SPDX-License-Identifier: MIT
# Host tests of posix_http::tcp over loopback sockets.
find_package(Threads REQUIRED)

house_cxx_add_module_test(posix_http tcp
    SOURCES
        posix_transport_test.cpp
        posix_http_test.cpp
        peer.cpp
    LIBRARIES
        posix_http::tcp
        emb_http::http
        emb_util::heap
        Threads::Threads
)

# Compile failures. The probe source builds normally here, so that it is known
# to be sound. A refusal test builds it again with PROBE defined, which selects
# one statement that must fail to compile for the reason EXPECT names.
add_library(posix_http_tcp_refusal_probe OBJECT refusal_probe.cpp)
target_link_libraries(posix_http_tcp_refusal_probe PRIVATE
    posix_http_strict posix_http::tcp)

function(posix_http_tcp_refusal NAME PROBE EXPECT)
    house_cxx_add_refusal_test(${NAME} PACKAGE posix_http
        SOURCE refusal_probe.cpp DEFINITIONS PROBE=${PROBE}
        LIBRARIES posix_http::tcp EXPECT "${EXPECT}")
endfunction()

posix_http_tcp_refusal(posix_http_refuses_discarded_listen 1 "nodiscard")
posix_http_tcp_refusal(posix_http_refuses_discarded_send 2 "nodiscard")
