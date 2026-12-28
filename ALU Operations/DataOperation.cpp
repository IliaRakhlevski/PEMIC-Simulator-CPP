#include "DataOperation.h"


DataOperation::DataOperation(int _mbr, int _a, int _min, int _max)
{
	Result = new Data(24, false);
	mbr = _mbr;
	a = _a;
	min = _min;
	max = _max;
}


// SHL operation
void DataOperation::operationSHL()
{
	d_a = new Data(24, false);
	d_a->SetNumber(a);
	vector<uint8_t> &res_bits = Result->GetBits();
	Z = 1;

	for (ushort i = 23; i > 0; i--)
	{
		res_bits[i] = (uint8_t)((uint8_t)d_a->GetBits()[i - 1]);
		if (res_bits[i] == 1) Z = 0;
	}
	res_bits[0] = 0;

	// set overflow flag
	if ((a * 2) > max || (a * 2) < min)
		O = 1;
	else
		O = 0;

	// set carry flag
	C = d_a->GetBits()[23];

	// set sign flag
	S = Result->GetBits()[Result->getSignBit() - 1];

	delete d_a;	
}


// AND operation
void DataOperation::operationAND()
{
	d_a = new Data(24, false);
	d_mbr = new Data(24, false);

	d_a->SetNumber(a);
	d_mbr->SetNumber(mbr);
	vector<uint8_t> &res_bits = Result->GetBits();
	Z = 1;

	for (ushort i = 0; i < 24; i++)
	{
		res_bits[i] = (uint8_t)((uint8_t)d_a->GetBits()[i] & (uint8_t)d_mbr->GetBits()[i]);
		if (res_bits[i] == 1) Z = 0;
	}

	// set overflow flag
	O = 0;

	// set carry flag
	C = 0;

	// set sign flag
	S = Result->GetBits()[Result->getSignBit() - 1];

	delete d_a;
	delete d_mbr;
}


// OR operation
void DataOperation::operationOR()
{
	d_a = new Data(24, false);
	d_mbr = new Data(24, false);

	d_a->SetNumber(a);
	d_mbr->SetNumber(mbr);
	vector<uint8_t> &res_bits = Result->GetBits();
	Z = 1;

	for (ushort i = 0; i < 24; i++)
	{
		res_bits[i] = (uint8_t)((uint8_t)d_a->GetBits()[i] | (uint8_t)d_mbr->GetBits()[i]);
		if (res_bits[i] == 1) Z = 0;
	}

	// set overflow flag
	O = 0;

	// set carry flag
	C = 0;

	// set sign flag
	S = Result->GetBits()[Result->getSignBit() - 1];

	delete d_a;
	delete d_mbr;
}

// CMP comparing operation
void DataOperation::operationCMP()
{
	operationSUB();
}


// ADD adding operation
void DataOperation::operationADD()
{
	uint8_t carry = 0;
	d_a = new Data(24, false);
	d_mbr = new Data(24, false);

	d_a->SetNumber(a);
	d_mbr->SetNumber(mbr);
	vector<uint8_t> &res_bits = Result->GetBits();
	Z = 1;

	for (ushort i = 0; i < 24; i++)
	{
		uint8_t r = (uint8_t)((uint8_t)d_a->GetBits()[i] + (uint8_t)d_mbr->GetBits()[i] + carry);
		if (r == 0 || r == 1)
		{
			res_bits[i] = r;
			carry = 0;
			if (r == 1)
				Z = 0;
		}
		else if (r == 2)
		{
			res_bits[i] = 0;
			carry = 1;
		}
		else if (r == 3)
		{
			res_bits[i] = 1;
			carry = 1;
			Z = 0;
		}
	}

	// set overflow flag
	if ((a + mbr) > max || (a + mbr) < min)
		O = 1;
	else
		O = 0;

	// set carry flag
	C = carry;

	// set sign flag
	S = Result->GetBits()[Result->getSignBit() - 1];

	delete d_a;
	delete d_mbr;
}


// SUB subtract operation
void DataOperation::operationSUB()
{
	uint8_t carry = 0;
	d_a = new Data(24, false);
	d_mbr = new Data(24, false);

	d_a->SetNumber(a);
	d_mbr->SetNumber(mbr);
	vector<uint8_t> &res_bits = Result->GetBits();
	Z = 1;

	for (ushort i = 0; i < 24; i++)
	{
		uint8_t r = (uint8_t)((uint8_t)d_a->GetBits()[i] - (uint8_t)d_mbr->GetBits()[i]);
		if (r == 1 || r == 0)
		{
			res_bits[i] = r;
			if (r == 1)
				Z = 0;
		}
		else
		{
			ushort j = (ushort)(i + 1);

			while (true)
			{
				if (j == 24)
				{
					res_bits[j - 1] = 0;
					carry = 1;
					break;
				}
				if (d_a->GetBits()[j] == 1)
				{
					d_a->GetBits()[j] = 0;
					break;
				}
				else
				{
					d_a->GetBits()[j++] = 1;
				}

			} // end while
			res_bits[i] = 1;
			Z = 0;
		}
	}  // end for


	// set overflow flag
	if ((a - mbr) > max || (a - mbr) < min)
		O = 1;
	else
		O = 0;

	// set carry flag
	C = carry;

	// set sign flag
	S = Result->GetBits()[Result->getSignBit() - 1];

	delete d_a;
	delete d_mbr;
}


DataOperation::~DataOperation()
{
	delete Result;
}
