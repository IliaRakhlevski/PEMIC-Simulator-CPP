#pragma once

#include "../../Simulator/Events.h"

#include <QMultiHash>
#include <QRectF>
#include <QString>
#include <QVector>
#include <QWidget>

class MemoryModel;
class QTableView;


// Draws the computer: ports, buses, CPU and memory. All the places are given on a
// drawing of a fixed size, which is stretched to the size of the widget.
class ComputerView : public QWidget
{
  Q_OBJECT

public:
  explicit ComputerView(QWidget *parent = nullptr);

  void setState(const StateEvent &state);
  void showTick(const TickStarted &tick);
  void showMovement(const MovementEvent &movement);
  void setOperation(const QString &text);

protected:
  void paintEvent(QPaintEvent *event) override;
  void resizeEvent(QResizeEvent *event) override;

private:
  enum class Light { NONE, SOURCE, TARGET };

  // What of the element a cell shows. IR is divided between three cells.
  enum class Part { VALUE, BITS, COMMAND, INDEX, ADDRESS };

  // A register, a flag, a port or a bus
  struct Cell
  {
    QString element;    // its name in the simulator
    QString label;
    QRectF place;
    Part part = Part::VALUE;
    QString value = "0";
    Light light = Light::NONE;
  };

  void createCells();
  void setValue(const ElementValue &element);
  void setLight(const std::string &element, Light light);
  void removeLights();
  QTableView* createTable(MemoryModel *model);

  QRectF toWidget(const QRectF &place) const;
  QFont getFont(double height, bool bold = false) const;
  void drawBlock(QPainter &painter, const QRectF &place, const QString &title, const QColor &color) const;
  void drawCell(QPainter &painter, const Cell &cell) const;
  void drawTicks(QPainter &painter) const;

  QVector<Cell> m_cells;
  QMultiHash<QString, int> m_cellsOfElement;   // the indexes in m_cells
  QString m_operation;
  QString m_cycle;
  int m_tick = -1;

  MemoryModel *m_memory = nullptr;
  MemoryModel *m_interrupts = nullptr;
  QTableView *m_memoryTable = nullptr;
  QTableView *m_interruptTable = nullptr;
};
