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
  MemoryModel(int size, const QString &emptyText, const QString &toolTip, QObject *parent = nullptr);

  void setCell(int address, const QString &text, const QString &bits = QString());
  void setShowBits(bool showBits);     // but a cell is always edited as text
  void setEditable(bool isEditable);   // the second column
  void clear();

  void setCurrent(int address);   // the command that is performed
  void setLight(int first, int last, const QColor &color);   // where a value goes from or to
  void removeLight();

  int rowCount(const QModelIndex &parent = QModelIndex()) const override;
  int columnCount(const QModelIndex &parent = QModelIndex()) const override;
  QVariant data(const QModelIndex &index, int role) const override;
  Qt::ItemFlags flags(const QModelIndex &index) const override;
  bool setData(const QModelIndex &index, const QVariant &value, int role) override;

signals:
  // The model does not change by itself: the new value comes from the computer
  void edited(int address, const QString &text);

private:
  struct Cell
  {
    QString text;
    QString bits;
  };

  void updateRows(int first, int last);

  int m_size;
  QString m_emptyText;
  QString m_toolTip;
  QMap<int, Cell> m_cells;

  bool m_showBits = false;
  bool m_isEditable = false;
  int m_current = -1;
  int m_firstLit = -1;
  int m_lastLit = -1;
  QColor m_light;
};
