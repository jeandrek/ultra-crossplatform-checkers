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

#ifndef _SCENEGRAPH_H_
#define _SCENEGRAPH_H_

#include <stddef.h>
#include <stdint.h>

#include "matrix.h"

struct scenegraph {
	void	(**render)(struct scenegraph *);
	void	(*resize)(void);
	size_t	num_render;
	int	cam3d_enabled;
	float	fov, near_plane, far_plane;
	float	cam_x, cam_y, cam_z;
	float	cam_dir_horiz, cam_dir_vert;
	int	light0_enabled;
	float	light0_x, light0_y, light0_z;
	uint32_t	light0_color;
	int	width, height;
};

struct rect {
	int left, top, right, bottom;
};

#define SG_OBJ_NOLIGHTDEPTH	(1<<0)
#define SG_OBJ_TEXTURED		(1<<1)
#define SG_OBJ_INDEXED		(1<<2)

struct sg_object {
	uint32_t	color;
	uint32_t	flags;
	struct texture	*texture;
	float		*vertices;
	size_t		num_vertices;
	uint8_t		*indices;
	size_t		num_indices;
	float		x, y, z;
};

#define SG_PROJECTION	0
#define SG_MODELVIEW	1

void	sg_init(int w, int h);
#ifndef __psp__
void	sg_resize(int w, int h);
#endif
void	sg_init_scenegraph(struct scenegraph *scenegraph);
void	sg_update(struct scenegraph *scenegraph);
void	sg_render(struct scenegraph *scenegraph);
void	sg_render_object(struct scenegraph *scenegraph, struct sg_object *obj);
void	sg_set_matrix(int id, matrix4f val);
matrix4f	sg_get_matrix(int id);
#ifdef USE_SHADERS
int	sg_shaders_available(void);
int	sg_fbos_available(void);
#ifdef USE_FIXED_MATRICES
void	sg_render_for_shadow(struct scenegraph *scenegraph);
#else
void	sg_render_for_shadow(struct scenegraph *scenegraph,
			     unsigned int shadow_mvp_location,
			     matrix4f shadow_projection,
			     matrix4f shadow_view);
#endif
unsigned int	sg_shaders_compile_program(const char *vert_name,
					   const char *frag_name);
void	sg_shaders_init(void);
int	sg_using_scenegraph_program(void);
void	sg_shaders_set_lighting_enabled(int enabled);
void	sg_shaders_set_texturing_enabled(int enabled);
void	sg_shadow_mapping_init(void);
void	sg_shadow_mapping_render_map(struct scenegraph *scenegraph);
void	sg_shadow_mapping_begin_render(void);
void	sg_shadow_mapping_set_shadows_enabled(int enabled);

extern int	sg_rendering_for_shadow;

extern unsigned long	sg_program;

extern unsigned	matrix_locations[SG_MODELVIEW + 1];

#ifdef USE_GL_ES
extern int	gl_es_major_ver;
#endif

#ifdef USE_GL_ES
extern unsigned	color_location;
extern unsigned position_location;
extern unsigned normal_location;
extern unsigned texcoord_location;

/* XXX */
extern unsigned mvp_location;
extern unsigned	lighting_enabled_location;
extern unsigned	texturing_enabled_location;
extern unsigned	surf_texture_location;
#endif

#endif

#ifdef __psp__
extern uint32_t	display_list[262144];
#endif

#endif /* !_SCENEGRAPH_H_ */
