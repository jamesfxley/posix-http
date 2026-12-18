cmake_minimum_required(VERSION 3.26)
project(posix_http_consumer_smoke LANGUAGES CXX)

# The installed package finds emb-http, which supplies the profile
# definitions. The smoke test must be excluded by .lintignore because it has
# no entry in the merged compile database.
find_package(posix_http REQUIRED)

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
    posix_http::tcp
)

target_compile_features(consumer_smoke PRIVATE cxx_std_20)
