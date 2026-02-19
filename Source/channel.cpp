#include "channel.h"

Channel::Channel() {
	gain = NULL;
	blockLen = NULL;

	genAmp = genPhase = NULL;
	distAmp = distPhase = NULL;
	genAWGN_real = genAWGN_imag = NULL;
	distAWGN_real = distAWGN_imag = NULL;
}
Channel::~Channel() {
	if (gain)
		delete[] gain;
	if (blockLen)
		delete[] blockLen;

	if (genAmp)
		delete genAmp;
	if (distAmp)
		delete distAmp;
	if (genAWGN_real)
		delete genAWGN_real;
	if (distAWGN_real)
		delete distAWGN_real;
	if (genAWGN_imag)
		delete genAWGN_imag;
	if (distAWGN_imag)
		delete distAWGN_imag;
}

void Channel::Init(Param p) {
	nModBits = p.nModBits;
	symbolLen = (int)ceil((double)(p.codeLen - p.nPunc) / p.nModBits);
	numBlock = p.numBlock;

	printf("symbolLen: %d\n", symbolLen);
	
	//blockLen = (p.codeLen / p.nModBits) / p.numBlock;
	int totalLen = 0;
	blockLen = new int[numBlock];
	for (int idx = 0; idx < numBlock; idx++) {
		do {
			printf("Block %d length: ", idx);
			scanf("%d", &blockLen[idx]);
		} while (blockLen[idx] < 0);

		totalLen += blockLen[idx];

		if (idx == numBlock - 1 && totalLen != symbolLen) {
			system("cls");
			printf("Block setting invalid!\n");
			idx = -1, totalLen = 0;
		}
	}

	gain = new complex[numBlock];
}

// Read class settings
void Channel::getBlockLen(int* blockLen) {
	for (int idx = 0; idx < numBlock; idx++)
		blockLen[idx] = this->blockLen[idx];
}

// channel gain generator
void Channel::setRayleigh() {
	if (genAmp)
		delete genAmp;
	if (distAmp)
		delete distAmp;
	if (genPhase)
		delete genPhase;
	if (distPhase)
		delete distPhase;

	// amplitude distribution: Rayleigh generated from Uniform [0,1]. (inverse cdf)
	genAmp = new std::mt19937(2);
	distAmp = new std::uniform_real_distribution<>(0, 1);

	// phase distribution: Uniform at [0,2*PI]
	genPhase = new std::mt19937(3);
	distPhase = new std::uniform_real_distribution<>(0, 2 * PI);
}
complex Channel::Rayleigh() {
	double amplitude = sqrt(-log(1 - (*distAmp)(*genAmp)));
	double phase = (*distPhase)(*genPhase);

	if (nModBits != 1)
		return complex(amplitude * cos(phase), amplitude * sin(phase));
	else
		return complex(amplitude, 0);
}


// noise generator
void Channel::setAWGN(double var) {
	if (genAWGN_real)
		delete genAWGN_real;
	if (distAWGN_real)
		delete distAWGN_real;
	if (genAWGN_imag)
		delete genAWGN_imag;
	if (distAWGN_imag)
		delete distAWGN_imag;

	genAWGN_real = new std::mt19937(4);
	distAWGN_real = new std::normal_distribution<>(0, sqrt(var));

	genAWGN_imag = new std::mt19937(5);
	distAWGN_imag = new std::normal_distribution<>(0, sqrt(var));
}
complex Channel::AWGN() {
	double real = (*distAWGN_real)(*genAWGN_real); // function pointer
	double imag = (*distAWGN_imag)(*genAWGN_imag);

	if (nModBits != 1)
		return complex(real, imag);
	else
		return complex(real, 0); // only real axis noise for BPSK
}

void Channel::tx_blockFading(complex* y, complex* ch_gain, complex* x) {
	for (int num = 0; num < numBlock; num++)
		gain[num] = Rayleigh();

	int symIdx = 0;
	for (int block = 0; block < numBlock; block++) {
		for (int sym = 0; sym < blockLen[block]; sym++) {
			y[symIdx] = gain[block] * x[symIdx] + AWGN();
			ch_gain[symIdx] = gain[block];
			symIdx++;
		}
	}
}
void Channel::tx_AWGN(complex* y, complex* ch_gain, complex* x) {
	int symIdx = 0;
	for (int block = 0; block < numBlock; block++) {
		for (int sym = 0; sym < blockLen[block]; sym++) {
			y[symIdx] = x[symIdx] + AWGN();
			ch_gain[symIdx] = complex(1, 0);
			symIdx++;
		}
	}
}


