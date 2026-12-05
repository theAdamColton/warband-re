// Operation::run opcodes 30..499 (core comparisons, control, misc).
// Add `case <opcode>:` blocks here; test with:
//   uv run tools/gate.py --fix src/game/ops/ops_core.inc

case 30: // ge
    res = (vals[0] >= vals[1]);
    break;

case 31: // eq
    res = (vals[0] == vals[1]);
    break;
