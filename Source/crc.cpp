#include "crc.h"

int gCRC4_ITU[] = { 1,   0,0,1,1 }; // 0x03 (max degree coeff. ignored)

int gCRC5_ITU[] = { 1,0,   1,1,1,1 }; // 0x15

int gCRC6_ITU[] = { 1,0,0,   0,0,1,1 }; // 0x03

int gCRC8_CCITT[] = { 1,   0,0,0,0,   0,1,1,1 }; // 0x07
int gCRC8_WCDMA[] = { 1,   1,0,0,1,   1,0,1,1 }; // 0x9B

int gCRC11_FlexRay[] = { 1,0,1,1,   1,0,0,0,   0,1,0,1 }; // 0x385

int gCRC12_teleCom[] = { 1,   1,0,0,0,   0,0,0,0,   1,1,1,1 }; // 0x80F

int gCRC16_CCITT[] = { 1,   0,0,0,1,   0,0,0,0,   0,0,1,0,   0,0,0,1 }; // 0x1021
int gCRC16_IBM[] = { 1,   1,0,0,0,   0,0,0,0,   0,0,0,0,   0,1,0,1 }; // 0x8005

int gCRC24_WCDMA[] = { 1,   1,0,0,0,   0,0,0,0,   0,0,0,0,   0,0,0,0,   0,1,1,0,   0,0,1,1 }; // 0x800063

int gCRC30_CDMA[] = { 1,1,0,   0,0,0,0,   0,0,1,1,   0,0,0,0,   1,0,1,1,   1,0,0,1,   1,1,0,0,   0,1,1,1 }; // 0x2030 B9C7

int gCRC32_ISO802_3[] = { 1,   0,0,0,0,   0,1,0,0,   1,1,0,0,   0,0,0,1,   0,0,0,1,   1,1,0,1,   1,0,1,1,   0,1,1,1 }; // 0x04C1 1DB7

int gCRC64_ISO[] = { 1,   0,0,0,0,   0,0,0,0,   0,0,0,0,   0,0,0,0,   0,0,0,0,   0,0,0,0,   0,0,0,0,   0,0,0,0,   0,0,0,0,   0,0,0,0,   0,0,0,0,   0,0,0,0,   0,0,0,0,   0,0,0,0,   0,0,0,1,   1,0,1,1 }; // 0x0000 0000 0000 001B


CRC::CRC() {
	paramFlag = false;

	nCRC = 0;
	g = NULL;
	checkbit = NULL;
}
// checkbit 메모리 길이 nCRC+4 범위에서 엑세스 위반 발생 짐작됨
CRC::~CRC() {
	g = NULL;
	if (checkbit)
		delete[] checkbit;
}

void CRC::Init(int numCRC, char* name) {
	if (!paramFlag) {
		int type;

		nCRC = numCRC;

		fflush(stdout); // 메모리에 기존에 있던 알 수 없는 데이터 출력 방지

		switch (nCRC) {
		case 4:
			g = gCRC4_ITU;
			strcat(name, "CRC 4 ITU: 0x03");
			break;

		case 5:
			g = gCRC5_ITU;
			strcat(name, "CRC 5 ITU: 0x15");
			break;

		case 6:
			g = gCRC6_ITU;
			strcat(name, "CRC 6 ITU: 0x03");
			break;

		case 8:
			printf("Choose generator type\n");
			printf("  1. CCITT\n");
			printf("  2. WCDMA\n");

			do {
				scanf("%d", &type);
			} while (!(type == 1 || type == 2));

			switch (type) {
			case 1:
				g = gCRC8_CCITT;
				strcat(name, "CRC 8 CCITT: 0x07");
				break;
			case 2:
				g = gCRC8_WCDMA;
				strcat(name, "CRC 8 WCDMA: 0x9B");
				break;
			}
			break;

		case 11:
			g = gCRC11_FlexRay;
			strcat(name, "CRC 11 FlexRay: 0x385");
			break;

		case 12:
			g = gCRC12_teleCom;
			strcat(name, "CRC 12 teleCom: 0x80F");
			break;

		case 16:
			printf("Choose generator type\n");
			printf("  1. CCITT\n");
			printf("  2. IBM\n");

			do {
				scanf("%d", &type);
			} while (!(type == 1 || type == 2));

			switch (type) {
			case 1:
				g = gCRC16_CCITT;
				strcat(name, "CRC 16 CCITT: 0x1021");
				break;
			case 2:
				g = gCRC16_IBM;
				strcat(name, "CRC 16 IBM: 0x8005");
				break;
			}
			break;

		case 24:
			g = gCRC24_WCDMA;
			strcat(name, "CRC 24 WCDMA: 0x80 0063");
			break;

		case 32:
			g = gCRC32_ISO802_3;
			strcat(name, "CRC 32 ISO 802.3: 0x04C1 1DB7");
			break;

		case 64:
			g = gCRC64_ISO;
			strcat(name, "CRC 64 ISO: 0x0000 0000 0000 001B");
			break;

		default:
			printf("CRC size invalid!\n");
			exit(1);
		}

		// Assign shift register; 1 bit added for temporary register (cyclic shift)
		checkbit = new int[nCRC + 1];

		paramFlag = true;
	}
}


void CRC::CRCEncoding(int* message, int* out, int messageLen) {
	// Encoding SR operation
	CRCs(message, messageLen);

	for (int i = 0; i < messageLen + nCRC; i++) {
		if (i < messageLen)
			out[i] = message[i];
		else
			out[i] = checkbit[nCRC - 1 - (i - messageLen)];
	}
}
int CRC::CRCDecoding(int* est_codeword, int messageLen) {
	int flag = 0;

	CRCs(est_codeword, messageLen);

	for (int i = 0; i < nCRC; i++)
		if (est_codeword[messageLen + i] != checkbit[nCRC - 1 - i])
			return 0;

	return 1;
}

void CRC::CRCs(int* message, int messageLen) {
	// SR reset
	memset(checkbit, 0, sizeof(int) * (nCRC + 1));

	for (int i = 0; i < messageLen; i++)
	{
		// XOR between SR bit and message bit
		checkbit[nCRC] = checkbit[nCRC - 1] ^ message[i];

		for (int j = 1; j < nCRC; j++)
		{
			if (g[j] == 1)
				checkbit[nCRC - j] = checkbit[nCRC - j - 1] ^ checkbit[nCRC];
			else
				checkbit[nCRC - j] = checkbit[nCRC - j - 1];
		}
		checkbit[0] = checkbit[nCRC];
	}
}

int CRC::Genie_CRC(int* in1, int* in2, int size) {

	int error_flag = 0;

	for (int i = 0; i < size; i++) {
		if (in1[i] != in2[i])
			error_flag = 1;

		if (error_flag == 1)
			break;
	}

	return error_flag;
}