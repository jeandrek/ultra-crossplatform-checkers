#ifdef USE_GL_ES
#include <GLES2/gl2.h>
#else
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#endif

#include "scenegraph.h"

GLuint matrix_locations[SG_MODELVIEW + 1];

void
sg_matrices_init(void)
{
	matrix_locations[SG_PROJECTION] = glGetUniformLocation(sg_program, "projection");
	matrix_locations[SG_MODELVIEW] = glGetUniformLocation(sg_program, "modelview");
}

void
sg_set_matrix(int which, matrix4f val)
{
#ifdef USE_FIXED_MATRICES
	glMatrixMode(which == SG_PROJECTION ? GL_PROJECTION : GL_MODELVIEW);
	glLoadMatrixf(&val);
#else
	glUniformMatrix4fv(matrix_locations[which], 1, GL_FALSE, (float *)&val);
#endif
}
