#pragma once
#include <iostream>
#include "..\CommandInfo.h"
#include "..\Computer Logic Elements\ComputerLogicBuffer.h"
#include "ObserverParams.h"


class NotificationsDispatcher : public Observer
{
  static NotificationsDispatcher *m_Instance;

  NotificationsDispatcher();
  NotificationsDispatcher(NotificationsDispatcher&);
  ~NotificationsDispatcher();

public:

  static NotificationsDispatcher* instance()
  {
    if (!m_Instance)
      m_Instance = new NotificationsDispatcher;
    return m_Instance;
  }

  void update(ObserverParams *param) { NotificationsProcess(param); }
  void NotificationsProcess(ObserverParams *params);
  
};

