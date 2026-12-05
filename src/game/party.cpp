// Reconstructed Party methods (campaign-map party). See include/party.h for the
// class layout.

#include "../../include/game.h"                // Party, rglQuad, Party_stack, Troop_kind, Map_event, cur_game
#include "../../include/game_party_template.h" // Game::party_add_template
#include "../../include/basic_game.h"
#include "../../include/map_scene.h"
#include "../rgl/rgl_entity.h"
#include "../rgl/rgl_scene.h"

// Weak template instances the game module carries out of line.
// WBRE_EQUIV _ZN14rglHash_vectorI5PartyE4nextERi: codegen-only diff vs the target (scan keeps i/slot in swapped regs, first-probe index zext vs movsxd -- behavior-neutral since h is in [0,10006] -- magic-load scheduling and scan block layout); probe sequence, tries==1000 handling and scan semantics are identical.
template void rglHash_vector<Party>::next(int &);
template rglHash_vector<Party>::~rglHash_vector();

// External state and helpers that live in other translation units.
extern const int troop_level_xp[];
extern unsigned long rgl_cur_msec[5]; // per timer type

struct Module_ini_options
{
    char pad_0[0xa8]; // 0x00
    float f_a8;       // 0xa8
    char pad_ac[0xb4 - 0xac];
    int f_b4; // 0xb4
    int f_b8; // 0xb8
    int f_bc; // 0xbc
    char pad_c0[0xcc - 0xc0];
    float min_hero_health_to_fight;   // 0xcc a wounded hero below this does not fight
    float min_player_health_to_fight; // 0xd0 the same for the player
};
extern Module_ini_options module_ini_options;

// Small game-state helpers reached by tail call; the originals live elsewhere.
float get_visibility_helper();
float party_speed_helper();                 // 0xe6b6d0: time-dependent speed multiplier
void party_process_ai_path_helper(Party *); // 0xe6b750: walk the party's AI path

void Party::set_move_mode_point(const rglVec2 &p, rglQuad *q)
{
    move_mode = 1;
    move_quad = q;
    move_point = p;
    if (move_point_kind != q->field_8)
    {
        move_point_reset = 0;
        move_point_valid = 1;
    }
}

void Party::set_move_mode_hold()
{
    move_mode = 0;
    move_point_reset = 0;
    move_point_valid = 0;
}

void Party::set_move_mode_formation(const int &party_no)
{
    move_mode = 3;
    move_target = party_no;
    const Party &target = cur_game->parties[move_target];
    rglVec3 target_pos;
    target_pos.x = target.map_pos_x;
    target_pos.y = target.map_pos_y;
    target_pos.z = target.map_pos_z;
    rglVec3 my_pos;
    my_pos.x = map_pos_x;
    my_pos.y = map_pos_y;
    my_pos.z = map_pos_z;
    const Party &target_2d = cur_game->parties[move_target];
    float dy = target_2d.map_pos_y - formation_pos.y;
    float dx = target_2d.map_pos_x - formation_pos.x;
    if (dy * dy + dx * dx > 10.0f)
    {
        move_point_reset = 0;
        rglVec3 delta = target_pos - my_pos;
        if (delta.x * delta.x + delta.y * delta.y + delta.z * delta.z > 10.0f)
            move_point_valid = 1;
        formation_pos = *(const rglVec2 *)&cur_game->parties[move_target].map_pos_x;
    }
}

// Hash lookup half of rglHash_vector<Party>::is_valid (the id bound is
// checked by the caller). Kept out of line, as the original was, so callers
// keep their real call sites.
static __attribute__((noinline)) int party_is_valid(rglHash_vector<Party> &parties, unsigned int id)
{
    int h;
    if (id <= 10006 && parties.hash_table[id].id == id)
        h = id;
    else
    {
        h = id % 10007;
        int tries = 0;
        while (parties.hash_table[h].id != id && tries < 1000)
        {
            h = (h + 79) % 10007;
            tries++;
        }
        if (tries == 1000)
            return 0;
    }
    int index = parties.hash_table[h].index;
    if (index < 0)
        return 0;
    return parties.items[index].valid == 1;
}

