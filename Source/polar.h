/*
	rate matching 구현 완벽하지 않음. 추후 설계 필요
*/

#ifndef _POLAR_H_
#define _POLAR_H_

#include <iostream>

#include "complex.h"
#include "stack.h"
#include "sort.hpp"
#include "crc.h"
#include "timecalc.h"
#include "param.h"


#define		mMAX		20
#define		LMAX		1024
#define		LLRMAX		100.
#define		N_MAX		2048

class POLAR {
private:
	// code parameters
	int codeLen; // codeword length
	int dimension; // message length
	int nCRC; // CRC type
	int L, m; // list size, layer upper bound

// rate matching
	int rateMatch_option; // rate matching option
	int nPunc; // # of puncturing bit
	int nRep; // # of repetition bit

// code construction
	int* blankLoc; // Puncturing or shortening location
	//int* shortVec; // shortening bit locations
	//int* puncVec; // puncturing bit locations
	int* frozenBits; // frozen bit list

// Encoding
	int* infoCRCBits; // CRC codeword

// Decoding
	Stack inactivePathIndices; // Stores usable(inactive) path indices.
	Stack inactiveArrayIndices[mMAX]; // Stores usable(inactive) array indices in each synthesis layer.
	bool activePath[LMAX]; // path validity indicator
	int pathIndexToArrayIndex[mMAX][LMAX]; // path number to array index temporary library
	int arrayReferenceCount[mMAX][LMAX]; // # of path referencing
	int** arrayPointerC[mMAX][LMAX]; // bit register for re-encoding (describes each estimated cadidate & each layer)
	int** C[mMAX]; // bit register for re-encoding (for single candidate)

// reliability values
	double* arrayPointerLLR[mMAX][LMAX]; // LLR update process storage - Stores LLRs at all layers (lambda) for every estimated candidate (l); lambda <= m, l <= L
	double* LLR[mMAX]; // LLR update process storage for a single candidate - To reduce memory manage complexity, memories for all layers are allocated.
	double** P[LMAX]; // Path metric
	double** invP[LMAX]; // Path metric^(-1)

	double** probForks;
	bool** contForks;

	// decoded sequences
	int** infoEstVec; // decoded info bits sequence
	int** uEstVec; // decoded polar codeword

// CRC object declaration (for CRC encoding / decoding)
	CRC mCRC;

	// unknown
	int rep_flag;




	// ########## Member functions ##########

	// Parameter control functions
public:
	bool InitializeParameters(Param p, char* CRCsetting);
	void CloseParameters();

	// code construction
public:
	void codeConstruction(char* chIndexFile, char* shortIndexFile); // setTest, bubble_int 함수 사용


// Encoder
public:
	void PolarEncoder(int* codeword, int* uVec, int* message);
	void KroneckerTransform(int* out, int* in);

	// Update in progress
	void Encoder(int* message, int* uVec, int* codeword);
	void SynthesisBlock(int* out, int* in, int size);


	// rate matching
public:
	void Puncturing(int* outVec, int* inVec);
	void InvPuncturing(double* outVec, double* inVec);


	// decoder
public:
	// top level functions
	bool OpSCLDecoder(int* eCodeword, double* inllrVec);
	bool SubopSCLDecoder(int* eCodeword, double* inllrVec);

	// mid level functions
private:
	inline void ContinuePathsFrozenBit(int phi); // Estimate frozen bits
	inline void ContinuePathsUnfrozenBit(int phi, int infoIndex); // Estimate info bits (for l paths)
	inline void ContinuePathsUnfrozenBit_sub(int phi, int infoIndex); // Estimate info bits (for l paths)

	int FindMostProbablePath(bool& crcPassFlag);

	// low level functions
private:
	void InitializedDataStructures();
	int AssignInitialPath();
	int ClonePath(int l, int phi, int infoIndex);
	void KillPath(int l);

	inline double* GetArrayPointerLLR(int lambda, int l); // Calls LLR memory
	inline int** GetArrayPointerC(int lambda, int l); // Calls estimated bit memory

	inline void RecursivelyCalcLLR(int lambda, int phi); // // ch. LLR to split ch. LLR (optimal)
	inline void RecursivelyCalcLLR_sub(int lambda, int phi); // ch. LLR to split ch. LLR (suboptimals)
	inline void RecursivelyUpdateC(int lambda, int phi); // re-encoding function for u hat

	void CalcPathMetric(int phi, int infoIndex); // path metric update
	void CalcPathMetric_sub(int phi, int infoIndex);

	inline bool PathIndexInactive(int l); // path validity checking function


// etc
public:
	POLAR();
	~POLAR();

	void ExtractMsg(int* out, int* in);
	void TransfX2U(int* out, int* in);

	int SetTest(int* Set, int Size, int Var);

	FILE* recLayerLLR;
};



#endif