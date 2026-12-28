#pragma once
#include <string>
#include <vector>
using namespace std;

typedef unsigned char byte;
typedef unsigned short ushort;

class Data
{
	bool IfUnsigned;        // indicates if the value is unsigned number
    string sbits;			// string contains values of bits[]
	vector<byte> bits;		// array of 1,0 
	byte LengthReg;			// number of bits in register
	int number;             // value of register (number)
	int sign_bit;           // index of sign bit - last bit
	int MinVal, MaxVal;     // minimal and maximal values

public:
	void ClearBits(ushort start, ushort end);
	void SetNumber(int num);
	vector<byte>& GetBits();
	void Update();
	int GetNumber();
	void ConvertToString();
	void InvertNumber();
	void ClearBits();
	void GetBitsFromNumber();
	void GetNumberFromBits();
	int getSignBit() { return sign_bit; }
	string getBitsString();

	Data(byte length, bool _unsigned);
	virtual ~Data();
};
