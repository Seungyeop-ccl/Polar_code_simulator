#include "complex.h"

// value settings
complex complex::set(double a, double b) {
	re = a; im = b;
	return *this;
}




// value reading functions
double complex::getre()
{
	return re;
}
double complex::getim()
{
	return im;
}




// user defined functions
double complex::abs() {
	return sqrt(pow(re, 2) + pow(im, 2));
}
double complex::norm() {
	return (double)(pow(re, 2) + pow(im, 2));
}
double complex::arg() {
	return atan(im / re);
}

complex complex::conj() {
	complex con(re, -im);
	return con;
}
complex complex::amp_angle(double amp, double ang) {
	re = amp * cos(ang); im = amp * sin(ang);
	return *this;
}




// operators
void complex::operator+=(const complex c1)
{
	re += c1.re;
	im += c1.im;
}
void complex:: operator+=(double c1)
{
	re += c1;
}
void complex:: operator-=(const complex c1)
{
	re -= c1.re;
	im -= c1.im;
}
void complex:: operator-=(double c1)
{
	re -= c1;
}
void complex:: operator*=(const complex c1)
{
	double a, b;
	a = (re * c1.re) - (im * c1.im);
	b = (re * c1.im) + (c1.re * im);
	re = a;
	im = b;
}
void complex:: operator*=(double c1)
{
	re *= c1;
	im *= c1;
}
void complex:: operator/=(const complex c1)
{
	double i, j;
	complex k = c1 * ~c1;
	i = ((re * c1.re) - (im * -c1.im)) / k.re;
	j = ((re * -c1.im) + (c1.re * im)) / k.re;
	re = i;
	im = j;
}
void complex:: operator/=(double c1)
{
	re /= c1;
	im /= c1;
}

complex::operator double()
{
	return re;
}




// friend operators 
complex operator-(const complex c)
{
	return complex(-c.re, -c.im);
}
complex operator~(const complex c)
{
	return complex(c.re, -c.im);
}

complex operator+(const complex c1, const complex c2)
{
	return complex((c1.re + c2.re), (c1.im + c2.im));
}
complex operator+(double c1, const complex c2)
{
	return complex(c1 + c2.re, c2.im);
}
complex operator+(const complex c1, double c2)
{
	return complex(c1.re + c2, c1.im);
}

complex operator-(const complex c1, const complex c2)
{
	return complex((c1.re - c2.re), (c1.im - c2.im));
}
complex operator-(double c1, const complex c2)
{
	return complex((c1 - c2.re), c2.im);
}
complex operator-(const complex c1, double c2)
{
	return complex((c1.re - c2), c1.im);
}

complex operator *(const complex c1, const complex c2)
{
	complex d;
	d.re = (c1.re * c2.re) - (c1.im * c2.im);
	d.im = (c1.re * c2.im) + (c2.re * c1.im);
	return d;
}
complex operator*(double c1, const complex c2)
{
	return complex(c1 * c2.re, c1 * c2.im);
}
complex operator*(const complex c1, double c2)
{
	return complex(c1.re * c2, c1.im * c2);
}

complex operator/ (const complex c1, const complex c2)
{
	complex d1, d2;
	d1 = c1 * ~c2;
	d2 = c2 * ~c2;
	return complex(d1.re / d2.re, d1.im / d2.re);
}
complex operator/ (const complex c1, double c2)
{
	return complex(c1.re / c2, c1.im / c2);
}
complex operator/ (double c1, const complex c2)
{
	complex d1, d2;
	d1 = c1 * ~c2;
	d2 = c2 * ~c2;
	return complex(d1.re / d2.re, d1.im / d2.re);
}

int operator==(const complex c1, const complex c2)
{
	return ((c1.re == c2.re) && (c1.im == c2.im));
}
int operator!=(const complex c1, const complex c2)
{
	return (!((c1.re == c2.re) && (c1.im == c2.im)));
}
ostream& operator << (ostream& out, const complex& c)
{
	if (c.re == 0 && c.im == 0)
		out << "0";
	else {
		out << "(";
		if (c.re != 0)
			out << c.re;


		if (c.im > 0)
			out << "+" << c.im << "i";
		else if (c.im < 0)
			out << "-" << -c.im << "i";
		out << ")";
	}
	return out;
}
istream& operator >> (istream& in, complex& c)
{
	cout << "Input Complex :(Real) (Image)=> ";
	in >> c.re >> c.im;
	return in;
}




// non member functions
complex expj(double in) {
	return complex(cos(in), sin(in));
}