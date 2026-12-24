#!/usr/bin/env bash
# Agent sandboxes for warband-re (image: sandbox/Dockerfile; gate: tools/mergeq.py).
#
#   tools/sandbox.sh NAME [claude|omp|pi|autopilot|shell] [ARGS...]
#                                                start sandbox NAME (default agent: claude) and
#                                                open it in a new tmux window (or attach here;
#                                                set WBRE_DETACH=1 to leave detached)
#   tools/sandbox.sh attach NAME                 attach in this terminal
#   tools/sandbox.sh send NAME TEXT...           type TEXT + Enter into NAME's agent pane
#   tools/sandbox.sh peek NAME [LINES]           print the last LINES of NAME's agent pane
#   tools/sandbox.sh sh NAME [CMD...]            shell (or CMD) inside NAME
#   tools/sandbox.sh ls | stop NAME | rm NAME | build | mergeq | tui
#
# Each sandbox is container wbre-sb-NAME with its own clone in
# sandbox.home/NAME (settings: config/template.yaml). The clone's
# origin is your repo (read-only); agents submit with `wbre-pr` to a local
# forge, and the merge queue (tmux window "mergeq", started here if needed)
# gates each PR and fast-forwards master. Inner tmux prefix is C-a.
# The container is disposable (stop/start freely); the clone persists.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
IMAGE=wbre-sandbox

die() { echo "sandbox: $*" >&2; exit 2; }
# Sets WBRE_<SECTION>_<KEY> for every setting. Only for commands that need it (~0.1 s).
load_config() {
    local settings
    settings="$(uv run -q --project "$ROOT" "$ROOT/tools/wbre_config.py" --sh)" || die "bad configuration"
    eval "$settings"
    SBHOME="$WBRE_SANDBOX_HOME"
    FORGE="$SBHOME/forge.git"
}
ctr() { case "$1" in wbre-sb-*) echo "$1" ;; *) echo "wbre-sb-$1" ;; esac; }
running() { [ "$(docker inspect -f '{{.State.Running}}' "$(ctr "$1")" 2>/dev/null)" = true ]; }
need_running() { running "$1" || die "$1 is not running (tools/sandbox.sh $1)"; }

build() {
    docker image inspect wbre-gcc54 >/dev/null 2>&1 || die "toolchain image missing: tools/compilers.sh build"
    local h
    h="$( (cat "$ROOT"/sandbox/Dockerfile; docker image inspect -f '{{.Id}}' wbre-gcc54; echo "$HOME") | sha256sum | cut -c1-16)"
    if [ "${1:-}" = force ] || [ "$(docker image inspect -f '{{index .Config.Labels "wbre.hash"}}' "$IMAGE" 2>/dev/null)" != "$h" ]; then
        echo "building $IMAGE (once; ~1 min) ..."
        docker build -q --label "wbre.hash=$h" --build-arg HOST_HOME="$HOME" -t "$IMAGE" "$ROOT/sandbox" >/dev/null
    fi
}

agent_cmd() {
    case "$1" in
    claude) echo "claude --dangerously-skip-permissions" ;;
    omp) echo omp ;;
    pi) echo pi ;;
    autopilot) shift; echo "uv run tools/autopilot.py $*" ;;
    shell) echo bash ;;
    *) die "unknown agent '$1' (claude|omp|pi|autopilot|shell)" ;;
    esac
}

workspace() {
    local ws="$SBHOME/$1" repo="$SBHOME/$1/warband-re"
    [ -d "$FORGE" ] || git init -q --bare "$FORGE"
    mkdir -p "$ws/tmp" "$ROOT/build/mergeq/status"
    if [ ! -d "$repo/.git" ]; then
        local author email
        author="$(git -C "$ROOT" config user.name)" && email="$(git -C "$ROOT" config user.email)" ||
            die "set git user.name and user.email first (sandbox commits use them)"
        git clone -q "$ROOT" "$repo"
        git -C "$repo" remote set-url origin /upstream
        git -C "$repo" remote add forge /forge
        # Commits are yours; the hook records which agent made them.
        git -C "$repo" config user.name "$author"
        git -C "$repo" config user.email "$email"
        mkdir -p "$repo/.git/hooks"
        cat > "$repo/.git/hooks/commit-msg" <<'EOF'
#!/bin/sh
exec git interpret-trailers --in-place --if-exists addIfDifferent --trailer "Agent: $SANDBOX" "$1"
EOF
        chmod +x "$repo/.git/hooks/commit-msg"
        echo "new workspace $repo (from master $(git -C "$ROOT" rev-parse --short master))"
    fi
}

copy_configs() {
    local dst="$SBHOME/$1/home" p
    mkdir -p "$dst"
    for p in .omp .pi .claude; do
        [ -d "$HOME/$p" ] || continue
        rsync -a "$HOME/$p/" "$dst/$p/" \
            --exclude sessions/ --exclude cache/ --exclude projects/ --exclude file-history/ \
            --exclude shell-snapshots/ --exclude backups/ --exclude paste-cache/ --exclude telemetry/ \
            --exclude downloads/ --exclude jobs/ --exclude session-env/ --exclude daemon/ \
            --exclude terminal-sessions/ --exclude logs/ --exclude run/ --exclude 'history*'
    done
    [ -f "$HOME/.claude.json" ] && cp "$HOME/.claude.json" "$dst/.claude.json"
    return 0
}

