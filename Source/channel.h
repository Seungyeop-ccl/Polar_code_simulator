#ifndef __CHANNEL_H
#define __CHANNEL_H

#include <iostream>
#include <random>
#include "complex.h"
#include "sort.hpp"
#include "param.h"

class Channel {
private:
	int symbolLen;
	int nModBits;
	int numBlock;
	int* blockLen;
	complex* gain;

// gain modules
	std::mt19937* genAmp;
	std::uniform_real_distribution<>* distAmp;

	std::mt19937* genPhase;
	std::uniform_real_distribution<>* distPhase;

// noise modules
	std::mt19937* genAWGN_real;
	std::normal_distribution<>* distAWGN_real;

	std::mt19937* genAWGN_imag;
	std::normal_distribution<>* distAWGN_imag;
public:
	Channel();
	~Channel();

	void Init(Param p); // 블록 수 및 gain 설정

	// Read class variables
	void getBlockLen(int* blockLen);


	// gain generator
	void setRayleigh();
	complex Rayleigh();

	// noise generator
	void setAWGN(double var);
	complex AWGN();

	// transmission
	void tx_blockFading(complex* y, complex* ch_gain, complex* x);
	void tx_AWGN(complex* y, complex* ch_gain, complex* x);
};


// ####### interleaver #######
// Modulation 비트 조정을 위한 인터리버
enum IntType { NONE, PERMUTE, RANDOM, BLOCK, TRIANGULAR };

// Modulation에 알맞은 rectangular size로 정의한 block interleaving 기능 구현 추가됨
class Interleaver {
private:
	int nModBits;
	int txCodeLen;
	int nPunc;
	int rateMatch_option; // 0: puncturing, 1: shortening
	IntType intLeavType;

	// (random) permutation
	int* mapping;
	double** randSorter;

	int* bitIn_buffer;
	int* bitOut_buffer;
	double* sigIn_buffer;
	double* sigOut_buffer;
	int* invalidIdx_beforeInt;
	int* invalidIdx_afterInt;

	std::mt19937* genRandom;
	std::uniform_real_distribution<>* distRandom;

	// block & triangular
	int P;
	int** codeRegister;
	double** signalRegister;
	bool** cellActive;

public:
	Interleaver();
	~Interleaver();
	void Init(Param p);

// Interleaver function
	// top level
	void interleave(int* out, int* in);
	void deinterleave(double* out, double* in);

	// low level
	void block(int* out, int* in);
	void invBlock(double* out, double* in);
	void triangular(int* out, int* in);
	void invTriangular(double* out, double* in);
	void permutation(int* out, int* in);
	void invPermutation(double* out, double* in);
};

#endif