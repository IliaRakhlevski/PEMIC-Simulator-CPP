#include "MemoryModel.h"

#include <utility>


MemoryModel::MemoryModel(int size, const QString &emptyText, const QString &toolTip, QObject *parent)
  : QAbstractTableModel(parent), m_size(size), m_emptyText(emptyText), m_toolTip(toolTip)
{
}


void MemoryModel::updateRows(int first, int last)
{
  if (first >= 0)
    emit dataChanged(index(first, 0), index(last, 1));
}


void MemoryModel::setCell(int address, const QString &text, const QString &bits)
{
  m_cells[address] = { text, bits };
  updateRows(address, address);
}


void MemoryModel::setShowBits(bool showBits)
{
  m_showBits = showBits;
  updateRows(0, m_size - 1);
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
    case Qt::EditRole:
    {
      if (index.column() == 0)
        return row;
      const Cell cell = m_cells.value(row, { m_emptyText, QString() });
      const bool isEmpty = cell.text.isEmpty() || cell.bits.isEmpty();   // an empty cell has no number to show
      return m_showBits && role == Qt::DisplayRole && !isEmpty ? cell.bits : cell.text;
    }
    case Qt::ToolTipRole:
      return m_toolTip;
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


void MemoryModel::setEditable(bool isEditable)
{
  m_isEditable = isEditable;
}


Qt::ItemFlags MemoryModel::flags(const QModelIndex &index) const
{
  const Qt::ItemFlags result = QAbstractTableModel::flags(index);
  return m_isEditable && index.column() == 1 ? result | Qt::ItemIsEditable : result;
}


bool MemoryModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
  if (role != Qt::EditRole || !m_isEditable || value.toString() == data(index, role).toString())
    return false;

  emit edited(index.row(), value.toString());
  return true;
}
