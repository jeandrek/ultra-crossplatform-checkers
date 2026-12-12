#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>

#include "checkers.h"
#include "scenegraph.h"
#include "texture.h"

#include <GLES2/gl2.h>

#include "matrix.h"

static int width, height;

int position_location;
int normal_location;
int texcoord_location;
int mvp_location;
int modelview_location;
int color_location;

int sg_rendering_for_shadow = 0;

extern GLuint lighting_enabled_location;
extern GLuint texturing_enabled_location;
extern GLuint texture_location;

void
sg_init(int w, int h)
{
	width = w;
	height = h;
	glEnable(GL_CULL_FACE);
	//glShadeModel(GL_SMOOTH);
	glEnable(GL_DEPTH_TEST);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glEnable(GL_BLEND);
	/* glEnableClientState(GL_VERTEX_ARRAY); */
	/* glEnableClientState(GL_NORMAL_ARRAY); */
	sg_program = sg_shaders_compile_program(SHADERS_DIR "vert-es2",
						    SHADERS_DIR "frag-es2");
	glUseProgram(sg_program);
	position_location = glGetAttribLocation(sg_program, "position");
	normal_location = glGetAttribLocation(sg_program, "normal");
	texcoord_location = glGetAttribLocation(sg_program, "texcoord");
	mvp_location = glGetUniformLocation(sg_program, "mvp");
	modelview_location = glGetUniformLocation(sg_program, "modelview");
	color_location = glGetUniformLocation(sg_program, "color");
	texture_location = glGetUniformLocation(sg_program, "texture");
	texturing_enabled_location = glGetUniformLocation(sg_program, "texturing_enabled");
	lighting_enabled_location = glGetUniformLocation(sg_program, "lighting_enabled");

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
	if (scenegraph->light0_enabled) {
		/* glMatrixMode(GL_MODELVIEW); */
		/* glLoadIdentity(); */
		/* glEnable(GL_LIGHTING); */
		/* glEnable(GL_LIGHT0); */
		/* glEnable(GL_COLOR_MATERIAL); */
	}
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

static matrix4f projection;
static matrix4f view;
static GLuint cur_mvp_location;

void
sg_render(struct scenegraph *scenegraph)
{
	GLfloat light_pos[] = {
		scenegraph->light0_x, scenegraph->light0_y,
		scenegraph->light0_z, 1
	};
	glClearColor(0, 0, 0, 1);
	glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);

	if (scenegraph->cam3d_enabled) {
		sg_shadow_mapping_render_map(scenegraph);
		projection =
			perspective_matrix(scenegraph->fov * M_PI/180,
					   (float)width/(float)height,
					   scenegraph->near_plane,
					   scenegraph->far_plane);
		/* glMatrixMode(GL_PROJECTION); */
		/* glLoadMatrixf(&projection); */
		/* glMatrixMode(GL_MODELVIEW); */
		/* glLoadIdentity(); */
	}

	matrix4f rot1 = rotation_matrix(-scenegraph->cam_dir_vert, 1, 0, 0);
	matrix4f rot2 = rotation_matrix(-scenegraph->cam_dir_horiz, 0, 1, 0);
	matrix4f trans = translation_matrix(-scenegraph->cam_x,
					    -scenegraph->cam_y,
					    -scenegraph->cam_z);
	view = product_matrix(product_matrix(rot1, rot2), trans);
	cur_mvp_location = mvp_location;

	sg_set_matrix(SG_MODELVIEW, view); /* XXX */

	sg_shadow_mapping_begin_render();
	//glLightfv(GL_LIGHT0, GL_POSITION, light_pos);
	for (size_t i = 0; i < scenegraph->num_render; i++) {
		scenegraph->render[i](scenegraph);
	}
}

void
sg_render_for_shadow(struct scenegraph *scenegraph,
		     unsigned int shadow_mvp_location,
		     matrix4f shadow_projection,
		     matrix4f shadow_view)
{
	cur_mvp_location = shadow_mvp_location;
	projection = shadow_projection;
	view = shadow_view;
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
	matrix4f modelview = product_matrix(view, model);
	matrix4f mvp = product_matrix(projection, product_matrix(view, model));

	glUniformMatrix4fv(cur_mvp_location, 1, GL_FALSE, (float *)&mvp);
	if (sg_using_scenegraph_program())
		glUniformMatrix4fv(modelview_location, 1, GL_FALSE,
				   (float *)&modelview);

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
