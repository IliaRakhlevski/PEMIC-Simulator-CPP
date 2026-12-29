#pragma once

#include <QString>

class QWidget;


// Asks where to save the text and writes it. The suggested path may be a name only;
// its extension is added if the user types none. Returns the path of the file, or
// nothing if the user has changed their mind or the file could not be written.
QString saveToFile(QWidget *parent, const QString &title, const QString &filter,
                   const QString &suggestedPath, const QString &text);
