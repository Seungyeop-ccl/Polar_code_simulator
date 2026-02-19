#include "polar.h"


// ##### macros #####
#define Sign(n) ((n) >= 0 ? 1 : -1)


// ##### Parameter control functions #####
// top level functions
bool POLAR::InitializeParameters(Param p, char* CRCsetting) {
	register int max;
	register char	chIndexFile[50] = "\0", shortIndexFile[50] = "\0";
	char discard[200];

	// Load parameter settings.
	{
		codeLen = p.codeLen;
		dimension = p.dimension;
		L = p.listSize;
		nCRC = p.nCRC;
		nPunc = p.nPunc;
		rateMatch_option = p.rateMatch_option;
		rep_flag = p.rep_flag;
	}

	// 입력 값 에러 시 알림 후 종료
	if (dimension + nCRC >= codeLen) {
		printf("CRC 범위 초과!\n");
		return false;
	}

	// CRC setting
	if (nCRC > 0)
		mCRC.Init(nCRC, CRCsetting);

	m = (int)log2((double)codeLen); // 채널 합성 계층의 수

	// Condition for Repetition - 정정 필요함
	if (codeLen > N_MAX) {
		nRep = codeLen - nPunc - N_MAX;
		codeLen = N_MAX;
		m = (int)log2((double)N_MAX);
		nPunc = 0;
	}
	//else if ((double)(codeLen / 2 - nPunc)/(double)(codeLen/2) < 0.1){
	else if (rep_flag == 1) {
		nRep = (codeLen / 2) - nPunc;
		codeLen = codeLen / 2;
		m = m - 1;
		nPunc = 0;
	}

	// New memory assign for class member.
	frozenBits = new int[codeLen - dimension - nCRC];
	if (nPunc > 0)
		blankLoc = new int[nPunc];

	// CRC codeword storage
	infoCRCBits = new int[dimension + nCRC];

	// List voting
	probForks = new double* [2 * L];
	for (int idx = 0; idx < 2 * L; idx++)
		probForks[idx] = new double[3];

	contForks = new bool* [L];
	for (int idx = 0; idx < L; idx++) {
		contForks[idx] = new bool[2];
		memset(contForks[idx], false, 2 * sizeof(bool));
	}

	// LLR & estimated bit storage
	for (int lambda = 0; lambda < m + 1; lambda++) {
		max = (int)pow(2., m - lambda);
		for (int s = 0; s < L; s++) {
			arrayPointerLLR[lambda][s] = new double[max];
			arrayPointerC[lambda][s] = new int* [max];
			for (int idx = 0; idx < max; idx++)
				arrayPointerC[lambda][s][idx] = new int[2];
		}
	}

	// reliability parameter storage
	for (int l = 0; l < L; l++) {
		P[l] = new double* [codeLen];
		invP[l] = new double* [codeLen];
		for (int idx = 0; idx < codeLen; idx++) {
			P[l][idx] = new double[2];
			invP[l][idx] = new double[2];
		}
	}

	// Estimated codeword & info seq storage
	infoEstVec = new int* [L];
	uEstVec = new int* [L];
	for (int idx = 0; idx < L; idx++) {
		infoEstVec[idx] = new int[dimension + nCRC];
		uEstVec[idx] = new int[codeLen];
	}

	return true;
}
void POLAR::CloseParameters() {
	int max;

	delete[] frozenBits;
	if (blankLoc)
		delete[] blankLoc;
	delete[] infoCRCBits;

	for (int lambda = 0; lambda < m + 1; lambda++) {
		max = (int)pow(2., m - lambda);
		for (int s = 0; s < L; s++) {
			delete[] arrayPointerLLR[lambda][s];
			for (int idx = 0; idx < max; idx++)
				delete[] arrayPointerC[lambda][s][idx];
			delete[] arrayPointerC[lambda][s];
		}
	}

	for (int idx = 0; idx < 2 * L; idx++)
		delete[] probForks[idx];
	delete[] probForks;

	for (int idx = 0; idx < L; idx++)
		delete[] contForks[idx];
	delete[] contForks;

	for (int l = 0; l < L; l++) {
		for (int idx = 0; idx < codeLen; idx++) {
			delete[] P[l][idx];
			delete[] invP[l][idx];
		}
		delete[] P[l];
		delete[] invP[l];
	}

	for (int idx = 0; idx < L; idx++) {
		delete[] infoEstVec[idx];
		delete[] uEstVec[idx];
	}
	delete[] infoEstVec;
	delete[] uEstVec;
}
// mid level functions
void POLAR::codeConstruction(char* chIndexFile, char* shortIndexFile) {
	register FILE* readChFile, * readShortFile;
	int frozenCnt;
	int* chIndex_unreliableOrder, * shortIndex_tmp;

	chIndex_unreliableOrder = new int[codeLen];
	shortIndex_tmp = new int[codeLen];

	fopen_s(&readChFile, chIndexFile, "r");
	fopen_s(&readShortFile, shortIndexFile, "r");

	// Load Indices for Shortening & Puncturing
	for (int i = 0; i < codeLen; i++)
		fscanf_s(readShortFile, "%d", shortIndex_tmp + i);

	if (rateMatch_option == 0) { // puncturing: frozen 위치 중 일부 전송 생략
		for (int i = 0; i < nPunc; i++)
			blankLoc[i] = shortIndex_tmp[i];
	}
	else { // shortening: info 위치 중 일부 전송 생략
		for (int i = 0; i < nPunc; i++)
			blankLoc[i] = shortIndex_tmp[codeLen - 1 - i];
	}

	bubble_ascend(blankLoc, nPunc);

	// Puncturing (or shortening) location registration into frozen.
	for (int i = 0; i < nPunc; i++)
		frozenBits[i] = blankLoc[i];

	// Frozen location registration.	
	frozenCnt = nPunc;

	for (int i = 0; i < codeLen; i++) {
		fscanf_s(readChFile, "%d", chIndex_unreliableOrder + i);

		if (!SetTest(frozenBits, nPunc, chIndex_unreliableOrder[i]))
			frozenBits[frozenCnt++] = chIndex_unreliableOrder[i];

		if (frozenCnt == (codeLen - dimension - nCRC))
			break;
	}

	bubble_ascend(frozenBits, codeLen - dimension - nCRC);

	delete[] chIndex_unreliableOrder;
	delete[] shortIndex_tmp;

	fclose(readChFile);
	fclose(readShortFile);
}



