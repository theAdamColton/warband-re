// Reconstructed script interpreter types: one compiled operation, a block of
// them, and the stack of open try/loop blocks the interpreter keeps while
// running a block.

#ifndef WBRE_SCRIPT_H
#define WBRE_SCRIPT_H

// Opcodes that open a block (header_operations.py numbering).
enum
{
    try_begin = 4,
    else_try = 5,
    try_for_range = 6,
    try_for_range_backwards = 7,
    try_for_parties = 11,
    try_for_agents = 12,
    try_for_attached_parties = 15,
    try_for_prop_instances = 16,
    try_for_active_players = 17,
};

// Operand tags: bits 56..62 of a non-negative operand (negative operands are
// plain constants); the low 56 bits are the index or value.
enum
{
    param_constant = 0,
    param_register = 1,
    param_global_variable = 2,
    param_local_variable = 17,
};

// One open block: the operation that opened it and its loop variable.
struct Try_block
{
    int op_no; // 0x0
    int value; // 0x4
};

class Try_stack
{
  public:
    void get_top(int &op_no, int &value) const
    {
        if (num > 0 && num < 128)
        {
            op_no = blocks[num - 1].op_no;
            value = blocks[num - 1].value;
        }
    }
    void set_top_value(int value)
    {
        if (num > 0 && num < 128)
            blocks[num - 1].value = value;
    }
    void pop()
    {
        if (num > 0)
            num--;
    }

    Try_block blocks[128]; // 0x000
    int num;               // 0x400
};

// One operation; 0x98 bytes.
class Operation
{
  public:
    // Value of operand param_no; param_type gets its tag.
    long long evaluate_param(const long long *local_variables, const int &param_no, int &param_type);
    // Store value into the lvalue operand 0.
    void set_param(long long *local_variables, const long long &value);

    int opcode;               // 0x00
    char pad_4[0x08 - 0x04];  // 0x04
    int num_params;           // 0x08
    char pad_c[0x10 - 0x0c];  // 0x0c
    long long params[16];     // 0x10
    char pad_90[0x98 - 0x90]; // 0x90
};

class Statement_block
{
  public:
    // Whether the loop on top of stack runs another iteration.
    bool check_loop_condition(const long long *local_variables, Try_stack &stack);
    // Handle the end of the innermost try/loop block: step and re-test a loop,
    // or pop the block.
    void do_end_try(long long *local_variables, Try_stack &stack, int &cur_op);

    Operation *operations; // 0x00
};

#endif
