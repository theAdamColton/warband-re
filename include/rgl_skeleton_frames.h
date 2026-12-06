// Inline bodies of the vector/frame/skeleton helpers. Most translation units
// (e.g. agent.cpp) only see the declarations and call the emitted weak copies;
// code that inlines them in the original (Agent::get_ai_eye) includes this.

#pragma once

#include "agent.h"
#include "rgl_math.h"
#include "../src/rgl/rgl_bounding_box.h"

#include <math.h>

#include <algorithm>

extern template class std::vector<rglMeta_mesh *>;

inline float rglVec3::normalize()
{
    float len = sqrtf(x * x + y * y + z * z);
    if (len > 1e-10f)
    {
        float inv = 1.0f / len;
        x *= inv;
        y *= inv;
        z *= inv;
    }
    else
    {
        x = 0.0f;
        y = 1.0f;
        z = 0.0f;
    }
    return len;
}

// WBRE_EQUIV _ZN11rglTrueVec39normalizeEv: identical math (same sqrtss/ucomiss NaN path, 1e-10 test); the scaling block differs only in register allocation -- GCC keeps 1/len in xmm1 with memory-operand mulss, while the target spills 1/len and reloads it per component with an extra xmm2 copy
inline void rglTrueVec3::normalize()
{
    float len2 = x * x + y * y + z * z;
    float len = std::isnan(len2) ? sqrtf(len2) : sqrtf(len2);
    if (len > 1e-10f)
    {
        float inv = 1.0f / len;
        x *= inv;
        y *= inv;
        z *= inv;
    }
    else
    {
        x = 0.0f;
        y = 1.0f;
        z = 0.0f;
    }
}

inline rglVec3 rglMat3::transform_to_parent(const rglVec3 &p) const
{
    rglVec3 r;
    r.z = rot_s.z * p.x + rot_f.z * p.y + rot_u.z * p.z;
    r.y = rot_s.y * p.x + rot_f.y * p.y + rot_u.y * p.z;
    r.x = rot_s.x * p.x + rot_f.x * p.y + rot_u.x * p.z;
    return r;
}

inline rglMat3 rglMat3::transform_to_parent(const rglMat3 &c) const
{
    rglVec3 u = transform_to_parent(c.rot_u);
    rglVec3 f = transform_to_parent(c.rot_f);
    rglVec3 s = transform_to_parent(c.rot_s);
    rglMat3 r;
    r.rot_s = s;
    r.rot_f = f;
    r.rot_u = u;
    return r;
}

inline rglMat3 rglMat3::transform_to_local(const rglMat3 &c) const
{
    rglMat3 r;
    r.rot_s.x = rot_s.x * c.rot_s.x + rot_s.y * c.rot_s.y + rot_s.z * c.rot_s.z;
    r.rot_s.y = rot_f.x * c.rot_s.x + rot_f.y * c.rot_s.y + rot_f.z * c.rot_s.z;
    r.rot_s.z = rot_u.x * c.rot_s.x + rot_u.y * c.rot_s.y + rot_u.z * c.rot_s.z;
    r.rot_f.x = rot_s.x * c.rot_f.x + rot_s.y * c.rot_f.y + rot_s.z * c.rot_f.z;
    r.rot_f.y = rot_f.x * c.rot_f.x + rot_f.y * c.rot_f.y + rot_f.z * c.rot_f.z;
    r.rot_f.z = rot_u.x * c.rot_f.x + rot_u.y * c.rot_f.y + rot_u.z * c.rot_f.z;
    r.rot_u.x = rot_s.x * c.rot_u.x + rot_s.y * c.rot_u.y + rot_s.z * c.rot_u.z;
    r.rot_u.y = rot_f.x * c.rot_u.x + rot_f.y * c.rot_u.y + rot_f.z * c.rot_u.z;
    r.rot_u.z = rot_u.x * c.rot_u.x + rot_u.y * c.rot_u.y + rot_u.z * c.rot_u.z;
    return r;
}

inline rglVec3 rglMatrix_frame::transform_to_parent(const rglVec3 &p) const
{
    rglVec3 r;
    r.z = rot_s.z * p.x + rot_f.z * p.y + rot_u.z * p.z + o.z;
    r.y = rot_s.y * p.x + rot_f.y * p.y + rot_u.y * p.z + o.y;
    r.x = rot_s.x * p.x + rot_f.x * p.y + rot_u.x * p.z + o.x;
    return r;
}