// Follow the current AI behaviour: head to a map event, a stored point, or
// another party; mark the move point stale when the target quad changed.
// WBRE_EQUIV _ZN5Party15update_behaviorEv: codegen only; GCC keeps is_valid's
// hash lookup as a separate local helper whose tail returns differ (184 vs
// 187 bytes), and allocates registers / schedules the three operator[] calls
// differently from the target
void Party::update_behavior()
{
    int mode = behavior;
    if (mode == 9)
    {
        unsigned int event_no = behavior_target;
        Map_event *event = cur_game->events[event_no >> 4] + (event_no & 0xf);
        move_quad = event->quad;
        move_point = event->pos;
        move_mode = 1;
        if (move_quad->field_8 == move_point_kind)
            goto done;
    }
    else if (mode == 6)
    {
        set_move_mode_point(behavior_point);
        goto done;
    }
    else if (mode == 4 || mode == 1)
    {
        int party_no = behavior_target;
        if (party_no >= 0 && (unsigned)party_no < (unsigned)cur_game->parties.end_id &&
            party_is_valid(cur_game->parties, party_no))
        {
            if (!(cur_game->parties[party_no].flags & 0x400))
            {
                set_move_mode_party(behavior_target);
                goto done;
            }
            move_quad = cur_game->parties[party_no].cur_quad;
            move_point = *(const rglVec2 *)&cur_game->parties[party_no].map_pos_x;
            move_mode = 1;
            if (move_quad->field_8 == move_point_kind)
                goto done;
        }
        else
        {
            goto done;
        }
    }
    else
    {
        goto done;
    }
    move_point_reset = 0;
    move_point_valid = 1;
done:
    field_31c = 0;
}

float Party::get_speed()
{
    if (__builtin_expect(!(flags & 0x200), 1))
        return party_speed_helper();
    return 15.0f * speed;
}

void Party::process_ai_path()
{
    if (__builtin_expect(move_point_reset != 0, 1))
        party_process_ai_path_helper(this);
}

float Party::get_visibility() const
{
    if (visibility == -1)
        return get_visibility_helper();
    return 1.0f;
}

void Party::update_speed_multiplier()
{
    basic_game.scratch = 100;
    cur_game->run_game_script(0x1e, id, 0);
    speed = (float)basic_game.scratch / 100.0f;
}

// Members of a stack, filtered by kind: 0x01 not the leader hero (stack 0),
// 0x02 no heroes, 0x04 no heroes too wounded to fight, 0x08 heroes only,
// 0x10 no prisoners, 0x20 not the player, 0x100 without the wounded.
// WBRE_EQUIV _ZNK5Party22count_members_in_stackEii: block layout (0x2/0x4 hero checks threaded differently), 405 vs 408 bytes
int Party::count_members_in_stack(int stack, int kind) const
{
    const Party_stack &s = stacks[stack];
    if ((kind & 0x20) && s.troop == cur_game->player_troop)
        return 0;
    if (stack == 0 && (kind & 1) && (cur_game->troop_kinds[s.troop].flags & 0x10))
        return 0;
    if ((kind & 2) && (cur_game->troop_kinds[s.troop].flags & 0x10))
        return 0;
    if (kind & 4)
    {
        const Troop_kind &t = cur_game->troop_kinds[s.troop];
        if (t.flags & 0x10)
        {
            float min = s.troop == cur_game->player_troop ? module_ini_options.min_player_health_to_fight
                                                          : module_ini_options.min_hero_health_to_fight;
            if (t.health < min)
                return 0;
        }
    }
    if ((kind & 8) && !(cur_game->troop_kinds[s.troop].flags & 0x10))
        return 0;
    if ((kind & 0x10) && (s.flags & 1))
        return 0;
    int n = s.cur;
    if ((kind & 0x100) && !(cur_game->troop_kinds[s.troop].flags & 0x10))
        n -= s.cap;
    if (n < 0)
        n = 0;
    return n;
}

