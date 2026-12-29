#pragma once

#include <QString>
#include <QVector>


// A page of Help about a part of the computer or about a command
struct HelpTopic
{
  QString element;   // its name in the simulator, empty if it has no value of its own
  QString title;     // "What is <title>?"
  QString page;      // the name of the file without .html

  bool isWritten() const;
};


HelpTopic getElementTopic(const QString &element);   // "Register A"
HelpTopic getCellTopic(int address);
HelpTopic getCommandTopic(const QString &command);   // "ADD"

// The only element that the page tells about. Empty if there are several, or none.
QString getElementOfPage(const QString &page);