// ##### encoder #####
// Bit reversal 없는 버전으로 구현됨. 복호 알고리즘의 경우 u_1 ~ u_N 순으로 순차 복호를 수행하는데, 이게 시뮬레이션 치명적인 오류인지 확인 필요
void POLAR::PolarEncoder(int* codeword, int* uVec, int* message) {
	int frozenIndex = 0, dataIndex = 0;
	int* tmp_codeword = new int[codeLen];

	// With CRC Precoding 
	if (nCRC > 0) {
		mCRC.CRCEncoding(message, infoCRCBits, dimension);

		for (int phi = 0; phi < codeLen; phi++) {
			if (frozenBits[frozenIndex] == phi) {
				frozenIndex++;
				uVec[phi] = 0;    // Frozen value
			}
			else
				uVec[phi] = infoCRCBits[dataIndex++];
		}
	}
	// Without CRC Precoding
	else {
		for (int phi = 0; phi < codeLen; phi++) {
			if (frozenBits[frozenIndex] == phi) {
				frozenIndex++;
				uVec[phi] = 0;    // Frozen value
			}
			else
				uVec[phi] = message[dataIndex++];
		}
	}

	// Applying Kronecker Power
	KroneckerTransform(codeword, uVec);

	delete[] tmp_codeword;
}
void POLAR::KroneckerTransform(int* out, int* in) { // in: uVec, out: codeword
	memcpy(out, in, codeLen * sizeof(int));

	// For each layer
	for (int layer = m; layer > 0; layer--) {
		int blkSize = pow(2, m - layer + 1);

		// For each block
		for (int block = 0; block < pow(2, layer - 1); block++)
			for (int idx = 0; idx < blkSize / 2; idx++)
				out[idx + block * blkSize] = out[idx + block * blkSize] ^ out[idx + blkSize / 2 + block * blkSize];
	}
}



