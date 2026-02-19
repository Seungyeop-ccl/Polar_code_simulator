#include "sim.h"

SIM::SIM() {
	fopen_s(&performanceFile, ".\\Results\\performance.txt", "wt");
	fopen_s(&EsN0File, ".\\Results\\EsN0.txt", "wt");

	fopen_s(&recSim, ".\\Results\\recSim.txt", "wt");
}
SIM::~SIM() {
	fclose(performanceFile);
	fclose(EsN0File);

	fclose(recSim);
}

void SIM::simulation(void) {
	static bool printFlag = false;

	//for (dimension = dimension_start; dimension <= dimension_end; dimension ++) {
	for (dimension = dimension_start; dimension <= __min(dimension_end, codeLen - nPunc - 1); dimension += dimension_step) {
		if (!Init(dimension))
			return;

		showParameters();
		if (!printFlag) {
			showParamEsN0();
			printFlag = true;
		}

		// off-line construction
		mPOLAR.codeConstruction(chIndexFile, shortIndexFile);

		// timer on
		tTimeCalc.TimeStart();
		for (EsN0_dB = simInit; EsN0_dB <= simEnd; EsN0_dB += simStep) {
			mTimeCalc.TimeStart();

			EsN0 = pow(10., EsN0_dB / 10.);
			EbN0_dB = EsN0_dB - 10. * log10(rate) - 10. * log10((double)nModBits);
			chVar = 1. / EsN0 * 0.5;

			blockError = 0;
			bitError = 0;
			nTransmission = 0;
			crcPass_nTransmission = 0;
			nFalseAlarm = 0;

			mChannel.setRayleigh(); // To avoid random generator correlation, synchronize reset timing.
			mChannel.setAWGN(chVar);
			setMessage();

			while (!(blockError == maxError || nTransmission == 1e7)) { // 복호 실패 개수 체크 시
			//while(nTransmission != 1) {
				// Generation of Random Binary Bits
				genMessage(message);


				// CRC Precoding & Polar Encoding
				mPOLAR.PolarEncoder(xVec, uVec, message);


				// Puncturing
				mPOLAR.Puncturing(xPuncVec, xVec);

				/*
				if (EsN0_dB >= 38 && (dimension == 2 || dimension == 4)) {
					fprintf(recX, "[nTransmission %d]\n", nTransmission);
					fprintf(recX, "EsN0: %.2edB\n", EsN0_dB);

					for (int idx = 0; idx < codeLen - nPunc; idx++)
						fprintf(recX, "<idx: %3d> code: %d\n", idx, xPuncVec[idx]);
				}
				*/


				// Interleaving
				mInt.interleave(intLeavVec, xPuncVec);

				/*
				if (EsN0_dB >= 38 && (dimension == 2 || dimension == 4)) {
					fprintf(recInt, "[nTransmission %d]\n", nTransmission);
					fprintf(recInt, "EsN0: %.2edB\n", EsN0_dB);

					for (int idx = 0; idx < codeLen - nPunc; idx++)
						fprintf(recInt, "<idx: %3d> code: %d\n", idx, intLeavVec[idx]);
				}
				*/
				

				// Modulation
				mMod.ModulationFrame(intLeavVec, tSignal);



				// Block Fading channel: rate matching not considered.
				switch (p.chType) {
				case 0:
					mChannel.tx_AWGN(rSignal, ch_gain, tSignal);
					break;
				case 1:
				mChannel.tx_blockFading(rSignal, ch_gain, tSignal);
					break; 
				}

				/*
				if (EsN0_dB >= 38 && (dimension == 2 || dimension == 4)) {
					fprintf(recY, "[nTransmission %d]\n", nTransmission);
					fprintf(recY, " EsN0: %.2edB\n", EsN0_dB);

					for (int idx = 0; idx < nSym; idx++)
						fprintf(recY, "<idx: %3d> rSignal: %.4e + j%.4e\n", nTransmission, rSignal[idx].getre(), rSignal[idx].getim());
				}
				*/

				// Demodulation: Need gain info!!
				mMod.DemodulationFrame(rSignal, demodLLR, ch_gain, EsN0_dB);

				/*
				// @@@@@@@ verification @@@@@@@
				fprintf(recSim, "[Demod LLR] ");
				for (int idx = 0; idx < codeLen - nPunc; idx++)
					fprintf(recSim, "_%.4e", demodLLR[idx]);
				fprintf(recSim, "\n");
				// @@@@@@@@@@@@@@@@@@@@
				*/

				// Deinterleaving
				mInt.deinterleave(punc_llrVec, demodLLR);


				// Inverse Puncturing (Punctured bits are unknown)
				mPOLAR.InvPuncturing(inllrVec, punc_llrVec);

				/*
				fprintf(LLRrec, "[nTransmission %d]\n", nTransmission);
				for (int i = 0;i < codeLen;i++)
					fprintf(LLRrec, "LLR: %6.4lf\n", inllrVec[i]);
				fprintf(LLRrec, "\n");
				*/


				// SCL Decoding
				if (decMode == 0)	// Optimal Decoding
					crcPassFlag = mPOLAR.OpSCLDecoder(xEstVec, inllrVec);
				else				// Suboptimal Decoding
					crcPassFlag = mPOLAR.SubopSCLDecoder(xEstVec, inllrVec);


				// Puncturing for Error Calculation
				mPOLAR.Puncturing(xPuncEstVec, xEstVec);


				// Error Calculation
				// 복호 실패
				if (BlockErrorCalc(xPuncEstVec, xPuncVec, codeLen - nPunc)) {
					blockError++;

					if (crcPassFlag)
						nFalseAlarm++;
				}


				mPOLAR.TransfX2U(uEstVec, xEstVec);
				mPOLAR.ExtractMsg(estMessage, uEstVec);
				bitError += BitErrorCalc(estMessage, message, dimension);

				nTransmission++;

				if (crcPassFlag)
					crcPass_nTransmission++;

				FER = (double)blockError / nTransmission;
				BER = (double)bitError / ((double)nTransmission * (double)dimension);
				//FA_Ratio = (double)nFalseAlarm / (double)nTransmission;
				FA_Ratio = (double)nFalseAlarm / (double)crcPass_nTransmission;

				if (!(nTransmission % (int)1e3))
					fprintf(stderr, "Es/N0=%5.2lf Eb/N0=%5.2lf Num_t:%7d FER:%2.3e BER:%2.3e FAR:%2.3e Error:%3d \r", \
						EsN0_dB, EbN0_dB, nTransmission, FER, BER, FA_Ratio, blockError);
			} // end of transmission repeat loop (while)

			mTimeCalc.TimeEnd();
			fprintf(stderr, "Es/N0=%5.2lf, Eb/N0=%5.2lf, Num_t:%7d, FER:%2.3e, BER:%2.3e, FAR:%2.3e ", \
				EsN0_dB, EbN0_dB, nTransmission, FER, BER, FA_Ratio);
			mTimeCalc.PrintElapsedTime();
			fprintf(performanceFile, "Es/N0=%5.2lf, Eb/N0=%5.2lf(Eb=%3.2lf),\t FER:%2.3e, BER:%2.3e, FAR:%2.3e, Error:%3d, FA:%3d\t", \
				EsN0_dB, EbN0_dB, EbN0_dB, FER, BER, FA_Ratio, blockError, nFalseAlarm);
			mTimeCalc.PrintElapsedTime(performanceFile);

			EsN0_dB_down = EsN0_dB;
			FER_down = FER;

			if (FER <= TER)
				break;

			EsN0_dB_up = EsN0_dB;
			FER_up = FER;
		} // end fo EbN0 variation loop (for)

		// Calculate target EsN0
		targetEsN0 = EsN0_dB_up + (EsN0_dB_down - EsN0_dB_up) * (log10(TER) - log10(FER_up)) / (log10(FER_down) - log10(FER_up));

		fprintf(EsN0File, " [K %d] targetEsN0: %.3lf\n", dimension, targetEsN0);

		terminate();

		printf("\n");
		fprintf(performanceFile, "\n");
	} // end of dimension variation loop (for)

	fprintf(stderr, "\n");
	fprintf(performanceFile, "\n"); 
}