// Expands this box to contain the given box after it is transformed by
// frame. Does nothing for an empty box.
inline void rglBounding_box::relax_with_transformed_bounding_box(const rglBounding_box &box,
                                                                 const rglMatrix_frame &frame)
{
    if (box.min.x > box.max.x)
        return;

    rglVec3 corner[8];
    corner[0].x = box.min.x;
    corner[0].y = box.min.y;
    corner[0].z = box.min.z;
    corner[1].x = box.max.x;
    corner[1].y = box.min.y;
    corner[1].z = box.min.z;
    corner[2].x = box.min.x;
    corner[2].y = box.max.y;
    corner[2].z = box.min.z;
    corner[3].x = box.max.x;
    corner[3].y = box.max.y;
    corner[3].z = box.min.z;
    corner[4].x = box.min.x;
    corner[4].y = box.min.y;
    corner[4].z = box.max.z;
    corner[5].x = box.max.x;
    corner[5].y = box.min.y;
    corner[5].z = box.max.z;
    corner[6].x = box.min.x;
    corner[6].y = box.max.y;
    corner[6].z = box.max.z;
    corner[7].x = box.max.x;
    corner[7].y = box.max.y;
    corner[7].z = box.max.z;

    for (int i = 0; i < 8; ++i)
    {
        rglVec3 p = frame.transform_to_parent(corner[i]);

        if (p.x < min.x)
            min.x = p.x;
        if (p.y < min.y)
            min.y = p.y;
        if (p.z < min.z)
            min.z = p.z;
        if (p.x > max.x)
            max.x = p.x;
        if (p.y > max.y)
            max.y = p.y;
        if (p.z > max.z)
            max.z = p.z;
    }
}

inline rglVec3 rglMatrix_frame::transform_to_local(const rglVec3 &p) const
{
    rglVec3 d = p - o;
    rglVec3 r;
    r.z = rot_u.x * d.x + rot_u.y * d.y + rot_u.z * d.z;
    r.y = rot_f.x * d.x + rot_f.y * d.y + rot_f.z * d.z;
    r.x = rot_s.x * d.x + rot_s.y * d.y + rot_s.z * d.z;
    return r;
}

inline rglMatrix_frame rglMatrix_frame::transform_to_parent(const rglMatrix_frame &c) const
{
    rglMatrix_frame r;
    r.o = transform_to_parent(c.o);
    (rglMat3 &)r = rglMat3::transform_to_parent(c);
    return r;
}

// WBRE_EQUIV _ZNK15rglMatrix_framemlERKS_: same 4x4 row product, same local-read order and element
// term order; GCC allocates the 32 spilled inputs to different stack slots/registers (1264 vs 1262 bytes)
inline rglMatrix_frame rglMatrix_frame::operator*(const rglMatrix_frame &c) const
{
    const float *a = &rot_s.x;
    const float *b = &c.rot_s.x;
    rglMatrix_frame r;
    float *out = &r.rot_s.x;
    float f1 = a[12];
    float f2 = a[13];
    float f3 = a[14];
    float f4 = a[15];
    float f5 = b[15];
    float f6 = b[3];
    float f7 = b[7];
    float f8 = b[11];
    float f9 = b[5];
    float f10 = b[9];
    float f11 = b[13];
    float f12 = b[2];
    float f13 = b[6];
    float f14 = b[10];
    float f15 = b[14];
    float f16 = b[1];
    float f17 = b[0];
    float f18 = a[0];
    float f19 = a[1];
    float f20 = b[4];
    float f21 = b[8];
    float f22 = a[2];
    float f23 = b[12];
    float f24 = a[3];
    float f25 = a[8];
    float f26 = a[9];
    float f27 = a[10];
    float f28 = a[11];
    float f29 = a[4];
    float f30 = a[5];
    float f31 = a[6];
    float f32 = a[7];
    out[0] = f23 * f24 + f18 * f17 + f19 * f20 + f21 * f22;
    out[1] = f11 * f24 + f16 * f18 + f9 * f19 + f10 * f22;
    out[2] = f15 * f24 + f12 * f18 + f13 * f19 + f14 * f22;
    out[3] = f18 * f6 + f19 * f7 + f22 * f8 + f24 * f5;
    out[4] = f23 * f32 + f29 * f17 + f30 * f20 + f21 * f31;
    out[5] = f11 * f32 + f16 * f29 + f9 * f30 + f10 * f31;
    out[6] = f15 * f32 + f12 * f29 + f13 * f30 + f14 * f31;
    out[7] = f29 * f6 + f30 * f7 + f31 * f8 + f32 * f5;
    out[8] = f23 * f28 + f25 * f17 + f26 * f20 + f21 * f27;
    out[9] = f11 * f28 + f16 * f25 + f9 * f26 + f10 * f27;
    out[10] = f15 * f28 + f12 * f25 + f13 * f26 + f14 * f27;
    out[11] = f25 * f6 + f26 * f7 + f27 * f8 + f28 * f5;
    out[12] = f17 * f1 + f20 * f2 + f21 * f3 + f23 * f4;
    out[13] = f16 * f1 + f9 * f2 + f10 * f3 + f11 * f4;
    out[14] = f13 * f2 + f12 * f1 + f14 * f3 + f15 * f4;
    out[15] = f7 * f2 + f6 * f1 + f8 * f3 + f5 * f4;
    return r;
}