// ##### rate matching #####
// 기존에 구현된 시뮬레이터 코드는 Encoder 함수 안에 rateMatching 위치를 frozen으로 이미 정한 상태이기 때문에
// 아래 함수가 필요 없어보임. 이게 맞는지 확실하지 않으므로 rateMatching 검증 후에 추후 정정 진행할 것
void POLAR::Puncturing(int* outVec, int* inVec) {
	if (nPunc == 0) {
		memcpy(outVec, inVec, codeLen * sizeof(int));
		return;
	}

	int txIdx = 0, blankIdx = 0;
	for (int idx = 0; idx < codeLen; idx++) {
		if (idx == blankLoc[blankIdx]) {
			blankIdx++;
			continue;
		}
		outVec[txIdx++] = inVec[idx];
	}
}
void POLAR::InvPuncturing(double* outVec, double* inVec) {
	if (nPunc == 0) {
		memcpy(outVec, inVec, codeLen * sizeof(double));
		return;
	}

	int blankIdx = 0, rxIdx = 0;
	for (int idx = 0; idx < codeLen; idx++) {
		if (idx == blankLoc[blankIdx]) {
			if (rateMatch_option == 0) //  puncturing
				outVec[idx] = 0.0;
			else // shortening
				outVec[idx] = DBL_MAX; // Overflow not occurs (VS2019)

			blankIdx++;
		}
		else {
			outVec[idx] = inVec[rxIdx++];
		}
	}
}




// ##### decoder #####
// top level functions
bool POLAR::OpSCLDecoder(int* eCodeword, double* inllrVec) {
	int l, frozenIndex = 0, infoIndex = 0;
	bool crcPassFlag = false;

	// Initialization
	InitializedDataStructures();
	l = AssignInitialPath();
	LLR[0] = GetArrayPointerLLR(0, l);

	// Assign Channel LLR
	for (int beta = 0; beta < codeLen; beta++)
		LLR[0][beta] = inllrVec[beta];

	// Main loop
	for (int phi = 0; phi < codeLen; phi++) {
		RecursivelyCalcLLR(m, phi); // LLR update (ch. LLR to u bit LLR)
		CalcPathMetric(phi, infoIndex);

		if (frozenIndex < codeLen - dimension - nCRC) {
			if (frozenBits[frozenIndex] == phi) { // frozen bit estimation
				frozenIndex++;
				ContinuePathsFrozenBit(phi);
			}
			else { // info bit estimation
				ContinuePathsUnfrozenBit(phi, infoIndex);
				infoIndex++;
			}
		}
		else { // info bit estimation
			ContinuePathsUnfrozenBit(phi, infoIndex);
			infoIndex++;
		}

		// re-encoding
		if (phi % 2 == 1)
			RecursivelyUpdateC(m, phi);
	}

	// Compare the final L survived codeword candidates
	l = FindMostProbablePath(crcPassFlag);
	C[0] = GetArrayPointerC(0, l);

	for (int beta = 0; beta < codeLen; beta++)
		eCodeword[beta] = C[0][beta][0];

	return crcPassFlag;
}

bool POLAR::SubopSCLDecoder(int* eCodeword, double* inllrVec) {
	int l, frozenIndex = 0, infoIndex = 0, idx = 0;
	bool crcPassFlag = false;

	// Decoder data structure initialization
	InitializedDataStructures();
	l = AssignInitialPath();
	LLR[0] = GetArrayPointerLLR(0, l);

	// Assign Channel LLR
	for (int phi = 0; phi < codeLen; phi++)
		LLR[0][phi] = inllrVec[phi];

	// Main loop - LLR and PM calculation
	for (int phi = 0; phi < codeLen; phi++) {
		RecursivelyCalcLLR_sub(m, phi);
		CalcPathMetric_sub(phi, infoIndex);

		if (frozenIndex < codeLen - dimension - nCRC) {
			if (frozenBits[frozenIndex] == phi) { // frozen bit
				frozenIndex++;
				ContinuePathsFrozenBit(phi);
			}
			else { // info bit
				ContinuePathsUnfrozenBit_sub(phi, infoIndex);
				infoIndex++;
			}
		}
		else { // info bit
			ContinuePathsUnfrozenBit_sub(phi, infoIndex);
			infoIndex++;
		}

		// re-encoding
		if (phi % 2 == 1)
			RecursivelyUpdateC(m, phi);

	} // end of main loop (phi 증가)


	  // Return the best codeword in the list
	l = FindMostProbablePath(crcPassFlag);
	C[0] = GetArrayPointerC(0, l);

	for (int beta = 0; beta < codeLen; beta++)
		eCodeword[beta] = C[0][beta][0];

	return crcPassFlag;
}

