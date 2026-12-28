#pragma once
#include "Data.h"


class DataOperation
{
	int mbr, a, min, max;			 // values in MBR and A registers
	Data *Result, *d_mbr, *d_a;          // result of operation
	

public:

	uint8_t Z, O, C, S;					 // flags

	DataOperation(int _mbr, int _a, int _min, int _max);
	void operationSHL();
	void operationAND();
	void operationOR();
	void operationCMP();
	void operationADD();
	void operationSUB();

	Data* getResult() { return Result; }
	virtual ~DataOperation();
};

