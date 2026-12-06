// rglManifold_body: a manifold physics body part.

#ifndef WBRE_RGL_MANIFOLD_BODY_H
#define WBRE_RGL_MANIFOLD_BODY_H

#include <vector>

#include "rgl_body_part.h"
#include "rgl_io.h"
#include "rgl_physics_manager.h"
#include "../../include/rgl_skeleton_frames.h"

struct rglBm_face
{
    int f_0;
    int flags;
    int index_count;
    int indices[5];
};

class rglManifold_body : public rglBody_part
{
  public:
    rglManifold_body() {}
    ~rglManifold_body() {}

    static void skip_reading(rglIO_Stream &stream);

    virtual int body_type() const
    {
        return 4;
    }
    virtual char *type_name()
    {
        return "manifold";
    }
    virtual void read(rglIO_Stream &stream)
    {
        int n;
        stream >> n;
        faces.resize(n);
        mid.resize(n);
        for (int i = 0; i < n; i++)
        {
            rglVec3 *v = &mid[i];
            stream >> v->x >> v->y >> v->z;
            faces[i] = mid[i];
        }
        int m;
        stream >> m;
        bm_faces.resize(m);
        for (int i = 0; i < m; i++)
        {
            stream >> bm_faces[i].f_0;
            stream >> bm_faces[i].flags;
            stream >> bm_faces[i].index_count;
            for (int j = 0; j < bm_faces[i].index_count; j++)
                stream >> bm_faces[i].indices[j];
        }
        refresh_min_max();
    }
    virtual void display(rglRender_context *ctx) {}

    virtual void write(rglIO_Stream &stream) const
    {
        int n = (int)faces.size();
        stream << n;
        for (int i = 0; i < n; i++)
        {
            const rglVec3 &v = faces[i];
            stream << v.x << v.y << v.z;
        }
        int m = (int)bm_faces.size();
        stream << m;
        for (int i = 0; i < m; i++)
        {
            stream << bm_faces[i].f_0;
            stream << bm_faces[i].flags;
            stream << bm_faces[i].index_count;
            for (int j = 0; j < bm_faces[i].index_count; j++)
                stream << bm_faces[i].indices[j];
        }
    }

    virtual void operator=(const rglManifold_body &other);

    // WBRE_WIP _ZN16rglManifold_body8box_min_Ev: GCC 5.4 emits minss via temp reg (movss+minss+movaps) instead of minss with memory operand; differs in SSE register allocation for const load (xmm2 vs xmm0) and empty-check pattern (cmp vs sub/sar/test) [demoted seed=0xbe8ca5592afe4383: run #31 (small): stop mismatch: target=ret vs ours=steps]
    virtual rglVec3 box_min_()
    {
        float mx = 1000000.0f;
        float my = 1000000.0f;
        float mz = 1000000.0f;
        const rglVec3 *p = faces.data();
        const rglVec3 *end = p + faces.size();
        while (p != end)
        {
            if (p->x < mx)
                mx = p->x;
            if (p->y < my)
                my = p->y;
            if (p->z < mz)
                mz = p->z;
            ++p;
        }
        rglVec3 r;
        r.x = mx;
        r.y = my;
        r.z = mz;
        r.w = 0;
        return r;
    }

    // WBRE_WIP _ZN16rglManifold_body8box_max_Ev: GCC 5.4 emits maxss via temp reg (movss+maxss+movaps) instead of maxss with memory operand; differs in SSE register allocation for const load (xmm2 vs xmm0) and empty-check pattern (cmp vs sub/sar/test) [demoted seed=0x74297fcb67ba0523: run #19 (small): stop mismatch: target=ret vs ours=steps]
    virtual rglVec3 box_max_()
    {
        float mx = -1000000.0f;
        float my = -1000000.0f;
        float mz = -1000000.0f;
        const rglVec3 *p = faces.data();
        const rglVec3 *end = p + faces.size();
        while (p != end)
        {
            if (p->x > mx)
                mx = p->x;
            if (p->y > my)
                my = p->y;
            if (p->z > mz)
                mz = p->z;
            ++p;
        }
        rglVec3 r;
        r.x = mx;
        r.y = my;
        r.z = mz;
        r.w = 0;
        return r;
    }

    virtual void scale_body(const rglVec3 &s)
    {
        for (size_t i = 0; i < faces.size(); i++)
        {
            mid[i].x *= s.x;
            mid[i].y *= s.y;
            mid[i].z *= s.z;
        }
        refresh_min_max();
    }

    virtual void set_frame(const rglMatrix_frame &frame)
    {
        size_t n = faces.size();
        for (size_t i = 0; i < n; i++)
            faces[i] = frame.transform_to_parent(mid[i]);
        refresh_min_max();
    }

    virtual void set_flags(int const &f, bool const &b)
    {
        int n = (int)bm_faces.size();
        flags = f;
        for (int i = 0; i < n; i++)
            bm_faces[i].flags = f;
        if (!b)
            return;
        if (rgl_physics_manager.f_30 == 0 || (f & 0x1b78112) == 0)
            return;
        void *entity = rgl_physics_manager.find_entity_with_data(this);
        if (!entity)
            return;
        rgl_physics_manager.set_entity_filter_with_body_flags(entity, flags);
    }

    virtual void add_flags(int const &f, bool const &b)
    {
        int n = (int)bm_faces.size();
        flags |= f;
        for (int i = 0; i < n; i++)
            bm_faces[i].flags |= f;
        if (!b)
            return;
        if (rgl_physics_manager.f_30 == 0 || (f & 0x1b78112) == 0)
            return;
        void *entity = rgl_physics_manager.find_entity_with_data(this);
        if (!entity)
            return;
        rgl_physics_manager.set_entity_filter_with_body_flags(entity, flags);
    }

    virtual void clear_flags(int const &f, bool const &b)
    {
        int n = (int)bm_faces.size();
        flags &= ~f;
        for (int i = 0; i < n; i++)
            bm_faces[i].flags &= ~f;
        if (!b)
            return;
        if (rgl_physics_manager.f_30 == 0 || (f & 0x1b78112) == 0)
            return;
        void *entity = rgl_physics_manager.find_entity_with_data(this);
        if (!entity)
            return;
        rgl_physics_manager.set_entity_filter_with_body_flags(entity, flags);
    }

    std::vector<rglVec3> faces;
    std::vector<rglVec3> mid;
    std::vector<rglBm_face> bm_faces;
};

#endif