// Experience a troop needs to upgrade: the script's answer (default 1000), or
// a fallback from the per-level experience table.
// Declared inline: add_experience_to_stack has it inlined twice, and at -O2
// GCC inlines a function not declared inline only when that shrinks the code.
static inline int get_upgrade_xp(int troop)
{
    Game *game = cur_game;
    if (troop < 0)
        return 1000;
    basic_game.scratch = 1000;
    if (game->run_game_script(0x2b, troop, 0))
        return basic_game.scratch;
    return (int)(troop_level_xp[game->troop_kinds[troop].level + 3] * 0.006f + 30.0f);
}

int Party::troop_get_upgrade_xp(int troop) const
{
    return get_upgrade_xp(troop);
}

// Give experience to a stack. A hero troop keeps it itself; otherwise, if the
// troop can upgrade, it builds up on the stack, each upgrade's worth making one
// more member upgradeable, and it is dropped once every member is.
void Party::add_experience_to_stack(int stack_no, int xp)
{
    Troop_kind &troop = cur_game->troop_kinds[stacks[stack_no].troop];
    if (troop.flags & 0x10)
    {
        troop.experience += xp;
        return;
    }
    if (troop.upgrade_troop == 0)
        return;
    stacks[stack_no].xp += xp;
    while (stacks[stack_no].xp >= get_upgrade_xp(stacks[stack_no].troop) &&
           stacks[stack_no].num_upgradeable < stacks[stack_no].cur)
    {
        stacks[stack_no].num_upgradeable++;
        float need = get_upgrade_xp(stacks[stack_no].troop);
        stacks[stack_no].xp -= need;
    }
    if ((float)stacks[stack_no].num_upgradeable >= (float)stacks[stack_no].cur)
        stacks[stack_no].xp = 0.0f;
}

int Party::get_limit_prisoner_members() const
{
    if (cur_game->run_game_script(0x16, id, 0))
        return (int)basic_game.scratch;
    int troop = stacks[0].troop;
    int sl = (cur_game->troop_kinds[troop].skill_levels[0] >> 8) & 0xf;
    int mult = module_ini_options.f_b8;
    basic_game.scratch = 0;
    cur_game->run_game_script(0x1b, troop, 2);
    int level = sl + (int)basic_game.scratch;
    if (level < 0)
        return 0;
    if (level > skills[2].max_level)
        level = skills[2].max_level;
    return level * mult;
}

// WBRE_EQUIV _ZNK5Party27get_limit_companion_membersEv: codegen only; target keeps the
// negative-level branch and the multiply behind it (190 vs 236 bytes), GCC clamps with a
// cmov and always multiplies (0 * mult == 0); same result for every input
int Party::get_limit_companion_members() const
{
    if (cur_game->run_game_script(0x15, id, 0))
        return (int)basic_game.scratch;
    int troop = stacks[0].troop;
    int level = (cur_game->troop_kinds[troop].skill_levels[0] >> 4) & 0xf;
    int mult = module_ini_options.f_b4;
    basic_game.scratch = 0;
    cur_game->run_game_script(0x1b, troop, 1);
    level += (int)basic_game.scratch;
    if (level < 0)
        level = 0;
    if (level > skills[1].max_level)
        level = skills[1].max_level;
    level *= mult;
    return level + module_ini_options.f_bc + cur_game->troop_kinds[troop].f29c;
}

// Shift the stacks in (from, to] down by one and put the stack that was at
// `to` into the slot at `from`.
void Party::replace_stacks_with_shifting_down(int from, int to)
{
    Party_stack saved = stacks[to];
    for (int i = to; i > from; i--)
        stacks[i] = stacks[i - 1];
    stacks[from] = saved;
}

