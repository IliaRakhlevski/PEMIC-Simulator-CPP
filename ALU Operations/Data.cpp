#include "Data.h"
#include <math.h>


Data::Data(uint8_t length, bool _unsigned)
{
	IfUnsigned = _unsigned;	
	bits.resize(length);
	LengthReg = length;
	number = 0;
	sign_bit = length - 1;
	if (!IfUnsigned) // signed number 
	{
		MaxVal = (int)(pow(2, length) / 2) - 1;
		MinVal = -(int)(pow(2, length) / 2);
	}
	else // unsigned
	{
		MinVal = 0;
		MaxVal = (int)(pow(2, length)) - 1;
	}
}

// set some bits to 0
void Data::ClearBits(ushort start, ushort end)
{
	if (start > sign_bit || end > sign_bit) return;
	for (ushort i = start; i <= end; i++)
		bits[i] = 0;
	GetNumberFromBits();
}

// set number in container
void Data::SetNumber(int num)
{
	if (num >= MinVal && num <= MaxVal)
	{
		number = num;
		GetBitsFromNumber();
		ConvertToString();
	}
}

// return bits - binary presentation of number 
vector<uint8_t>& Data::GetBits()
{
	return bits;
}

// update container:
// get number from bits and convert it to string
void Data::Update()
{
	GetNumberFromBits();
	ConvertToString();
}

// return number 
int Data::GetNumber()
{
	return number;
}


// convert bits to string
void Data::ConvertToString()
{
	sbits = "";
	for (int i = sign_bit; i >= 0; i--)
	{
		if (bits[i] == 0)
			sbits += "0";
		else
			sbits += "1";
	}
}

string Data::getBitsString()
{
	return sbits;
}

// change sign of number
void Data::InvertNumber()
{
	int i;

	if (IfUnsigned) return; // this function for signed numbers only

	for (i = 0; i <= sign_bit; i++)
	{
		if (bits[i] == 0) { continue; }
		else if (bits[i] == 1)
		{
			break;
		}
	}
	i++;

	for (; i <= sign_bit; i++)
	{
		if (bits[i] == 0)
			bits[i] = 1;
		else if (bits[i] == 1)
		{
			bits[i] = 0;
		}
	}

} // InvertNumber()


// set all the bits to 0
void Data::ClearBits()
{
	for (ushort i = 0; i <= sign_bit; i++)
	{
		bits[i] = 0;
	}
}


// convert number to array of bits
void Data::GetBitsFromNumber()
{
	int num = 0;
	if (number < 0)
		num = -(number);
	else
		num = number;

	ClearBits();
	int i = 0;
	while (true)
	{
		bits[i] = (uint8_t)(num % 2);
		num = num / 2;
		i++;
		if (num == 0) break;
	}

	if (number < 0) InvertNumber();
}


// get number from array of bits
void Data::GetNumberFromBits()
{
	bool IfNegativ = false;
	if (bits[sign_bit] == 1 && IfUnsigned == false)  // signed negative number
	{
		IfNegativ = true;
		InvertNumber();
	}

	int num_of_bits;

	if (IfUnsigned)
		num_of_bits = sign_bit + 1;
	else
		num_of_bits = sign_bit;
	number = 0;
	for (int i = 0; i < num_of_bits; i++)
	{
		number += (bits[i] * ((int)pow(2, i)));
	}

	if (IfNegativ)
	{
		InvertNumber();
		number = number * (-1);
		if (number == 0)
			number = MinVal;
	}
}




Data::~Data()
{
}
