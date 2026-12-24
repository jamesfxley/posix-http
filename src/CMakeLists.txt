# SPDX-License-Identifier: MIT
set(POSIX_HTTP_PUBLIC_INCLUDE_DIR ${PROJECT_SOURCE_DIR}/include)

# Transport over non-blocking POSIX sockets, driven by the application through
# poll_once(). It needs no library beyond emb-http, so the package exports it.
add_library(posix_http_tcp STATIC
    posix_transport.cpp
)
add_library(posix_http::tcp ALIAS posix_http_tcp)

target_sources(posix_http_tcp PUBLIC
    FILE_SET HEADERS
    BASE_DIRS ${POSIX_HTTP_PUBLIC_INCLUDE_DIR}
    FILES
        ${POSIX_HTTP_PUBLIC_INCLUDE_DIR}/posix_http/detail/posix_slot.hpp
        ${POSIX_HTTP_PUBLIC_INCLUDE_DIR}/posix_http/posix_transport.hpp
)

target_include_directories(posix_http_tcp PUBLIC
    $<BUILD_INTERFACE:${POSIX_HTTP_PUBLIC_INCLUDE_DIR}>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_compile_features(posix_http_tcp PUBLIC cxx_std_20)

target_link_libraries(posix_http_tcp PUBLIC
    emb_http::tcp
)

target_link_libraries(posix_http_tcp PRIVATE
    posix_http_strict
)

# The library compares the header constants with the CMake version.
house_cxx_version_definitions(posix_http_tcp posix_http PRIVATE)

# The umbrella target alone installs the umbrella header.
add_library(posix_http_core INTERFACE)
add_library(posix_http::core ALIAS posix_http_core)

target_sources(posix_http_core INTERFACE
    FILE_SET HEADERS
    BASE_DIRS ${POSIX_HTTP_PUBLIC_INCLUDE_DIR}
    FILES
        ${POSIX_HTTP_PUBLIC_INCLUDE_DIR}/posix_http/posix_http.hpp
)

target_include_directories(posix_http_core INTERFACE
    $<BUILD_INTERFACE:${POSIX_HTTP_PUBLIC_INCLUDE_DIR}>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_compile_features(posix_http_core INTERFACE cxx_std_20)

target_link_libraries(posix_http_core INTERFACE
    posix_http::tcp
)
