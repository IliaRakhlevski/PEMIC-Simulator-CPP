#pragma once

#include "../../Assembler Program/CompiledProgram.h"

#include <QWidget>

#include <vector>

class QLabel;
class QPlainTextEdit;
class QPushButton;


// The assembly editor with the messages of the compiler under it
class EditorPanel : public QWidget
{
  Q_OBJECT

public:
  explicit EditorPanel(QWidget *parent = nullptr);

  QString getProgram() const;
  void setProgram(const QString &text);
  bool openExample(const QString &text);   // false: the user keeps the old program

  // The answer of the compiler; no errors means that the program is loaded
  void showResult(const std::vector<CompileError> &errors);

  // Asks what to do with changes that were not saved. False: the user changed their mind
  bool canLeaveProgram();

  // The button of return is seen only while the editor is a separate window
  void setSeparate(bool isSeparate);

signals:
  void compileClicked();
  void returnClicked();

private:
  void open();
  bool save();   // false if nothing was saved
  void replaceProgram(const QString &text, const QString &path);
  void setFile(const QString &path);
  void showFileName();
  void markLines(const std::vector<CompileError> &errors);
  void unmarkCurrentLine();
  void warnAboutChange();

  QString m_file;            // empty while the program has no file
  QString m_loadedText;      // what the computer has
  bool m_isLoaded = false;   // and it is what the editor shows

  QLabel *m_fileName = nullptr;
  QPlainTextEdit *m_text = nullptr;
  QPlainTextEdit *m_output = nullptr;
  QPushButton *m_return = nullptr;
};