// ####### Interleaver #######
Interleaver::Interleaver() {
	codeRegister = NULL;
	signalRegister = NULL;
	cellActive = NULL;
	
	mapping = NULL;
	randSorter = NULL;

	bitIn_buffer = NULL;
	bitOut_buffer = NULL;
	sigIn_buffer = NULL;
	sigOut_buffer = NULL;
	invalidIdx_beforeInt = NULL;
	invalidIdx_afterInt = NULL;

	genRandom = NULL;
	distRandom = NULL;
}
Interleaver::~Interleaver() {
	// (random) permutation
	if (mapping)
		delete[] mapping;
	if (randSorter) {
		for (int idx = 0; idx < txCodeLen; idx++)
			delete[] randSorter[idx];
		delete[] randSorter;
	}

	if (bitIn_buffer)
		delete[] bitIn_buffer;
	if (bitOut_buffer)
		delete[] bitOut_buffer;
	if (sigIn_buffer)
		delete[] sigIn_buffer;
	if (sigOut_buffer)
		delete[] sigOut_buffer;
	if (nPunc > 0) {
		if (invalidIdx_beforeInt)
			delete[] invalidIdx_beforeInt;
		if (invalidIdx_afterInt)
			delete[] invalidIdx_afterInt;
	}

	if (genRandom)
		delete genRandom;
	if (distRandom)
		delete distRandom;

	// block & triangular
	if (codeRegister) {
		for (int idx = 0; idx < P; idx++)
			delete[] codeRegister[idx];
		delete[] codeRegister;
	}
	if (signalRegister) {
		for (int idx = 0; idx < P; idx++)
			delete[] signalRegister[idx];
		delete[] signalRegister;
	}
	if (cellActive) {
		for (int idx = 0; idx < P; idx++)
			delete[] cellActive[idx];
		delete[] cellActive;
	}
}
void Interleaver::Init(Param p) {
	txCodeLen = p.codeLen - p.nPunc;
	nModBits = p.nModBits;
	nPunc = p.nPunc;
	rateMatch_option = p.rateMatch_option; // 0: puncturing, 1: shortening

	switch (p.intLeavType) {
	case NONE:
		intLeavType = NONE;
		break;
	case RANDOM:
	{
		intLeavType = RANDOM;

		randSorter = new double* [txCodeLen];
		for (int idx = 0; idx < txCodeLen; idx++)
			randSorter[idx] = new double[2];
		mapping = new int[txCodeLen];

		genRandom = new std::mt19937(7);
		distRandom = new std::uniform_real_distribution<>(0, 1);
	}
	break;
	case PERMUTE:
	{
		intLeavType = PERMUTE;
		FILE* mappingFile;
		fopen_s(&mappingFile, ".\\Resource\\mapping.txt", "rt");

		mapping = new int[txCodeLen + nPunc];
		for (int idx = 0; idx < txCodeLen + nPunc; idx++)
			fscanf(mappingFile, "%d", &mapping[idx]);

		fclose(mappingFile);

		bitIn_buffer = new int[txCodeLen + nPunc];
		bitOut_buffer = new int[txCodeLen + nPunc];
		sigIn_buffer = new double[txCodeLen + nPunc];
		sigOut_buffer = new double[txCodeLen + nPunc];
		if (nPunc > 0) {
			invalidIdx_beforeInt = new int[nPunc];
			invalidIdx_afterInt = new int[nPunc];
		}

		char fileName[250] = "";
		sprintf(fileName, ".\\Resource\\%s", p.shortIndexFile);

		FILE* rateMatchFile;
		fopen_s(&rateMatchFile, fileName, "rt");

		int* buffer_rateMatch = new int[p.codeLen];
		for (int idx = 0; idx < p.codeLen; idx++)
			fscanf(rateMatchFile, "%d", buffer_rateMatch + idx);

		if (p.rateMatch_option == 0) {// puncturing
			for (int idx = 0; idx < nPunc; idx++)
				invalidIdx_beforeInt[idx] = buffer_rateMatch[idx];
		}
		else { // shortening
			for (int idx = 0; idx < nPunc; idx++)
				invalidIdx_beforeInt[idx] = buffer_rateMatch[p.codeLen - 1 - idx];
		}

		bubble_ascend(invalidIdx_beforeInt, nPunc);

		fclose(rateMatchFile);
	}
	break;
	case BLOCK:
	{
		intLeavType = BLOCK;

		/*
		// modulation dependent rectangular
		P = (int)ceil((double)txCodeLen / nModBits);

		codeRegister = new int* [P];
		cellActive = new bool* [P];
		signalRegister = new double* [P];
		for (int row = 0; row < P; row++) {
			codeRegister[row] = new int[nModBits];
			cellActive[row] = new bool[nModBits];
			signalRegister[row] = new double[nModBits];
		}
		*/

		// square type
		P = 0;
		while (P * P < txCodeLen)
			P++;

		codeRegister = new int* [P];
		cellActive = new bool* [P];
		signalRegister = new double* [P];
		for (int row = 0; row < P; row++) {
			codeRegister[row] = new int[P];
			cellActive[row] = new bool[P];
			signalRegister[row] = new double[P];
		}
	}
	break;
	case TRIANGULAR:
	{
		intLeavType = TRIANGULAR;

		P = 0;
		while (P * (P + 1) / 2 < txCodeLen)
			P++;

		codeRegister = new int* [P];
		cellActive = new bool* [P];
		signalRegister = new double* [P];
		for (int row = 0; row < P; row++) {
			codeRegister[row] = new int[P - row];
			cellActive[row] = new bool[P - row];
			signalRegister[row] = new double[P - row];
		}
	}
	break;
	}
}