// mid level functions
inline void POLAR::ContinuePathsFrozenBit(int phi) {
	int i = 0, cnt = 0;

	for (int l = 0; l < L; l++) {
		if (PathIndexInactive(l)) continue;
		C[m] = GetArrayPointerC(m, l);
		C[m][0][phi % 2] = 0; // frozen value of u_phi
		uEstVec[l][phi] = 0;
		cnt++;
	}
}
inline void POLAR::ContinuePathsUnfrozenBit(int phi, int infoIndex) {
	int b, i, l, rho, lPrime, nActivePath;

	i = 0;
	nActivePath = 0;

	// populate probForks
	for (l = 0; l < L; l++) {
		if (PathIndexInactive(l)) {
			probForks[2 * i][0] = -1;
			probForks[2 * i + 1][0] = -1;

			probForks[2 * i][1] = 0;
			probForks[2 * i + 1][1] = 1;

			probForks[2 * i][2] = l;
			probForks[2 * i + 1][2] = l;
		}

		else {
			probForks[2 * i][0] = invP[l][phi][0];
			probForks[2 * i + 1][0] = invP[l][phi][1];

			probForks[2 * i][1] = 0;
			probForks[2 * i + 1][1] = 1;

			probForks[2 * i][2] = l;
			probForks[2 * i + 1][2] = l;
			nActivePath = nActivePath + 2;
		}
		i = i + 1;
	}
	rho = __min(nActivePath, L);

	bubble_refValue_descend(probForks, __min(nActivePath, 2 * L), 3, 0); // invP, estimated bit, path index 의 묶음을 하나의 요소로 갖는 배열 (2차원 배열 구조)을 신뢰도 기준으로 정렬하는 것

	for (int idx = 0; idx < L; idx++)
		memset(contForks[idx], false, 2 * sizeof(bool));

	// The following is possible in O(L) time
	for (int r = 0; r < rho; r++) {
		l = (int)probForks[r][2];
		b = (int)probForks[r][1];
		contForks[l][b] = 1;
	}

	// First, kill-off non-continuing paths
	for (int l = 0; l < L; l++) {
		if (PathIndexInactive(l))
			continue;
		if (contForks[l][0] == false && contForks[l][1] == false)
			KillPath(l);
	}

	// Then, continue relevant paths, and duplicate if necessary
	for (int l = 0; l < L; l++) {
		if (PathIndexInactive(l))
			continue;

		// both forks are bad, or invalid
		if (contForks[l][0] == false && contForks[l][1] == false)
			continue;
		C[m] = GetArrayPointerC(m, l);

		// both forks are good
		if (contForks[l][0] == true && contForks[l][1] == true) {
			C[m][0][phi % 2] = 0;
			infoEstVec[l][infoIndex] = 0;
			uEstVec[l][phi] = 0;

			lPrime = ClonePath(l, phi, infoIndex);
			C[m] = GetArrayPointerC(m, lPrime);

			C[m][0][phi % 2] = 1;
			infoEstVec[lPrime][infoIndex] = 1;
			uEstVec[lPrime][phi] = 1;

			// Path Metric Update
			LLR[m] = GetArrayPointerLLR(m, l);
			P[l][phi][0] = P[l][phi - 1][uEstVec[l][phi - 1]] + log(1. + exp(-1. * LLR[m][0]));
			P[lPrime][phi][1] = P[l][phi - 1][uEstVec[l][phi - 1]] + log(1. + exp(LLR[m][0]));

			invP[l][phi][0] = pow(P[l][phi][0], -1.);
			invP[lPrime][phi][1] = pow(P[lPrime][phi][1], -1.);
		}
		// exactly one fork is good
		else {
			if (contForks[l][0] == true) {
				C[m][0][phi % 2] = 0;
				infoEstVec[l][infoIndex] = 0;
				uEstVec[l][phi] = 0;
			}
			else {
				C[m][0][phi % 2] = 1;
				infoEstVec[l][infoIndex] = 1;
				uEstVec[l][phi] = 1;
			}
		}
	}
}
inline void POLAR::ContinuePathsUnfrozenBit_sub(int phi, int infoIndex) {
	int b, i, j, l, rho, lPrime, nActivePath;

	i = 0, j = 0;
	nActivePath = 0;

	// populate probForks
	for (l = 0; l < L; l++) {
		if (PathIndexInactive(l)) { // 비활성 상태의 리스트 - 무효 정보
			probForks[2 * i][0] = -1;
			probForks[2 * i + 1][0] = -1;

			probForks[2 * i][1] = 0;
			probForks[2 * i + 1][1] = 1;

			probForks[2 * i][2] = l;
			probForks[2 * i + 1][2] = l;
		}

		else { // 활성 상태의 리스트 - 유효 정보
			probForks[2 * i][0] = invP[l][phi][0];
			probForks[2 * i + 1][0] = invP[l][phi][1];

			probForks[2 * i][1] = 0;
			probForks[2 * i + 1][1] = 1;

			probForks[2 * i][2] = l;
			probForks[2 * i + 1][2] = l;
			nActivePath = nActivePath + 2;
		}
		i = i + 1; // probForks 인덱스를 1 증가 - i와 l은 루프 사이클마다 동일한 값이 됨
	}

	rho = __min(nActivePath, L);

	bubble_refValue_descend(probForks, __min(nActivePath, 2 * L), 3, 0); // 0번째 요소를 기준으로 내림차순 정렬

	for (int idx = 0; idx < L; idx++)
		memset(contForks[idx], false, 2 * sizeof(bool));

	// L path flagging
	// The following is possible in O(L) time
	for (int r = 0; r < rho; r++) {
		l = (int)probForks[r][2];
		b = (int)probForks[r][1];
		contForks[l][b] = 1;
	}

	// First, kill-off non-continuing paths
	for (int l = 0; l < L; l++) {
		if (PathIndexInactive(l)) // invalid path
			continue;

		if (contForks[l][0] == false && contForks[l][1] == false) // Kill bad paths
			KillPath(l);
	}
	// Then, continue relevant paths, and duplicate if necessary
	for (int l = 0; l < L; l++) {
		if (PathIndexInactive(l)) // Invalid path
			continue;

		// both forks are bad
		if (contForks[l][0] == false && contForks[l][1] == false)
			continue;

		C[m] = GetArrayPointerC(m, l);

		// both forks are good
		if (contForks[l][0] == true && contForks[l][1] == true) {
			// 비트 0으로 추정
			C[m][0][phi % 2] = 0;
			infoEstVec[l][infoIndex] = 0;
			uEstVec[l][phi] = 0;

			// 비트 1로 추정
			lPrime = ClonePath(l, phi, infoIndex);
			C[m] = GetArrayPointerC(m, lPrime);

			C[m][0][phi % 2] = 1;
			infoEstVec[lPrime][infoIndex] = 1;
			uEstVec[lPrime][phi] = 1;

			// Path Metric Update
			// 경로 l의 위치가 바뀌면서 l에 할당된 경로에 대응하는 PM을 PM[l] 위치에 다시 갱신하기 위한 코드
			LLR[m] = GetArrayPointerLLR(m, l);

			// 기존의 경로 l에서 갈라진 두 경로의 PM 계산 - 0에 대한 P계산은 코드 주석처리 가능(동일한 메모리 위치에 동일한 값 기록하는 코드임)
			if (LLR[m][0] >= .0) {
				P[l][phi][0] = P[l][phi - 1][uEstVec[l][phi - 1]];
				P[lPrime][phi][1] = P[l][phi - 1][uEstVec[l][phi - 1]] + abs(LLR[m][0]); // 이 부분이 실제 경로 number 변경 시 반드시 실행되야 함
			}
			else {
				P[l][phi][0] = P[l][phi - 1][uEstVec[l][phi - 1]] + abs(LLR[m][0]);
				P[lPrime][phi][1] = P[l][phi - 1][uEstVec[l][phi - 1]];
			}

			invP[l][phi][0] = pow(P[l][phi][0], -1.);
			invP[lPrime][phi][1] = pow(P[lPrime][phi][1], -1.);
		}
		// exactly one fork is good
		else {
			if (contForks[l][0] == true) {
				C[m][0][phi % 2] = 0;
				infoEstVec[l][infoIndex] = 0;
				uEstVec[l][phi] = 0;
			}
			else {
				C[m][0][phi % 2] = 1;
				infoEstVec[l][infoIndex] = 1;
				uEstVec[l][phi] = 1;
			}
		}
	} // end of path l loop (for)
}

