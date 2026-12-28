#pragma once
#include <iostream>
#include <string>
#include "ComputerLogicElementType.h"
#include "../Utils.h"
#include "../Log.h"
#include "../Observer/Notifier.h"
using namespace std;



class ComputerLogicElement
{
  const Notifier &m_Notifier;
  int m_ElementType;
  string m_ElementName;
  int m_ElementId;

protected:
  void notifyChanged() const { m_Notifier.elementChanged(*this); }

public:
  ComputerLogicElement(const Notifier &notifier, int type, const char* name, int id);
  int getElementType() const;
  int getElementID() const;
  const char* getElementName() const;
  virtual string getValueText() const { return ""; }   // what the element holds now, for the observers
  virtual void printElement() const;
  virtual ~ComputerLogicElement();
};