void Interleaver::interleave(int* out, int* in) {
	switch (intLeavType) {
	case NONE:
		memcpy(out, in, txCodeLen * sizeof(int));
		break;
	case PERMUTE:
		permutation(out, in);
		break;
	case RANDOM: {
		for (int idx = 0; idx < txCodeLen; idx++) {
			randSorter[idx][0] = idx;
			randSorter[idx][1] = (*distRandom)(*genRandom);
		}

		bubble_refValue_ascend(randSorter, txCodeLen, 2, 1);

		for (int idx = 0; idx < txCodeLen; idx++)
			mapping[idx] = (int)randSorter[idx][0];

		permutation(out, in);
	}
		break;
	case BLOCK:
		block(out, in);
		break;
	case TRIANGULAR:
		triangular(out, in);
		break;
	}
}
void Interleaver::deinterleave(double* out, double* in) {
	switch (intLeavType) {
	case NONE:
		memcpy(out, in, txCodeLen * sizeof(double));
		break;
	case PERMUTE:
	case RANDOM:
		invPermutation(out, in);
		break;
	case BLOCK:
		invBlock(out, in);
		break;
	case TRIANGULAR:
		invTriangular(out, in);
		break;
	}
}


// square type
void Interleaver::block(int* out, int* in) {
	int in_idx = 0;
	for (int row = 0; row < P; row++) {
		for (int col = 0; col < P; col++) {
			if (in_idx < txCodeLen) {
				codeRegister[row][col] = in[in_idx];
				cellActive[row][col] = true;
				in_idx++;
			}
			else
				cellActive[row][col] = false;
		}
	}

	in_idx = 0;
	for (int col = 0; col < P; col++) {
		for (int row = 0; row < P; row++) {
			if (cellActive[row][col]) {
				out[in_idx] = codeRegister[row][col];
				in_idx++;
			}
		}
	}
}
/*
// Rectangular type
void Interleaver::block(int* out, int* in) {
	int in_idx = 0;
	for (int row = 0; row < P; row++) {
		for (int col = 0; col < nModBits; col++) {
			if (in_idx < txCodeLen) {
				codeRegister[row][col] = in[in_idx];
				cellActive[row][col] = true;
				in_idx++;
			}
			else
				cellActive[row][col] = false;
		}
	}

	in_idx = 0;
	for (int col = 0; col < nModBits; col++) {
		for (int row = 0; row < P; row++) {
			if (cellActive[row][col]) {
				out[in_idx] = codeRegister[row][col];
				in_idx++;
			}
		}
	}
}
*/

