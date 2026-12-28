#pragma once
#include "../Computer Logic Elements/Word.h"
#include "Data.h"


// One operation of the ALU on the values of MBR and A.
// It is performed bit by bit, the result and the flags are ready after it.
class DataOperation
{
  int mbr;
  int a;
  Data dataMBR{ Word::SIZE };
  Data dataA{ Word::SIZE };
  Data result{ Word::SIZE };

  void finish(int64_t exactResult, int carry);   // sets the flags

public:

  int Z = 0;
  int O = 0;
  int C = 0;
  int S = 0;

  DataOperation(int valueMBR, int valueA);

  void operationSHL();
  void operationAND();
  void operationOR();
  void operationCMP();
  void operationADD();
  void operationSUB();

  int getResult() const { return result.getNumber(); }
};
