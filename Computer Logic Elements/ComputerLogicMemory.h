#pragma once
#include "ComputerLogicBuffer.h"
#include "ComputerLogicElement.h"
#include <string>
#include <vector>


// What a cell held before it was changed
struct CellChange
{
  int address;
  Word previous;
};


// The main memory. An address without a cell causes std::out_of_range.
class ComputerLogicMemory : public ComputerLogicElement
{
  std::vector<ComputerLogicBuffer> m_Memory;
  std::vector<CellChange> changes;
  bool isRecording = false;

public:

  ComputerLogicMemory(const Notifier &notifier, int size, std::string name);

  void setCellValue(int address, const Word &value);
  const ComputerLogicBuffer& getCell(int address) const;
  const std::vector<ComputerLogicBuffer>& getCells() const { return m_Memory; }
  void clearMemory();   // also ends the recording

  // To go back without a copy of all the cells: every change is recorded
  void startRecording();
  std::vector<CellChange> takeChanges();   // since the last call
  void undo(const std::vector<CellChange> &undone);
};
