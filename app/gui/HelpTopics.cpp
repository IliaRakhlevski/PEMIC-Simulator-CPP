#include "HelpTopics.h"

#include <QFile>


namespace
{
  const QVector<HelpTopic>& getTopics()
  {
    static const QVector<HelpTopic> topics =
    {
      { "Register A",          "A",                    "register-a" },
      { "Register X",          "X",                    "register-x" },
      { "Register PC",         "PC",                   "register-pc" },
      { "Register IR",         "IR",                   "register-ir" },
      { "Register MAR",        "MAR",                  "register-mar" },
      { "Register MBR",        "MBR",                  "register-mbr" },
      { "Register INT",        "INT",                  "register-int" },
      { "Register ICODE",      "ICODE",                "register-icode" },

      { "Flag E",              "E",                    "flags-e-f" },
      { "Flag F",              "F",                    "flags-e-f" },
      { "Flag M",              "M",                    "register-sw" },
      { "Flag Z",              "Z",                    "register-sw" },
      { "Flag O",              "O",                    "register-sw" },
      { "Flag C",              "C",                    "register-sw" },
      { "Flag S",              "S",                    "register-sw" },

      { "ALU Register A",      "A in the ALU",         "alu" },
      { "ALU Register MBR",    "MBR in the ALU",       "alu" },
      { "ALU Register Result", "Result in the ALU",    "alu" },

      { "Memory Bus RW",       "the read/write bus",   "bus" },
      { "Memory Bus Add",      "the address bus",      "bus" },
      { "Memory Bus Data",     "the data bus",         "bus" },
      { "IO Bus RW",           "the read/write bus",   "bus" },
      { "IO Bus Add",          "the address bus",      "bus" },
      { "IO Bus Data",         "the data bus",         "bus" },

      { "Port 0",              "a port",               "ports" },
      { "Port 1",              "a port",               "ports" },
      { "Port 2",              "a port",               "ports" },
      { "Port 3",              "a port",               "ports" }
    };
    return topics;
  }
}


bool HelpTopic::isWritten() const
{
  return QFile::exists(":/help/" + page + ".html");
}


HelpTopic getElementTopic(const QString &element)
{
  for (const HelpTopic &topic : getTopics())
    if (topic.element == element)
      return topic;
  return {};
}


HelpTopic getCellTopic(int address)
{
  return { QString("MemoryCell_%1").arg(address), QString("cell %1").arg(address), "memory" };
}


HelpTopic getCommandTopic(const QString &command)
{
  return { QString(), command, "command-" + command.toLower() };
}


QString getElementOfPage(const QString &page)
{
  QString result;
  for (const HelpTopic &topic : getTopics())
  {
    if (topic.page != page)
      continue;
    if (!result.isEmpty())
      return QString();
    result = topic.element;
  }
  return result;
}
