#include "MemoryModel.h"

#include <utility>


MemoryModel::MemoryModel(int size, const QString &emptyText, QObject *parent)
  : QAbstractTableModel(parent), m_size(size), m_emptyText(emptyText)
{
}


void MemoryModel::updateRows(int first, int last)
{
  if (first >= 0)
    emit dataChanged(index(first, 0), index(last, 1));
}


void MemoryModel::setCell(int address, const QString &text)
{
  m_cells[address] = text;
  updateRows(address, address);
}


void MemoryModel::clear()
{
  m_cells.clear();
  updateRows(0, m_size - 1);
}


void MemoryModel::setCurrent(int address)
{
  const int previous = std::exchange(m_current, address);
  updateRows(previous, previous);
  updateRows(address, address);
}


void MemoryModel::setLight(int first, int last, const QColor &color)
{
  removeLight();
  m_firstLit = first;
  m_lastLit = last;
  m_light = color;
  updateRows(first, last);
}


void MemoryModel::removeLight()
{
  const int first = std::exchange(m_firstLit, -1);
  const int last = std::exchange(m_lastLit, -1);
  updateRows(first, last);
}


int MemoryModel::rowCount(const QModelIndex &parent) const
{
  return parent.isValid() ? 0 : m_size;
}


int MemoryModel::columnCount(const QModelIndex &parent) const
{
  return parent.isValid() ? 0 : 2;
}


QVariant MemoryModel::data(const QModelIndex &index, int role) const
{
  const int row = index.row();
  const bool isLit = m_firstLit >= 0 && row >= m_firstLit && row <= m_lastLit;

  switch (role)
  {
    case Qt::DisplayRole:
      return index.column() == 0 ? QVariant(row) : QVariant(m_cells.value(row, m_emptyText));
    case Qt::TextAlignmentRole:
      return QVariant(Qt::AlignLeft | Qt::AlignVCenter);
    case Qt::BackgroundRole:
      if (isLit)
        return m_light;
      return row == m_current ? QVariant(QColor("orange")) : QVariant();
    case Qt::ForegroundRole:
      if (isLit)
        return QColor("white");
      return row == m_current ? QVariant(QColor("black")) : QVariant();
    default:
      return QVariant();
  }
}
