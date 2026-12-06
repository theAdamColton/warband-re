// Module_ini_options: the module.ini settings, a single rglString member whose
// destructor is the entire class teardown. Field names come from the ini keys
// they hold; unpinned fields keep their offsets.

#ifndef WBRE_MODULE_INI_OPTIONS_H
#define WBRE_MODULE_INI_OPTIONS_H

#include "../src/rgl/rgl_string.h"

class Module_ini_options
{
  public:
    ~Module_ini_options() {}

    void reset_to_default();
    void read_operation_set_version();

    rglString m_0;  // 0x00
    int m_98;       // 0x98 set once compatible module resources loaded
    int m_9c;       // 0x9c
    int m_a0;       // 0xa0
    float m_a4;     // 0xa4 0.15
    float m_a8;     // 0xa8 6.5
    float m_ac;     // 0xac 0.8
    float m_b0;     // 0xb0 2.0
    int m_b4;       // 0xb4 5
    int m_b8;       // 0xb8 5
    int m_bc;       // 0xbc 5
    float m_c0;     // 0xc0 1.0
    float m_c4;     // 0xc4 1.0
    float m_c8;     // 0xc8 1.0
    float m_cc;     // 0xcc 15.0
    float m_d0;     // 0xd0 5.0
    int m_d4;       // 0xd4 0
    float m_d8;     // 0xd8 0.0
    float m_dc;     // 0xdc 0.0
    float m_e0;     // 0xe0 0.0
    float m_e4;     // 0xe4 0.0
    float m_e8;     // 0xe8 0.0
    float m_ec;     // 0xec 0.0
    float m_f0;     // 0xf0 0.0
    float m_f4;     // 0xf4 175.0
    float m_f8;     // 0xf8 pi/2
    float m_fc;     // 0xfc 0.1
    int m_100;      // 0x100 0
    int m_104;      // 0x104 -1000
    int m_108;      // 0x108 0
    int m_10c;      // 0x10c 0
    int m_110;      // 0x110 0
    int m_114;      // 0x114 0
    int m_118;      // 0x118 0
    int m_11c;      // 0x11c 1200
    int m_120;      // 0x120 2
    int m_124;      // 0x124 number of entries in the ini file
    float m_128;    // 0x128 0.0
    float m_12c;    // 0x12c 0.0
    float m_130;    // 0x130 1.0
    float m_134;    // 0x134 0.5
    float m_138;    // 0x138 0.5
    float m_13c;    // 0x13c 0.0
    float m_140;    // 0x140 0.0
    float m_144;    // 0x144 0.0
    float m_148;    // 0x148 1.0
    float m_14c;    // 0x14c 1.0
    int m_150;      // 0x150 0
    int m_154;      // 0x154 180
    float m_158;    // 0x158 1.0
    float m_15c;    // 0x15c 1.0
    float m_160;    // 0x160 1.0
    float m_164;    // 0x164 25.0
    float m_168;    // 0x168 3.0
    int m_16c;      // 0x16c 0
    int m_170;      // 0x170 0
    int m_174;      // 0x174 0
    int m_178;      // 0x178 0
    int m_17c;      // 0x17c 1
    int m_180;      // 0x180 0
    int m_184;      // 0x184 0
    int m_188;      // 0x188 0
    int m_18c;      // 0x18c 0
    int m_190;      // 0x190 0
    int m_194;      // 0x194 0
    int m_198;      // 0x198 0
    int m_19c;      // 0x19c 1
    float m_1a0;    // 0x1a0 3.0
    int m_1a4;      // 0x1a4 0
    int m_1a8;      // 0x1a8 0
    int m_1ac;      // 0x1ac 1
    int m_1b0;      // 0x1b0 0
    int m_1b4;      // 0x1b4 1
    int m_1b8;      // 0x1b8 enables multiplayer sound events
    int m_1bc;      // 0x1bc 0
    int m_1c0;      // 0x1c0 1
    int m_1c4;      // 0x1c4 1
    int m_1c8;      // 0x1c8 1
    int m_1cc;      // 0x1cc 1
    int m_1d0;      // 0x1d0 0
    int m_1d4;      // 0x1d4 0
    int m_at_0x1d8; // 0x1d8
    int m_1dc;      // 0x1dc 0
    int m_1e0;      // 0x1e0 0
    float m_1e4;    // 0x1e4 0.01
    int m_1e8;      // 0x1e8 0
    bool m_1ec;     // 0x1ec false
    int m_1f0;      // 0x1f0 1
    int m_1f4;      // 0x1f4 0
    int m_1f8;      // 0x1f8 1000000
    int m_1fc;      // 0x1fc 10000
    int m_200;      // 0x200 10000
    int m_204;      // 0x204 200000
    int m_208;      // 0x208 10000
    int m_20c;      // 0x20c 21401
    int m_210;      // 0x210 10000
    int m_214;      // 0x214 10000
    int m_218;      // 0x218 10000
    int m_21c;      // 0x21c 10000
    int m_220;      // 0x220 10000
    float m_224;    // 0x224 0.002
    float m_228;    // 0x228 0.002
    float m_22c;    // 0x22c 0.5
    float m_230;    // 0x230 0.5
    float m_234;    // 0x234 2.4
    int m_238;      // 0x238 0
    int m_23c;      // 0x23c 0
    int m_at_0x240; // 0x240
    int m_244;      // 0x244 0
    int m_248;      // 0x248 0
    int m_24c;      // 0x24c 30
    int m_250;      // 0x250 150
    int m_254;      // 0x254 0
    float m_258;    // 0x258 1.0
    float m_25c;    // 0x25c 1.0
    float m_260;    // 0x260 10.0
    float m_264;    // 0x264 1.0
    int m_268;      // 0x268 attribute divisor for learning skills
    int m_26c;      // 0x26c 0
    int m_270;      // 0x270 0
    int m_274;      // 0x274 0
    int m_278;      // 0x278 0
    int m_at_0x27c; // 0x27c on-demand textures ini flag
    int m_280;      // 0x280 0
    int m_284;      // 0x284 0
    int m_288;      // 0x288 100
    int m_28c;      // 0x28c 0
    int m_290;      // 0x290 0
    int m_294;      // 0x294 0
    int m_298;      // 0x298 0
};

#endif