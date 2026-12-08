#ifndef _MATRIX_H_
#define _MATRIX_H_

typedef struct {
	float x, y, z, w;
} vector4f;

typedef struct {
	vector4f col0, col1, col2, col3;
} matrix4f;

matrix4f translation_matrix(float x, float y, float z);
matrix4f rotation_matrix(float angle, float x, float y, float z);
matrix4f transpose_matrix(matrix4f m);
float dot(vector4f a, vector4f b);
matrix4f product_matrix(matrix4f a, matrix4f b);
matrix4f perspective_matrix(float fovy, float aspect, float near, float far);

#endif
