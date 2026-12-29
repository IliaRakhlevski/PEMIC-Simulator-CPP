#pragma once

#include "../../Simulator/Events.h"
#include "HelpTopics.h"

#include <QMultiHash>
#include <QRectF>
#include <QString>
#include <QVector>
#include <QWidget>

class MemoryModel;
class QLineEdit;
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
  void setShowBits(bool showBits);         // everything as 0 and 1
  void setStatus(RunStatus status);        // the memory can be edited while nothing runs, ports and INT always
  void showChangeByHand(const ChangedByHand &change);

signals:
  void cellEdited(int address, const QString &text);
  void portEdited(int port, int value);
  void interruptClicked(int number, bool isWaiting);   // the new value
  void helpRequested(const HelpTopic &topic);

protected:
  bool event(QEvent *event) override;    // the tooltips of the cells
  void paintEvent(QPaintEvent *event) override;
  void resizeEvent(QResizeEvent *event) override;
  void mouseMoveEvent(QMouseEvent *event) override;
  void mouseDoubleClickEvent(QMouseEvent *event) override;
  void contextMenuEvent(QContextMenuEvent *event) override;    // also for the two tables
  bool eventFilter(QObject *object, QEvent *event) override;   // of the port editor

private:
  enum class Light { NONE, SOURCE, TARGET };

  // What of the element a cell shows. IR is divided between three cells.
  enum class Part { VALUE, BITS, COMMAND, MODE, ADDRESS };

  // A register, a flag, a port or a bus
  struct Cell
  {
    QString element;    // its name in the simulator
    QString label;
    QRectF place;
    Part part = Part::VALUE;
    QString value = "0";
    QString bits = "0";
    Light light = Light::NONE;
  };

  static QString getValue(const Cell &cell, const QString &value);
  static QString getBitLines(const Cell &cell);
  QString getToolTip(const QPointF &position) const;
  QVector<HelpTopic> getHelpTopics(const QPoint &position) const;   // about what is in this place

  void createCells();
  void createPortEditor();
  void closePortEditor(bool isAccepted);
  int findPort(const QPointF &position) const;
  void setValue(const ElementValue &element);
  void setLight(const std::string &element, Light light);
  void removeLights();
  QTableView* createTable(MemoryModel *model);

  QRectF toWidget(const QRectF &place) const;
  QFont getFont(double height, bool bold = false) const;
  QFont getTableFont(const QTableView *table) const;
  void drawBlock(QPainter &painter, const QRectF &place, const QString &title, const QColor &color) const;
  void drawName(QPainter &painter, const QRectF &place, const QString &name) const;
  void drawCell(QPainter &painter, const Cell &cell) const;
  void drawTicks(QPainter &painter) const;

  QVector<Cell> m_cells;
  QMultiHash<QString, int> m_cellsOfElement;   // the indexes in m_cells
  QString m_operation;
  QString m_cycle;
  int m_tick = -1;
  bool m_showBits = false;
  RunStatus m_status = RunStatus::EMPTY;

  MemoryModel *m_memory = nullptr;
  MemoryModel *m_interrupts = nullptr;
  QTableView *m_memoryTable = nullptr;
  QTableView *m_interruptTable = nullptr;
  QLineEdit *m_portEditor = nullptr;
  int m_editedPort = -1;   // -1: none
};
