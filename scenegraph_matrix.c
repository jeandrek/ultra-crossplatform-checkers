/*
 * Copyright (c) 2026 Jeandre Kruger
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * ``AS IS'' AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
 * PARTICULAR PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE FOUNDATION OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#if defined(USE_GL_ES)
#include <GLES2/gl2.h>
#elif defined(__APPLE__)
#include <OpenGL/gl.h>
#elif defined(USE_FIXED_MATRICES)
#include <GL/gl.h>
#else
#include "gl3.h"
#endif

#include "scenegraph.h"

#ifndef USE_FIXED_MATRICES
GLuint matrix_locations[SG_MODELVIEW + 1];
#endif
matrix4f matrices[SG_MODELVIEW + 1];

void
sg_matrices_init(void)
{
#ifndef USE_FIXED_MATRICES
	matrix_locations[SG_PROJECTION] = glGetUniformLocation(sg_program, "projection");
	matrix_locations[SG_MODELVIEW] = glGetUniformLocation(sg_program, "modelview");
#endif
}

void
sg_set_matrix(int id, matrix4f val)
{
#ifndef USE_FIXED_MATRICES
	matrix4f mvp;
#endif

	matrices[id] = val;
#ifdef USE_FIXED_MATRICES
	glMatrixMode(id == SG_PROJECTION ? GL_PROJECTION : GL_MODELVIEW);
	glLoadMatrixf((float *)&val);
#else
	glUniformMatrix4fv(matrix_locations[id], 1, GL_FALSE, (float *)&val);

	mvp = product_matrix(matrices[SG_PROJECTION],
			     matrices[SG_MODELVIEW]);
	glUniformMatrix4fv(mvp_location, 1, GL_FALSE, (float *)&mvp);
#endif
}

matrix4f
sg_get_matrix(int id)
{
#ifdef USE_FIXED_MATRICES
	matrix4f m;
	glGetFloatv(id == SG_PROJECTION ? GL_PROJECTION_MATRIX : GL_MODELVIEW_MATRIX, (float *)&m);
	return m;
#else
	return matrices[id];
#endif
}
