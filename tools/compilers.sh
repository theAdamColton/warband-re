#!/usr/bin/env bash
# Provision the GCC 5.4.0 toolchain (Ubuntu 16.04 container).
#
#   tools/compilers.sh build   # fetch + verify debs, build image wbre-gcc54
#   tools/compilers.sh check   # print compiler .comment vs the binary's
#
# Afterwards use tools/bin/wbre-gcc and tools/bin/wbre-g++ like gcc/g++.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
IMAGE=wbre-gcc54  # also in tools/bin/wbre-gcc and tools/wbre_config.py
VER="5.4.0-6ubuntu1~16.04.10"
CTX="$ROOT/build/toolchain"
TC="$ROOT/tools/toolchain"

build() {
    mkdir -p "$CTX/debs"
    while read -r pkg; do
        f="$CTX/debs/${pkg}_${VER}_amd64.deb"
        [[ -s $f ]] || curl -sfL -o "$f" \
            "https://launchpad.net/ubuntu/+archive/primary/+files/${pkg}_${VER}_amd64.deb"
    done < "$TC/gcc54.packages"
    (cd "$CTX/debs" && sha256sum -c --quiet "$TC/gcc54.sha256")
    cp "$TC/Dockerfile" "$TC/gcc54.sha256" "$CTX/"
    docker build -q -t "$IMAGE" "$CTX"
    # Rootless docker maps container root to the host user; -u would map to
    # an unwritable subuid. Record the right user flag for tools/bin/wbre-gcc.
    if docker info -f '{{.SecurityOptions}}' | grep -q rootless; then
        echo "" > "$CTX/user_args"
    else
        echo "-u $(id -u):$(id -g)" > "$CTX/user_args"
    fi
}

check() {
    tmp="$(mktemp -d -p "$CTX")"; trap 'rm -rf "$tmp"' EXIT
    echo 'int f(int x){return x+1;}' > "$tmp/t.c"
    (cd "$tmp" && "$ROOT/tools/bin/wbre-gcc" -c t.c -o t.o)
    got="$(readelf -p .comment "$tmp/t.o" | grep -o 'GCC:.*')"
    bin="$(uv run --project "$ROOT" "$ROOT/tools/wbre_config.py" --target)"
    want="$(readelf -p .comment "$bin" | grep -o 'GCC:.*5\.4\.0.*')"
    echo "compiler: $got"; echo "binary:   $want"
    [[ "$got" == "$want" ]] && echo MATCH || { echo MISMATCH; exit 1; }
}

case "${1:-}" in
    build) build ;;
    check) check ;;
    *) echo "usage: $0 build|check" >&2; exit 2 ;;
esac
