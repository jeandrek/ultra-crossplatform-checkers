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
 * For ES 2+ (ES 1 is stale but lives in scenegraph-gl.c) -- if OpenGL
 * core is needed, this can easily become the core version as well.
 */

#include <math.h>
#include <stdint.h>

#include <GLES2/gl2.h>

#include "checkers.h"
#include "scenegraph.h"
#include "texture.h"
#include "matrix.h"

static int width, height;

GLuint position_location;
GLuint normal_location;
GLuint texcoord_location;
GLuint color_location;
static GLuint light0_pos_location;

int sg_rendering_for_shadow = 0;

void
sg_init(int w, int h)
{
	const char *vert_shader_name, *frag_shader_name;

	width = w;
	height = h;
	glEnable(GL_CULL_FACE);
	glEnable(GL_DEPTH_TEST);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glEnable(GL_BLEND);
	vert_shader_name = (gl_es_major_ver >= 3 ?
			    SHADERS_DIR "vert-es3" : SHADERS_DIR "vert-es2");
	frag_shader_name = (gl_es_major_ver >= 3 ?
			    SHADERS_DIR "frag-es3" : SHADERS_DIR "frag-es2");
	sg_program = sg_shaders_compile_program(&vert_shader_name, 1,
						&frag_shader_name, 1);
	glUseProgram(sg_program);
	position_location = glGetAttribLocation(sg_program, "position");
	normal_location = glGetAttribLocation(sg_program, "normal");
	texcoord_location = glGetAttribLocation(sg_program, "texcoord");
	light0_pos_location = glGetUniformLocation(sg_program, "light0_pos");
	color_location = glGetUniformLocation(sg_program, "color");
	surf_texture_location = glGetUniformLocation(sg_program, "surf_texture");
	texturing_enabled_location = glGetUniformLocation(sg_program, "texturing_enabled");
	lighting_enabled_location = glGetUniformLocation(sg_program, "lighting_enabled");

	sg_matrices_init();

	sg_shadow_mapping_init();

	sg_shaders_set_lighting_enabled(1);
	sg_shaders_set_texturing_enabled(0);
}

void
sg_resize(int w, int h)
{
	width = w;
	height = h;
	glViewport(0, 0, w, h);
}

void
sg_init_scenegraph(struct scenegraph *scenegraph)
{
	scenegraph->width = width;
	scenegraph->height = height;
}

void
sg_update(struct scenegraph *scenegraph)
{
	if (scenegraph->width != width || scenegraph->height != height) {
		scenegraph->width = width;
		scenegraph->height = height;
		if (scenegraph->resize != NULL)
			scenegraph->resize();
	}
}

void
sg_render(struct scenegraph *scenegraph)
{
	glClearColor(0, 0, 0, 1);
	glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);

	if (scenegraph->cam3d_enabled) {
		sg_shadow_mapping_render_map(scenegraph);
		sg_set_matrix(SG_PROJECTION,
			      perspective_matrix(scenegraph->fov * M_PI/180,
						 (float)width/(float)height,
						 scenegraph->near_plane,
						 scenegraph->far_plane));
	}

	matrix4f rot1 = rotation_matrix(-scenegraph->cam_dir_vert, 1, 0, 0);
	matrix4f rot2 = rotation_matrix(-scenegraph->cam_dir_horiz, 0, 1, 0);
	matrix4f trans = translation_matrix(-scenegraph->cam_x,
					    -scenegraph->cam_y,
					    -scenegraph->cam_z);
	matrix4f view = product_matrix(product_matrix(rot1, rot2), trans);
	sg_set_matrix(SG_VIEW, view);
	//sg_set_matrix(SG_MODEL, scaling_matrix(1, 1, 1));
	if (scenegraph->light0_enabled) {
		vector4f light_pos = ((vector4f){scenegraph->light0_x, scenegraph->light0_y,
						  scenegraph->light0_z, 1});
		matrix4f view_t = transpose_matrix(view);
		glUniform4f(light0_pos_location,
			    dot(view_t.col0, light_pos),
			    dot(view_t.col1, light_pos),
			    dot(view_t.col2, light_pos),
			    dot(view_t.col3, light_pos));
	}

	for (size_t i = 0; i < scenegraph->num_render; i++) {
		scenegraph->render[i](scenegraph);
	}
}

void
sg_render_for_shadow(struct scenegraph *scenegraph)
{
	sg_rendering_for_shadow = 1;
	for (size_t i = 0; i < scenegraph->num_render; i++) {
		scenegraph->render[i](scenegraph);
	}
	sg_rendering_for_shadow = 0;
}

void
sg_render_object(struct scenegraph *scenegraph, struct sg_object *obj)
{
	if (obj->flags & SG_OBJ_NOLIGHTDEPTH) {
		glDisable(GL_DEPTH_TEST);
		sg_shaders_set_lighting_enabled(0);
	}
	if (obj->flags & SG_OBJ_TEXTURED) {
		sg_shaders_set_texturing_enabled(1);
		glBindTexture(GL_TEXTURE_2D, obj->texture->gl_tex);
		glEnableVertexAttribArray(texcoord_location);
	}
	if (sg_using_scenegraph_program())
		glUniform4f(color_location,
			    (obj->color & 0xff)/255.0,
			    ((obj->color >> 8) & 0xff)/255.0,
			    ((obj->color >> 16) & 0xff)/255.0,
			    (obj->color >> 24)/255.0);

	matrix4f model = translation_matrix(obj->x, obj->y, obj->z);
	sg_set_matrix(SG_MODEL, model);

	glEnableVertexAttribArray(position_location);
	glEnableVertexAttribArray(normal_location);

	if (obj->flags & SG_OBJ_TEXTURED) {
		int stride = 8*sizeof (float);
		glVertexAttribPointer(texcoord_location,
				      2, GL_FLOAT, GL_FALSE, stride,
				      obj->vertices);
		glVertexAttribPointer(normal_location,
				      3, GL_FLOAT, GL_FALSE, stride,
				      &obj->vertices[2]);
		glVertexAttribPointer(position_location,
				      3, GL_FLOAT, GL_FALSE, stride,
				      &obj->vertices[5]);
	} else {
		int stride = 6*sizeof (float);
		glVertexAttribPointer(normal_location,
				      3, GL_FLOAT, GL_FALSE, stride,
				      obj->vertices);
		glVertexAttribPointer(position_location,
				      3, GL_FLOAT, GL_FALSE, stride,
				      &obj->vertices[3]);
	}
	if (obj->flags & SG_OBJ_INDEXED)
		glDrawElements(GL_TRIANGLES, obj->num_indices,
			       GL_UNSIGNED_BYTE, obj->indices);
	else
		glDrawArrays(GL_TRIANGLES, 0, obj->num_vertices);
	if (obj->flags & SG_OBJ_TEXTURED) {
		glDisableVertexAttribArray(texcoord_location);
		sg_shaders_set_texturing_enabled(0);
	}
	if (obj->flags & SG_OBJ_NOLIGHTDEPTH) {
		glEnable(GL_DEPTH_TEST);
		sg_shaders_set_lighting_enabled(1);
	}
}