// square type
void Interleaver::invBlock(double* out, double* in) {
	int in_idx = 0;
	for (int col = 0; col < P; col++) {
		for (int row = 0; row < P; row++) {
			if (cellActive[row][col]) {
				signalRegister[row][col] = in[in_idx];
				in_idx++;
			}
		}
	}

	in_idx = 0;
	for (int row = 0; row < P; row++) {
		for (int col = 0; col < P; col++) {
			if (cellActive[row][col]) {
				out[in_idx] = signalRegister[row][col];
				in_idx++;
			}
		}
	}
}
/*
// Rectangular type
void Interleaver::invBlock(double* out, double* in) {
	int in_idx = 0;
	for (int col = 0; col < nModBits; col++) {
		for (int row = 0; row < P; row++) {
			if (cellActive[row][col]) {
				signalRegister[row][col] = in[in_idx];
				in_idx++;
			}
		}
	}

	in_idx = 0;
	for (int row = 0; row < P; row++) {
		for (int col = 0; col < nModBits; col++) {
			if (cellActive[row][col]) {
				out[in_idx] = signalRegister[row][col];
				in_idx++;
			}
		}
	}
}
*/
void Interleaver::triangular(int* out, int* in) {
	int bitIdx = 0;

	// Insert codeword to interleaver
	for (int row=0; row < P; row++) {
		for (int col = 0; col < P - row; col++) { // row i의 공간: 길이 P - row
			if (bitIdx < txCodeLen) {
				codeRegister[row][col] = in[bitIdx];
				cellActive[row][col] = true;
				bitIdx++;
			}
			else {
				cellActive[row][col] = false;
			}
		}
	}

	// Acquire interleaver output
	bitIdx = 0;

	for (int col = 0; col < P; col++) {
		for (int row = 0; row < P - col; row++) {
			if (cellActive[row][col]) {
				out[bitIdx] = codeRegister[row][col];
				bitIdx++;
			}
		}
	}
}
void Interleaver::invTriangular(double* out, double* in) {
	int bitIdx = 0;
	for (int col = 0; col < P; col++) {
		for (int row = 0; row < P - col; row++) {
			if (cellActive[row][col]) {
				signalRegister[row][col] = in[bitIdx];
				bitIdx++;
			}
		}
	}

	bitIdx = 0;
	for (int row = 0; row < P; row++) {
		for (int col = 0; col < P - row; col++) {
			if (cellActive[row][col]) {
				out[bitIdx] = signalRegister[row][col];
				bitIdx++;
			}
		}
	}
}

void Interleaver::permutation(int* out, int* in) {
	switch (intLeavType) {
	case RANDOM:
	{
		for (int idx = 0; idx < txCodeLen; idx++)
			out[idx] = in[mapping[idx]];
	}
	break;
	case PERMUTE:
	{
		// Fill in the punctured or shortened bit as -1.
		int blankCursor = 0, dataCursor = 0;
		for (int idx = 0; idx < txCodeLen + nPunc; idx++) {
			if (blankCursor < nPunc) {
				if (idx == invalidIdx_beforeInt[blankCursor]) {
					blankCursor++;
					bitIn_buffer[idx] = -1;
					continue;
				}
			}

			bitIn_buffer[idx] = in[dataCursor++];
		}

		// Interleave
		for (int idx = 0; idx < txCodeLen + nPunc; idx++)
			bitOut_buffer[idx] = bitIn_buffer[mapping[idx]];

		// Punctured or shortened bit exclusion.
		int outIdx = 0, delIdx = 0;
		for (int idx = 0; idx < txCodeLen + nPunc; idx++) {
			if (bitOut_buffer[idx] == -1) {
				invalidIdx_afterInt[delIdx++] = idx;
				continue;
			}
			out[outIdx++] = bitOut_buffer[idx];
		}
	}
	break;
	}
}
void Interleaver::invPermutation(double* out, double* in) {
	switch (intLeavType) {
	case RANDOM:
	{
		for (int idx = 0; idx < txCodeLen; idx++)
			out[mapping[idx]] = in[idx];
	}
	break;
	case PERMUTE:
	{
		// Fill in the removed location as negative max integer.
		int inIdx = 0, delIdx = 0;
		for (int idx = 0; idx < txCodeLen + nPunc; idx++) {
			if (delIdx < nPunc) {
				if (idx == invalidIdx_afterInt[delIdx]) {
					sigIn_buffer[idx] = DBL_MIN; // 음의 최대값
					delIdx++;
				}
				else {
					sigIn_buffer[idx] = in[inIdx];
					inIdx++;
				}
			}
			else {
				sigIn_buffer[idx] = in[inIdx];
				inIdx++;
			}
		}

		// Deinterleave
		for (int idx = 0; idx < txCodeLen + nPunc; idx++)
			sigOut_buffer[mapping[idx]] = sigIn_buffer[idx];

		int outIdx = 0;
		for (int idx = 0; idx < txCodeLen + nPunc; idx++) {
			if (sigOut_buffer[idx] == DBL_MIN)
				continue;

			out[outIdx++] = sigOut_buffer[idx];
		}
	}
	break;
	}
}