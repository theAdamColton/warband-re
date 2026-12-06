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

    // WBRE_EQUIV _ZN16rglManifold_body8box_min_Ev: same count-guarded scan (size = (finish-begin)>>4, skip when 0, do-while over faces); identical count-guarded scan and minss-with-memory-operand loop body; only the const load's SSE register differs (target xmm0, GCC 5.4 xmm1)
    virtual rglVec3 box_min_()
    {
        rglVec3 r;
        r.x = 1000000.0f;
        r.y = 1000000.0f;
        r.z = 1000000.0f;
        r.w = 0;
        size_t n = faces.size();
        const rglVec3 *p = faces.data();
        for (size_t i = 0; i < n; ++i)
        {
            const rglVec3 &v = p[i];
            r.x = (r.x < v.x) ? r.x : v.x;
            r.y = (r.y < v.y) ? r.y : v.y;
            r.z = (r.z < v.z) ? r.z : v.z;
        }
        return r;
    }

    // WBRE_EQUIV _ZN16rglManifold_body8box_max_Ev: same count-guarded scan (size = (finish-begin)>>4, skip when 0, do-while over faces); identical count-guarded scan and maxss-with-memory-operand loop body; only the const load's SSE register differs (target xmm0, GCC 5.4 xmm1)
    virtual rglVec3 box_max_()
    {
        rglVec3 r;
        r.x = -1000000.0f;
        r.y = -1000000.0f;
        r.z = -1000000.0f;
        r.w = 0;
        size_t n = faces.size();
        const rglVec3 *p = faces.data();
        for (size_t i = 0; i < n; ++i)
        {
            const rglVec3 &v = p[i];
            r.x = (r.x > v.x) ? r.x : v.x;
            r.y = (r.y > v.y) ? r.y : v.y;
            r.z = (r.z > v.z) ? r.z : v.z;
        }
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
