# SPDX-License-Identifier: MIT
# Transport over non-blocking POSIX sockets, driven by the application through
# poll_once(). It needs no library beyond emb-http, so the package exports it.
add_library(posix_http_tcp STATIC
    posix_transport.cpp
)
add_library(posix_http::tcp ALIAS posix_http_tcp)

target_sources(posix_http_tcp PUBLIC
    FILE_SET HEADERS
    BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/include
    FILES
        include/posix_http/tcp/posix_transport.hpp
)

target_include_directories(posix_http_tcp PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_compile_features(posix_http_tcp PUBLIC cxx_std_20)

target_link_libraries(posix_http_tcp PUBLIC
    emb_http::tcp
)

target_link_libraries(posix_http_tcp PRIVATE
    posix_http_strict
)
