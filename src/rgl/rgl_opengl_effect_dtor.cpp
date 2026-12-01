// rglOpenGL_effect destructor. Defined in its own translation unit so it calls
// Release() out of line (Release is defined in rgl_opengl_effect.cpp). The map
// members are destroyed implicitly (reverse declaration order) — their
// destructors call the out-of-line _Rb_tree::_M_erase, which does not reset the
// map fields, matching the target (an explicit clear() would inline resets).

#include "rgl_opengl_effect.h"

rglOpenGL_effect::~rglOpenGL_effect()
{
    Release();
}