// Move the hero stacks to the front of the party, keeping the troop order.
// The scan for the first prisoner stack stops the first pass short; the second
// pass then runs over the whole party.
// WBRE_EQUIV _ZN5Party11sort_heroesEv: codegen only; target lays the two compaction passes and the
// prisoner scan out in a different order (339 vs 297 bytes) and keeps num_stacks in a register where
// the target re-reads it after the call; the pass ranges, counters and calls are the same
void Party::sort_heroes()
{
    if (num_stacks <= 0)
        return;
    int i = 0;
    int hero = 0;
    if (!(stacks[0].flags & 1))
    {
        int limit = num_stacks;
        for (i = 1; i < num_stacks; i++)
        {
            if (stacks[i].flags & 1)
            {
                limit = i;
                break;
            }
        }
        hero = 0;
        for (i = 0; i < limit; i++)
        {
            if (cur_game->troop_kinds[stacks[i].troop].flags & 0x10)
            {
                if (hero != i)
                    replace_stacks_with_shifting_down(hero, i);
                hero++;
            }
        }
        if (limit >= num_stacks)
            return;
        // The rest of the party is compacted on its own, starting from that slot.
        hero = limit;
        i = limit;
    }
    for (; i < num_stacks; i++)
    {
        if (cur_game->troop_kinds[stacks[i].troop].flags & 0x10)
        {
            if (hero != i)
                replace_stacks_with_shifting_down(hero, i);
            hero++;
        }
    }
}

// WBRE_EQUIV _ZN5Party16force_add_memberEiiii: codegen only; GCC allocates the search/merge loop and append registers differently and keeps the no-prisoner scan separate
int Party::force_add_member(int troop, int count, int kind, int wounded)
{
    if (count == 0)
        return 0;
    int found = -1;
    for (int i = 0; i < num_stacks; i++)
    {
        if (stacks[i].troop == troop && ((stacks[i].flags ^ kind) & 1) == 0)
            found = i;
    }
    if (found != -1)
        return 0;

    bool prisoner = (kind & 1) != 0;
    if (num_stacks <= 0)
    {
        if (num_stacks < 0)
        {
            flag_288 = 1;
            return -1;
        }
    }
    else
    {
        int first = 0;
        if (!(stacks[0].flags & 1))
        {
            first = 1;
            while (first < num_stacks && !(stacks[first].flags & 1))
                first++;
        }
        bool need_merge = prisoner ? (first != num_stacks && num_stacks - first > 0xff) : (first > 0xff);
        if (need_merge)
        {
            if (!(cur_game->troop_kinds[troop].flags & 0x10))
            {
                flag_288 = 1;
                return -1;
            }
            int idx = -1;
            for (int i = 0; i < num_stacks; i++)
            {
                if (!(cur_game->troop_kinds[stacks[i].troop].flags & 0x10) &&
                    ((stacks[i].flags ^ kind) & 1) == 0)
                    idx = i;
            }
            if (idx < 0)
            {
                flag_288 = 1;
                return -1;
            }
            cur_game->remove_troops_from_party(id, stacks[idx].troop, stacks[idx].cur, prisoner, false);
            int result = force_add_member(troop, count, kind, wounded);
            flag_288 = 1;
            return result;
        }
    }

    stacks.resize(std::max(num_stacks + 1, 0x20));
    int pos = num_stacks;
    num_stacks = pos + 1;
    Party_stack &s = stacks[pos];
    s.num_upgradeable = 0;
    s.f0c = 0;
    s.xp = 0;
    s.troop = troop;
    s.cur = count;
    s.cap = wounded;
    s.flags = kind;
    if (!prisoner)
        raise_stack_to_non_prisoner(pos);
    flag_288 = 1;
    return pos;
}

// Clamp negative stack sizes to zero and, for non-hero stacks, keep the
// wounded count within the stack size.
int Party::check_sanity()
{
    for (int i = 0; i < num_stacks; i++)
    {
        Party_stack &s = stacks[i];
        if (s.cur < 1)
            s.cur = 0;
        if (!(cur_game->troop_kinds[s.troop].flags & 0x10) && s.cap > s.cur)
            s.cap = s.cur;
    }
    return 1;
}