void SIM::readParameters() {
	char discard[200];

	fopen_s(&parameterFile, ".\\Resource\\parameter.txt", "rt");
	if (!parameterFile) {
		printf("File open error!: parameter.txt\n");
		exit(1);
	}

	// Read parameters
	{
		fscanf(parameterFile, "%s", discard);
		fscanf(parameterFile, "%d", &p.rSeed);

		// SNR and Error count
		fscanf(parameterFile, "%s", discard);
		fscanf(parameterFile, "%lf", &p.simInit);

		fscanf(parameterFile, "%s", discard);
		fscanf(parameterFile, "%lf", &p.simEnd);

		fscanf(parameterFile, "%s", discard);
		fscanf(parameterFile, "%lf", &p.simStep);

		fscanf(parameterFile, "%s", discard);
		fscanf(parameterFile, "%d", &p.maxError);

		fscanf(parameterFile, "%s", discard);
		fscanf(parameterFile, "%lf", &p.TER);

		// channel setting
		fscanf(parameterFile, "%s", discard);
		fscanf(parameterFile, "%d", &p.chType);

		fscanf(parameterFile, "%s", discard);
		fscanf(parameterFile, "%d", &p.numBlock);

		fscanf(parameterFile, "%s", discard);
		fscanf(parameterFile, "%d", &p.intLeavType);

		// Modulation
		fscanf(parameterFile, "%s", discard);
		fscanf(parameterFile, "%d", &p.nModBits);

		// Polar & CRC setting
		fscanf(parameterFile, "%s", discard);
		fscanf(parameterFile, "%d", &p.codeLen);

		fscanf(parameterFile, "%s", discard);
		fscanf(parameterFile, "%d", &p.dimension_start);

		fscanf(parameterFile, "%s", discard);
		fscanf(parameterFile, "%d", &p.dimension_end);

		fscanf(parameterFile, "%s", discard);
		fscanf(parameterFile, "%d", &p.dimension_step);

		fscanf(parameterFile, "%s", discard);
		fscanf(parameterFile, "%d", &p.listSize);

		fscanf(parameterFile, "%s", discard);
		fscanf(parameterFile, "%d", &p.nCRC);

		fscanf(parameterFile, "%s", discard);
		fscanf(parameterFile, "%d", &p.nPunc);

		fscanf(parameterFile, "%s", discard);
		fscanf(parameterFile, "%d", &p.decMode);

		fscanf(parameterFile, "%s", discard);
		fscanf(parameterFile, "%d", &p.rateMatch_option); // puncturing, shortening 선택 옵션 (0: puncturing, 1: shortening)

		fscanf(parameterFile, "%s", discard);
		fscanf(parameterFile, "%d", &p.rep_flag);

		// Polar index set
		fscanf(parameterFile, "%s", discard);
		fscanf(parameterFile, "%s", p.chIndexFile);

		fscanf(parameterFile, "%s", discard);
		fscanf(parameterFile, "%s", p.shortIndexFile);
	}

	// Values from parameter.txt
	{
		simInit = p.simInit;
		simEnd = p.simEnd;
		simStep = p.simStep;
		maxError = p.maxError;
		TER = p.TER;

		nModBits = p.nModBits;

		codeLen = p.codeLen;
		dimension_start = p.dimension_start;
		dimension_end = p.dimension_end;
		dimension_step = p.dimension_step;
		nPunc = p.nPunc;
		decMode = p.decMode;
		rep_flg = p.rep_flag;

		strcat(chIndexFile, p.chIndexFile);
		strcat(shortIndexFile, p.shortIndexFile);
	}

	fclose(parameterFile);
}

