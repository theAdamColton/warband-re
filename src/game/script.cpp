// Script interpreter: operand access (Operation) and the end-of-block handler
// for try/loop blocks (Statement_block). Types are in include/script.h.

#include "../../include/basic_game.h"
#include "../../include/game.h"
#include "../../include/mission.h"
#include "../../include/multiplayer_data.h"
#include "../../include/script.h"

// File-local helpers of the original TU (stripped statics). Operation::run and
// Statement_block::run_aux, not reconstructed yet, call them too, so they stay
// out of line; until they are reconstructed here they are declared, not
// defined, so their call sites keep the original shape.
bool check_register_no(int reg_no); // 0x1029b40
void report_illegal_lvalue();       // 0x1029cb0: "Illegal lvalue in statement; Opcode = %d"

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

// WBRE_WIP _ZN9Operation9set_paramEPxRKx: block layout matches; VRP drops the `& 0x7f` on the type (the original keeps it), which shifts the prologue's register allocation
void Operation::set_param(long long *local_variables, const long long &value)
{
    unsigned long long param = params[0];
    unsigned long long type = (long long)param < 0 ? param_constant : (param >> 56) & 0x7f;
    long long index = param & 0xffffffffffffffLL;
    switch (type)
    {
    case param_register:
        basic_game.registers[(int)index] = value;
        break;
    case param_global_variable:
        basic_game.global_variables.set((int)index, value);
        break;
    case param_local_variable:
        local_variables[(int)index] = value;
        break;
    default:
        report_illegal_lvalue();
    }
}

// WBRE_WIP _ZN9Operation14evaluate_paramEPKxRKiRi: the register case's block is placed after the global-variable case's (original: before it)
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
