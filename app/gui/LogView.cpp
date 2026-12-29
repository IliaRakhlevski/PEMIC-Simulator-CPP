#include "LogView.h"

#include <QStringList>
#include <QTextBlock>


namespace
{
  const int MAX_LINES = 10000;   // the oldest are removed
}


LogView::LogView(QWidget *parent) : QPlainTextEdit(parent)
{
  setReadOnly(true);
  setUndoRedoEnabled(false);
  setLineWrapMode(NoWrap);
  setMaximumBlockCount(MAX_LINES);
  setMinimumHeight(60);
}


void LogView::add(const QList<LogLine> &lines)
{
  QStringList texts;
  for (const LogLine &line : lines)
  {
    texts += line.text;
    m_ticks.push_back(line.tick);
  }
  while (m_ticks.size() > static_cast<std::size_t>(MAX_LINES))
    m_ticks.pop_front();

  appendPlainText(texts.join("\n"));
  markLastLine();
}


void LogView::removeFrom(std::uint64_t tick)
{
  while (!m_ticks.empty() && m_ticks.back() >= tick)
    m_ticks.pop_back();

  if (m_ticks.empty())
  {
    removeAll();
    return;
  }

  // From the end of the last line that stays to the end of the text
  const QTextBlock last = document()->findBlockByNumber(static_cast<int>(m_ticks.size()) - 1);
  QTextCursor cursor(last);
  cursor.movePosition(QTextCursor::EndOfBlock);
  cursor.movePosition(QTextCursor::End, QTextCursor::KeepAnchor);
  cursor.removeSelectedText();
  markLastLine();
}


void LogView::removeAll()
{
  m_ticks.clear();
  setExtraSelections({});
  clear();
}


void LogView::markLastLine()
{
  QTextEdit::ExtraSelection current;
  current.cursor = QTextCursor(document()->lastBlock());
  current.format.setBackground(QColor("lightskyblue"));
  current.format.setProperty(QTextFormat::FullWidthSelection, true);
  setExtraSelections({ current });
}
