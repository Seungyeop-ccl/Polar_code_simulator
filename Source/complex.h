// updated by S.H. Kim, Sept 2003. 

#ifndef _COMPLEX_H
#define _COMPLEX_H
#define PI 3.1415926535

#include <iostream>
#include <stdio.h> 
#include <math.h> 
using namespace std;

class complex {
public:
	double re, im;


	// value setting functions
	complex(void) { re = 0.0; im = 0.0; }
	complex(double real, double image) { re = real; im = image; }
	complex(const complex& z) { re = z.re; im = z.im; } // copy constructor

	void setre(double a) { re = a; }
	void setim(double a) { im = a; }
	complex set(double a, double b);


	// value reading functions
	double getre();
	double getim();


	// user defined functions
	double abs(); // the first norm 
	double norm();	// second norm
	double arg(); // 

	complex conj(); // conjugate 
	complex amp_angle(double amp, double ang);
	

	// operators
	void operator+= (const complex);
	void operator+= (double);
	void operator-= (const complex);
	void operator-= (double);
	void operator*= (const complex);
	void operator*= (double);
	void operator/= (const complex);
	void operator/= (double);
	void operator= (const complex& a) { re = a.re; im = a.im; }
	void operator= (double v1) { re = v1; im = 0.0; }

	operator double(); // get real part (overloading of type caster)
	

	// friend operators
	friend complex operator- (const complex);
	friend complex operator~ (const complex); // complex conjugate

	friend complex operator+ (const complex, const complex);
	friend complex operator+ (double, const complex);
	friend complex operator+ (const complex, double);

	friend complex operator- (const complex, const complex);
	friend complex operator- (double, const complex);
	friend complex operator- (const complex, double);

	friend complex operator* (const complex, const complex);
	friend complex operator* (double, const complex);
	friend complex operator* (const complex, double);

	friend complex operator/ (const complex, const complex);
	friend complex operator/ (double, const complex);
	friend complex operator/ (const complex, double);

	friend int operator== (const complex, const complex);
	friend int operator!= (const complex, const complex);

	friend ostream& operator<<(ostream&, const complex&);
	friend istream& operator >> (istream&, complex&);
	

	// etc
	void fprint(FILE* file_p) {
		fprintf(file_p, "[%.1f, %.1f] ", re, im);
	}
};

// non member functions
complex expj(double in);

#endif
