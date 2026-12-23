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

/*
 * Shadow mapping
 * Only one shadow map is allowed in a scene.
 */

#include <math.h>

#if defined(USE_GL_ES)
#include <GLES3/gl3.h>
#define glFrustum glFrustumf
#elif defined(__APPLE__)
#include <OpenGL/gl.h>
#else
#include "gl3.h"
#endif

#include "checkers.h"
#include "scenegraph.h"
#include "matrix.h"

#ifndef GL_COMPARE_REF_TO_TEXTURE
#define GL_COMPARE_REF_TO_TEXTURE GL_COMPARE_R_TO_TEXTURE
#endif

#ifndef GL_FRAMEBUFFER
#define GL_FRAMEBUFFER GL_FRAMEBUFFER_EXT
#define GL_DEPTH_ATTACHMENT GL_DEPTH_ATTACHMENT_EXT
#define glGenFramebuffers glGenFramebuffersEXT
#define glBindFramebuffer glBindFramebufferEXT
#define glFramebufferTexture2D glFramebufferTexture2DEXT
#endif

#define SHADOW_MAP_SIZE		1024

static GLuint shadow_map_program;

static GLuint shadow_fbo;
static GLuint shadow_map_tex;

static GLuint shadows_enabled_location;
static GLuint shadow_map_location;
static GLuint inverse_view_location;
static GLuint shadow_view_location;
static GLuint shadow_proj_location;

static GLuint shadow_map_program_mvp_location;

static const short dummy_pixels[SHADOW_MAP_SIZE*SHADOW_MAP_SIZE] = {0};

static inline int
sg_shadow_mapping_available(void)
{
#ifdef USE_GL_ES
	return gl_es_major_ver >= 3;
#else
	return sg_fbos_available();
#endif
}

void
sg_shadow_mapping_init(void)
{
	const char *vert_shader_name;

	if (!sg_shadow_mapping_available()) return;

	glGenFramebuffers(1, &shadow_fbo);
	glGenTextures(1, &shadow_map_tex);

	glActiveTexture(GL_TEXTURE1);
	glGenTextures(1, &shadow_map_tex);
	glBindTexture(GL_TEXTURE_2D, shadow_map_tex);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D,
			GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT16,
		     SHADOW_MAP_SIZE, SHADOW_MAP_SIZE, 0,
		     GL_DEPTH_COMPONENT, GL_UNSIGNED_SHORT, dummy_pixels);
	glActiveTexture(GL_TEXTURE0);

	shadows_enabled_location = glGetUniformLocation(sg_program, "shadows_enabled");
	shadow_map_location = glGetUniformLocation(sg_program, "shadow_map");
	inverse_view_location = glGetUniformLocation(sg_program, "inverse_view");
	shadow_view_location = glGetUniformLocation(sg_program, "shadow_view");
	shadow_proj_location = glGetUniformLocation(sg_program, "shadow_proj");

	glUniform1i(shadows_enabled_location, 1);
	glUniform1i(shadow_map_location, 1);

#ifdef USE_GL_ES
	vert_shader_name = SHADERS_DIR "vert-shadow-map-es3";
#else
	vert_shader_name = SHADERS_DIR "vert-shadow-map";
#endif
	shadow_map_program =
		sg_shaders_compile_program(vert_shader_name,
					   SHADERS_DIR "frag-shadow-map");
	shadow_map_program_mvp_location = glGetUniformLocation(shadow_map_program, "mvp");
}

void
sg_shadow_mapping_render_map(struct scenegraph *scenegraph)
{
	matrix4f view, proj;

	if (!sg_shadow_mapping_available()) return;

	glBindFramebuffer(GL_FRAMEBUFFER, shadow_fbo);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D,
			       shadow_map_tex, 0);

	glUseProgram(shadow_map_program);

	proj = perspective_matrix(100 * M_PI/180, 1, 1, 4);
#if USE_FIXED_MATRICES
	glMatrixMode(GL_PROJECTION);
	glLoadMatrixf((float *)&proj);
#endif

	view = product_matrix(rotation_matrix(M_PI/2, 1, 0, 0),
			      translation_matrix(-scenegraph->light0_x,
						 -scenegraph->light0_y,
						 -scenegraph->light0_z));
#ifdef USE_FIXED_MATRICES
	glMatrixMode(GL_MODELVIEW);
	glLoadMatrixf((float *)&view);
#endif

	glEnable(GL_POLYGON_OFFSET_FILL);
	glPolygonOffset(1, 8);

	glViewport(0, 0, SHADOW_MAP_SIZE, SHADOW_MAP_SIZE);
	glClear(GL_DEPTH_BUFFER_BIT);
#ifdef USE_FIXED_MATRICES
	sg_render_for_shadow(scenegraph);
#else
	sg_render_for_shadow(scenegraph, shadow_map_program_mvp_location,
			     proj, view);
#endif
	glViewport(0, 0, scenegraph->width, scenegraph->height);

	glDisable(GL_POLYGON_OFFSET_FILL);

	glUseProgram(sg_program);

	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	glUniformMatrix4fv(shadow_view_location, 1, GL_FALSE, (float *)&view);
	glUniformMatrix4fv(shadow_proj_location, 1, GL_FALSE, (float *)&proj);
}

void
sg_shadow_mapping_begin_render(void)
{
	matrix4f inverse_view;

	if (!sg_shadow_mapping_available()) return;

	/* glGetFloatv(GL_MODELVIEW_MATRIX, view); */
	inverse_view = inverse_matrix(sg_get_matrix(SG_MODELVIEW));
	glUniformMatrix4fv(inverse_view_location, 1, GL_FALSE, (float *)&inverse_view);
}

void
sg_shadow_mapping_set_shadows_enabled(int enabled)
{
	if (!sg_shadow_mapping_available()) return;
	if (!sg_using_scenegraph_program()) return;
	glUniform1i(shadows_enabled_location, enabled);
}
