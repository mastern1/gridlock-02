// OpenGL 4.5 core. On Linux libOpenGL exports every one of its functions, so nothing has to be loaded by hand. The four functions new in 4.6
// (glMultiDraw*IndirectCount, glSpecializeShader, glPolygonOffsetClamp) are missing there: using one fails when linking.
#pragma once

#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
