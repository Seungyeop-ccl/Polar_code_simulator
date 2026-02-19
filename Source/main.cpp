/*
    simulator 특이사항
	 - 블록 인터리버 규격을 P by nModBits 직사각형으로 정의하였음
*/
#include <iostream>

#include "sim.h"

int main()
{
	SIM sim;

	sim.readParameters();
	sim.simulation();

	printf("\nInsert Enter key to finish.\n");
	while (getchar() != '\n');

	return 0;
}