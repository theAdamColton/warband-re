# Agent sandbox for warband-re: tools/sandbox.sh builds and runs it.
#
# Rootless docker: container root is the host user, so files written to the
# shared config mounts stay owned by them. HOME is the host home path, so
# omp/pi/claude configs (mounted from the host) resolve unchanged. The agent
# binaries themselves are mounted read-only from the host, not installed here.
#
# GCC 5.4.0 is the wbre-gcc54 image's root filesystem, run via chroot
# (tools/bin/wbre-gcc with WBRE_TOOLCHAIN_CHROOT), so no docker socket is needed.
FROM wbre-gcc54 AS gcc54

FROM ghcr.io/astral-sh/uv:0.11.17 AS uv

FROM ubuntu:24.04
# Your home directory's path; tools/sandbox.sh passes it.
ARG HOST_HOME
ARG NODE_VERSION=26.13.1

RUN apt-get update \
 && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
        ca-certificates libatomic1 binutils curl git tmux less ripgrep jq xz-utils procps file vim-tiny sqlite3 python3 python-is-python3 \
 && rm -rf /var/lib/apt/lists/*

RUN curl -fsSL "https://nodejs.org/dist/v${NODE_VERSION}/node-v${NODE_VERSION}-linux-x64.tar.xz" \
    | tar -xJ -C /usr/local --strip-components=1 --exclude='*.md' --exclude=LICENSE

COPY --from=uv /uv /uvx /usr/local/bin/

COPY --from=gcc54 / /opt/gcc54/
# /work and /tmp are bind-mounted here too (same host dirs), /dev/null at run time.
RUN mkdir -p /opt/gcc54/work /opt/gcc54/tmp /opt/gcc54/dev && rm -f /opt/gcc54/dev/null && touch /opt/gcc54/dev/null

RUN mkdir -p "${HOST_HOME}" /work
ENV HOME=${HOST_HOME} \
    PATH=/upstream/sandbox:${HOST_HOME}/.local/bin:${HOST_HOME}/.bun/bin:${HOST_HOME}/.npm-packages/bin:/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin \
    WBRE_TOOLCHAIN_CHROOT=/opt/gcc54 \
    DISABLE_AUTOUPDATER=1 \
    IS_SANDBOX=1 \
    TERM=xterm-256color \
    LANG=C.UTF-8
WORKDIR /work/warband-re
# wbre-pr, sandbox-init and tmux.conf run live from the host repo (/upstream/sandbox).
CMD ["/upstream/sandbox/sandbox-init"]
