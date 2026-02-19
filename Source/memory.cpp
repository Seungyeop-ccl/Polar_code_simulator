#include "memory.h"

// 1 D alloca with initialization
bool* new1b(int length) {
	bool* ans;

	ans = new bool[length];
	memset(ans, 0x00, length * sizeof(bool));

	return ans;
}

int* new1i(int length) {
	int* ans;

	ans = new int[length];
	memset(ans, 0x00, length * sizeof(int));

	return ans;
}

double* new1f(int length) {
	double* ans;

	ans = new double[length];
	memset(ans, 0x00, length * sizeof(double));
	return ans;
}

complex* new1c(int length) {
	complex* ans;

	ans = new complex[length];
	memset(ans, 0x00, length * sizeof(complex));

	return ans;
}

Stack* new1s(int length) {
	Stack* ans;

	ans = new Stack[length];

	return ans;
}

void del1b(bool* in) {
	delete[] in;
}

void del1i(int* in) {
	delete[] in;
}

void del1f(double* in) {
	delete[] in;
}

void del1c(complex* in) {
	delete[] in;
}

void del1s(Stack* in) {
	delete[] in;
}




// 2D alloc with initialization
bool** new2b(int row, int col) {
	int i;
	bool** temp;
	temp = new bool*[row];
	for (i = 0; i < row; i++) {
		temp[i] = new bool[col];
		memset(temp[i], 0x00, col * sizeof(bool));
	}

	return temp;
}

int** new2i(int row, int col) {
	int i;
	int** temp;
	temp = new int*[row];
	for (i = 0; i < row; i++) {
		temp[i] = new int[col];
		memset(temp[i], 0x00, col * sizeof(int));
	}

	return temp;
}

double** new2f(int row, int col) {
	int	i;
	double** temp;
	temp = new double*[row];
	for (i = 0; i < row; i++) {
		temp[i] = new double[col];
		memset(temp[i], 0x00, col * sizeof(double));
	}

	return temp;
}

Stack** new2s(int row, int col) {
	int i;
	Stack** temp;
	temp = new Stack *[row];
	for (i = 0; i < row; i++)
		temp[i] = new Stack[col];

	return temp;
}

complex** new2c(int row, int col) {
	int i, j;
	complex** temp;
	temp = new complex *[row];
	for (i = 0; i < row; i++)
		temp[i] = new complex[col];
	// initialize
	for (i = 0; i < row; i++)
		for (j = 0; j < col; j++)
			temp[i][j].set(0., 0.);

	return temp;
}

char** new2ch(int row, int col) {
	int i;
	char** temp;
	temp = new char*[row];
	for (i = 0; i < row; i++) {
		temp[i] = new char[col];
		memset(temp[i], 0x00, col * sizeof(char));
	}
	return temp;
}

void del2b(bool** in, int row) {
	int i;
	for (i = 0; i < row; i++)
		delete[] in[i];
	delete[] in;
}

void del2i(int** in, int row) {
	int i;
	for (i = 0; i < row; i++)
		delete[] in[i];
	delete[] in;
}

void del2f(double** in, int row) {
	int i;
	for (i = 0; i < row; i++)
		delete[] in[i];
	delete[] in;
}

void del2c(complex** in, int row) {
	int i;
	for (i = 0; i < row; i++)
		delete[] in[i];
	delete[] in;
}

void del2s(Stack** in, int row) {
	int i;
	for (i = 0; i < row; i++)
		delete[] in[i];
	delete[] in;
}

void del2ch(char** in, int row) {
	int i;
	for (i = 0; i < row; i++)
		delete[] in[i];
	delete[] in;
}