// 파일 전달하지 않을 경우 반드시 MetricFlag true로 전달!!!! - 안할 경우 NULL 참조 일어남
int POLAR::FindMostProbablePath(bool& crcPassFlag) {
	int		lPrime = 0;
	double	pPrime = 0;

	for (int l = 0; l < L; l++) {
		if (PathIndexInactive(l))
			continue;
		C[m] = GetArrayPointerC(m, l);

		if (nCRC > 0) {
			if (mCRC.CRCDecoding(infoEstVec[l], dimension)) {
				crcPassFlag = true; // L개 후보 중 CRC 통과하는 것이 존재한다면 true 체크
				if (pPrime < invP[l][codeLen - 1][C[m][0][1]]) {
					lPrime = l;
					pPrime = invP[l][codeLen - 1][C[m][0][1]];
				}
			}
		}
		else {
			if (pPrime < invP[l][codeLen - 1][C[m][0][1]]) {
				lPrime = l;
				pPrime = invP[l][codeLen - 1][C[m][0][1]];
			}
		}

	}

	return lPrime;
}

// low level functions
void POLAR::InitializedDataStructures() {
	// initialization of data structures
	for (int lambda = 0; lambda < m + 1; lambda++) {
		for (int s = L - 1; s >= 0; s--) {
			arrayReferenceCount[lambda][s] = 0;
			inactiveArrayIndices[lambda].Push(s);
		}
	}

	for (int l = L - 1; l >= 0; l--) {
		activePath[l] = false;
		inactivePathIndices.Push(l);
	}
}
int POLAR::AssignInitialPath() {
	int l, s;

	l = inactivePathIndices.Pop();

	activePath[l] = true;

	// Associate arrays wih path index
	for (int lambda = 0; lambda < m + 1; lambda++) {
		s = inactiveArrayIndices[lambda].Pop();
		pathIndexToArrayIndex[lambda][l] = s;
		arrayReferenceCount[lambda][s] = 1;
	}

	return l;
}
int POLAR::ClonePath(int l, int phi, int infoIndex) {
	int lPrime, s;

	lPrime = inactivePathIndices.Pop();
	activePath[lPrime] = true;

	// Make l' reference same arrays as l
	for (int lambda = 0; lambda < m + 1; lambda++) {
		s = pathIndexToArrayIndex[lambda][l];
		pathIndexToArrayIndex[lambda][lPrime] = s;
		arrayReferenceCount[lambda][s]++;
	}
	for (int lambda = 0; lambda < infoIndex; lambda++)
		infoEstVec[lPrime][lambda] = infoEstVec[l][lambda];

	for (int lambda = 0; lambda < phi; lambda++)
		uEstVec[lPrime][lambda] = uEstVec[l][lambda];

	return lPrime;
}
void POLAR::KillPath(int l) {
	int s;

	// Mark the path index l as inactive
	activePath[l] = false;
	inactivePathIndices.Push(l);

	// Disassociate arrays with path index
	for (int lambda = 0; lambda < m + 1; lambda++) {
		s = pathIndexToArrayIndex[lambda][l];
		arrayReferenceCount[lambda][s]--;

		if (arrayReferenceCount[lambda][s] == 0)
			inactiveArrayIndices[lambda].Push(s);
	}
}

