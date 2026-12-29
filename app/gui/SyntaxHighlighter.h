#pragma once

#include <QSyntaxHighlighter>
#include <QTextCharFormat>


// Colours the text of a program: comments, commands, numbers. A word that can be
// none of them is underlined while it is being typed, before the program is compiled.
class SyntaxHighlighter : public QSyntaxHighlighter
{
  Q_OBJECT

public:
  explicit SyntaxHighlighter(QTextDocument *document);

protected:
  void highlightBlock(const QString &line) override;   // Qt calls it for every changed line

private:
  const QTextCharFormat& getFormat(const QString &word, bool isFirst) const;

  QTextCharFormat m_comment;
  QTextCharFormat m_address;   // the number at the beginning of a line
  QTextCharFormat m_command;
  QTextCharFormat m_number;
  QTextCharFormat m_wrong;
};
