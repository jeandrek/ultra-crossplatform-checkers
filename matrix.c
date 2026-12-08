#include <math.h>
#include "matrix.h"

matrix4f
translation_matrix(float x, float y, float z)
{
	return ((matrix4f)
		{{1, 0, 0, 0},
		 {0, 1, 0, 0},
		 {0, 0, 1, 0},
		 {x, y, z, 1}});
}

matrix4f
rotation_matrix(float angle, float x, float y, float z)
{
	float c = cosf(angle);
	float s = sinf(angle);
	return ((matrix4f)
		{{x*x*(1 - c) + c, y*x*(1 - c) + z*s, x*z*(1 - c) - y*s, 0},
		 {x*y*(1 - c) - z*s, y*y*(1 - c) + c, y*z*(1 - c) + x*s, 0},
		 {x*z*(1 - c) + y*s, y*z*(1 - c) - x*s, z*z*(1 - c) +  c, 0},
		 {0, 0, 0, 1}});
}

matrix4f
transpose_matrix(matrix4f m)
{
	return ((matrix4f)
		{{m.col0.x, m.col1.x, m.col2.x, m.col3.x},
		 {m.col0.y, m.col1.y, m.col2.y, m.col3.y},
		 {m.col0.z, m.col1.z, m.col2.z, m.col3.z},
		 {m.col0.w, m.col1.w, m.col2.w, m.col3.w}});
}

float
dot(vector4f a, vector4f b)
{
	return a.x*b.x + a.y*b.y + a.z*b.z + a.w*b.w;
}

matrix4f
product_matrix(matrix4f a, matrix4f b)
{
	matrix4f a_t = transpose_matrix(a);
	return ((matrix4f)
		{{dot(a_t.col0, b.col0), dot(a_t.col1, b.col0),
		  dot(a_t.col2, b.col0), dot(a_t.col3, b.col0)},
		 {dot(a_t.col0, b.col1), dot(a_t.col1, b.col1),
		  dot(a_t.col2, b.col1), dot(a_t.col3, b.col1)},
		 {dot(a_t.col0, b.col2), dot(a_t.col1, b.col2),
		  dot(a_t.col2, b.col2), dot(a_t.col3, b.col2)},
		 {dot(a_t.col0, b.col3), dot(a_t.col1, b.col3),
		  dot(a_t.col2, b.col3), dot(a_t.col3, b.col3)}});
}

matrix4f
perspective_matrix(float fovy, float aspect, float near, float far)
{
	return ((matrix4f)
		{{1/tanf(fovy / 2.0)/aspect, 0, 0, 0},
		 {0, 1/tanf(fovy / 2.0), 0, 0},
		 {0, 0, ((near + far)/(near - far)), -1},
		 {0, 0, 2*near*far/(near - far), 0}});
}