// A party can hide in forest terrain, or anywhere at night (before 4:00 or
// from 20:00 of the campaign clock).
bool Party::can_hide()
{
    if (cur_quad)
    {
        int type = basic_game.map_scene->mesh->faces[cur_quad->field_8].terrain_type;
        if (type >= 10 && type <= 13)
            return true;
    }
    float hour = fmodf((float)(long long)rgl_cur_msec[1] / 100000.0f, 24.0f);
    bool day = hour >= 4.0f && hour < 20.0f;
    if (day)
        return false;
    return true;
}

// Map sight radius: the module's base range scaled by 10% per Spotting level
// (skill 13), halved at night (before 4:00 or from 20:00).
float Party::seeing_range()
{
    float range = (get_skill_level(13) * 0.1f + 1.0f) * module_ini_options.f_a8;
    float hour = fmodf((float)(long long)rgl_cur_msec[1] / 100000.0f, 24.0f);
    if (!(hour >= 4.0f && hour < 20.0f))
        range *= 0.5f;
    return range;
}

// Members of the given kind over all stacks (see count_members_in_stack).
int Party::count_members(int kind) const
{
    int total = 0;
    for (int i = 0; i < num_stacks; i++)
        total += count_members_in_stack(i, kind);
    return total;
}

// The stack holding the member at the given 0-based rank, counting members
// of the given kind in stack order; -1 when the party has fewer members.
int Party::get_stack_with_member_rank(int rank, int kind)
{
    int total = 0;
    for (int i = 0; i < num_stacks; i++)
    {
        int n = count_members_in_stack(i, kind);
        total += n;
        if (n != 0 && total > rank)
            return i;
    }
    return -1;
}

void Party::leave_battle()
{
    if (f2a8 >= 0 && flag_2ac)
    {
        cur_game->detach_party(id);
        return;
    }
    if (visibility < 0)
        return;
    unsigned v = (unsigned)visibility;
    (cur_game->events[v >> 4] + (v & 0xf))->terminate();
}

// Mark the party terminated and remove its map entity. An empty party with
// flag 0x400 is left alone.
void Party::terminate_party()
{
    if (f234 <= 0 && (flags & 0x400))
        return;
    if (map_entity)
    {
        ((rglScene *)basic_game.map_scene)->do_remove(map_entity->m_index);
        map_entity = 0;
    }
    flags |= 0x100;
}

// A hero too badly hurt to fight (the player has a separate threshold).
static inline bool troop_is_wounded(int troop)
{
    Troop_kind &k = cur_game->troop_kinds[troop];
    if (troop == cur_game->player_troop)
        return k.health < module_ini_options.min_player_health_to_fight;
    return k.health < module_ini_options.min_hero_health_to_fight;
}

// The party's level in a skill: the best of its fit heroes; for leader skills
// the leader's own level adds a bonus on top.
// WBRE_EQUIV _ZNK5Party15get_skill_levelEi: 32 bytes short; GCC rotates the hero loop (latch after the body, not
// before it) and hoists the leader's troop address above the player check; otherwise instruction-identical
int Party::get_skill_level(int skill) const
{
    int best = 0;
    if (num_stacks != 0)
    {
        int leader_level = 0;
        if (!troop_is_wounded(stacks[0].troop))
            leader_level = cur_game->troop_get_skill_level(stacks[0].troop, skill,
                                                           stacks[0].troop == cur_game->player_troop);
        best = leader_level;
        for (int i = 1; i < num_stacks; i++)
        {
            const Party_stack &s = stacks[i];
            if ((cur_game->troop_kinds[s.troop].flags & 0x10) && s.flags == 0 && !troop_is_wounded(s.troop))
            {
                int level = cur_game->troop_get_skill_level(s.troop, skill,
                                                            stacks[0].troop == cur_game->player_troop);
                if (level > best)
                    best = level;
            }
        }
        if (skills[skill].flags & 0x10)
        {
            if (leader_level >= 2)
                best++;
            if (leader_level >= 5)
                best++;
            if (leader_level >= 8)
                best++;
            if (leader_level >= 10)
                best++;
        }
    }
    return best;
}

template rglStable_vector<Map_event>::~rglStable_vector();
