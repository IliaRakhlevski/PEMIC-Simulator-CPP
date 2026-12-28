#include "DataOperation.h"


DataOperation::DataOperation(int valueMBR, int valueA) : mbr(valueMBR), a(valueA)
{
  dataMBR.setNumber(mbr);
  dataA.setNumber(a);
}


// O is set if the exact result does not fit into the register
void DataOperation::finish(int64_t exactResult, int carry)
{
  result.updateNumber();

  Z = result.getNumber() == 0 ? 1 : 0;
  O = exactResult < Word::MIN_NUMBER || exactResult > Word::MAX_NUMBER ? 1 : 0;
  C = carry;
  S = result.getBits()[result.getSignBit()];
}


void DataOperation::operationSHL()
{
  for (int i = Word::SIZE - 1; i > 0; i--)
    result.getBits()[i] = dataA.getBits()[i - 1];
  result.getBits()[0] = 0;

  finish(int64_t{ a } * 2, dataA.getBits()[dataA.getSignBit()]);
}


void DataOperation::operationAND()
{
  for (int i = 0; i < Word::SIZE; i++)
    result.getBits()[i] = dataA.getBits()[i] & dataMBR.getBits()[i];

  finish(0, 0);
}


void DataOperation::operationOR()
{
  for (int i = 0; i < Word::SIZE; i++)
    result.getBits()[i] = dataA.getBits()[i] | dataMBR.getBits()[i];

  finish(0, 0);
}


// CMP is SUB whose result is not copied to A
void DataOperation::operationCMP()
{
  operationSUB();
}


void DataOperation::operationADD()
{
  int carry = 0;
  for (int i = 0; i < Word::SIZE; i++)
  {
    const int sum = dataA.getBits()[i] + dataMBR.getBits()[i] + carry;
    result.getBits()[i] = sum % 2;
    carry = sum / 2;
  }

  finish(int64_t{ a } + mbr, carry);
}


void DataOperation::operationSUB()
{
  int borrow = 0;
  for (int i = 0; i < Word::SIZE; i++)
  {
    int difference = dataA.getBits()[i] - dataMBR.getBits()[i] - borrow;
    borrow = difference < 0 ? 1 : 0;
    if (borrow == 1)
      difference += 2;              // 1 borrowed from the next bit
    result.getBits()[i] = static_cast<uint8_t>(difference);
  }

  finish(int64_t{ a } - mbr, borrow);
}
