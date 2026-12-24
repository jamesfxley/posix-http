# posix-http

[![CI](https://github.com/jamesfxley/posix-http/actions/workflows/ci.yml/badge.svg)](https://github.com/jamesfxley/posix-http/actions/workflows/ci.yml)

posix-http serves HTTP from a Linux host over non-blocking POSIX sockets. It
is the POSIX transport adapter of
[emb-http](https://github.com/jamesfxley/emb-http), the portable HTTP/1.1
server core: it implements emb-http's `ITcpTransport`, and `HttpService`, the
parser and the sizing profiles are emb-http's. It needs no Pico SDK, no lwIP
and no other library.

The lwIP transports for the Raspberry Pi Pico 2 W are in
[pico-http](https://github.com/jamesfxley/pico-http).

All symbols live in `namespace posix_http` with headers under the
`posix_http/` prefix. The core's symbols live in `namespace emb_http` with
headers under `emb_http/`.

## Quick start

```cmake
include(FetchContent)
FetchContent_Declare(posix_http
    GIT_REPOSITORY https://github.com/jamesfxley/posix-http.git
    GIT_TAG v0.2.0)  # pin the release you build against
set(EMB_HTTP_PROFILE default CACHE STRING "")  # emb-http's sizing profile
FetchContent_MakeAvailable(posix_http)

target_link_libraries(app PRIVATE posix_http::core emb_http::core)
```

`posix_http::core` gives the transport and `posix_http/posix_http.hpp`; the
application names `emb_http::core` for the service and `emb_http/emb_http.hpp`.
The installed package finds emb-http through `find_package(emb_http)`:

```cmake
find_package(posix_http CONFIG REQUIRED)
target_link_libraries(app PRIVATE posix_http::core emb_http::core)
```

The application gives the service a `PosixTransport` and calls `poll_once()`
in a loop on its own thread. No thread is started for you. The transport
listens on the IPv6 wildcard address, which also accepts IPv4. The
[usage guide](docs/usage-guide.md#serving-from-a-linux-host) has the loop, its
threading rules and how the receive window and the drain close behave.

Routes, body modes, keep-alive, timeouts, limits, statistics and the host
test double are emb-http's; its [usage
guide](https://github.com/jamesfxley/emb-http/blob/v0.2.0/docs/usage-guide.md)
covers them.

## Layout

| Target | Contents |
|---|---|
| `posix_http::core` | Umbrella INTERFACE target: `posix_http/posix_http.hpp`, with the version constants, and a link to `posix_http::tcp` |
| `posix_http::tcp` | `PosixTransport`, a transport over non-blocking POSIX sockets. The application calls `poll_once()` on its own thread, and every callback runs on that thread; `poll(2)` supplies readiness and a self-pipe wakes it for deferred completions. It installs with the package. |

The core targets are emb-http's: `emb_http::core` (the umbrella),
`emb_http::config`, `emb_http::util`, `emb_http::tcp`, `emb_http::http`,
`emb_http::bench` and `emb_http::testing`. The build is Linux only: on another
host the configure says so and builds no transport (see
[future work](docs/future-work.md)).

Product dependency pins live in `CMakeLists.txt`: emb-http and emb-util. The
`infra` submodule supplies the pinned House build support. Source overrides
are explicit; sibling checkouts are not discovered.

## Sizing profile

The profile is emb-http's, selected whole-build at configure time with
`EMB_HTTP_PROFILE` (`default` or `p8-rp2350`); posix-http declares none of its
own. emb-http's [custom-profile
guide](https://github.com/jamesfxley/emb-http/blob/v0.2.0/docs/usage-guide.md#a-custom-profile)
covers replacement profiles.

## Building & tests

Initialise the pinned dependencies with `git submodule update --init
--recursive`. House supplies the build helpers, gates and the devcontainer.
`CMakeLists.txt` declares product revisions.

```sh
python3 dev.py check
python3 dev.py build --tree host
python3 dev.py gate consumer
```

Host tests are configured when posix-http is the top-level project. They run
the transport over loopback sockets with a real peer; the core's tests run in
emb-http. [docs/orientation.md](docs/orientation.md) lists the commands and
the layout.

## Documentation

- [Documentation index](docs/README.md): what each document is for
- [Orientation](docs/orientation.md): commands, conventions and traps, before
  a first change
- [Contributing](CONTRIBUTING.md): how a change is proposed, and what the gates
  ask of it
- [Technical specification](docs/technical-specification.md): normative; the
  requirements this repository owns, its conformance to emb-http's, and the
  traceability matrix
- [Architecture](docs/architecture.md): how the transport works
- [Usage guide](docs/usage-guide.md): serving from a Linux host
- [Future work](docs/future-work.md): deliberately deferred work
- [Standing deviations](docs/deviations.md): scope-wide rule suppressions and
  their review dates
- [Releases](https://github.com/jamesfxley/posix-http/releases): what changed per
  release, and what to change in your code when an API broke

## Releases

Public API compatibility and release notes follow [EN-06.1 and
EN-06.3](infra/standard/engineering/06-release-and-versioning.md).
[Releases](https://github.com/jamesfxley/posix-http/releases) include migration
steps.

## AI-assisted development

This project is developed with AI assistance. Design decisions, review and
acceptance are human; an AI agent writes and refactors code under direction and
against a written engineering standard. Every change passes the repository's own
gates before it lands.

This section is a disclosure and gives no warranty. The terms in
[LICENSE](LICENSE) apply unchanged, including its disclaimer of warranties.
