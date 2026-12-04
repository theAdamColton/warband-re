// Tableau_manager: owns the inline Tableau_material array and the record
// indices of the five game tableaus (set up by name from the materials).

#ifndef WBRE_TABLEAU_MANAGER_H
#define WBRE_TABLEAU_MANAGER_H

#include <cstddef>
#include <vector>

#include "../src/rgl/rgl_io.h"
#include "tableau_material.h"

class Tableau_manager
{
  public:
    // WBRE_EQUIV _ZN15Tableau_manager27setup_game_tableau_code_mapEv: identical logic (scan the materials for
    // each of the five game tableau names, warn and store -1 when absent), but only codegen differs: the target
    // keeps the code-table pointer in a stack slot and peels the first iteration (r12d = first name up front),
    // tracks j in rbp / byte offset in rbx, and branches `cmp count,j; ja` into the compare, while our GCC
    // keeps the table pointer in rbx, uses r14/r15 for the counters, and inverts the bounds branch
    // (241 vs 223 bytes).
    void setup_game_tableau_code_map()
    {
        static const char *const game_tableau_codes[] = {
            "tab_game_character_sheet", "tab_game_inventory_window", "tab_game_party_window",
            "tab_game_troop_label_banner", "tab_game_profile_window"};
        const char *const *code = game_tableau_codes;
        int *out = game_tableaus;
        while (out != game_tableaus + 5)
        {
            int found = -1;
            size_t j = 0;
            while (j < materials.size())
            {
                if (materials[j] == *code)
                {
                    found = (int)j;
                    break;
                }
                j++;
            }
            if (found < 0)
                rgl_log << "WARNING: UNABLE TO MAP GAME TABLEAU CODE: " << *code << "\n";
            *out = found;
            code++;
            out++;
        }
    }

    std::vector<Tableau_material> materials; // 0x00
    char pad_18[0x34 - 0x18];                // 0x18
    int game_tableaus[5];                    // 0x34 record index per game tableau (-1 = none)
};

#endif