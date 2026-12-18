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
