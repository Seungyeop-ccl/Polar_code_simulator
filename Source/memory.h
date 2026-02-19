#ifndef _MEMORY_H_
#define _MEMORY_H_
#include <stdio.h> 
#include "complex.h"
#include "stack.h"


// 1D functions 
bool* new1b(int length);
int* new1i(int length);
double* new1f(int length);
complex* new1c(int length);
Stack* new1s(int length);

void		del1b(bool* in);
void		del1i(int* in);
void		del1f(double* in);
void		del1c(complex* in);
void		del1s(Stack* in);

// 2D functions
bool** new2b(int row, int col);
int** new2i(int row, int col);
double** new2f(int row, int col);
complex** new2c(int row, int col);
Stack** new2s(int row, int col);
char** new2ch(int row, int col);

void		del2b(bool** in, int row);
void		del2i(int** in, int row);
void		del2f(double** in, int row);
void		del2c(complex** in, int row);
void		del2s(Stack** in, int row);
void		del2ch(char** in, int row);

#endif 