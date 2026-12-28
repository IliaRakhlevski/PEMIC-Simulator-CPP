#pragma once
#include <string>
#include "ComputerLogicElementType.h"
#include "../Log.h"
#include "../Observer/Notifier.h"
using namespace std;



class ComputerLogicElement
{
  const Notifier &m_Notifier;
  int m_ElementType;
  string m_ElementName;

protected:
  void notifyChanged() const { m_Notifier.elementChanged(*this); }

public:
  ComputerLogicElement(const Notifier &notifier, int type, const char* name);
  int getElementType() const;
  const char* getElementName() const;
  virtual string getValueText() const { return ""; }   // what the element holds now, for the observers
  virtual ~ComputerLogicElement() = default;
};