start() {
    load_config
    local name="$1" agent="${2:-claude}" ws="$SBHOME/$1" gd
    shift $(( $# >= 2 ? 2 : 1 ))
    [[ "$name" =~ ^[A-Za-z0-9][A-Za-z0-9_.-]*$ ]] || die "bad name '$name'"
    if running "$name"; then
        [ -n "$agent" ] && echo "note: $name already running; agent choice ignored (stop it to change)"
    else
        build
        workspace "$name"
        gd="$(dirname "$(uv run -q --project "$ROOT" "$ROOT/tools/wbre_config.py" --target)")"
        local m=(
            -v "$ws:/work" -v "$ws:/opt/gcc54/work"
            -v "$ws/tmp:/tmp" -v "$ws/tmp:/opt/gcc54/tmp" -v /dev/null:/opt/gcc54/dev/null
            -v "$ROOT:/upstream:ro" -v "$FORGE:/forge" -v "$ROOT/build/mergeq/status:/mergeq:ro"
            -v "$gd:/game:ro" -v "$WBRE_PATHS_DATA_DIR:/data:ro"
        )
        local ref_env=()
        if [ -n "$WBRE_PATHS_REFERENCE_DIR" ]; then
            m+=(-v "$WBRE_PATHS_REFERENCE_DIR:/ref/mountandblade-decomp:ro")
            ref_env=(-e WBRE_PATHS_REFERENCE_DIR=/ref/mountandblade-decomp)
        fi
        # Host agent configs are copied (refreshed on every start; the sandbox's own sessions
        # are kept), agent installs mounted read-only, uv caches shared. Same paths as the host.
        local p
        copy_configs "$name"
        for p in .omp .pi .claude .claude.json; do
            [ -e "$ws/home/$p" ] && m+=(-v "$ws/home/$p:$HOME/$p")
        done
        for p in .cache/uv .local/share/uv; do
            [ -e "$HOME/$p" ] && m+=(-v "$HOME/$p:$HOME/$p")
        done
        for p in .bun/bin .npm-packages .local/share/claude .local/bin/claude; do
            [ -e "$HOME/$p" ] && m+=(-v "$HOME/$p:$HOME/$p:ro")
        done
        docker rm -f "$(ctr "$name")" >/dev/null 2>&1 || true
        docker run -d --name "$(ctr "$name")" --hostname "sb-$name" --network host --init \
            --cpus="$WBRE_SANDBOX_CPUS" \
            -e SANDBOX="$name" -e WBRE_BUILD_JOBS="$WBRE_SANDBOX_JOBS" \
            -e WBRE_AGENT_CMD="$(agent_cmd "$agent" "$@")" \
            -e WBRE_PATHS_DATA_DIR=/data -e WBRE_PATHS_GAME_DIR=/game \
            -e WBRE_AGENTS_AUTOPILOT_MODEL="$WBRE_AGENTS_AUTOPILOT_MODEL" \
            "${ref_env[@]}" "${m[@]}" "$IMAGE" >/dev/null
        for _ in $(seq 50); do
            docker exec "$(ctr "$name")" tmux has-session -t "$name" 2>/dev/null && break
            sleep 0.1
        done
    fi
    ensure_mergeq
    [ "${WBRE_DETACH:-0}" = 1 ] && return 0
    if [ -n "${TMUX:-}" ]; then
        if tmux list-windows -F '#{window_name}' | grep -qx "sb-$name"; then
            tmux select-window -t "sb-$name"
        else
            tmux new-window -n "sb-$name" "docker exec -it $(ctr "$name") tmux attach -t $name"
        fi
    else
        attach "$name"
    fi
}

attach() { need_running "$1"; exec docker exec -it "$(ctr "$1")" tmux attach -t "$1"; }

ensure_mergeq() {
    pgrep -f "tools/mergeq.py" >/dev/null && return
    if [ -n "${TMUX:-}" ]; then
        tmux new-window -d -n mergeq -c "$ROOT" "uv run tools/mergeq.py; echo 'mergeq exited'; read -r"
        echo "started merge queue in tmux window 'mergeq'"
    else
        echo "merge queue not running: start it with 'uv run tools/mergeq.py' in $ROOT"
    fi
}

cmd="${1:-}"
case "$cmd" in
"" | -h | --help) sed -n '2,19p' "$0" ;;
build) build force ;;
ls) docker ps -a --filter name=wbre-sb- --format 'table {{.Names}}\t{{.Status}}' ;;
attach) attach "${2:?name}" ;;
send)
    name="${2:?name}"; shift 2; need_running "$name"
    docker exec "$(ctr "$name")" tmux send-keys -t "$name:agent" -l -- "$*"
    sleep 0.2  # let TUIs take the paste before Enter
    docker exec "$(ctr "$name")" tmux send-keys -t "$name:agent" Enter
    ;;
peek)
    need_running "${2:?name}"
    docker exec "$(ctr "$2")" tmux capture-pane -p -J -t "$2:agent" -S "-${3:-40}" | sed -e :a -e '/^\n*$/{$d;N;ba' -e '}' | tail -n "${3:-40}"
    ;;
sh)
    name="${2:?name}"; shift 2; need_running "$name"
    if [ $# -gt 0 ]; then exec docker exec -it "$(ctr "$name")" bash -lc "$*"; fi
    exec docker exec -it "$(ctr "$name")" bash -l
    ;;
stop)
    name="${2:?name}"
    docker inspect "$(ctr "$name")" >/dev/null 2>&1 || die "no container $(ctr "$name")"
    docker rm -f "$(ctr "$name")" >/dev/null && echo "stopped $name (workspace kept)"
    ;;
rm)
    name="${2:?name}"
    load_config
    read -r -p "delete sandbox $name and its workspace $SBHOME/$name (unpushed work is lost)? [y/N] " yn
    [ "$yn" = y ] || exit 1
    docker rm -f "$(ctr "$name")" >/dev/null 2>&1 || true
    rm -rf "${SBHOME:?}/$name"
    ;;
mergeq) ensure_mergeq ;;
tui) shift; exec uv run "$ROOT/tools/tui.py" "$@" ;;
*) start "$@" ;;
esac
