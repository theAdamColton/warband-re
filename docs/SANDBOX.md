# Agent sandboxes and merge queue

Optional: containers in which coding agents work on functions in parallel, and a local queue that
gates and merges their work. You don't need any of this to contribute by hand.

> **Before you start one:** agents run without permission prompts. The container uses the host's
> network and gets a copy of your agent configuration (`~/.claude`, `~/.omp`, `~/.pi`), including
> any credentials in it. The queue fast-forwards your local `master` by itself.

Needs Docker, tmux and rsync on the host, plus the agents you want to use (`claude`, `omp`, `pi`).
They are mounted read-only from your home directory. The image was built for rootless Docker,
where root in the container is your own user.

```sh
tools/sandbox.sh NAME [claude|omp|pi|autopilot|shell]   # start and open in a tmux window
tools/sandbox.sh send NAME "do X"                       # type into the agent's pane
tools/sandbox.sh peek NAME 60                           # print its last lines
tools/sandbox.sh sh NAME                                # shell inside
tools/sandbox.sh ls | attach NAME | stop NAME | rm NAME | build | tui
uv run tools/mergeq.py                                  # the queue (sandbox.sh starts it in tmux)
```

Settings are the `sandbox` and `agents` sections of `config/template.yaml`. The tmux prefix inside
a sandbox is `C-a`.

## Inside a sandbox

| Path | Contents |
|---|---|
| `/work/warband-re` | the sandbox's own clone; kept in `sandbox.home` on the host |
| `/upstream` | your checkout, read-only; the clone's `origin` |
| `/data` | `paths.data_dir`, read-only |
| `/game` | the game, read-only |
| `/ref/mountandblade-decomp` | `paths.reference_dir`, read-only, if you have it |
| `/forge` | bare repository that receives submissions |
| `/mergeq` | results from the merge queue |

Commits are made under your git name and email, with an `Agent: NAME` line in the message.

GCC 5.4 runs from a copy of the toolchain image by `chroot`, so the container has no access to
Docker. The game can't be run inside.

## Merge queue

Agents follow [AGENTS.md](../AGENTS.md) and submit with `wbre-pr`, which pushes to `/forge`.
`tools/mergeq.py` then:

1. rejects changes outside `src/` and `include/`, and files over 256 KiB;
2. stacks the waiting submissions on `master`. If `agents.integrator_model` is set, a `pi` agent
   gets one try at resolving a conflict;
3. runs the gate once for the batch and checks that no matched function was lost. If it fails, it
   bisects the batch and rejects only the bad submissions;
4. fast-forwards `master` and writes each result for `wbre-pr status`.

If `master` is checked out, uncommitted edits to the same files make the queue wait.
Submissions are compiled on the host but never run.

## Autopilot

`tools/sandbox.sh NAME autopilot --areas rgl,game` runs `tools/autopilot.py`: a loop that picks a
small batch of unmatched functions, gives a `pi` agent the disassembly and context, submits what
matches and moves on. Set the model with `agents.autopilot_model`.
