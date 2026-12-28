#pragma once
#include <string>

enum { SET_VALUE, GET_VALUE, CLEAR_VALUE, SET_STRING };

enum { BUFFER_VALUE, CURRENT_OPER_STRING, INT_VAL };


class ComputerLogicBuffer;
class ComputerLogicINTReg;


class ObserverParams
{
  static char* m_ActionTypeName[];

public:

  int type;
  ObserverParams(int _type) : type(_type) {}
  static char* getActionTypeName(int index);
  static int ObserverParams::m_ActionTypeNameLen;
  virtual ~ObserverParams() {}
};


class ObserverParamsBufferChanges : public ObserverParams
{
public:

  ComputerLogicBuffer *element;
  int action;

  ObserverParamsBufferChanges(int _action, ComputerLogicBuffer *_element) : ObserverParams(BUFFER_VALUE), action(_action), element(_element) {}
  ~ObserverParamsBufferChanges() {}
};


class ObserverParamsCurrentString : public ObserverParams
{
public:

  std::string currentOperString;

  ObserverParamsCurrentString(std::string _str) : ObserverParams(CURRENT_OPER_STRING), currentOperString(_str) {}
  ~ObserverParamsCurrentString() {}
};


class ObserverParamsBitValue : public ObserverParams
{
public:

  ComputerLogicINTReg *element;
  bool bitVal;

  ObserverParamsBitValue(int ind, bool _val, ComputerLogicINTReg *_element) : ObserverParams(INT_VAL), bitVal(_val), element(_element) {}
  ~ObserverParamsBitValue() {}
};


