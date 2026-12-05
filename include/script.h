// Reconstructed script interpreter types: one compiled operation, a block of
// them, and the stack of open try/loop blocks the interpreter keeps while
// running a block.

#ifndef WBRE_SCRIPT_H
#define WBRE_SCRIPT_H

#include "../src/rgl/rgl_string.h"

class rglIO_Stream;

// Opcodes the interpreter handles itself (header_operations.py numbering):
// block structure (<= 20), script calls and script parameters (< 30).
enum
{
    call_script = 1,
    try_end = 3,
    try_begin = 4,
    else_try = 5,
    try_for_range = 6,
    try_for_range_backwards = 7,
    try_for_parties = 11,
    try_for_agents = 12,
    try_for_attached_parties = 15,
    try_for_prop_instances = 16,
    try_for_active_players = 17,
    store_script_param_1 = 21,
    store_script_param_2 = 22,
    store_script_param = 23,
};

// Opcode (without its flag bits) of the operation being run.
extern int current_opcode;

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
    Try_stack()
    {
        num = 0;
        reserved = 0;
    }

    void push(int op_no, int value)
    {
        if (num >= 0 && num < 128)
        {
            blocks[num].op_no = op_no;
            blocks[num].value = value;
            num++;
        }
    }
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
    int reserved;          // 0x404
};

// One operation; 0x98 bytes.
class Operation
{
  public:
    // Value of operand param_no; param_type gets its tag.
    long long evaluate_param(const long long *local_variables, const int &param_no, int &param_type);
    // Store value into the lvalue operand 0.
    void set_param(long long *local_variables, const long long &value);
    // Run a non-block operation; false fails the enclosing try block. error
    // gets the number of errors reported.
    bool run(long long *local_variables, const int &context, int &error);

    int opcode;               // 0x00
    char pad_4[0x08 - 0x04];  // 0x04
    int num_params;           // 0x08
    char pad_c[0x10 - 0x0c];  // 0x0c
    long long params[16];     // 0x10
    int end_op_no;            // 0x90 where to continue when the block / condition ends
    char pad_94[0x98 - 0x94]; // 0x94
};

class Statement_block
{
  public:
    Statement_block()
    {
        operations = 0;
        num_operations = 0;
        parsed = false;
    }

    ~Statement_block()
    {
        if (operations)
            delete[] operations;
    }
    void read(rglIO_Stream &stream);
    // Resolve the block structure (each operation's end_op_no) once.
    void parse();
    // Run the block with no script parameters.
    bool run(int context);
    // Run the block: context is passed on to the operations, depth counts
    // nested call_script levels, params are the script parameters and trace
    // tags a traced run.
    bool run_aux(int context, int depth, const int &num_params, const long long *params, int trace);
    // Whether the loop on top of stack runs another iteration.
    bool check_loop_condition(const long long *local_variables, Try_stack &stack);
    // Handle the end of the innermost try/loop block: step and re-test a loop,
    // or pop the block.
    void do_end_try(long long *local_variables, Try_stack &stack, int &cur_op);

    Operation *operations; // 0x00
    int num_operations;    // 0x08
    bool parsed;           // 0x0c
    rglString name;        // 0x10
};

// A module script; 0x150 bytes.
class Script
{
  public:
    char pad_0[0x08];                // 0x00
    rglString name;                  // 0x08
    char pad_a0[0xa8 - 0xa0];        // 0xa0
    Statement_block statement_block; // 0xa8
};

class Script_manager
{
  public:
    ~Script_manager()
    {
        delete[] scripts;
    }

    Script *scripts;        // 0x00
    int num_scripts;        // 0x08
    char pad_c[0x10 - 0xc]; // 0x0c
    int game_scripts[56];   // 0x10 script number per game-script hook, -1 if absent
};

extern Script_manager script_manager;

#endif