bool SIM::Init(int dimension) {
	static bool paramFlag = false; // param setting flag

	nSym = (int)ceil((double)(codeLen - nPunc) / nModBits);
	this->dimension = dimension;
	p.dimension = dimension;

	// If failed to initialize polar setting, return false.
	if (!mPOLAR.InitializeParameters(p, CRCsetting))
		return false;

	// Params set only once.
	if (!paramFlag) {
		mChannel.Init(p);
		mInt.Init(p);
		mMod.Init(codeLen - nPunc, nSym, nModBits);
		paramFlag = true;
	}

	// Values from mPOLAR
	rate = (double)dimension / (double)(codeLen - nPunc);
	nRep = 0;

	message = new int[dimension];
	uVec = new int[codeLen];
	xVec = new int[codeLen];
	xPuncVec = new int[codeLen - nPunc];
	intLeavVec = new int[codeLen - nPunc];

	tSignal = new complex[nSym];
	rSignal = new complex[nSym];
	ch_gain = new complex[nSym];

	inllrVec = new double[codeLen];
	demodLLR = new double[codeLen - nPunc];
	punc_llrVec = new double[codeLen - nPunc];
	uEstVec = new int[codeLen];
	xEstVec = new int[codeLen];
	xPuncEstVec = new int[codeLen - nPunc];
	estMessage = new int[dimension];

	return true;
}

