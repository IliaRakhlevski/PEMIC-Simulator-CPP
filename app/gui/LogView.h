#pragma once

#include <QPlainTextEdit>

#include <cstdint>
#include <deque>


struct LogLine
{
  QString text;
  std::uint64_t tick;   // 0 before the first tick
};


// The log under the computer. It remembers the tick of every line, so the lines
// of cancelled ticks can be removed. The last line is the current one.
class LogView : public QPlainTextEdit
{
  Q_OBJECT

public:
  explicit LogView(QWidget *parent = nullptr);

  void add(const QList<LogLine> &lines);
  void removeFrom(std::uint64_t tick);   // the lines of this tick and of all later ones
  void removeAll();

private:
  void markLastLine();

  std::deque<std::uint64_t> m_ticks;     // one for every line
};
