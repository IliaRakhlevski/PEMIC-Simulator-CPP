#pragma once
#include <iostream>
#include <string>
#include "ComputerLogicElementType.h"
#include "../Utils.h"
#include "../Log.h"
#include "../Observer/Observer.h"
using namespace std;



class ComputerLogicElement : public Notifier
{
  int m_ElementType;
  string m_ElementName;
  int m_ElementId;

public:
  ComputerLogicElement(int type, const char* name, int id);
  int getElementType() const;
  int getElementID() const;
  const char* getElementName() const;
  virtual void printElement() const;
  virtual ~ComputerLogicElement();
};

