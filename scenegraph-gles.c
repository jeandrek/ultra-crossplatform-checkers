#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>

#include "scenegraph.h"
#include "texture.h"

#include <GLES2/gl2.h>
/* #define GL_GLEXT_PROTOTYPES */
/* #include <GL/gl.h> */
/* #include <GL/glu.h> */
/* #include <GL/glext.h> */

#include "matrix.h"

static int width, height;

const char *vert_shader_source =
	"#version 100\n"
	"attribute vec3 position;\n"
	"attribute vec3 normal;\n"
	"attribute vec2 texcoord;\n"
	"uniform mat4 mvp;\n"
	"varying mediump float lighting;\n"
	"varying mediump vec2 frag_texcoord;\n"
	"void main()\n"
	"{\n"
	"  lighting = clamp(dot(normal, vec3(0.707,0.707,0.0)), 0.0, 1.0);\n"
	"  lighting = clamp(lighting + 0.2, 0.0, 1.0);\n"
	"  frag_texcoord = texcoord;\n"
	"  gl_Position = mvp * vec4(position, 1);\n"
	"}\n";

const char *frag_shader_source =
	"#version 100\n"
	"varying mediump float lighting;\n"
	"varying mediump vec2 frag_texcoord;\n"
	"uniform mediump vec4 color;\n"
	"uniform mediump float texture_weight;\n"
	"uniform sampler2D texture;\n"
	"void main()\n"
	"{\n"
	"  mediump vec4 texel_color = texture2D(texture, frag_texcoord);\n"
	"  mediump vec4 surf_color = texture_weight * texel_color + (1.0 - texture_weight) * color;\n"
	"  gl_FragColor = vec4(lighting*surf_color.x, lighting*surf_color.y, lighting*surf_color.z, surf_color.w);\n"
	"}\n";

GLuint program;

int position_location;
int normal_location;
int texcoord_location;
int mvp_location;
int color_location;
int texture_weight_location;
int texture_location;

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

	GLuint vert_shader = glCreateShader(GL_VERTEX_SHADER);
	GLuint frag_shader = glCreateShader(GL_FRAGMENT_SHADER);
	GLuint program = glCreateProgram();
	int len = strlen(vert_shader_source);
	glShaderSource(vert_shader, 1, &vert_shader_source, &len);
	len = strlen(frag_shader_source);
	glShaderSource(frag_shader, 1, &frag_shader_source, &len);
	glCompileShader(vert_shader);
	{
		char buf[1024];
		int sz;
		glGetShaderInfoLog(vert_shader, 1024, &sz, buf);
		if (sz != 0)
			printf("vertex errors:\n");
		printf("%s", buf);
	}
	glCompileShader(frag_shader);
	{
		char buf[1024];
		int sz;
		glGetShaderInfoLog(frag_shader, 1024, &sz, buf);
		if (sz != 0)
			printf("fragment errors:\n");
		printf("%s", buf);
	}
	glAttachShader(program, vert_shader);
	glAttachShader(program, frag_shader);
	glLinkProgram(program);
	glValidateProgram(program);
	{
		char buf[1024];
		int sz;
		glGetProgramInfoLog(program, 1024, &sz, buf);
		if (sz != 0)
			printf("program errors:\n");
		printf("%s", buf);
	}
	glUseProgram(program);
	position_location = glGetAttribLocation(program, "position");
	normal_location = glGetAttribLocation(program, "normal");
	texcoord_location = glGetAttribLocation(program, "texcoord");
	mvp_location = glGetUniformLocation(program, "mvp");
	color_location = glGetUniformLocation(program, "color");
	texture_weight_location = glGetUniformLocation(program, "texture_weight");
	texture_location = glGetUniformLocation(program, "texture");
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

matrix4f projection;
matrix4f view;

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


	//glLightfv(GL_LIGHT0, GL_POSITION, light_pos);
	for (size_t i = 0; i < scenegraph->num_render; i++) {
		scenegraph->render[i](scenegraph);
	}
}

void
sg_render_object(struct scenegraph *scenegraph, struct sg_object *obj)
{
	if (obj->flags & SG_OBJ_NOLIGHTDEPTH) {
		glDisable(GL_DEPTH_TEST);
	}
	if (obj->flags & SG_OBJ_TEXTURED) {
		/* glEnable(GL_TEXTURE_2D); */
		glBindTexture(GL_TEXTURE_2D, obj->texture->gl_tex);
		glUniform1i(texture_location, 0);
		/* glEnableClientState(GL_TEXTURE_COORD_ARRAY); */
		glEnableVertexAttribArray(texcoord_location);
	}
	glUniform4f(color_location,
		    (obj->color & 0xff)/255.0,
		    ((obj->color >> 8) & 0xff)/255.0,
		    ((obj->color >> 16) & 0xff)/255.0,
		    (obj->color >> 24)/255.0);

	matrix4f model = translation_matrix(obj->x, obj->y, obj->z);
	matrix4f mvp = product_matrix(projection, product_matrix(view, model));

	glUniformMatrix4fv(mvp_location, 1, GL_FALSE, &mvp);
	glUniform1f(texture_weight_location,
		    (obj->flags & SG_OBJ_TEXTURED) ? 1.0 : 0.0);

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
		/* glDisableClientState(GL_TEXTURE_COORD_ARRAY); */
		/* glDisable(GL_TEXTURE_2D); */
		glDisableVertexAttribArray(texcoord_location);
	}
	if (obj->flags & SG_OBJ_NOLIGHTDEPTH) {
		glEnable(GL_DEPTH_TEST);
	}
}
