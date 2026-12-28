#pragma once
#include "ObserverParams.h"
#include <string>
#include <iostream>
#include <algorithm>
#include <list>
using namespace std;





class Observer
{
public:

  virtual void update(ObserverParams *param) = 0;
  Observer() {};
  virtual ~Observer() {};
};


class Notifier
{
  list<Observer*> observers;

public:

  void registerObserver(Observer *obs)
  {
    if (find(observers.begin(), observers.end(), obs) == observers.end())
      observers.push_back(obs);
    else
      cout << "Observer already exists" << endl;
  }

  void removeObserver(Observer *obs)
  {
    if (find(observers.begin(), observers.end(), obs) != observers.end())
      observers.remove(obs);
    else
      cout << "Observer does not exist" << endl;
  }

  void notifyObservers(ObserverParams *params)
  {
    for (Observer *obs : observers)
      obs->update(params);
  }

  Notifier() {};
  virtual ~Notifier() {};
};






