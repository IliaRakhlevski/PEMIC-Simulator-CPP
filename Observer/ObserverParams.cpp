#include "ObserverParams.h"

const char* ObserverParams::m_ActionTypeName[] =
{
  { "SET_VALUE" },
  { "GET_VALUE" },
  { "CLEAR_VALUE" },
  { "SET_STRING" }
};

int ObserverParams::m_ActionTypeNameLen = sizeof(ObserverParams::m_ActionTypeName) /
sizeof(ObserverParams::m_ActionTypeName[0]);


const char* ObserverParams::getActionTypeName(int index)
{
  if (index < 0 || index > m_ActionTypeNameLen - 1)
    return m_ActionTypeName[0];
  return m_ActionTypeName[index];
}