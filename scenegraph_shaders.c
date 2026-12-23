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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(USE_GL_ES)
#include <GLES2/gl2.h>
#define glFrustum glFrustumf
#elif defined(__APPLE__)
#include <OpenGL/gl.h>
#else
#include "gl3.h"
#endif

#include "checkers.h"
#include "asset.h"
#include "scenegraph.h"

#ifdef __ANDROID__
#include <android/log.h>
#define fprintf(x, ...) __android_log_print(ANDROID_LOG_INFO, "Checkers", __VA_ARGS__)
#endif

GLuint lighting_enabled_location;
GLuint texturing_enabled_location;
GLuint surf_texture_location;

unsigned sg_program;

static int
check_for_extension(char *name)
{
	const char *extensions = (const char *)glGetString(GL_EXTENSIONS);
	return strstr(extensions, name) != NULL;
}

int
sg_shaders_available(void)
{
#ifdef USE_GL_ES2
	return 1;
#else
	static int checked = 0;
	static int present;
	if (!checked) {
		present = check_for_extension("GL_ARB_shader_objects");
		checked = 1;
	}
	return present;
#endif
}

int
sg_vertex_shaders_available(void)
{
#ifdef USE_GL_ES2
	return 1;
#else
	static int checked = 0;
	static int present;
	if (!checked) {
		present = check_for_extension("GL_ARB_vertex_shader");
		checked = 1;
	}
	return present;
#endif
}

int
sg_fragment_shaders_available(void)
{
#ifdef USE_GL_ES2
	return 1;
#else
	static int checked = 0;
	static int present;
	if (!checked) {
		present = check_for_extension("GL_ARB_fragment_shader");
		checked = 1;
	}
	return present;
#endif
}

int
sg_fbos_available(void)
{
#ifdef USE_GL_ES2
	return gl_es_major_ver >= 3;
#else
	static int checked = 0;
	static int present;
	if (!checked) {
		present =
			check_for_extension("GL_EXT_framebuffer_object")
			|| check_for_extension("GL_ARB_framebuffer_object");
		checked = 1;
	}
	return present;
#endif
}

static GLuint
compile_shader(GLenum type, const char **names, size_t count)
{
	GLuint shader = glCreateShader(type);
	GLint *lens = malloc(count * sizeof (GLint));
	char **srcs = malloc(count * sizeof (char *));
	GLint log_size;
	GLint status;

	for (size_t i = 0; i < count; i++) {
		size_t len;
		srcs[i] = asset_read(names[i], SHADER, &len);
		lens[i] = len;
	}
	glShaderSource(shader, count, (const GLchar **)srcs, lens);
	for (size_t i = 0; i < count; i++)
		asset_free(srcs[i]);
	free(lens);
	free(srcs);

	glCompileShader(shader);
	glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &log_size);
	glGetShaderiv(shader, GL_COMPILE_STATUS, &status);
	if (log_size > 0) {
		char *log;
		log = malloc(log_size);
		glGetShaderInfoLog(shader, log_size, NULL, log);
		fprintf(stderr, "checkers: shader compilation log:\n%s\n", log);
		free(log);
	}
	if (!status) {
		fprintf(stderr, "checkers: %s shader compilation failed\n",
			type == GL_VERTEX_SHADER ? "vertex" : "fragment");
		exit(1);
	}

	return shader;
}

unsigned int
sg_shaders_compile_program(const char **vert_names,
			   size_t num_vert,
			   const char **frag_names,
			   size_t num_frag)
{
	GLuint program = glCreateProgram();
	GLint log_size;
	GLint status;

	if (sg_vertex_shaders_available()) {
		GLuint vert_shader =
			compile_shader(GL_VERTEX_SHADER, vert_names, num_vert);
		glAttachShader(program, vert_shader);
		glDeleteShader(vert_shader);
	}
	if (sg_fragment_shaders_available()) {
		GLuint frag_shader =
			compile_shader(GL_FRAGMENT_SHADER, frag_names, num_frag);
		glAttachShader(program, frag_shader);
		glDeleteShader(frag_shader);
	}

	glLinkProgram(program);
	glGetProgramiv(program, GL_INFO_LOG_LENGTH, &log_size);
	glGetProgramiv(program, GL_LINK_STATUS, &status);
	if (log_size > 0) {
		char *log;
		log = malloc(log_size);
		glGetProgramInfoLog(program, log_size, NULL, log);
		fprintf(stderr, "checkers: program linking log:\n%s\n", log);
		free(log);
	}
	if (!status) {
		fprintf(stderr, "checkers: program linking failed\n");
		exit(1);
	}

	return program;
}

void
sg_shaders_init(void)
{
	const char *vert_shader_name = SHADERS_DIR "vert";
	const char *frag_shader_names[] = {
		SHADERS_DIR "frag",
		SHADERS_DIR "null-shadow-mapping"
	};

	if (sg_fbos_available())
		frag_shader_names[1] = SHADERS_DIR "shadow-mapping";
	
#ifdef _WIN32
	gl3_win_init();
#endif

	if (!sg_shaders_available()) return;

	sg_program = sg_shaders_compile_program(&vert_shader_name, 1,
						frag_shader_names, 2);

	lighting_enabled_location =
		glGetUniformLocation(sg_program, "lighting_enabled");
	texturing_enabled_location =
		glGetUniformLocation(sg_program, "texturing_enabled");
	surf_texture_location = glGetUniformLocation(sg_program, "surf_texture");

	glUseProgram(sg_program);

	glUniform1i(surf_texture_location, 0);

}

int
sg_using_scenegraph_program(void)
{
	int p;
	glGetIntegerv(GL_CURRENT_PROGRAM, &p);
	return p == sg_program;
}

void
sg_shaders_set_lighting_enabled(int enabled)
{
	if (!sg_shaders_available()) return;
	if (!sg_using_scenegraph_program()) return;
	glUniform1i(lighting_enabled_location, enabled);
}

void
sg_shaders_set_texturing_enabled(int enabled)
{
	if (!sg_shaders_available()) return;
	if (!sg_using_scenegraph_program()) return;
	glUniform1i(texturing_enabled_location, enabled);
}
