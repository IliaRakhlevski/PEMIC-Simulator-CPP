#pragma once
#include <cstdint>
#include <vector>
using namespace std;

typedef unsigned short ushort;

class Data
{
	vector<uint8_t> bits;		// array of 1,0 
	uint8_t LengthReg;			// number of bits in register
	int number;             // value of register (number)
	int sign_bit;           // index of sign bit - last bit
	int MinVal, MaxVal;     // minimal and maximal values

public:
	void ClearBits(ushort start, ushort end);
	void SetNumber(int num);
	vector<uint8_t>& GetBits();
	int GetNumber();
	void InvertNumber();
	void ClearBits();
	void GetBitsFromNumber();
	void GetNumberFromBits();
	int getSignBit() { return sign_bit; }

	Data(uint8_t length);
};
