#include "SyntaxHighlighter.h"

#include "../../Assembler Program/InstructionTable.h"
#include "../../Assembler Program/StringUtils.h"

#include <QColor>
#include <QFont>
#include <QRegularExpression>


SyntaxHighlighter::SyntaxHighlighter(QTextDocument *document) : QSyntaxHighlighter(document)
{
  m_comment.setForeground(QColor("green"));
  m_address.setForeground(QColor("gray"));
  m_command.setForeground(QColor("blue"));
  m_command.setFontWeight(QFont::Bold);
  m_number.setForeground(QColor("darkred"));
  m_wrong.setForeground(QColor("red"));
  m_wrong.setUnderlineColor(QColor("red"));
  m_wrong.setUnderlineStyle(QTextCharFormat::WaveUnderline);
}


void SyntaxHighlighter::highlightBlock(const QString &line)
{
  if (line.trimmed().startsWith(';'))
  {
    setFormat(0, static_cast<int>(line.size()), m_comment);
    return;
  }

  static const QRegularExpression word("[^ ]+");
  bool isFirst = true;
  for (const QRegularExpressionMatch &match : word.globalMatch(line))
  {
    setFormat(static_cast<int>(match.capturedStart()), static_cast<int>(match.capturedLength()),
              getFormat(match.captured(), isFirst));
    isFirst = false;
  }
}


// The core decides what is a command and what is a number, there is no second list here
const QTextCharFormat& SyntaxHighlighter::getFormat(const QString &word, bool isFirst) const
{
  const std::string text = word.toStdString();
  if (isFirst)
    return StringUtils::isAddress(text) ? m_address : m_wrong;
  if (InstructionTable::findByName(text) != nullptr)
    return m_command;
  return StringUtils::isNumber(text) ? m_number : m_wrong;
}