// WBRE_EQUIV _ZNK15rglMatrix_frame18transform_to_localERKS_: identical origin/axis dot products and stores, but GCC schedules the origin and the three result rows in a different order and allocates registers differently (685 vs 700 bytes)
inline rglMatrix_frame rglMatrix_frame::transform_to_local(const rglMatrix_frame &c) const
{
    rglMatrix_frame r;
    r.o = transform_to_local(c.o);
    (rglMat3 &)r = rglMat3::transform_to_local(c);
    return r;
}

// WBRE_EQUIV _ZN11rglSkeleton12setup_framesEv: register allocation of the final 64-byte frame copy differs (target keeps three callee-saved registers), so the uninitialised w lanes come from different places; 1174 vs 1209 bytes
inline void rglSkeleton::setup_frames()
{
    if (!frames_valid)
    {
        if (field_a4 == 0)
            setup_frames_dynamic();
        else
        {
            for (int i = 0; i < num_bones; i++)
            {
                rglBone &b = bones[i];
                if (b.parent == -1)
                    b.frame = b.local;
                else
                    b.frame = bones[b.parent].frame.transform_to_parent(b.local);
            }
            field_90 = 0;
            frames_valid = true;
        }
    }
}

// Returns the particle system with `tag` on bone `bone`, or null if none.
// WBRE_EQUIV _ZN11rglSkeleton26get_particle_system_by_tagERKiS1_: the speculative inlined rglBone loop schedules its second-loop counter/flags differently (extra cmov/loop rotation) than the target; same lookup order and result
inline rglParticle_system *rglSkeleton::get_particle_system_by_tag(int const &bone, int const &tag)
{
    int index;
    bool flag;
    bones[bone].get_particle_system_by_tag(&index, &flag, tag);
    if (index < 0)
        return 0;
    if (flag)
        return bones[bone].meta_meshes[0]->lods[0].meshes[0]->v_238[index];
    return bones[bone].meshes_1f0[0]->v_238[index];
}

// Moves `mesh` from wherever it is attached to bone `bone`, giving it `frame`.
// WBRE_EQUIV _ZN11rglSkeleton23reloc_meta_mesh_to_boneERKiP12rglMeta_meshRK15rglMatrix_frame: same calls/removal/copy, but the mesh argument is spilled instead of kept in rbx and the frame reference lands in r15 instead of r14 (register allocation only)
inline void rglSkeleton::reloc_meta_mesh_to_bone(int const &bone, rglMeta_mesh *mesh,
                                                 rglMatrix_frame const &frame)
{
    rglMeta_mesh *const local = mesh;
    if (local)
    {
        std::vector<rglMeta_mesh *>::iterator new_end =
            std::remove(meta_meshes.begin(), meta_meshes.end(), local);
        if (new_end != meta_meshes.end())
            meta_meshes.erase(new_end, meta_meshes.end());
        else
        {
            for (int i = 0; i < num_bones; i++)
            {
                std::vector<rglMeta_mesh *> &v = bones[i].meta_meshes;
                std::vector<rglMeta_mesh *>::iterator bone_end = std::remove(v.begin(), v.end(), local);
                if (bone_end != v.end())
                {
                    v.erase(bone_end, v.end());
                    break;
                }
            }
        }
    }
    local->frame = frame;
    bones[bone].meta_meshes.push_back(local);
}

