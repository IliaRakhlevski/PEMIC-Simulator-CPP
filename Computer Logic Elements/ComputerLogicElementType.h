#pragma once


enum _ComputerLogicElementType_
{
  UNKNOWN,
  REGISTER,
  BUS,
  PORT,
  MEMORY,
  MEM_CELL
};

class ComputerLogicElementType
{
  static char* m_ComputerLogicElementTypeName[];
  static int m_ComputerLogicElementTypeNameArrayLen;

public:
  static char* getComputerLogicElementTypeName(int index);

};


