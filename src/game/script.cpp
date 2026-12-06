// Script interpreter: operand access (Operation) and the block driver with
// its try/loop handling (Statement_block). Types are in include/script.h.

// Keep rglHash_vector::next out of line here so do_end_try emits the shared
// template instance instead of inlining the header definition.
#define WBRE_NO_HASH_VECTOR_NEXT_DEF
#define WBRE_NO_CUSTOM_DATA_ENSURE_SIZE_DEF

#include "../../include/basic_game.h"
#include "../../include/game.h"
#include "../../include/mission.h"
#include "../../include/multiplayer_data.h"
#include "../../include/rgl_window_manager.h"
#include "../../include/script.h"
#include "../rgl/rgl_gl_common.h"
#include "../rgl/rgl_io.h"

#include <cstdio>

// File-local helpers of the original TU (stripped statics). Operation::run,
// not reconstructed yet, calls them too, so they stay
// out of line; until they are reconstructed here they are declared, not
// defined, so their call sites keep the original shape.
bool check_register_no(int reg_no);       // 0x1029b40
void report_illegal_lvalue();             // 0x1029cb0: "Illegal lvalue in statement; Opcode = %d"
void parse_block(Statement_block *block); // 0x1029900: sets each operation's end_op_no
bool check_script_param_no(int no, const int &num_params); // 0x1029bb0: "Invalid Script Parameter ID"
bool check_party_no(int party_no);                         // 0x1029c20

// File-local state of the original TU (0x44df094..): defined with the
// functions that read them.
extern int script_error_flag;    // 0x44df094
extern int num_script_errors;    // 0x44df098 errors reported while parsing / running
extern int current_operation_no; // 0x44df09c

static inline rglVec3 make_vec3(float x, float y, float z)
{
    rglVec3 v;
    v.x = x;
    v.y = y;
    v.z = z;
    return v;
}

static inline float distance_squared(const rglVec3 &a, const rglVec3 &b)
{
    rglVec3 d = make_vec3(a.x - b.x, a.y - b.y, a.z - b.z);
    return d.x * d.x + d.y * d.y + d.z * d.z;
}

// WBRE_EQUIV _ZN9Operation9set_paramEPxRKx: same switch, index width and illegal-lvalue paths; GCC 5.4 differs only in frame layout (ours 0x20 vs target 0x18, rbp kept for the spilled value) and cold-block placement
void Operation::set_param(long long *local_variables, const long long &value)
{
    unsigned long long param = params[0];
    if ((long long)param < 0)
    {
        report_illegal_lvalue();
        return;
    }
    int type = (int)(param >> 56) & 0x7f;
    int index = (int)(param & 0xffffffffffffffLL);
    switch (type)
    {
    case param_register:
        basic_game.registers[index] = value;
        break;
    case param_global_variable:
        basic_game.global_variables.ensure_size(index + 1);
        basic_game.global_variables.data[index] = value;
        break;
    case param_local_variable:
        local_variables[index] = value;
        break;
    default:
        report_illegal_lvalue();
        break;
    }
}

// WBRE_EQUIV _ZN9Operation14evaluate_paramEPKxRKiRi: the register case's block is placed after the global-variable case's (original: before it)
long long Operation::evaluate_param(const long long *local_variables, const int &param_no, int &param_type)
{
    unsigned long long param = params[param_no];
    if ((long long)param < 0)
    {
        param_type = param_constant;
        return param;
    }
    param_type = (int)(param >> 56) & 0x7f;
    long long value = param & 0xffffffffffffffLL;
    switch (param_type)
    {
    case param_constant:
        return param;
    case param_register:
        return basic_game.registers[(int)value];
    case param_global_variable:
        return basic_game.global_variables.get((int)value);
    case param_local_variable:
        return local_variables[value];
    }
    return value;
}

// WBRE_WIP _ZN15Statement_block5parseEv: branch inverted (original: jne ret; jmp parse_block)
void Statement_block::parse()
{
    if (!parsed)
        parse_block(this);
}

