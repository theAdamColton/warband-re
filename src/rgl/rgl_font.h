// rglFont: font rendering for UI text.

#ifndef WBRE_RGL_FONT_H
#define WBRE_RGL_FONT_H

#include <vector>

#include "../../include/rgl_math.h"
#include "rgl_string.h"
#include "rgl_vec.h"

class rglMesh;
class rglMeta_mesh;

// Value kinds attached to hyperlink runs (only the type name matters for
// rglFont::add_hypertext's signature).
enum rglHyperlink_value_types
{
    RGL_HYPERLINK_VALUE_NONE = 0
};

// One character's metrics. 0x1c bytes: two corner pairs and three floats.
struct rglFontGlyph
{
    rglVec2 lo; // 0x00
    rglVec2 hi; // 0x08
    float f10;  // 0x10
    float f14;  // 0x14
    float f18;  // 0x18
};

// A node of the sparse glyph table (characters >= 0x200).
struct rglFontGlyphNode
{
    rglFontGlyphNode *next; // 0x00
    int key;                // 0x08
    rglFontGlyph glyph;     // 0x0c
};

class rglFont
{
  public:
    rglVec2 add_text(const rglString &text, const float &x, const rglVec2 &size, rglMesh &mesh,
                     const unsigned int &color, const float &pos, const float &layout, unsigned int flags,
                     const float &opacity);

    // Same as add_text, but builds the text into a meta mesh's LOD list instead of
    // a plain mesh. Out of line in the target, so declared only here.
    rglVec2 draw_text_with_image(const rglString &text, const float &x, const rglVec2 &size,
                                 rglMeta_mesh &mesh, const unsigned int &color, const float &pos,
                                 const float &layout, unsigned int flags, const float &opacity);

    rglVec2 add_hypertext(const rglString &text, const float &y, const rglVec2 &size, rglMesh &mesh,
                          const unsigned int &color_a, const unsigned int &color_b,
                          const unsigned int &color_c, const float &text_x, const float &layout_x,
                          unsigned int align, int link, std::vector<rglVec3> &vertices,
                          std::vector<rglVec3> &corners, std::vector<int> &link_ids,
                          std::vector<rglHyperlink_value_types> &value_types, std::vector<int> &extra);

    // Width in pixels of the text in [start, end), skipping tags and handling
    // <img=...> items.
    // WBRE_EQUIV _ZNK7rglFont14get_word_widthEPjiRKiS2_: same logic; differs only in compiler codegen (end reference rematerialised into edi vs kept in rbp, j/offset register allocation, stack slot of sum)
    float get_word_width(unsigned int *text, int len, const int &start, const int &end) const
    {
        float sum = 0.0f;
        int i = start;
        if (i < end && i < len)
        {
            bool in_tag = false;
            do
            {
                if (in_tag)
                {
                    in_tag = text[i] != '>';
                }
                else
                {
                    int c = text[i];
                    if (c == '<')
                    {
                        int j = i + 5;
                        if (j < end && j < len && text[i + 1] == 'i' && text[i + 2] == 'm' &&
                            text[i + 3] == 'g' && text[i + 4] == '=')
                        {
                            rglString tag;
                            while (j < end && j < len)
                            {
                                tag.append((char)text[j]);
                                if (text[j + 1] == '>')
                                {
                                    j += 2;
                                    break;
                                }
                                ++j;
                            }
                            i = j;
                        }
                        else
                        {
                            in_tag = true;
                        }
                    }
                    else if (c == '\t')
                    {
                        sum = (float)(int)(sum * 4.0f) * 0.25f + 0.4f;
                    }
                    else
                    {
                        const rglFontGlyph *glyph;
                        if (c <= 0x1ff)
                        {
                            glyph = &m_ascii[c];
                        }
                        else
                        {
                            unsigned long buckets = m_buckets_end - m_buckets_begin;
                            rglFontGlyphNode *node = m_buckets_begin[c % buckets];
                            while (node != 0)
                            {
                                if (node->key == c)
                                    break;
                                node = node->next;
                            }
                            glyph = node != 0 ? &node->glyph : &m_default;
                        }
                        sum += glyph->f10 + glyph->f18;
                    }
                }
                ++i;
            } while (i < len && i < end);
        }
        return sum;
    }

    int m_unknown00[11];                // 0x00
    rglFontGlyph m_default;             // 0x2c
    int m_unknown48[2];                 // 0x48
    rglFontGlyphNode **m_buckets_begin; // 0x50
    rglFontGlyphNode **m_buckets_end;   // 0x58
    rglFontGlyphNode **m_buckets_cap;   // 0x60
    int m_unknown68[2];                 // 0x68
    rglFontGlyph m_ascii[0x200];        // 0x70
};

#endif