inline double* POLAR::GetArrayPointerLLR(int lambda, int l) {
	int s, sPrime, betaMAX;

	betaMAX = (int)pow(2, m - lambda); // # of sub synthesized channel block

	s = pathIndexToArrayIndex[lambda][l]; // Get memory address of path l

	if (arrayReferenceCount[lambda][s] == 1)
		sPrime = s;
	else {
		sPrime = inactiveArrayIndices[lambda].Pop();

		for (int beta = 0; beta < betaMAX; beta++) {
			arrayPointerC[lambda][sPrime][beta][0] = arrayPointerC[lambda][s][beta][0];
			arrayPointerC[lambda][sPrime][beta][1] = arrayPointerC[lambda][s][beta][1];
			arrayPointerLLR[lambda][sPrime][beta] = arrayPointerLLR[lambda][s][beta];
		}
		arrayReferenceCount[lambda][s]--;
		arrayReferenceCount[lambda][sPrime] = 1;
		pathIndexToArrayIndex[lambda][l] = sPrime;
	}

	return arrayPointerLLR[lambda][sPrime];
}
inline int** POLAR::GetArrayPointerC(int lambda, int l) {
	int s, sPrime, betaMAX;

	betaMAX = (int)pow(2, m - lambda);

	s = pathIndexToArrayIndex[lambda][l];

	if (arrayReferenceCount[lambda][s] == 1)
		sPrime = s;
	else {
		sPrime = inactiveArrayIndices[lambda].Pop();

		for (int beta = 0; beta < betaMAX; beta++) {
			arrayPointerC[lambda][sPrime][beta][0] = arrayPointerC[lambda][s][beta][0];
			arrayPointerC[lambda][sPrime][beta][1] = arrayPointerC[lambda][s][beta][1];
		}
		arrayReferenceCount[lambda][s]--;
		arrayReferenceCount[lambda][sPrime] = 1;
		pathIndexToArrayIndex[lambda][l] = sPrime;
	}

	return arrayPointerC[lambda][sPrime];
}

