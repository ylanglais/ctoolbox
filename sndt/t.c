#include <stdlib.h>
#include <stdio.h>

int
main(void) {
	double *x;
	double *y;

	x = malloc(20 * sizeof(double));
	y = x + 10;
	printf("x = %p\n", (void *) x);
	printf("y = %p\n", (void *) y);
	printf("t = %p\n", ((void *) x + 10 * sizeof(double)));  
	return 0;
}
