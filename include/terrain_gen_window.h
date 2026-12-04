// Reconstructed Terrain_gen_window: the terrain generation editor window.
// Inherits Game_window; adds an rglScene* at 0x2e8 used for terrain preview.

#ifndef WBRE_TERRAIN_GEN_WINDOW_H
#define WBRE_TERRAIN_GEN_WINDOW_H

#include "game_window.h"
#include "rgl_window_manager.h"
#include "../src/rgl/rgl_scene.h"
#include "../src/rgl/rgl_widget.h"

// Terrain generation parameters shared by the generator and this window.
struct Terrain_gen_data
{
    int f_0;             // 0x00
    int f_4;             // 0x04
    int f_8;             // 0x08
    int flags_c;         // 0x0c
    int f_10;            // 0x10
    unsigned int key_14; // 0x14
};

extern Terrain_gen_data terrain_gen;

class Terrain_gen_window : public Game_window
{
  public:
    virtual ~Terrain_gen_window() {}

    void set_terrain_params();

    void update_numeric_key()
    {
        set_terrain_params();
        rglString key;
        key = "0x";
        unsigned int *p = (unsigned int *)&terrain_gen + 5;
        unsigned int *first = (unsigned int *)&terrain_gen;
        do
        {
            char hex[9];
            unsigned int v = *p;
            for (int i = 7; i >= 0; --i)
            {
                unsigned int d = v & 0xf;
                v >>= 4;
                hex[i] = d < 10 ? (char)('0' + d) : (char)('W' + d);
            }
            hex[8] = '\0';
            rglString part(hex);
            key.append(part);
            --p;
        } while (p != first - 1);
        m_2f8->set_text(key);
    }

    void deactivate()
    {
        rgl_window_manager.clear_all();
        delete m_scene;
    }

    bool full_screen()
    {
        return true;
    }

  private:
    char pad_150[0x2e8 - 0x150]; // 0x150
    rglScene *m_scene;           // 0x2e8
    char pad_2f0[0x2f8 - 0x2f0]; // 0x2f0
    rglWidget_base *m_2f8;       // 0x2f8; text widget updated by update_numeric_key
};

#endif
