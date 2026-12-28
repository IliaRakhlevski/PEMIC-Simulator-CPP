#pragma once
#include <string>
#include <vector>

class ComputerLogicElement;


// Everything that happens in the simulator, reported as it happens.
// Implemented outside the core: by the console, by a log file, by a test,
// later by a GUI. Without observers the core works in silence.
class ISimulatorObserver
{
public:

  virtual ~ISimulatorObserver() = default;

  // One step was announced: a micro-operation or a message about the run
  virtual void on_step(const std::string &text) = 0;

  // A value is about to move to the element 'to'; it has not changed yet.
  // 'from' holds the elements the value comes from: usually one, two for
  // X + IR or an ALU operation, none for a constant. The pointers are
  // valid only during the call.
  virtual void on_transfer(const std::vector<const ComputerLogicElement*> &from,
                           const ComputerLogicElement &to) { (void)from; (void)to; }

  // A register, flag, bus, port or memory cell has a new value:
  // element.getElementName() and element.getValueText() describe it.
  // Not pure: an observer that only writes text has nothing to do here.
  virtual void on_element_changed(const ComputerLogicElement &element) { (void)element; }
};