// Removes `mesh` from the skeleton's (or one of its bones') meta_mesh lists without deleting it.
// WBRE_EQUIV _ZN11rglSkeleton31remove_meta_mesh_without_deleteEP12rglMeta_mesh: identical calls/removal logic, but GCC rotates the bone loop differently (pre-tested do-while with separate 32-bit counter ebp + 64-bit offset r12 vs our walked rbx pointer) and assigns this to rbx instead of rbp (register allocation only)
inline void rglSkeleton::remove_meta_mesh_without_delete(rglMeta_mesh *mesh)
{
    if (mesh)
    {
        std::vector<rglMeta_mesh *>::iterator new_end =
            std::remove(meta_meshes.begin(), meta_meshes.end(), mesh);
        if (new_end != meta_meshes.end())
            meta_meshes.erase(new_end, meta_meshes.end());
        else
        {
            rglBone *b = bones;
            for (int i = 0; i < num_bones; i++, b++)
            {
                std::vector<rglMeta_mesh *>::iterator bone_end =
                    std::remove(b->meta_meshes.begin(), b->meta_meshes.end(), mesh);
                if (bone_end != b->meta_meshes.end())
                {
                    b->meta_meshes.erase(bone_end, b->meta_meshes.end());
                    break;
                }
            }
        }
    }
}

// Removes `mesh` from the skeleton's (or one of its bones') meta_mesh lists and deletes it.
// WBRE_EQUIV _ZN11rglSkeleton16remove_meta_meshEP12rglMeta_mesh: fails fuzz --runs 1500 --seed 0x9e3779b97f4a7c15 (run #7): call #2 differs: target=_ZN9rglStringD1Ev((806355216,)) vs ours=; was EQUIV: same removal + delete sequence, but GCC rotates the bone loop differently (pre-tested do-while with separate 32-bit counter + 64-bit offset registers vs our walked pointer) and assigns this to rbx instead of rbp (register allocation only)
inline void rglSkeleton::remove_meta_mesh(rglMeta_mesh *mesh)
{
    rglMeta_mesh *const local = mesh;
    if (local)
    {
        std::vector<rglMeta_mesh *>::iterator new_end =
            std::remove(meta_meshes.begin(), meta_meshes.end(), local);
        if (new_end != meta_meshes.end())
            meta_meshes.erase(new_end, meta_meshes.end());
        else
        {
            for (int i = 0; i < num_bones; i++)
            {
                std::vector<rglMeta_mesh *> &v = bones[i].meta_meshes;
                std::vector<rglMeta_mesh *>::iterator bone_end = std::remove(v.begin(), v.end(), local);
                if (bone_end != v.end())
                {
                    v.erase(bone_end, v.end());
                    break;
                }
            }
        }
        delete local;
    }
}

// One animation channel of a skeleton (0xe0 bytes): an EnvRec-like record with
// a per-bone array of reference rotations.
struct rglSkeleton_anim_channel
{
    float weight; // 0x00
    char pad_04[4];
    unsigned long long active_mask; // 0x08
    char pad_10[8];
    float field_18; // 0x18 interpolation time
    char field_1c;  // 0x1c
    char field_1d;  // 0x1d
    char pad_1e[2];
    int field_20;   // 0x20
    int field_24;   // 0x24
    int field_28;   // 0x28
    float field_2c; // 0x2c
    float field_30; // 0x30
    int field_34;   // 0x34
    float field_38; // 0x38
    char pad_3c[8];
    int field_44; // 0x44
    int field_48; // 0x48
    char pad_4c[4];
    unsigned long long field_50; // 0x50
    char pad_58[0x10];
    rglVec3 *ref; // 0x68 per-bone reference rotations
    char pad_70[0x30];
    unsigned long long field_a0; // 0xa0
    int type;                    // 0xa8
    float period;                // 0xac
    int field_b0;                // 0xb0
    int field_b4;                // 0xb4
    int field_b8;                // 0xb8
    char field_bc;               // 0xbc
    char pad_bd[7];
    int field_c4;   // 0xc4
    float field_c8; // 0xc8
    float field_cc; // 0xcc
    int field_d0;   // 0xd0
    int field_d4;   // 0xd4
    int field_d8;   // 0xd8
    int field_dc;   // 0xdc

