#include "EditorPanel.h"

#include "SyntaxHighlighter.h"

#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSaveFile>
#include <QSplitter>
#include <QTextBlock>
#include <QTextDocument>
#include <QVBoxLayout>


namespace
{
  const QString FILE_FILTER = "Assembler files (*.asm);;All files (*)";
}


EditorPanel::EditorPanel(QWidget *parent) : QWidget(parent)
{
  setMinimumWidth(220);

  QFont font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
  font.setPointSize(12);

  m_text = new QPlainTextEdit;
  m_text->setFont(font);
  m_text->setLineWrapMode(QPlainTextEdit::NoWrap);
  new SyntaxHighlighter(m_text->document());   // the document owns it
  setFocusProxy(m_text);

  m_output = new QPlainTextEdit;
  m_output->setReadOnly(true);
  m_output->setPlaceholderText("Output of the compiler");

  auto *splitter = new QSplitter(Qt::Vertical);
  splitter->addWidget(m_text);
  splitter->addWidget(m_output);
  splitter->setChildrenCollapsible(false);
  splitter->setSizes({700, 140});

  auto *open = new QPushButton("Open");
  open->setToolTip("Open a program from a file");
  connect(open, &QPushButton::clicked, this, &EditorPanel::open);

  auto *save = new QPushButton("Save");
  save->setToolTip("Save the program to a file");
  connect(save, &QPushButton::clicked, this, &EditorPanel::save);

  auto *buttons = new QHBoxLayout;
  buttons->addWidget(open);
  buttons->addWidget(save);
  auto *compile = new QPushButton("Compile");
  compile->setToolTip("Compile the program and load it to the memory");
  connect(compile, &QPushButton::clicked, this, &EditorPanel::compileClicked);
  buttons->addWidget(compile);

  m_fileName = new QLabel;
  connect(m_text->document(), &QTextDocument::modificationChanged, this, &EditorPanel::showFileName);
  showFileName();

  // Otherwise Run would silently run the old program
  connect(m_text, &QPlainTextEdit::textChanged, this, &EditorPanel::warnAboutChange);
  connect(m_text->document(), &QTextDocument::contentsChange, this, &EditorPanel::unmarkCurrentLine);

  m_return = new QPushButton("Return to the main window");
  m_return->setMinimumHeight(34);
  m_return->hide();
  connect(m_return, &QPushButton::clicked, this, &EditorPanel::returnClicked);

  auto *layout = new QVBoxLayout(this);
  layout->setContentsMargins(6, 6, 6, 6);
  layout->addWidget(m_return);
  layout->addLayout(buttons);
  layout->addWidget(m_fileName);
  layout->addWidget(splitter, 1);
}


void EditorPanel::setProgram(const QString &text)
{
  m_text->setPlainText(text);
}


QString EditorPanel::getProgram() const
{
  return m_text->toPlainText();
}


void EditorPanel::showResult(const std::vector<CompileError> &errors)
{
  markLines(errors);
  if (!errors.empty())
  {
    QStringList texts;
    for (const CompileError &error : errors)
      texts += QString::fromStdString(error.text);
    m_output->setPlainText(texts.join("\n"));
    return;
  }
  m_loadedText = getProgram();
  m_isLoaded = true;
  m_output->setPlainText("No errors. The program is loaded to the memory.");
}


// All the wrong lines become red, and the cursor goes to the first of them
void EditorPanel::markLines(const std::vector<CompileError> &errors)
{
  QList<QTextEdit::ExtraSelection> marks;
  for (const CompileError &error : errors)
  {
    if (error.line == 0)
      continue;
    QTextEdit::ExtraSelection mark;
    mark.cursor = QTextCursor(m_text->document()->findBlockByNumber(error.line - 1));
    mark.format.setBackground(QColor(255, 200, 200));
    mark.format.setProperty(QTextFormat::FullWidthSelection, true);
    marks += mark;
  }

  if (!marks.isEmpty())
  {
    m_text->setTextCursor(marks.first().cursor);
    m_text->setFocus();
  }
  m_text->setExtraSelections(marks);
}


// A line that is being corrected is not red any more, the others still are
void EditorPanel::unmarkCurrentLine()
{
  QList<QTextEdit::ExtraSelection> marks = m_text->extraSelections();
  const int current = m_text->textCursor().blockNumber();
  const auto removed = marks.removeIf([current](const QTextEdit::ExtraSelection &mark)
  {
    return mark.cursor.blockNumber() == current;
  });
  if (removed > 0)
    m_text->setExtraSelections(marks);
}


void EditorPanel::warnAboutChange()
{
  // New colours are reported as a change too, so the text itself is compared.
  // If it was not loaded, the errors of the compiler stay while they are being corrected.
  if (!m_isLoaded || getProgram() == m_loadedText)
    return;

  m_isLoaded = false;
  m_output->setPlainText("The program was changed. Press Compile to load it.");
}


void EditorPanel::open()
{
  if (!canLeaveProgram())
    return;

  const QString path = QFileDialog::getOpenFileName(this, "Open Program", QFileInfo(m_file).path(), FILE_FILTER);
  if (path.isEmpty())
    return;

  QFile file(path);
  if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
  {
    QMessageBox::warning(this, "Open Program", "Cannot open the file:\n" + file.errorString());
    return;
  }
  m_text->setExtraSelections({});
  setProgram(QString::fromUtf8(file.readAll()));
  setFile(path);
  m_isLoaded = false;
  m_output->setPlainText("The file is opened. Press Compile to load the program.");
}


bool EditorPanel::save()
{
  QFileDialog dialog(this, "Save Program", QString(), FILE_FILTER);
  dialog.setAcceptMode(QFileDialog::AcceptSave);   // asks before it replaces a file
  dialog.setDefaultSuffix("asm");
  if (!m_file.isEmpty())
    dialog.setDirectory(QFileInfo(m_file).path());
  dialog.selectFile(m_file.isEmpty() ? "Program.asm" : QFileInfo(m_file).fileName());
  if (dialog.exec() != QDialog::Accepted)
    return false;

  // The old file is replaced only when the new one is completely written
  const QString path = dialog.selectedFiles().first();
  QSaveFile file(path);
  if (!file.open(QIODevice::WriteOnly | QIODevice::Text) || file.write(getProgram().toUtf8()) < 0 || !file.commit())
  {
    QMessageBox::warning(this, "Save Program", "Cannot save the file:\n" + file.errorString());
    return false;
  }
  setFile(path);
  return true;
}


bool EditorPanel::canLeaveProgram()
{
  if (!m_text->document()->isModified())
    return true;

  switch (QMessageBox::question(this, "Save Changes", "Do you want to save your changes?",
                                QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Save))
  {
    case QMessageBox::Save:    return save();
    case QMessageBox::Discard: return true;
    default:                   return false;
  }
}


void EditorPanel::setFile(const QString &path)
{
  m_file = path;
  m_text->document()->setModified(false);
  showFileName();
}


void EditorPanel::showFileName()
{
  const QString name = m_file.isEmpty() ? "New program" : QFileInfo(m_file).fileName();
  m_fileName->setText(m_text->document()->isModified() ? name + " *" : name);
  m_fileName->setToolTip(QDir::toNativeSeparators(m_file));
}


void EditorPanel::setSeparate(bool isSeparate)
{
  m_return->setVisible(isSeparate);
}
