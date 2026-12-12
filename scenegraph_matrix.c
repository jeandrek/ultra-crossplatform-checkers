#ifdef USE_GL_ES
#include <GLES2/gl2.h>
#else
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#endif

#include "scenegraph.h"

GLuint matrix_locations[SG_MODELVIEW + 1];
matrix4f matrices[SG_MODELVIEW + 1];

void
sg_matrices_init(void)
{
	matrix_locations[SG_PROJECTION] = glGetUniformLocation(sg_program, "projection");
	matrix_locations[SG_MODELVIEW] = glGetUniformLocation(sg_program, "modelview");
}

void
sg_set_matrix(int id, matrix4f val)
{
	matrices[id] = val;
#ifdef USE_FIXED_MATRICES
	glMatrixMode(id == SG_PROJECTION ? GL_PROJECTION : GL_MODELVIEW);
	glLoadMatrixf((float *)&val);
#else
	glUniformMatrix4fv(matrix_locations[id], 1, GL_FALSE, (float *)&val);
#endif
}

matrix4f
sg_get_matrix(int id)
{
	matrix4f m;
#ifdef USE_FIXED_MATRICES
	glGetFloatv(id == SG_PROJECTION ? GL_PROJECTION_MATRIX : GL_MODELVIEW_MATRIX, (float *)&m);
	return m;
#else
	return matrices[id];
#endif
}
