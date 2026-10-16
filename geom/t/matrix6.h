#ifndef _matrix6_h_
#define _matrix6_h_

#ifdef __cplusplus 
extern "C" {
#endif

#include <stdio.h>
#include <math.h>
#define trig_sin(x)  sin(x)
#define trig_cos(x)  cos(x)

#define matSIZE 6

#define mat6_dump(A, str) mat6_fdump(NULL, (A), (str))

typedef struct {
	double a[matSIZE];
} vect6_t, *pvect6_t;

typedef struct {
	double a[matSIZE][matSIZE]; 
} mat6_t, *pmat6_t;

typedef enum {
	_x0_ = 0,
	_x1_ = 1,
	_x2_ = 2,
	_x3_ = 3,
	_x4_ = 4,
	_x5_ = 5,
} axis_t;

mat6_t mat6_null();
mat6_t mat6_ident();

void     mat6_fdump(FILE *f, mat6_t A, char *name);
mat6_t   mat6_add(mat6_t A, mat6_t B);
mat6_t   mat6_sub(mat6_t A, mat6_t B);
mat6_t   mat6_mul(mat6_t A, mat6_t B);
vect6_t  mat6_mul_vect6(mat6_t M, vect6_t v);
mat6_t   mat6_transpose(mat6_t A);
double   mat6_det(mat6_t A);
mat6_t   mat6_scale(double sx, double sy);
mat6_t   mat6_rotation(double angle);
mat6_t   mat6_translation(double dx, double dy);
mat6_t   mat6_projection(double k, double l, double m);

#ifdef __cplusplus 
}
#endif
#endif