bool Statement_block::check_loop_condition(const long long *local_variables, Try_stack &stack)
{
    if (stack.num == 0)
        return false;
    int op_no;
    int value;
    if (stack.num > 0 && stack.num < 128)
    {
        op_no = stack.blocks[stack.num - 1].op_no;
        value = stack.blocks[stack.num - 1].value;
    }
    int opcode = operations[op_no].opcode;
    int param_type;
    int limit;
    if (opcode == try_for_range)
        limit = (int)operations[op_no].evaluate_param(local_variables, 2, param_type);
    else if (opcode == try_for_range_backwards)
    {
        if (value < (int)operations[op_no].evaluate_param(local_variables, 1, param_type))
            return false;
        return true;
    }
    else if (opcode == try_for_agents)
        limit = cur_mission->agents.num;
    else if (opcode == try_for_parties)
        limit = cur_game->parties.end_id;
    else if (opcode == try_for_prop_instances)
        limit = cur_mission->mission_objects.num;
    else if (opcode == try_for_active_players)
        limit = 250;
    else if (opcode == try_for_attached_parties)
    {
        int party_no = (int)operations[op_no].evaluate_param(local_variables, 1, param_type);
        if (check_party_no(party_no))
            limit = cur_game->parties[party_no].attached_parties.size();
        else
            limit = -1;
    }
    else
        limit = (int)operations[op_no].evaluate_param(local_variables, 1, param_type);
    return value < limit;
}

void Statement_block::do_end_try(long long *local_variables, Try_stack &stack, int &cur_op)
{
    ++cur_op;
    if (stack.num == 0)
        return;
    int op_no;
    int value;
    stack.get_top(op_no, value);
    int opcode = operations[op_no].opcode;
    switch (opcode)
    {
    case try_begin:
        stack.pop();
        break;
    case else_try:
        stack.pop();
        break;
    case try_for_range:
    case try_for_range_backwards:
    case try_for_parties:
    case try_for_agents:
    case try_for_attached_parties:
    case try_for_prop_instances:
    case try_for_active_players:
    {
        if (opcode == try_for_agents)
        {
            // Optional operands 1 and 2: only visit agents within a radius of
            // a position register.
            int param_type;
            if (operations[op_no].num_params > 1)
            {
                int pos_no = (int)operations[op_no].evaluate_param(local_variables, 1, param_type);
                if (pos_no > 0 && check_register_no(pos_no))
                {
                    float radius = (float)operations[op_no].evaluate_param(local_variables, 2, param_type) /
                                   (float)basic_game.fixed_point_multiplier;
                    float radius_sq = radius * radius;
                    do
                    {
                        cur_mission->agents.next(value);
                    } while (value < cur_mission->agents.num &&
                             distance_squared(basic_game.position_registers[pos_no].o,
                                              cur_mission->agents[value].position) > radius_sq);
                }
                else
                    cur_mission->agents.next(value);
            }
            else
                cur_mission->agents.next(value);
        }
        else if (opcode == try_for_range_backwards)
            value--;
        else if (opcode == try_for_parties)
            cur_game->parties.next(value);
        else if (opcode == try_for_prop_instances)
        {
            // Operands 1 and 2 filter by scene prop kind and object type (<= 0: any).
            int param_type;
            int prop_kind = (int)operations[op_no].evaluate_param(local_variables, 1, param_type);
            int object_type = (int)operations[op_no].evaluate_param(local_variables, 2, param_type);
            do
            {
                ++value;
            } while (
                value < cur_mission->mission_objects.num &&
                !(cur_mission->mission_objects.is_valid(value) &&
                  (prop_kind <= 0 || cur_mission->mission_objects[value].sub_kind_no == prop_kind) &&
                  (object_type <= 0 || cur_mission->mission_objects[value].meta_type == object_type - 1)));
        }
        else if (opcode == try_for_active_players)
        {
            do
            {
                ++value;
            } while (value < 250 && !multiplayer_data.players[value].is_active());
        }
        else
            value++;
        stack.set_top_value(value);
        if (check_loop_condition(local_variables, stack))
        {
            if (opcode == try_for_attached_parties)
            {
                int param_type;
                int party_no = (int)operations[op_no].evaluate_param(local_variables, 1, param_type);
                operations[op_no].set_param(local_variables,
                                            cur_game->parties[party_no].attached_parties[value]);
            }
            else
                operations[op_no].set_param(local_variables, value);
            cur_op = op_no + 1;
        }
        else
            stack.pop();
        break;
    }
    }
}