    rglSkeleton_anim_channel()
    {
        field_dc = 0;
        active_mask = ~0ull;
        weight = 0.0f;
        ref = 0;
        field_28 = 0;
        field_34 = -1;
        field_38 = 1.0f;
        field_b0 = 10;
        type = 13;
        field_b4 = 20;
        field_c4 = 0;
        field_c8 = 1.0f;
        period = 1.0f;
        field_2c = 4.3f;
        field_30 = 4.3f;
        field_a0 = 0;
        field_44 = 0;
        field_48 = 0;
        field_20 = 0;
        field_24 = 0;
        field_b8 = 0;
        field_bc = 0;
        field_d4 = 0;
        field_d0 = 0;
        field_d8 = 0;
        field_50 = 0;
        field_cc = 1.0f;
        field_1c = 0;
        field_1d = 0;
    }

    ~rglSkeleton_anim_channel()
    {
        delete[] ref;
    }
};

// One bone's keyframe channel inside an animation mesh: the frame numbers and
// the 16-byte (w, x, y, z) quaternions.
struct rglSkeleton_anim_keys
{
    rglQuat *rotations; // 0x00
    int *frames;        // 0x08
    int count;          // 0x10
    char pad_14[0x24];
};

struct rglSkeleton_anim_mesh
{
    char pad_b0[0xb0];
    rglSkeleton_anim_keys *bones; // 0xb0 indexed by bone
};

struct rglSkeleton_anim_range
{
    char pad_10[0x10];
    int start; // 0x10
    int end;   // 0x14
};

inline void rglSkeleton::attach_anim_channels(int const &channels)
{
    if (anim_channels != 0)
    {
        delete[] anim_channels;
        if (anim_channel_indices != 0)
            delete[] anim_channel_indices;
    }
    int count = channels;
    num_anim_channels = count;
    anim_channels = new rglSkeleton_anim_channel[count];
    anim_channel_indices = new int[num_anim_channels];
    for (int i = 0; i < num_anim_channels; i++)
    {
        rglSkeleton_anim_channel &channel = anim_channels[i];
        if (num_bones != 0)
            channel.ref = new rglVec3[num_bones];
        else
            channel.ref = 0;
    }
}

