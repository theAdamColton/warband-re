// rglImage_button_widget: an image button widget.

#ifndef WBRE_RGL_IMAGE_BUTTON_WIDGET_H
#define WBRE_RGL_IMAGE_BUTTON_WIDGET_H

#include <cmath>

#include "rgl_button.h"

static inline int rgl_image_button_round(float f)
{
    float floored = floorf(f);
    int i = (int)floored;
    if (!(f - floored <= 0.5f))
        i++;
    return i;
}

class rglImage_button_widget : public rglButton_base
{
  public:
    rglImage_button_widget()
    {
        f_318 = false;
        f_31c = 0;
    }

    ~rglImage_button_widget() {}
    virtual int get_type()
    {
        return 9;
    }

    // WBRE_EQUIV _ZN22rglImage_button_widget4tickEf: fails fuzz --runs 1500 --seed 0x9e3779b97f4a7c15 (run #282): written pages differ: target_only=['0x100000000'] ours_only=[]; was EQUIV: identical timer sampling and
    // size/color/alpha/position animation math (same branches, rounding, mesh color
    // and set_position writes); GCC 5.4 schedules the remainder/inverse loads
    // differently and allocates the rounded channels to different registers,
    // producing cmov/seta variants with a smaller frame.
    virtual void tick(float)
    {
        tick_tooltip();

        float color_time =
            (float)((long long)rgl_cur_msec[anim_timer.type] - (long long)anim_timer.start_msec) / 100000.0f;
        float alpha_time =
            (float)((long long)rgl_cur_msec[timer_28.type] - (long long)timer_28.start_msec) / 100000.0f;
        float size_time =
            (float)((long long)rgl_cur_msec[size_timer.type] - (long long)size_timer.start_msec) / 100000.0f;
        float position_time =
            (float)((long long)rgl_cur_msec[position_timer.type] - (long long)position_timer.start_msec) /
            100000.0f;

        if (size_anim_duration > size_time)
        {
            float inv = 1.0f / size_anim_duration;
            float remain = size_anim_duration - size_time;
            rglVec2 new_size;
            new_size.x = (size_anim_target.x * size_time + size_anim_source.x * remain) * inv;
            new_size.y = (size_anim_target.y * size_time + size_anim_source.y * remain) * inv;
            rglVec3 scale;
            scale.x = new_size.x / size.x;
            scale.y = new_size.y / size.y;
            scale.z = 1.0f;
            meshes[4]->scale_vertices(scale, false, 1.0f);
            meshes[3]->scale_vertices(scale, false, 1.0f);
            calculate_size_from_meshes();
            size = new_size;
        }
        else if (size_animating)
        {
            size_animating = false;
            rglVec3 scale;
            scale.x = size_anim_target.x / size.x;
            scale.y = size_anim_target.y / size.y;
            scale.z = 1.0f;
            meshes[4]->scale_vertices(scale, false, 1.0f);
            meshes[3]->scale_vertices(scale, false, 1.0f);
            calculate_size_from_meshes();
            size = size_anim_target;
        }

        if (color_anim_duration > color_time)
        {
            float inv = 1.0f / color_anim_duration;
            float remain = color_anim_duration - color_time;
            unsigned int src = color_anim_source;
            unsigned int tgt = color_anim_target;
            unsigned int c0 = rgl_image_button_round(
                ((float)(src & 0xff) * remain + (float)(tgt & 0xff) * color_time) * inv);
            unsigned int c1 = rgl_image_button_round(
                ((float)((src >> 8) & 0xff) * remain + (float)((tgt >> 8) & 0xff) * color_time) * inv);
            unsigned int c2 = rgl_image_button_round(
                ((float)((src >> 16) & 0xff) * remain + (float)((tgt >> 16) & 0xff) * color_time) * inv);
            unsigned int result = (c0 + (c1 << 8) + (c2 << 16)) | (color & 0xff000000);
            meshes[4]->color = result;
            meshes[3]->color = result;
            set_text_color(result);
        }
        else if (color_animating)
        {
            color_animating = false;
            unsigned int result = (color & 0xff000000) | (color_anim_target & 0xffffff);
            meshes[4]->color = result;
            meshes[3]->color = result;
            set_text_color(result);
        }

        if (f_7c > alpha_time)
        {
            float inv = 1.0f / f_7c;
            float remain = f_7c - alpha_time;
            unsigned int alpha =
                rgl_image_button_round(((float)((alpha_anim_source >> 24) & 0xff) * remain +
                                        (float)((alpha_anim_target >> 24) & 0xff) * alpha_time) *
                                       inv);
            *((unsigned char *)&meshes[4]->color + 3) = (unsigned char)alpha;
            *((unsigned char *)&meshes[3]->color + 3) = (unsigned char)alpha;
            unsigned int result = (color & 0xffffff) | (alpha << 24);
            set_text_color(result);
        }
        else if (f_d1)
        {
            f_d1 = false;
            meshes[4]->color = (meshes[4]->color & 0xffffff) | alpha_anim_target;
            meshes[3]->color = (meshes[3]->color & 0xffffff) | alpha_anim_target;
            unsigned int result = (color & 0xffffff) | alpha_anim_target;
            set_text_color(result);
        }

        if (position_anim_duration > position_time)
        {
            float inv = 1.0f / position_anim_duration;
            float remain = position_anim_duration - position_time;
            rglVec2 p;
            p.x = (position_anim_target.x * position_time + position_anim_source.x * remain) * inv;
            p.y = (position_anim_target.y * position_time + position_anim_source.y * remain) * inv;
            set_position(p);
        }
        else if (position_animating)
        {
            position_animating = false;
            set_position(position_anim_target);
        }
    }

    bool f_318; // 0x318
    int f_31c;  // 0x31c
};

#endif