inline void POLAR::RecursivelyCalcLLR(int lambda, int phi) {
	int		psi, uPrime, betaMAX;

	betaMAX = (int)pow(2, m - lambda);

	if (lambda == 0) return; // Stopping condition
	psi = (int)floor(phi / 2);
	// Recurse first, if needed
	if (phi % 2 == 0) RecursivelyCalcLLR(lambda - 1, psi);

	// Perform the calculation
	for (int l = 0; l < L; l++) {
		if (PathIndexInactive(l))
			continue;
		LLR[lambda] = GetArrayPointerLLR(lambda, l);
		LLR[lambda - 1] = GetArrayPointerLLR(lambda - 1, l);
		C[lambda] = GetArrayPointerC(lambda, l);

		// R. Mori & T. Tanaka, "Performance and Construction of Polar codes ~"의 LLR update 설명 참조
		// 각 비트채널의 transition prob. 으로부터 tanh 으로 표현된 LLR 수식 유도 중간 과정에서 나오는 식!!
		for (int beta = 0; beta < betaMAX; beta++) {
			// Check Node Processing
			if (phi % 2 == 0)
				//LLR[lambda][beta] = LLR[lambda - 1][beta] + log(1 + exp(-(LLR[lambda - 1][beta] + LLR[lambda - 1][beta + betaMAX]))) - log(1 + exp(LLR[lambda - 1][beta] - LLR[lambda - 1][beta + betaMAX]));
				LLR[lambda][beta] = log(1 + exp(LLR[lambda - 1][beta] + LLR[lambda - 1][beta + betaMAX])) - log(exp(LLR[lambda - 1][beta]) + exp(LLR[lambda - 1][beta + betaMAX]));
			// Variable Node Processing
			else {
				uPrime = C[lambda][beta][0];
				LLR[lambda][beta] = pow(-1.0, uPrime) * LLR[lambda - 1][beta] + LLR[lambda - 1][beta + betaMAX];
			}
		}
	}

	// normalize probabilities	
	for (int l = 0; l < L; l++) {
		if (PathIndexInactive(l))
			continue;
		LLR[lambda] = GetArrayPointerLLR(lambda, l);
		for (int beta = 0; beta < betaMAX; beta++) {
			if (LLR[lambda][beta] >= LLRMAX)
				LLR[lambda][beta] = LLRMAX;
			else if (LLR[lambda][beta] <= -LLRMAX)
				LLR[lambda][beta] = -LLRMAX;
		}
	}
}
inline void POLAR::RecursivelyCalcLLR_sub(int lambda, int phi) {
	int		psi, uPrime, betaMAX;

	betaMAX = (int)pow(2, m - lambda);

	if (lambda == 0)// Stopping condition
		return;

	psi = (int)floor(phi / 2);

	// Recurse first, if needed
	if (phi % 2 == 0) RecursivelyCalcLLR_sub(lambda - 1, psi);

	// Perform the calculation
	for (int l = 0; l < L; l++) {
		if (PathIndexInactive(l))
			continue;
		LLR[lambda] = GetArrayPointerLLR(lambda, l);
		LLR[lambda - 1] = GetArrayPointerLLR(lambda - 1, l);
		C[lambda] = GetArrayPointerC(lambda, l);

		// Samsung 기고문에 따른 설계 방법
		for (int beta = 0; beta < betaMAX; beta++) {
			// Check Node Processing
			if (phi % 2 == 0)
				LLR[lambda][beta] = Sign(LLR[lambda - 1][beta]) * Sign(LLR[lambda - 1][beta + betaMAX]) * __min(abs(LLR[lambda - 1][beta]), abs(LLR[lambda - 1][beta + betaMAX]));
			// Variable Node Processing
			else {
				uPrime = C[lambda][beta][0];
				LLR[lambda][beta] = pow(-1.0, uPrime) * LLR[lambda - 1][beta] + LLR[lambda - 1][beta + betaMAX];
			}
		}
	}

	// LLR clipping
	for (int l = 0; l < L; l++) {
		if (PathIndexInactive(l))
			continue;
		LLR[lambda] = GetArrayPointerLLR(lambda, l);
		for (int beta = 0; beta < betaMAX; beta++) {
			if (LLR[lambda][beta] >= LLRMAX)
				LLR[lambda][beta] = LLRMAX;
			else if (LLR[lambda][beta] <= -LLRMAX)
				LLR[lambda][beta] = -LLRMAX;
		}
	}
}
inline void POLAR::RecursivelyUpdateC(int lambda, int phi) {
	int psi, betaMAX;

	betaMAX = (int)pow(2, m - lambda);
	psi = (int)floor(phi / 2);

	for (int l = 0; l < L; l++) {
		if (PathIndexInactive(l))
			continue;
		C[lambda] = GetArrayPointerC(lambda, l);
		C[lambda - 1] = GetArrayPointerC(lambda - 1, l);

		for (int beta = 0; beta < betaMAX; beta++) {
			C[lambda - 1][beta][psi % 2] = C[lambda][beta][0] ^ C[lambda][beta][1];
			C[lambda - 1][beta + betaMAX][psi % 2] = C[lambda][beta][1];
		}
	}
	if (psi % 2 == 1)
		RecursivelyUpdateC(lambda - 1, psi);
}

