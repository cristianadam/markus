# Checks markus.h and main.cc with Safe C++ (safec++ -fsafe-cxx -fsyntax-only).
# Build from the repo root:
#   docker build -f safe-c-check/Dockerfile -t markus-safe-c .
# Run:
#   docker run --rm markus-safe-c
FROM ubuntu:24.04

# libc6-dev provides the glibc dev headers the package's bundled libc++ needs.
# No system libc++: safec++ always uses the package's own hardened libc++
# (bundled with its clang 24) via -stdlib=libc++.
RUN apt-get update \
 && apt-get install -y --no-install-recommends curl ca-certificates libc6-dev \
 && rm -rf /var/lib/apt/lists/*

# Safe C release package, auto-selected for the build platform via `uname -m`
# (works under qemu/buildx emulation); override with SAFE_C_PLATFORM if needed.
ARG SAFE_C_VERSION=safe-c-v0.5.13
ARG SAFE_C_PLATFORM=
RUN set -eu; \
    platform="${SAFE_C_PLATFORM:-$(case "$(uname -m)" in \
      x86_64) echo linux-x86_64 ;; \
      aarch64|arm64) echo linux-arm64 ;; \
      *) echo "unsupported architecture: $(uname -m)" >&2; false ;; \
    esac)}"; \
    curl -fsSL -o /tmp/safe-c.tar.gz \
      "https://github.com/safe-c-project/safe-c/releases/download/${SAFE_C_VERSION}/safe-c-${platform}.tar.gz"; \
    tar xzf /tmp/safe-c.tar.gz -C /opt; \
    rm /tmp/safe-c.tar.gz; \
    echo "/opt/safe-c-${platform}/lib" > /etc/ld.so.conf.d/zz-safe-c.conf; \
    ldconfig; \
    for tool in /opt/safe-c-${platform}/bin/*; do \
      ln -s "$tool" "/usr/local/bin/$(basename "$tool")"; \
    done

WORKDIR /src
COPY markus.h main.cc ./
COPY safe-c-check/check.cc ./

# Syntax-only checks: nothing is written, no build needed. Zero errors means
# the code is Safe-C++-legal (a proof of memory safety for the checked TUs).
CMD ["sh", "-c", "\
safec++ -fsafe-cxx -fsyntax-only -std=c++20 -ferror-limit=100000 -I. safe-c-check/check.cc && \
safec++ -fsafe-cxx -fsyntax-only -std=c++20 -ferror-limit=100000 -I. main.cc && \
echo 'safe-c-check: OK (0 errors)'"]
