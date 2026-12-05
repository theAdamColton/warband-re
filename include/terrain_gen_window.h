// Reconstructed Terrain_gen_window: the terrain generation editor window.
// Inherits Game_window; adds an rglScene* at 0x2e8 used for terrain preview.

#ifndef WBRE_TERRAIN_GEN_WINDOW_H
#define WBRE_TERRAIN_GEN_WINDOW_H

#include <cmath>

#include "game_window.h"
#include "rgl_window_manager.h"
#include "../src/rgl/rgl_scene.h"
#include "../src/rgl/rgl_simple_button.h"
#include "../src/rgl/rgl_snprintf.h"
#include "../src/rgl/rgl_string.h"
#include "../src/rgl/rgl_text_box.h"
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
extern unsigned long long _rgl_two_to_the_power_table[64];

class Terrain_gen_window : public Game_window
{
  public:
    virtual ~Terrain_gen_window() {}

    // WBRE_EQUIV _ZN18Terrain_gen_window18set_terrain_paramsEv: identical table-driven
    // masking, clamps, rounding and field offsets; GCC 5 schedules the many whole-word
    // read-modify-writes differently from the target here.
    void set_terrain_params() __attribute__((noinline))
    {
        unsigned int m1 = (unsigned int)_rgl_two_to_the_power_table[1] - 1;
        unsigned int m2 = (unsigned int)_rgl_two_to_the_power_table[2] - 1;
        unsigned int m4 = (unsigned int)_rgl_two_to_the_power_table[4] - 1;
        unsigned int m7 = (unsigned int)_rgl_two_to_the_power_table[7] - 1;
        unsigned int m10 = (unsigned int)_rgl_two_to_the_power_table[10] - 1;
        unsigned int m31 = (unsigned int)_rgl_two_to_the_power_table[31] - 1;

        unsigned int r12 = ~(m1 << 31);
        unsigned int flags = (unsigned int)terrain_gen.flags_c;
        flags = (flags & ~(m1 << 30)) | ((m_158 && m1) ? 0x40000000u : 0u);
        terrain_gen.flags_c = (int)flags;

        unsigned int b = (unsigned int)m_15c;
        if (b > m2)
            b = m2;
        unsigned int key = ((unsigned int)terrain_gen.key_14 & ~(m2 << 2)) | (b << 2);
        terrain_gen.key_14 = key;

        flags &= r12;
        if (m_150 && m1)
            flags |= 0x80000000u;
        terrain_gen.flags_c = (int)flags;

        r12 = (unsigned int)terrain_gen.f_4 & r12;
        if (m_154 && m1)
            r12 |= 0x80000000u;

        unsigned int e = (unsigned int)m_160;
        if (e > m10)
            e = m10;
        unsigned int f = (unsigned int)m_164;
        if (f > m10)
            f = m10;
        flags = (flags & ~m10) | e;
        flags = (flags & ~(m10 << 10)) | (f << 10);
        terrain_gen.flags_c = (int)flags;

        float gf = m_168;
        if (!(gf > 0.0f))
            gf = gf - 0.99999988079071044921875f;
        int g = (int)gf;
        if (g < 0)
            g = 0;
        else
        {
            if (g > 127)
                g = 127;
            if (m7 < (unsigned int)g)
                g = (int)m7;
        }

        float h100 = 100.0f * m_16c;
        float hfl = floorf(h100);
        int hr = (int)hfl;
        if (!(0.5f >= (h100 - hfl)))
            hr = hr + 1;
        if (hr < 0)
            hr = 0;
        else
        {
            if (hr > 99)
                hr = 99;
            if (m7 < (unsigned int)hr)
                hr = (int)m7;
        }

        unsigned int k = (unsigned int)m_178;
        if (k > m31)
            k = m31;
        terrain_gen.f_0 = (int)(((unsigned int)terrain_gen.f_0 & ~m31) | k);

        unsigned int j = (unsigned int)m_174;
        if (j > m7)
            j = m7;

        unsigned int l = (unsigned int)m_17c;
        if (l > m31)
            l = m31;
        r12 &= ~m31;
        terrain_gen.f_4 = (int)(l | r12);

        unsigned int mm = (unsigned int)m_180;
        if (mm > m31)
            mm = m31;
        terrain_gen.f_8 = (int)(((unsigned int)terrain_gen.f_8 & ~m31) | mm);

        float i100 = 100.0f * m_170;
        float ifl = floorf(i100);
        int ir = (int)ifl;
        if (!(0.5f >= (i100 - ifl)))
            ir = ir + 1;
        if (ir < 0)
            ir = 0;
        else
        {
            if (ir > 99)
                ir = 99;
            if (m7 < (unsigned int)ir)
                ir = (int)m7;
        }

        unsigned int n = (unsigned int)m_184;
        if (n > m4)
            n = m4;

        unsigned int f10 = (((unsigned int)terrain_gen.f_10 & ~(m7 << 7)) | ((unsigned int)g << 7));
        unsigned int hfield = (f10 & ~m7) | (unsigned int)hr;
        hfield &= ~(m7 << 14);
        hfield |= j << 14;
        f10 = hfield;
        unsigned int ifield = (unsigned int)ir << 21;
        f10 &= ~(m7 << 21);
        ifield |= f10;
        ifield &= ~(m4 << 28);
        ifield |= n << 28;
        terrain_gen.f_10 = (int)ifield;

        unsigned int o = (unsigned int)m_188;
        if (o > m2)
            o = m2;
        key = (key & ~m2) | o;
        terrain_gen.key_14 = key;
    }

