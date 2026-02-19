#ifndef _MOD_H
#define _MOD_H

#include <iostream> 
#include "memory.h"
#include "complex.h"

const double maxLLR = 30.;

class MOD {
public:
	int nModBits;
	int txCodeLen;
	int nSymbol;
	
	int* paddedWord;
	double* paddedLLR;

	MOD();
	~MOD();

	void Init(int txCodeLen, int nSymbol, int nModBits);

	// modulation
	void ModulationFrame(int* txSequence, complex* symbolOutput);
	complex Modulation(int* txSequence);
	complex ModBPSK(int* txSequence);
	complex ModQPSK(int* txSequence);
	complex Mod16QAM(int* txSequence);
	complex Mod64QAM(int* txSequence);
	complex Mod256QAM(int* txSequence);
	complex Mod1024QAM(int* txSequence);


	// demodulation
	void DemodulationFrame(complex* receivedSig, double* LLRoutput, complex* chGain, double SNR);
	void DemodBPSK(complex* rSymbol, double* LLRoutput, complex* chGain, double scaling);
	void DemodQPSK(complex* rSymbol, double* LLRoutput, complex* chGain, double scaling);
	void Demod16QAM(complex* rSymbol, double* LLRoutput, complex* chGain, double scaling);
	void Demod64QAM(complex* rSymbol, double* LLRoutput, complex* chGain, double scaling);
	void Demod256QAM(complex* rSymbol, double* LLRoutput, complex* chGain, double scaling);
	void Demod1024QAM(complex* rSymbol, double* LLRoutput, complex* chGain, double scaling);

	// scrambling
	void Scrambling(int* in, int* out, int codeLen);
	void Descrambling(double* in, double* out, int codeLen);
};

#endif