/*======================================================
File Name	: CRC.h
Destription	: Cyclic Redundancy Check (CRC)
Source		: Daehyeon Ryu
Date of Rel.: 2013.04.11
Last update	: 2021.03.10 - Jisang Park
=======================================================*/

#ifndef _CRC_H_
#define _CRC_H_

#include <iostream>
#include "memory.h"

class CRC {
private:
	bool paramFlag;

	int* g;
	int* checkbit;
	int nCRC;

	// ########## Member functions ##########
public:
	CRC();
	~CRC();

	void	Init(int numCRC, char* name); // 'name' should have length at lest 100.

	void	CRCEncoding(int* message, int* codeword, int messageLen);
	int		CRCDecoding(int* est_codeword, int messageLen);
	int		Genie_CRC(int* in1, int* in2, int size); // Error detection

private:
	void	CRCs(int* message, int messageLen); // CRC parity calculator
};

#endif