// Global (skeleton-space) orientation of a bone in an animation channel,
// interpolated between its two surrounding keyframes and composed with the
// parent bone's orientation.
// WBRE_WIP _ZN11rglSkeleton15get_global_quatERKiS1_: keyframe selection, quaternion blend and parent composition reconstructed from the disassembly; GCC recursively inlines one level of the self call and Unicorn fuzz diverges only on cyclic/aliased parent chains
inline rglQuat rglSkeleton::get_global_quat(int const &anim_channel, int const &bone_index)
{
    int channel_index = anim_channel;
    rglBone *bone = bones + bone_index;
    rglSkeleton_anim_channel *channel = anim_channels + channel_index;
    rglSkeleton_anim_mesh *mesh = (rglSkeleton_anim_mesh *)channel->field_50;

    float qw;
    float qx;
    float qy;
    float qz;

    if (mesh == 0)
    {
        qw = 0.0f;
        qx = 0.0f;
        qy = 1.0f;
        qz = 0.0f;
    }
    else
    {
        rglSkeleton_anim_range *range = (rglSkeleton_anim_range *)channel->field_a0;
        rglSkeleton_anim_keys *keys = mesh->bones + bone_index;
        int *frames = keys->frames;
        int count = keys->count;
        int const cached_index = *(int *)((char *)bone + 0x14c + channel_index * 8);

        float time = (float)range->start + 0.0f + channel->field_18 * (float)(range->end - range->start);

        float clamped = (float)frames[0];
        if (clamped <= time)
        {
            float last = (float)frames[count - 1];
            clamped = (last <= time) ? last : time;
        }

        int key = 0;
        int next = 0;
        int key_frame = 0;
        int next_frame = 0;
        float key_time = 0.0f;
        bool search = true;

        if (cached_index >= 0)
        {
            if (cached_index < count - 1)
            {
                int a = frames[cached_index];
                if ((float)a <= clamped)
                {
                    int b = frames[cached_index + 1];
                    key = cached_index;
                    next = cached_index + 1;
                    key_frame = a;
                    next_frame = b;
                    key_time = (float)a;
                    search = false;
                    if ((float)b <= clamped)
                    {
                        if (cached_index >= count - 2 || (float)frames[cached_index + 2] <= clamped)
                            search = true;
                        else
                        {
                            key = cached_index + 1;
                            next = key + 1;
                            key_frame = b;
                            next_frame = frames[cached_index + 2];
                            key_time = (float)b;
                        }
                    }
                }
                else if (cached_index >= 1 && !(clamped < (float)frames[cached_index - 1]))
                {
                    key = cached_index - 1;
                    next = key + 1;
                    key_frame = frames[key];
                    next_frame = a;
                    key_time = (float)key_frame;
                    search = false;
                }
            }
        }

        if (search)
        {
            int lo = 0;
            int high = count - 1;
            int limit = count - 2;
            while (lo < limit)
            {
                int mid = (high + lo) >> 1;
                if ((float)frames[mid] <= clamped)
                    lo = mid;
                else
                {
                    limit = mid - 1;
                    high = mid;
                }
            }
            key = lo;
            next = key + 1;
            key_frame = frames[key];
            next_frame = frames[key + 1];
            key_time = (float)key_frame;
        }

        float blend = (clamped - key_time) / (float)(next_frame - key_frame);

        if (cached_index != key ||
            mesh != *(rglSkeleton_anim_mesh **)((char *)bone + 0x160 + channel_index * 8))
        {
            *(int *)((char *)bone + 0x14c + channel_index * 8) = key;

            int const updated_bone = bone_index;
            int const updated_channel = anim_channel;
            bone = bones + updated_bone;
            channel_index = updated_channel;
            *(rglSkeleton_anim_mesh **)((char *)bone + 0x160 + channel_index * 8) = mesh;

            rglQuat *rotations = (mesh->bones + updated_bone)->rotations;
            char *dst = (char *)bone + channel_index * 0x20;
            unsigned long long lo = ((unsigned long long *)rotations)[key * 2];
            unsigned long long hi = ((unsigned long long *)rotations)[key * 2 + 1];
            *(unsigned long long *)(dst + 0x178) = hi;
            *(unsigned long long *)(dst + 0x170) = lo;
            lo = ((unsigned long long *)rotations)[next * 2];
            hi = ((unsigned long long *)rotations)[next * 2 + 1];
            *(unsigned long long *)(dst + 0x1b8) = hi;
            *(unsigned long long *)(dst + 0x1b0) = lo;
        }

        rglQuat *q0 = (rglQuat *)((char *)bone + 0x170 + channel_index * 0x20);
        rglQuat *q1 = (rglQuat *)((char *)bone + 0x1b0 + channel_index * 0x20);

        float dot = q0->y * q1->y + q0->x * q1->x + q0->z * q1->z + q0->w * q1->w;
        float sign = dot < 0.0f ? -1.0f : 1.0f;

        float base = 1.0f - blend;
        blend *= sign;
        qz = q0->z * base + q1->z * blend;
        qx = q0->x * base + q1->x * blend;
        qy = q0->y * base + q1->y * blend;
        qw = q0->w * base + blend * q1->w;
    }

    if (bone->parent != -1)
    {
        rglQuat parent = get_global_quat(anim_channel, bone->parent);

        float const pw = parent.w;
        float const px = parent.x;
        float const py = parent.y;
        float const pz = parent.z;

        float const t30 = py * qz;
        float const t31 = pz * qx;
        float const t26 = px * qw;
        float const t27 = px * qz;
        float const t28 = py * qw;
        float const t29 = pz * qw;

        float const nw = pw * qw - (qz * pz + px * qx + qy * py);
        float const nz = (px * qy - py * qx) + pw * qz + t29;
        float const nx = (t30 - pz * qy) + pw * qx + t26;
        float const ny = (t31 - t27) + pw * qy + t28;

        qw = nw;
        qx = nx;
        qy = ny;
        qz = nz;
    }

    rglQuat result;
    result.w = qw;
    result.x = qx;
    result.y = qy;
    result.z = qz;
    return result;
}
