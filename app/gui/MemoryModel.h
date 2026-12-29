#pragma once

#include <QAbstractTableModel>
#include <QColor>
#include <QMap>


// Numbered cells for a table: the memory or the bits of INT.
// The table asks only for the rows it shows.
class MemoryModel : public QAbstractTableModel
{
  Q_OBJECT

public:
  MemoryModel(int size, const QString &emptyText, QObject *parent = nullptr);

  void setCell(int address, const QString &text);
  void clear();

  void setCurrent(int address);   // the command that is performed
  void setLight(int first, int last, const QColor &color);   // where a value goes from or to
  void removeLight();

  int rowCount(const QModelIndex &parent = QModelIndex()) const override;
  int columnCount(const QModelIndex &parent = QModelIndex()) const override;
  QVariant data(const QModelIndex &index, int role) const override;

private:
  void updateRows(int first, int last);

  int m_size;
  QString m_emptyText;
  QMap<int, QString> m_cells;

  int m_current = -1;
  int m_firstLit = -1;
  int m_lastLit = -1;
  QColor m_light;
};