// WBRE_WIP _ZN15Statement_block7run_auxEiiRKiPKxi: the log-call split now matches (out of line twice, inlined
// at the loop bottom), but register allocation differs (original keeps cur_op in ebx and the operation pointer
// in r8; ours uses edx/rdi), and the store_script_param/props/players blocks are placed differently (3465 vs 3482 bytes).
bool Statement_block::run_aux(int context, int depth, const int &num_params, const long long *params,
                              int trace)
{
    char buf[512];
    num_script_errors = 0;
    parse();
    if (num_script_errors > 0)
    {
        snprintf(buf, sizeof buf, "At %s.", name.char_p());
        rgl_window_manager.post_message_line(rglString(buf), 0xffff5555, false);
        rgl_log << buf;
    }
    num_script_errors = 0;

    long long local_variables[128];
    Try_stack stack;
    script_error_flag = 0;
    // Whether the last condition held; else_try skips to the end when it did.
    bool succeeded = true;
    int cur_op = 0;
    bool result = true;
    while (cur_op < num_operations)
    {
        current_operation_no = cur_op;
        int opcode = operations[cur_op].opcode;
        int masked = opcode & 0xfffffff;
        current_opcode = masked;
        if (masked <= 20 && masked != call_script)
        {
            if (opcode == try_end)
                do_end_try(local_variables, stack, cur_op);
            else if (opcode == try_begin)
            {
                stack.push(cur_op, 0);
                cur_op++;
            }
            else if (opcode == else_try)
            {
                if (succeeded)
                    cur_op = operations[cur_op].end_op_no;
                else
                    cur_op++;
            }
            else
            {
                // A loop: find its first value, then enter it or skip it.
                int param_type;
                int value;
                if (opcode == try_for_range)
                    value = (int)operations[cur_op].evaluate_param(local_variables, 1, param_type);
                else if (opcode == try_for_range_backwards)
                    value = (int)operations[cur_op].evaluate_param(local_variables, 2, param_type) - 1;
                else if (opcode == try_for_agents)
                {
                    value = 0;
                    while (value < cur_mission->agents.num && !cur_mission->agents[value].valid)
                        value++;
                    if (operations[cur_op].num_params > 1)
                    {
                        int pos_no = (int)operations[cur_op].evaluate_param(local_variables, 1, param_type);
                        if (pos_no > 0 && check_register_no(pos_no))
                        {
                            float radius =
                                (float)operations[cur_op].evaluate_param(local_variables, 2, param_type) /
                                (float)basic_game.fixed_point_multiplier;
                            float radius_sq = radius * radius;
                            while (value < cur_mission->agents.num &&
                                   distance_squared(basic_game.position_registers[pos_no].o,
                                                    cur_mission->agents[value].position) > radius_sq)
                            {
                                do
                                    value++;
                                while (value < cur_mission->agents.num && !cur_mission->agents[value].valid);
                            }
                        }
                    }
                }
                else if (opcode == try_for_parties)
                    value = cur_game->parties.first();
                else if (opcode == try_for_prop_instances)
                {
                    if (operations[cur_op].num_params > 1)
                    {
                        int prop_kind =
                            (int)operations[cur_op].evaluate_param(local_variables, 1, param_type);
                        int object_type =
                            (int)operations[cur_op].evaluate_param(local_variables, 2, param_type);
                        for (value = 0; value < cur_mission->mission_objects.num; value++)
                            if (cur_mission->mission_objects.is_valid(value) &&
                                (prop_kind <= 0 ||
                                 cur_mission->mission_objects[value].sub_kind_no == prop_kind) &&
                                (object_type <= 0 ||
                                 cur_mission->mission_objects[value].meta_type == object_type - 1))
                                break;
                    }
                    else
                        value = 0;
                }
                else if (opcode == try_for_active_players)
                {
                    if (operations[cur_op].num_params > 1)
                    {
                        int skip_server =
                            (int)operations[cur_op].evaluate_param(local_variables, 1, param_type);
                        value = 0;
                        while ((value == 0 && skip_server) ||
                               (value < 250 && !multiplayer_data.players[value].is_active()))
                            value++;
                    }
                    else
                        value = 0;
                }
                else if (opcode == try_for_attached_parties)
                    value = 0;
                else
                {
                    rgl_error("invalid opcode %d", opcode);
                    value = 0;
                }
                stack.push(cur_op, value);
                operations[cur_op].set_param(local_variables, value);
                if (!check_loop_condition(local_variables, stack))
                    cur_op = operations[cur_op].end_op_no;
                else
                    cur_op++;
            }
            succeeded = true;
            result = true;
        }
        else
        {
            if (current_opcode < 30)
            {
                if (current_opcode == call_script)
                {
                    int param_type;
                    int script_no = (int)operations[cur_op].evaluate_param(local_variables, 0, param_type);
                    if (script_no >= 0 && script_no < script_manager.num_scripts && depth < 256)
                    {
                        long long args[16];
                        for (int i = 1; i < operations[cur_op].num_params; i++)
                            args[i - 1] = operations[cur_op].evaluate_param(local_variables, i, param_type);
                        result = script_manager.scripts[script_no].statement_block.run_aux(
                            context, depth + 1, operations[cur_op].num_params - 1, args,
                            cur_game->trace_scripts && script_manager.scripts[script_no].name.same_as(
                                                           cur_game->trace_script_name)
                                ? (script_no << 16) | cur_game->trace_flags
                                : -1);
                    }
                    else
                        result = false;
                }
                else
                {
                    if (current_opcode == store_script_param_1)
                    {
                        if (check_script_param_no(0, num_params))
                            operations[cur_op].set_param(local_variables, params[0]);
                    }
                    else if (current_opcode == store_script_param_2)
                    {
                        if (check_script_param_no(1, num_params))
                            operations[cur_op].set_param(local_variables, params[1]);
                    }
                    else if (current_opcode == store_script_param)
                    {
                        int param_type;
                        int param_no =
                            (int)operations[cur_op].evaluate_param(local_variables, 1, param_type) - 1;
                        if (check_script_param_no(param_no, num_params))
                            operations[cur_op].set_param(local_variables, params[param_no]);
                    }
                    result = true;
                }
            }
            else
            {
                int error = 0;
                result = operations[cur_op].run(local_variables, context, error);
                if (error > 0)
                {
                    snprintf(buf, sizeof buf, "At %s.", name.char_p());
                    rgl_window_manager.post_message_line(rglString(buf), 0xffff5555, false);
                    rgl_log << buf;
                }
            }
            if (result)
                cur_op++;
            else
            {
                succeeded = false;
                cur_op = operations[cur_op].end_op_no;
            }
        }
        // Inside a try block a failed condition only ends the block.
        if (stack.num != 0)
            result = true;
        if (num_script_errors > 0)
        {
            snprintf(buf, sizeof buf, "At %s.", name.char_p());
            rgl_window_manager.post_message_line(rglString(buf), 0xffff5555, false);
            rgl_log.write(buf);
        }
        if (!result)
            break;
    }
    return result;
}

bool Statement_block::run(int context)
{
    long long params[16];
    return run_aux(context, 0, 0, params, -1);
}
