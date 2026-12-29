#include "SaveFile.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>
#include <QSaveFile>


QString saveToFile(QWidget *parent, const QString &title, const QString &filter,
                   const QString &suggestedPath, const QString &text)
{
  const QFileInfo suggested(suggestedPath);
  QFileDialog dialog(parent, title, QString(), filter);
  dialog.setAcceptMode(QFileDialog::AcceptSave);   // asks before it replaces a file
  dialog.setDefaultSuffix(suggested.suffix());
  if (suggested.isAbsolute())
    dialog.setDirectory(suggested.path());
  dialog.selectFile(suggested.fileName());
  if (dialog.exec() != QDialog::Accepted)
    return QString();

  // The old file is replaced only when the new one is completely written
  const QString path = dialog.selectedFiles().first();
  QSaveFile file(path);
  if (!file.open(QIODevice::WriteOnly | QIODevice::Text) || file.write(text.toUtf8()) < 0 || !file.commit())
  {
    QMessageBox::warning(parent, title, "Cannot save the file:\n" + file.errorString());
    return QString();
  }
  return path;
}
