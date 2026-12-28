#pragma once
#include "../Observer/Notifier.h"
#include <string>


enum class ElementType
{
  REGISTER,
  BUS,
  PORT,
  MEMORY,
  MEM_CELL
};


// A part of the computer that has a name and tells the observers about changes
class ComputerLogicElement
{
  const Notifier &m_Notifier;
  ElementType m_ElementType;
  std::string m_ElementName;

protected:

  void notifyChanged() const { m_Notifier.elementChanged(*this); }

public:

  ComputerLogicElement(const Notifier &notifier, ElementType type, std::string name);
  virtual ~ComputerLogicElement() = default;

  ElementType getElementType() const { return m_ElementType; }
  const std::string& getElementName() const { return m_ElementName; }
  virtual std::string getValueText() const { return ""; }   // what the element holds now, for the observers
};
