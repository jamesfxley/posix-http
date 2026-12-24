# SPDX-License-Identifier: MIT
cmake_minimum_required(VERSION 3.26)
project(posix_http_consumer_smoke LANGUAGES CXX)

# house_cxx_strict_consumer comes from House's modules, which the consumer gate
# adds to CMAKE_MODULE_PATH. A configuration by hand passes
# -DCMAKE_MODULE_PATH=<checkout>/infra/cxx/cmake.
include(house_consumer)

# The installed package finds emb-http, which supplies the profile
# definitions. The smoke test must be excluded by .lintignore because it has
# no entry in the merged compile database.
find_package(posix_http CONFIG REQUIRED)

add_executable(consumer_smoke consumer_smoke.cxx)

# Naming each exported target detects a missing export. The emb_http targets
# come from the package posix_http finds, so naming them detects a missing
# dependency, including the shipped test double.
target_link_libraries(consumer_smoke PRIVATE
    emb_http::core
    emb_http::config
    emb_http::tcp
    emb_http::http
    emb_http::testing
    posix_http::core
    posix_http::tcp
)

target_compile_features(consumer_smoke PRIVATE cxx_std_20)

# The source asserts that the installed headers carry the version of the package
# that was found.
target_compile_definitions(consumer_smoke PRIVATE
    POSIX_HTTP_FOUND_VERSION_MAJOR=${posix_http_VERSION_MAJOR}
    POSIX_HTTP_FOUND_VERSION_MINOR=${posix_http_VERSION_MINOR}
    POSIX_HTTP_FOUND_VERSION_PATCH=${posix_http_VERSION_PATCH}
)

# Warnings fail here, in installed headers too, because .lintignore excludes
# this unit from clang-tidy.
house_cxx_strict_consumer(consumer_smoke)
