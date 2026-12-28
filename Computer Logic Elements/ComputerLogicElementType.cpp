#include "ComputerLogicElementType.h"

const char* ComputerLogicElementType::m_ComputerLogicElementTypeName[] =
{
  "Unknown",
  "Register",
  "Bus",
  "Port",
  "Memory",
  "Memory Cell"
};

int ComputerLogicElementType::m_ComputerLogicElementTypeNameArrayLen = sizeof(ComputerLogicElementType::m_ComputerLogicElementTypeName) /
sizeof(ComputerLogicElementType::m_ComputerLogicElementTypeName[0]);


const char* ComputerLogicElementType::getComputerLogicElementTypeName(int index)
{
  if (index < 0 || index > m_ComputerLogicElementTypeNameArrayLen - 1)
    return m_ComputerLogicElementTypeName[0];
  return m_ComputerLogicElementTypeName[index];
}