void SIM::terminate() {
	mPOLAR.CloseParameters();

	delete[] message;
	delete[] uVec;
	delete[] xVec;
	delete[] xPuncVec;
	delete[] intLeavVec;

	delete[] ch_gain;
	delete[] rSignal;
	delete[] tSignal;

	delete[] inllrVec;
	delete[] demodLLR;
	delete[] punc_llrVec;
	delete[] uEstVec;
	delete[] xEstVec;
	delete[] xPuncEstVec;
	delete[] estMessage;
}

void SIM::showParameters() {
	static bool clearFlag = false;
	
	if (!clearFlag) {
		system("cls");
		clearFlag = true;
	}

	printf("[CRC setting]\n");
	printf("   %s\n", CRCsetting);
	fprintf(performanceFile, "[CRC setting]\n");
	fprintf(performanceFile, "   %s\n", CRCsetting);

	// channel setting
	printf("[Channel setting]\n");
	fprintf(performanceFile, "[Channel setting]\n");

	switch (p.chType) {
	case 0:
		printf("   AWGN Ch.\n");
		fprintf(performanceFile, "   AWGN Ch.\n");
		break;
	case 1:
		printf("   Block Fading Ch. (# of ch. block: %d)\n", p.numBlock);
		fprintf(performanceFile, "   Block Fading Ch. (# of ch. block: %d)\n", p.numBlock);
		break;
	}

	int* blockLen = new int[p.numBlock];
	mChannel.getBlockLen(blockLen);
	printf("   ");
	fprintf(performanceFile, "   ");
	for (int block = 0; block < p.numBlock; block++) {
		printf("block %d len: %d / ", block, blockLen[block]);
		fprintf(performanceFile, "block %d len: %d / ", block, blockLen[block]);
	}
	printf("\n");
	fprintf(performanceFile, "\n");
	delete[] blockLen;

	printf("   Interleaver type: ");
	fprintf(performanceFile, "   Interleaver type: ");
	switch (p.intLeavType) {
	case NONE:
		printf("none");
		fprintf(performanceFile, "none");
		break;   
	case RANDOM:
		printf("random");
		fprintf(performanceFile, "random");
		break;
	case BLOCK:
		printf("block");
		fprintf(performanceFile, "block");
		break;
	case TRIANGULAR:
		printf("triangular");
		fprintf(performanceFile, "triangular");
		break;
	case PERMUTE:
		printf("permutation");
		fprintf(performanceFile, "permutation");
		break;
	}

	printf("\n");
	fprintf(performanceFile, "\n");


	// Polar setting
	printf("[Polar setting]\n");
	fprintf(performanceFile, "[Polar setting]\n");

	if (p.decMode == 0) {
		printf("   Decoding: Optimal\n");
		fprintf(performanceFile, "   Decoding: Optimal\n");
	}
	else {
		printf("   Decoding: Suboptimal\n");
		fprintf(performanceFile, "   Decoding: Suboptimal\n");
	}

	printf("   N: %d, K: %d", p.codeLen - p.nPunc, p.dimension);
	fprintf(performanceFile, "   N: %d, K: %d", p.codeLen - p.nPunc, p.dimension);

	if (p.nCRC > 0) {
		printf(", CRC-%d, L: %d\n", p.nCRC, p.listSize);
		fprintf(performanceFile, ", CRC-%d, L: %d\n", p.nCRC, p.listSize);
	}
	else {
		printf(", L: %d\n", p.listSize);
		fprintf(performanceFile, ", L: %d\n", p.listSize);
	}

	if (p.nModBits == 1) {
		printf("   BPSK");
		fprintf(performanceFile, "   BPSK");
	}
	else if (p.nModBits == 2) {
		printf("   QPSK");
		fprintf(performanceFile, "   QPSK");
	}
	else if (p.nModBits == 4) {
		printf("   16-QAM");
		fprintf(performanceFile, "   16-QAM");
	}
	else if (p.nModBits == 6) {
		printf("   64-QAM");
		fprintf(performanceFile, "   64-QAM");
	}
	else if (p.nModBits == 8) {
		printf("   256-QAM");
		fprintf(performanceFile, "   256-QAM");
	}
	else if (p.nModBits == 10) {
		printf("   1024-QAM");
		fprintf(performanceFile, "   1024-QAM");
	}

	printf("\n");
	fprintf(performanceFile, "\n");

	printf("   Construction: %s\n", p.chIndexFile);
	fprintf(performanceFile, "   Construction: %s\n", p.chIndexFile);

	if (nPunc > 0) {
		if (p.rateMatch_option == 0) {
			fprintf(stderr, "   Puncturing: %s\n", p.shortIndexFile);
			fprintf(performanceFile, "   Puncturing: %s\n", p.shortIndexFile);
		}
		else {
			fprintf(stderr, "   Shortening: %s\n", p.shortIndexFile);
			fprintf(performanceFile, "   Shortening: %s\n", p.shortIndexFile);
		}
	}

	printf("\n");
	fprintf(performanceFile, "\n");
}

