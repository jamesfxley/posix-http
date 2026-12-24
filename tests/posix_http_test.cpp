// SPDX-License-Identifier: MIT
// The umbrella compiles under analysis. Its version is checked against CMake.
#include "posix_http/posix_http.hpp"

#include <gtest/gtest.h>

// CMake supplies the expected version. Copying header literals would hide
// drift.
TEST(PosixHttp, VersionMatchesTheBuildSystem) {
    EXPECT_EQ(posix_http::VERSION_MAJOR, POSIX_HTTP_CMAKE_VERSION_MAJOR);
    EXPECT_EQ(posix_http::VERSION_MINOR, POSIX_HTTP_CMAKE_VERSION_MINOR);
    EXPECT_EQ(posix_http::VERSION_PATCH, POSIX_HTTP_CMAKE_VERSION_PATCH);
}
