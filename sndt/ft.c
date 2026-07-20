#include <stdlib.h>
#include <math.h>
#include <unistd.h>
#include <stdio.h>

#include <tbx/coverage.h>
#include <tbx/err.h>
#include "ampl.h"

// gcc -g -o ft ft.c -I$HOME/include -L$HOME/lib -lsndt -ltbx -lm -pedantic -Wall

double _frqs_[] = {
/*             A        A#/Bb      B         C        C#/Db      D        D#/Eb      E         F        F#/Gb      G       G#/Ab   */
/*  0 */	   13.75,    14.57,    15.43,    16.35,    17.32,    18.35,    19.45,    20.60,    21.83,    23.12,    24.50,    25.96,
/*  1 */	   27.50,    29.14,    30.87,    32.70,    34.65,    36.71,    38.89,    41.20,    43.65,    46.25,    49.00,    51.91,
/*  2 */	   55.00,    58.27,    61.74,    65.41,    69.30,    73.42,    77.78,    82.41,    87.31,    92.50,    98.00,   103.83,
/*  3 */	  110.00,   116.54,   123.47,   130.81,   138.59,   146.83,   155.56,   164.81,   174.61,   185.00,   196.00,   207.65,
/*  4 */	  220.00,   233.08,   246.94,   261.63,   277.18,   293.66,   311.13,   329.63,   349.23,   369.99,   392.00,   415.30,
/*  5 */	  440.00,   466.16,   493.88,   523.25,   554.37,   587.33,   622.25,   659.26,   698.46,   739.99,   783.99,   830.61,
/*  6 */	  880.00,   932.33,   987.77,  1046.50,  1108.73,  1174.66,  1244.51,  1318.51,  1396.91,  1479.98,  1567.98,  1661.22,
/*  7 */	 1760.00,  1864.66,  1975.53,  2093.00,  2217.46,  2349.32,  2489.02,  2637.02,  2793.83,  2959.96,  3135.96,  3322.44,
/*  8 */	 3520.00,  3729.31,  3951.07,  4186.01,  4434.92,  4698.64,  4978.03,  5274.04,  5587.65,  5919.91,  6271.93,  6644.88,
/*  9 */	 7040.00,  7458.62,  7902.13,  8372.02,  8869.84,  9397.27,  9956.06, 10548.08, 11175.30, 11839.82, 12543.85, 13289.75,
///* 10 */	14080.00, 14917.24, 15804.27, 16744.04, 17739.69, 18794.55, 19912.13, 21096.16, 22350.61, 23679.64, 25087.71, 26579.50,
};

#define _nfrqs_  (sizeof(_frqs_) / sizeof(double))
int
_nfreqs() {
	return _nfrqs_;
}

double
frq_frequency(int i) {
	if (i < 0 || i >= _nfrqs_) return 0.;
	return _frqs_[i];
}

int
frq_dtf_1(double t0, double dt, int nsamples, double *A, double *f) {
	static double m2PI = 2. * M_PI;
    register int i, k;
    register double arg, karg;
	register double *x, *y;
	
	/* Allocate buffers: */
    if (!(x  = (double *) malloc(2 * _nfrqs_ * sizeof(double)))) {
		return 2;
	}
    if (!(y  = (double *) malloc(2 * _nfrqs_ * sizeof(double)))) {
		free(x);
		return 3;
	}

	y = x + _nfrqs_;

    for (i = 0; i < _nfrqs_; i++) {
        x[i] = 0;
        y[i] = 0;

		double t;
        arg =  m2PI * _frqs_[i];
        for (k = 0, t = t0; k < nsamples; k++, t += dt) {
			karg = t * arg; 
            x[i] +=   A[k] * cos(karg); 
            y[i] += - A[k] * sin(karg); 
        }
		/* Normalize: */
		x[i] *= 2. / (double) nsamples; 
		y[i] *= 2. / (double) nsamples;
    }

	for (i = 0; i < _nfrqs_; i++) {
		f[i] = sqrt(x[i] * x[i] + y[i] * y[i]);	
	}
	free(x);
    return 0;
}

int
frq_dtf_2(double t0, double dt, int nsamples, double *A, double *f) {
	static double m2PI = 2. * M_PI;
    register int i, k;
    register double arg, karg;
	register double x, y;
	

	register double norm = 2. / nsamples;
	
    for (i = 0; i < _nfrqs_; i++) {
        x = y = 0;

		register double t;
        arg =  m2PI * _frqs_[i];
        for (k = 0, t = t0; k < nsamples; k++, t += dt) {
			karg = t * arg; 
            x +=   A[k] * cos(karg); 
            y += - A[k] * sin(karg); 
        }
		x *= norm; 
		y *= norm;
		f[i] = sqrt(x * x + y * y);	
	}
    return 0;
}

int main(int n, char *aa[]) {
	if (n < 2) {
		err_error("%s usage: %s infile ", aa[0], aa[0]);
		exit(1);
	}
	pampl_t a;
	if (!(a = ampl_wav_load(aa[1], 0))) {
		err_error("cannot open %s", aa[1]);
		exit(2);
	}	
err_level_set(err_INFO);

	double *f1, *f2;
	double tpp  =    0.05; 
	//int    ftns = 4410; 
	double t0 = 0.;

	double *A   = ampl_amplitudes(a);
	double dt   = ampl_tunit(a);
	int    ns   = ampl_samples(a);
	//int    sr   = ampl_samplerate(a);
	int    npix = ampl_duration(a) / tpp;
//	int    nspp = (int) ((double) sr * tpp);

	struct timeval dft1, dft2;

	if (!(f1 = malloc(2 * _nfrqs_ * npix * sizeof(double)))) {
		err_error("cannot alloc");
		exit(3);
	}
	
	f2 = f1 + (_nfrqs_ * npix);

err_info("Method 1");
	dft1 = cov_time_get(); 
	frq_dtf_1(t0, dt, ns, A, f1);
	dft1 = cov_time_sub(cov_time_get(),dft1);
err_info("Method 2");
	
	dft2 = cov_time_get(); 
	frq_dtf_2(t0, dt, ns, A, f2);
	dft2 = cov_time_sub(cov_time_get(), dft2);

err_info("Computing diffs");

    int ndiffs = 0;

    for (int i = 0; i < npix * _nfrqs_; i++) {
        if (f1[i] - f2[i] > 1e-5) {
            ndiffs++;
            err_info("%d -> %f != %f -> %f (%.2f%%)\n", i, f1[i], f2[i], f1[i]-f2[i], (f1[i] - f2[i]) / f1[i] * 100);
        }
    }
	char *b1, *b2;

    printf("mthd1: %s\nmthd2: %s\nndiffs %d on %ld values\n", 
        b1= cov_time_fmt(dft1), 
		b2 = cov_time_fmt(dft2), 
		ndiffs, 
		npix*_nfrqs_);

	free(b1); free(b2);
	ampl_destroy(a);
        
    exit(0);
}
