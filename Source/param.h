/*
	This template is for the purpose of sharing parameter settings in the file 'parameter.txt'.
	No need to define 'parameters.cpp' file.
*/
#ifndef __PARAMETERS_H
#define __PARAMETERS_H

struct Param {
	int rSeed;

	double simInit; // SNR start point
	double simEnd; // SNR end point
	double simStep; // SNR step
	int maxError; // TxRx iteration stopping criterion (stops when # of error reaches this point)
	double TER;

	int chType; // 0: AWGN, 1: block fading
	int numBlock; // # of fading blocks
	int intLeavType; // interleaver type

	int nModBits; // modulation order

	int codeLen; // codeword length
	int dimension_start; // message length
	int dimension_end;
	int dimension_step;
	int listSize;
	int nCRC; // CRC type
	int nPunc; // # of puncturing bit
	int decMode; // optimal or suboptimal
	int rateMatch_option; // rate matching option
	int rep_flag;

	char chIndexFile[50] = "", shortIndexFile[50] = "";

	// non-reading parameters
	int dimension;

private:
	Param operator=(Param& p) { // 대입연산자 사용 차단
	}
};

#endif