    void set_enabled_text(rglSimple_button *button)
    {
        if (button->get_value_i() != 0)
            button->set_text("Enabled");
        else
            button->set_text("Disabled");
    }

    void update_random_seed_box(int index)
    {
        char buf[512];
        const int *seeds = (const int *)((const char *)this + 0x178);
        rgl_snprintf(buf, sizeof buf, "%d", seeds[index]);

        typedef double (*set_text_fn)(rglWidget_base *, const rglString &);
        set_text_fn set_text;
        set_text = ((set_text_fn *)(*(void ***)m_390[index]))[0x198 / sizeof(void *)];
        rglString text(buf);
        set_text(m_390[index], text);
    }

    // WBRE_EQUIV _ZN18Terrain_gen_window14update_buttonsEv: identical values, calls and
    // branches; the target reaches the virtual set_value_f slot through the usual
    // devirtualisation guard (compare vtable[0x98] to rglWidget_base::set_value_f, then
    // inline store or indirect call), while our header declares set_value_f non-virtual.
    // We keep the dynamic dispatch through the vtable slot explicitly, so only the guard
    // and the resulting block layout differ.
    void update_buttons()
    {
        m_3c0->set_value_i(m_158);
        set_enabled_text(m_3c0);
        m_3c8->set_value_i(m_15c);
        set_enabled_text(m_3c8);
        m_3d0->set_value_i(m_150);
        set_enabled_text(m_3d0);
        m_3d8->set_value_i(m_154);
        set_enabled_text(m_3d8);

        static const int sizes[8] = {2, 3, 4, 5, 11, 12, 10, 13};
        int index = -1;
        for (int i = 0; i < 8; i++)
        {
            if (m_184 == sizes[i])
            {
                index = i;
                break;
            }
        }
        if (index != -1)
            m_3e0->set_value_i(index);

        m_3e8->set_value_i(m_188);

        typedef void (*set_value_f_fn)(rglWidget_base *, float);
        set_value_f_fn set_f;
        set_f = ((set_value_f_fn *)(*(void ***)m_310))[0x98 / sizeof(void *)];
        set_f(m_310, (m_160 - 140.0f) / 700.0f);
        set_f = ((set_value_f_fn *)(*(void ***)m_318))[0x98 / sizeof(void *)];
        set_f(m_318, (m_164 - 140.0f) / 700.0f);
        set_f = ((set_value_f_fn *)(*(void ***)m_320))[0x98 / sizeof(void *)];
        set_f(m_320, (m_168 - 10.0f) / 100.0f);
        set_f = ((set_value_f_fn *)(*(void ***)m_328))[0x98 / sizeof(void *)];
        set_f(m_328, m_16c);
        set_f = ((set_value_f_fn *)(*(void ***)m_330))[0x98 / sizeof(void *)];
        set_f(m_330, (float)m_174 / 100.0f);
        set_f = ((set_value_f_fn *)(*(void ***)m_338))[0x98 / sizeof(void *)];
        set_f(m_338, m_170);
        update_random_seed_box(0);
        update_random_seed_box(1);
        update_random_seed_box(2);
    }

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
    int m_150;   // 0x150
    int m_154;   // 0x154
    int m_158;   // 0x158
    int m_15c;   // 0x15c
    float m_160; // 0x160
    float m_164; // 0x164
    float m_168; // 0x168
    float m_16c; // 0x16c
    float m_170; // 0x170
    int m_174;   // 0x174
    int m_178;   // 0x178
    int m_17c;   // 0x17c
    int m_180;   // 0x180
    int m_184;   // 0x184
    int m_188;   // 0x188

    char pad_18c[0x2e8 - 0x18c]; // 0x18c
    rglScene *m_scene;           // 0x2e8
    char pad_2f0[0x2f8 - 0x2f0]; // 0x2f0
    rglWidget_base *m_2f8;       // 0x2f8; text widget updated by update_numeric_key
    char pad_300[0x310 - 0x300]; // 0x300
    rglWidget_base *m_310;       // 0x310
    rglWidget_base *m_318;       // 0x318
    rglWidget_base *m_320;       // 0x320
    rglWidget_base *m_328;       // 0x328
    rglWidget_base *m_330;       // 0x330
    rglWidget_base *m_338;       // 0x338
    char pad_340[0x390 - 0x340]; // 0x340
    rglText_box *m_390[3];       // 0x390 random seed text boxes
    char pad_3a8[0x3c0 - 0x3a8]; // 0x3a8
    rglSimple_button *m_3c0;     // 0x3c0
    rglSimple_button *m_3c8;     // 0x3c8
    rglSimple_button *m_3d0;     // 0x3d0
    rglSimple_button *m_3d8;     // 0x3d8
    rglWidget_base *m_3e0;       // 0x3e0
    rglWidget_base *m_3e8;       // 0x3e8
};

#endif
