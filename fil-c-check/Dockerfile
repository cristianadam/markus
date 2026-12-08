# Runs the markus test suite under Fil-C (runtime memory-safety checks).
# Build from the repo root:
#   docker build -f fil-c-check/Dockerfile -t markus-filc .
# Run the tests (mounts the repo, builds with Fil-C's clang++, runs ctest):
#   ./fil-c-check/run_tests.sh
FROM ubuntu:24.04

# patchelf: needed by Fil-C's setup.sh; libc6-dev: kernel headers setup.sh
# symlinks into pizfix/os-include; binutils: the clang driver shells out to
# `ld`; cmake/ninja/git/python3: build and tests; xz-utils: unpack the
# release tarball.
RUN apt-get update \
 && apt-get install -y --no-install-recommends \
        curl ca-certificates xz-utils patchelf libc6-dev binutils \
        cmake ninja-build git python3 bash \
 && rm -rf /var/lib/apt/lists/*

# Fil-C release (pizfix slice: musl-based, self-contained). setup.sh bakes
# absolute rpaths, so it must run from the final location.
ARG FILC_VERSION=0.687
ARG FILC_PLATFORM=linux-aarch64
RUN curl -fsSL -o /tmp/filc.tar.xz \
        "https://github.com/pizlonator/fil-c/releases/download/v${FILC_VERSION}/filc-${FILC_VERSION}-${FILC_PLATFORM}.tar.xz" \
 && mkdir /opt/filc \
 && tar xJf /tmp/filc.tar.xz -C /opt/filc --strip-components=1 \
 && rm /tmp/filc.tar.xz \
 && cd /opt/filc && ./setup.sh

ENV PATH=/opt/filc/build/bin:$PATH

WORKDIR /src
COPY fil-c-check/in-container.sh /usr/local/bin/
CMD ["/usr/local/bin/in-container.sh"]