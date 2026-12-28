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

  // what the element holds now, for the observers
  virtual std::string getValueText() const { return ""; }   // "-5", "LDA 0 99", "" for an empty cell
  virtual std::string getBitsText() const { return ""; }    // the same as 0 and 1, one character for every bit
};
