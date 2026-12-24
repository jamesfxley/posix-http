# posix-http

posix-http is the POSIX socket transport for emb-http's HTTP/1.1 server, for
Linux hosts. It depends on emb-http, which holds the portable core, and on
emb-util, which emb-http uses and its tests read. It uses House through the
pinned `infra` submodule and nothing else: no Pico SDK, no lwIP. This guide
covers local commands, layout and constraints.

The [pinned standard](../infra/standard/README.md) owns engineering and C++
policy.

## Commands

`python3 dev.py check` runs every offline gate that applies; `--list` names them
and `--all` adds the online ones.
`python3 dev.py build` configures, clean-builds and tests enabled trees.
`python3 dev.py build --tree host` selects the host tree.
`python3 dev.py gate consumer` builds relocated installed consumers.
`python3 dev.py format --check` and `python3 dev.py lint` run the tool groups.
The [House routes](../infra/agents/AGENTS.md) name the pinned guides.

The matrix maps `HOUSE_MATRIX_PROFILE` to `EMB_HTTP_PROFILE`, emb-http's
sizing profile, which this repository does not declare itself; both named
profiles have host tests. `HOUSE_MATRIX_SANITIZE=address` or `thread` enables
the sanitiser tree. ThreadSanitizer needs the repository's seccomp profile,
`.devcontainer/seccomp.json`, a plain copy of emb-http's file of the same
name at `v0.2.0`, which the devcontainer applies.

CI runs a Debug `build` job with AddressSanitizer and a Release one with
ThreadSanitizer for each profile.

## Layout

- `src/` holds the one module, `posix_http::tcp`, with `PosixTransport`: the
  application calls `poll_once()` on its own thread, and the target needs no
  other library than emb-http. It is built when the system is Linux; on another
  host the configure says so and builds nothing (FW-5). The package exports it.
- `include/posix_http/` holds the public headers. `posix_http.hpp` is the
  umbrella header, which `posix_http::core` installs; `detail/` is not public
  API. A single module has no directory of its own (CXX-13.1).
- `tests/` runs the transport over loopback sockets with a real peer socket,
  checks the version constants, and tests that a discarded result of `listen()`,
  `send()` or `poll_once()` does not compile.
- `tests/docs/` compiles the usage guide's example without linking.
- `tests/consumer/` is the smoke test the consumer gate builds against the
  installed package, once per profile.
- `docs/` holds this repository's requirements, architecture and usage.
  Deliberately deferred work is in `docs/future-work.md` (EN-03.7).

The portable core (service, parser, slot table, scheduler, `TxRing`, sizing
configuration and fakes) comes from emb-http, fetched at a pinned revision by
`CMakeLists.txt`. `FixedString`, byte accessors and `HeapWatermark` belong to
emb-util, at the revision emb-http pins.

## Conventions

### House policy

The [pinned engineering standard](../infra/standard/README.md) owns common
rules. The [House routes](../infra/agents/AGENTS.md) name the guides.

### Repo specifics

- Host targets take `-Werror` through `posix_http_strict`.
- `docs/technical-specification.md` owns AR-8, AR-15, AR-16, AR-20 and AR-21
  and the host transport statement. The other requirement IDs are emb-http's at
  v0.2.0 and are cited `emb_http:<ID>` (EN-02.8).
- The [allocation model](architecture.md#allocation) records that the
  transport allocates nothing after start-up. Protocol tolerances and boundary
  behaviour belong to emb-http.
- The emb-util and emb-http revisions in `CMakeLists.txt` agree with the
  revisions emb-http pins; change them together.
- The House pin stays at or above the House pins of emb-http and emb-util, on
  the same 0.x release line, which House's context rule requires.