void SIM::showParamEsN0() {
	fprintf(EsN0File, "[CRC setting]\n");
	fprintf(EsN0File, "   %s\n", CRCsetting);

	// channel setting
	fprintf(EsN0File, "[Channel setting]\n");

	switch (p.chType) {
	case 0:
		fprintf(EsN0File, "   AWGN Ch.\n");
		break;
	case 1:
		fprintf(EsN0File, "   Block Fading Ch. (# of ch. block: %d)\n   ", p.numBlock);
		break;
	}

	int* blockLen = new int[p.numBlock];
	mChannel.getBlockLen(blockLen);
	fprintf(EsN0File, "   ");
	for (int block = 0; block < p.numBlock; block++)
		fprintf(EsN0File, "block %d len: %d / ", block, blockLen[block]);
	fprintf(EsN0File, "\n");
	delete[] blockLen;

	fprintf(EsN0File, "   Interleaver type: ");
	switch (p.intLeavType) {
	case NONE:
		fprintf(EsN0File, "none");
		break;
	case RANDOM:
		fprintf(EsN0File, "random");
		break;
	case BLOCK:
		fprintf(EsN0File, "block");
		break;
	case TRIANGULAR:
		fprintf(EsN0File, "triangular");
		break;
	case PERMUTE:
		fprintf(EsN0File, "permutation");
		break;
	}

	fprintf(EsN0File, "\n");


	// Polar setting
	fprintf(EsN0File, "[Polar setting]\n");

	if (p.decMode == 0)
		fprintf(EsN0File, "   Decoding: Optimal\n");
	else
		fprintf(EsN0File, "   Decoding: Suboptimal\n");


	fprintf(EsN0File, "   N: %d, K_init: %d, K_end: %d", \
		p.codeLen - p.nPunc, p.dimension_start, p.dimension_end);


	if (p.nCRC > 0)
		fprintf(EsN0File, ", CRC-%d, L: %d\n", p.nCRC, p.listSize);
	else
		fprintf(EsN0File, ", L: %d\n", p.listSize);

	if (p.nModBits == 1)
		fprintf(EsN0File, "   BPSK");
	else if (p.nModBits == 2)
		fprintf(EsN0File, "   QPSK");
	else if (p.nModBits == 4)
		fprintf(EsN0File, "   16-QAM");
	else if (p.nModBits == 6)
		fprintf(EsN0File, "   64-QAM");
	else if (p.nModBits == 8)
		fprintf(EsN0File, "   256-QAM");
	else if (p.nModBits == 10)
		fprintf(EsN0File, "   1024-QAM");

	fprintf(EsN0File, "\n");

	fprintf(EsN0File, "   Construction: %s\n", p.chIndexFile);

	if (nPunc > 0) {
		if (p.rateMatch_option == 0)
			fprintf(EsN0File, "   Puncturing: %s\n", p.shortIndexFile);
		else
			fprintf(EsN0File, "   Shortening: %s\n", p.shortIndexFile);
	}

	fprintf(EsN0File, "[Target FER]\n");
	fprintf(EsN0File, "   %.3e\n", TER);

	fprintf(EsN0File, "\n");
}

void SIM::setMessage() {
	if (genMsg)
		delete genMsg;
	if (distMsg)
		delete distMsg;

	genMsg = new std::mt19937(1);
	distMsg = new std::uniform_real_distribution<>(0, 1);
}
void SIM::genMessage(int* message) {
	for (int idx = 0; idx < dimension; idx++) {
		if ((*distMsg)(*genMsg) > 0.5)
			message[idx] = 0;
		else
			message[idx] = 1;
	}
}


// error calculation
int SIM::BlockErrorCalc(int estIn[], int In[], int codeLen)
{
	int errCount = 0;

	for (int i = 0; i < codeLen; i++) {
		if (estIn[i] != In[i])
			errCount++;
	}

	return errCount;
}
int SIM::BitErrorCalc(int estIn[], int In[], int messageLen)
{
	int nbiterror = 0;

	for (int i = 0; i < messageLen; i++) {
		if (estIn[i] != In[i])
			nbiterror++;
	}

	return nbiterror;
}