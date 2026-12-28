#pragma once
#include "ISimulatorObserver.h"
#include <algorithm>
#include <string>
#include <vector>


// The one list of observers of the whole machine.
// The observers are not owned: they are created outside and live longer.
class Notifier
{
  std::vector<ISimulatorObserver*> observers;

public:

  void addObserver(ISimulatorObserver &observer)
  {
    if (std::find(observers.begin(), observers.end(), &observer) == observers.end())
      observers.push_back(&observer);
  }

  void removeObserver(ISimulatorObserver &observer)
  {
    observers.erase(std::remove(observers.begin(), observers.end(), &observer), observers.end());
  }

  void step(const std::string &text) const
  {
    for (ISimulatorObserver *observer : observers)
      observer->on_step(text);
  }

  void transfer(const std::vector<const ComputerLogicElement*> &from, const ComputerLogicElement &to) const
  {
    for (ISimulatorObserver *observer : observers)
      observer->on_transfer(from, to);
  }

  void elementChanged(const ComputerLogicElement &element) const
  {
    for (ISimulatorObserver *observer : observers)
      observer->on_element_changed(element);
  }
};
