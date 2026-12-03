// rglSkeleton out-of-line methods.

#include "rgl_entity.h"

#include "../../include/agent.h"

void rglSkeleton::deform_mesh(rglMesh *mesh, bool flag)
{
    deform_mesh_Imp(this, mesh);
    if (flag || (int)mesh->material->shader->f_ac < 0)
    {
        if (mesh->f_2c4 != 0)
        {
            mesh->f_2c4 = 0;
            mesh->sorting_key_valid = false;
        }
    }
    else if (mesh->f_2c4 != 1)
    {
        mesh->f_2c4 = 1;
        mesh->sorting_key_valid = false;
    }
}
