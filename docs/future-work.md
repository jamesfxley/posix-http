# Future work

Each deferral has one entry in the form `EN-03.7` defines.

## FW-1 — Dropped

No deferral of this repository has this number.

## FW-2 — Dropped

No deferral of this repository has this number.

## FW-3 — Dropped

No deferral of this repository has this number.

## FW-4 — Dropped

No deferral of this repository has this number.

## FW-5 — The POSIX transport on hosts other than Linux

### What is absent

`posix_http::tcp` is built only on Linux. macOS, the BSDs and Windows
configure without it.

### Why it is not built

The transport creates its sockets and pipe with `accept4()`, `pipe2()` and the
`SOCK_NONBLOCK` and `SOCK_CLOEXEC` flags, which Linux and some BSDs provide. A
host without them sets the flags afterwards with `fcntl()`, a variadic call
that the repository's lint forbids without a suppression, and nothing here
runs on those hosts to test it. Windows has no `poll(2)` or `pipe2()`.

### What would have to be true to build it

A host that provides the calls above is added to the build condition and its
host tests run in CI. A host that lacks them needs a design for setting the
flags that the lint accepts, or an approved suppression, and a test run on that
host.

### Version cost

Not breaking under `EN-06.1`: it adds a target on hosts that lack it.

### Affected repositories

posix-http.

## FW-6 — The aarch64 cross build and the Jetson run

### What is absent

The repository builds and tests for the host only. It has no aarch64
toolchain, no cross-compiled test run and no run on a Jetson, so nothing here
shows the transport working on that target.

### Why it is not built

A cross build needs an aarch64 cross compiler in this repository's own
container, so that its devcontainer supports this repository's development
alone, a Jetson to run the tests on, and the bench example server of FW-7
for the run to drive. None of these exists yet.

### What would have to be true to build it

The repository's Dockerfile gains the aarch64 cross compiler, House's
toolchain support names it, the host tests build for aarch64, and a run on a
Jetson is recorded with its conditions. The Jetson run drives the bench
example server of FW-7. The Jetson's kernel and C library are those the run
record names.

### Version cost

Not breaking under `EN-06.1`: it adds a build and evidence, and no public API.

### Affected repositories

posix-http.

## FW-7 — The POSIX bench platform

### What is absent

An `emb_http::bench::IPlatform` for `PosixTransport`, an example server that
registers emb-http's bench routes on it, and the target value of each
network-measured figure that emb-http asks an adapter's specification to state
(`emb_http:PR-1` and `emb_http:PR-3` to `emb_http:PR-7`). Without them the
transport reports no lock-hold durations (`emb_http:AR-3`) or receive timing
(`emb_http:PR-2`), cannot be driven by emb-http's bench driver
(`emb_http:AR-14`) and declares no performance target, and the bench-verified
requirements (`emb_http:PR-8`, `emb_http:PR-9`, `emb_http:RR-1`,
`emb_http:RR-2`, `emb_http:RR-4` to `emb_http:RR-6`, and the adapter fields of
`emb_http:OR-2` and `emb_http:OR-4`) have no evidence on this transport. The
specification's §12 records them as unmet.

### Why it is not built

The repository holds the host transport and its tests. The bench
platform needs an example server to run, a decision on each target value, and
a bench run whose conditions a run record can state, and none of these exists.

### What would have to be true to build it

`IPlatform` is implemented for `PosixTransport`, including the lock-hold
sampling that `emb_http:AR-3` asks for, the example server is built and tested,
the specification states the targets, and a bench run on the host is recorded
with its conditions. FW-6 follows from it: the same server, cross-built for
aarch64, is what the Jetson run drives, so FW-6 needs this entry's server and
adds the aarch64 build and its run.

### Version cost

Not breaking under `EN-06.1`: it adds an example target and a specification
section, and no public API of `posix_http::tcp`.

### Affected repositories

posix-http. emb-http provides the bench library and driver and changes only if
the work finds a defect there.
