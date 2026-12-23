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
#include "gl3.h"

PFNGLACTIVETEXTUREPROC glActiveTexture;
PFNGLATTACHSHADERPROC glAttachShader;
PFNGLBINDFRAMEBUFFERPROC glBindFramebuffer;
PFNGLCOMPILESHADERPROC glCompileShader;
PFNGLCREATEPROGRAMPROC glCreateProgram;
PFNGLCREATESHADERPROC glCreateShader;
PFNGLDELETESHADERPROC glDeleteShader;
PFNGLFRAMEBUFFERTEXTURE2DPROC glFramebufferTexture2D;
PFNGLGENFRAMEBUFFERSPROC glGenFramebuffers;
PFNGLGETPROGRAMINFOLOGPROC glGetProgramInfoLog;
PFNGLGETPROGRAMIVPROC glGetProgramiv;
PFNGLGETSHADERINFOLOGPROC glGetShaderInfoLog;
PFNGLGETSHADERIVPROC glGetShaderiv;
PFNGLGETUNIFORMLOCATIONPROC glGetUniformLocation;
PFNGLLINKPROGRAMPROC glLinkProgram;
PFNGLSHADERSOURCEPROC glShaderSource;
PFNGLUNIFORM1IPROC glUniform1i;
PFNGLUNIFORMMATRIX4FVPROC glUniformMatrix4fv;
PFNGLUSEPROGRAMPROC glUseProgram;

#define INIT_GL_PROC(name)						\
	do {								\
		name = (void *)wglGetProcAddress(#name);		\
		if (!name) {						\
			fprintf(stderr, "checkers: couldn't get address for " #name "\n"); \
			exit(1);					\
		}							\
	} while (0)

void
gl3_win_init(void)
{
	INIT_GL_PROC(glActiveTexture);
	INIT_GL_PROC(glAttachShader);
	INIT_GL_PROC(glBindFramebuffer);
	INIT_GL_PROC(glCompileShader);
	INIT_GL_PROC(glCreateProgram);
	INIT_GL_PROC(glCreateShader);
	INIT_GL_PROC(glDeleteShader);
	INIT_GL_PROC(glFramebufferTexture2D);
	INIT_GL_PROC(glGenFramebuffers);
	INIT_GL_PROC(glGetProgramInfoLog);
	INIT_GL_PROC(glGetProgramiv);
	INIT_GL_PROC(glGetShaderInfoLog);
	INIT_GL_PROC(glGetShaderiv);
	INIT_GL_PROC(glGetUniformLocation);
	INIT_GL_PROC(glLinkProgram);
	INIT_GL_PROC(glShaderSource);
	INIT_GL_PROC(glUniform1i);
	INIT_GL_PROC(glUniformMatrix4fv);
	INIT_GL_PROC(glUseProgram);
}
