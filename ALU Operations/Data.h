#pragma once
#include <cstdint>
#include <string>
#include <vector>
using namespace std;

typedef unsigned short ushort;

class Data
{
	bool IfUnsigned;        // indicates if the value is unsigned number
    string sbits;			// string contains values of bits[]
	vector<uint8_t> bits;		// array of 1,0 
	uint8_t LengthReg;			// number of bits in register
	int number;             // value of register (number)
	int sign_bit;           // index of sign bit - last bit
	int MinVal, MaxVal;     // minimal and maximal values

public:
	void ClearBits(ushort start, ushort end);
	void SetNumber(int num);
	vector<uint8_t>& GetBits();
	void Update();
	int GetNumber();
	void ConvertToString();
	void InvertNumber();
	void ClearBits();
	void GetBitsFromNumber();
	void GetNumberFromBits();
	int getSignBit() { return sign_bit; }
	string getBitsString();

	Data(uint8_t length, bool _unsigned);
	virtual ~Data();
};
