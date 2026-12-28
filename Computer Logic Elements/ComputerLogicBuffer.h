#pragma once
#include "ComputerLogicElement.h"
#include "Word.h"
#include <string>


// A register, a flag, a bus, a port or a memory cell. A new memory cell
// is empty, everything else holds 0.
class ComputerLogicBuffer : public ComputerLogicElement
{
  int bufferSize;    // in bits
  Word value;

  Word getInitialValue() const;

public:

  ComputerLogicBuffer(const Notifier &notifier, ElementType type, int size, std::string name);

  int getBufferSize() const { return bufferSize; }

  void clearValue();
  void setValue(const Word &newValue);
  const Word& getValue() const { return value; }

  int getNumber() const { return value.getNumber(); }
  std::string getValueText() const override;
  std::string getBitsText() const override;    // the highest bit first
};