void POLAR::CalcPathMetric(int phi, int infoIndex) {
	for (int l = 0; l < L; l++) {
		if (PathIndexInactive(l))
			continue;

		LLR[m] = GetArrayPointerLLR(m, l);

		// Calculation of Path Metric
		if (phi == 0) {
			P[l][phi][0] = log(1. + exp(-1. * LLR[m][0]));
			P[l][phi][1] = log(1. + exp(LLR[m][0]));
		}
		else {
			P[l][phi][0] = P[l][phi - 1][uEstVec[l][phi - 1]] + log(1. + exp(-1. * LLR[m][0]));
			P[l][phi][1] = P[l][phi - 1][uEstVec[l][phi - 1]] + log(1. + exp(LLR[m][0]));
		}
		invP[l][phi][0] = pow(P[l][phi][0], -1.);
		invP[l][phi][1] = pow(P[l][phi][1], -1.);
	}
}
void POLAR::CalcPathMetric_sub(int phi, int infoIndex) {
	for (int l = 0; l < L; l++) {
		if (PathIndexInactive(l))
			continue;

		LLR[m] = GetArrayPointerLLR(m, l);

		if (phi == 0) { // 맨 처음 비트에 대한 PM 계산
			if (LLR[m][0] >= .0) { // LLR positive or 0
				P[l][phi][0] = 1e-20; // 거의 0에 가까운 값
				P[l][phi][1] = abs(LLR[m][0]);
			}
			else { // LLR negative
				P[l][phi][0] = abs(LLR[m][0]);
				P[l][phi][1] = 1e-20; // 거의 0에 가까움
			}
		}
		else { // 맨 첫 비트 이후의 비트 추정에 대한 PM 계산
			if (LLR[m][0] >= .0) { // LLR positive or 0
				P[l][phi][0] = P[l][phi - 1][uEstVec[l][phi - 1]];
				P[l][phi][1] = P[l][phi - 1][uEstVec[l][phi - 1]] + abs(LLR[m][0]); // 1 선택 시 penalty 부여
			}
			else { // LLR negative
				P[l][phi][0] = P[l][phi - 1][uEstVec[l][phi - 1]] + abs(LLR[m][0]); // 0 선택 시 penalty 부여
				P[l][phi][1] = P[l][phi - 1][uEstVec[l][phi - 1]];
			}
		}

		invP[l][phi][0] = pow(P[l][phi][0], -1.);
		invP[l][phi][1] = pow(P[l][phi][1], -1.);
	}
}

inline bool POLAR::PathIndexInactive(int l) {
	if (activePath[l] == true)
		return false;
	else
		return true;
}




// etc
void POLAR::ExtractMsg(int* out, int* in) {
	int frozenIndex = 0, dataIndex = 0;

	for (int phi = 0; phi < codeLen; phi++) {
		if (frozenBits[frozenIndex] == phi)
			frozenIndex++;
		else {
			if (dataIndex < dimension)
				out[dataIndex++] = in[phi];
		}
	}
}
void POLAR::TransfX2U(int* out, int* in) {
	// Applying Kronecker Power
	KroneckerTransform(out, in);
}

// friend functitons
int POLAR::SetTest(int* Set, int Size, int Var) {

	for (int i = 0; i < Size; i++) {
		if (Set[i] == Var)
			return 1;
	}

	return 0;
}

POLAR::POLAR() {
	//fopen_s(&recLayerLLR, ".\\Results\\recLayerLLR.txt", "wt");
	blankLoc = NULL;
}
POLAR::~POLAR() {
	//fclose(recLayerLLR);
}