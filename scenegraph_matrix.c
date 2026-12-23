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
#else
#include "gl3.h"
#endif

#include "scenegraph.h"

matrix4f matrices[SG_MODEL + 1];

#ifndef USE_FIXED_MATRICES
GLuint mvp_location, modelview_location, normal_mat_location;
#endif
GLuint model_location;

void
sg_matrices_init(void)
{
#ifdef USE_SHADERS
#ifndef USE_FIXED_MATRICES
	mvp_location = glGetUniformLocation(sg_program, "mvp");
	modelview_location = glGetUniformLocation(sg_program, "modelview");
	normal_mat_location = glGetUniformLocation(sg_program, "normal_mat");
#endif
	model_location = glGetUniformLocation(sg_program, "model");
#endif
}

void
sg_set_matrix(int id, matrix4f val)
{
	matrix4f modelview;
#ifndef USE_FIXED_MATRICES
	matrix4f mvp;
#endif

	matrices[id] = val;
#ifdef USE_FIXED_MATRICES
	if (id == SG_PROJECTION) {
		glMatrixMode(GL_PROJECTION);
		glLoadMatrixf((float *)&val);
	} else if (id == SG_VIEW || id == SG_MODEL) {
		modelview = product_matrix(matrices[SG_VIEW],
					   matrices[SG_MODEL]);
		glMatrixMode(GL_MODELVIEW);
		glLoadMatrixf((float *)&modelview);
	}
#else
	modelview = product_matrix(matrices[SG_VIEW],
				   matrices[SG_MODEL]);
	if (id != SG_PROJECTION && sg_using_scenegraph_program()) {
		matrix4f mv_invtrans =
			inverse_upper_3x3_part_matrix(transpose_matrix(modelview));
		float normal_mat[9] = {
			mv_invtrans.col0.x, mv_invtrans.col0.y, mv_invtrans.col0.z,
			mv_invtrans.col1.x, mv_invtrans.col1.y, mv_invtrans.col1.z,
			mv_invtrans.col2.x, mv_invtrans.col2.y, mv_invtrans.col2.z,
		};
		glUniformMatrix4fv(modelview_location, 1, GL_FALSE,
				   (float *)&modelview);
		glUniformMatrix3fv(normal_mat_location, 1, GL_FALSE,
				   normal_mat);
	}

	mvp = product_matrix(matrices[SG_PROJECTION],
			     modelview);

	int program;		/* XXX */
	glGetIntegerv(GL_CURRENT_PROGRAM, &program);
	glUniformMatrix4fv(glGetUniformLocation(program, "mvp"),
			   1, GL_FALSE, (float *)&mvp);
#endif

#ifdef USE_SHADERS
	if (id == SG_MODEL && sg_using_scenegraph_program()) {
		glUniformMatrix4fv(model_location, 1, GL_FALSE,
				   (float *)&matrices[SG_MODEL]);
	}
#endif
}

matrix4f
sg_get_matrix(int id)
{
	return matrices[id];
}
