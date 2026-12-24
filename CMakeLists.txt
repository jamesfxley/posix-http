# SPDX-License-Identifier: MIT
cmake_minimum_required(VERSION 3.26)

include(cmake/house_bootstrap.cmake)

project(posix_http VERSION 0.1.0 LANGUAGES CXX)

house_cxx_common_settings(OFF)

# Every compiled source is owned, so -Werror applies to all of them.
house_cxx_add_strict_target(posix_http_strict)

# Sanitisers are set before creating GoogleTest so both sides of library
# boundaries are instrumented.
house_cxx_enable_sanitizers(POSIX_HTTP)

# Options are declared before subdirectories read them.
house_cxx_declare_tests_option(POSIX_HTTP)

# The top-level project owns package exports.
house_cxx_declare_install_option(POSIX_HTTP)

# The transport uses accept4(), pipe2() and the SOCK_* creation flags, which
# Linux provides. Another host configures without building it.
if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    message(STATUS
        "posix_http: ${CMAKE_SYSTEM_NAME} is not Linux, so the POSIX "
        "transport is not built; see docs/future-work.md (FW-5).")
    return()
endif()

# Exported targets need their dependencies in an export set, so dependency
# install rules are enabled before fetching. The sizing profile is emb-http's
# EMB_HTTP_PROFILE, which the consumer sets; this package declares none.
house_cxx_propagate_install(POSIX_HTTP EMB_HTTP EMB_UTIL)
house_cxx_dependency(emb_util
    REPOSITORY https://github.com/jamesfxley/emb-util.git
    REVISION b950047e8ec6e2a2aebb04c59d82ff333abc47f6)
house_cxx_dependency(emb_http
    REPOSITORY https://github.com/jamesfxley/emb-http.git
    REVISION f622a53fff0290ee568373c1b73e793420d9a44b)
house_cxx_make_available(emb_util emb_http)

add_subdirectory(src)

if(POSIX_HTTP_ENABLE_TESTS)
    house_cxx_enable_gtest()
    add_subdirectory(tests)
endif()

if(POSIX_HTTP_ENABLE_INSTALL)
    # The installed package serves a consumer on its own (AR-21).
    # house_cxx_install_package strips the namespace prefix so imported
    # targets match source targets.
    house_cxx_install_package(
        PACKAGE posix_http VERSION ${PROJECT_VERSION}
        NAMESPACE posix_http
        TARGETS
            posix_http_strict
            posix_http_core
            posix_http_tcp
        DEPENDS emb_http
    )
endif()
