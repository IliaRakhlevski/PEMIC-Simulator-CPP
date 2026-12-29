#include "ComputerView.h"

#include "MemoryModel.h"

#include <QHeaderView>
#include <QPainter>
#include <QTableView>

#include <algorithm>
#include <optional>


namespace
{
  // The size of the drawing
  const double WIDTH = 1200;
  const double HEIGHT = 690;

  const int MEMORY_SIZE = 32768;
  const int INTERRUPT_COUNT = 256;
  const int TICKS_IN_CYCLE = 4;

  const QRectF PORTS(8, 60, 125, 440);
  const QRectF CPU(258, 40, 570, 570);
  const QRectF ALU(446, 262, 372, 200);
  const QRectF MEMORY(945, 40, 247, 570);
  const QRectF INTERRUPTS(668, 492, 150, 108);
  const QRectF OPERATION(8, 632, 1184, 44);

  // The colours of the C# version
  const QColor BACKGROUND("lavender");
  const QColor BLOCK("wheat");
  const QColor ALU_BLOCK("bisque");
  const QColor CELL("lightskyblue");
  const QColor SOURCE("blue");
  const QColor TARGET("red");
  const QColor OPERATION_TEXT("darkred");

  const QString INTERRUPT_REGISTER = "Register INT";


  // "MemoryCell_100" gives 100, the names of other elements give nothing
  std::optional<int> getAddress(const QString &element)
  {
    static const QString prefix = "MemoryCell_";
    if (!element.startsWith(prefix))
      return std::nullopt;
    return element.mid(prefix.size()).toInt();
  }


  QString getCycleName(Cycle cycle)
  {
    switch (cycle)
    {
      case Cycle::FETCH:     return "FETCH";
      case Cycle::EXECUTE:   return "EXECUTE";
      case Cycle::INTERRUPT: return "INTERRUPT";
    }
    return QString();
  }
}


ComputerView::ComputerView(QWidget *parent) : QWidget(parent)
{
  setMinimumSize(620, 360);

  m_memory = new MemoryModel(MEMORY_SIZE, QString(), this);
  m_interrupts = new MemoryModel(INTERRUPT_COUNT, "0", this);
  m_memoryTable = createTable(m_memory);
  m_interruptTable = createTable(m_interrupts);

  createCells();
}


QTableView* ComputerView::createTable(MemoryModel *model)
{
  auto *table = new QTableView(this);
  table->setModel(model);
  table->horizontalHeader()->hide();
  table->horizontalHeader()->setStretchLastSection(true);
  table->verticalHeader()->hide();
  table->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
  table->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  table->setSelectionMode(QAbstractItemView::NoSelection);
  return table;
}


void ComputerView::createCells()
{
  const auto add = [this](const QString &element, const QString &label, const QRectF &place, Part part = Part::VALUE)
  {
    m_cellsOfElement.insert(element, static_cast<int>(m_cells.size()));
    m_cells.push_back({ element, label, place, part });
  };

  for (int port = 0; port < 4; ++port)
  {
    const QString name = QString("Port %1").arg(port);
    add(name, name, QRectF(25, 118 + port * 100, 91, 28));
  }

  const auto addBuses = [&add](const QString &name, const QRectF &from, const QRectF &to)
  {
    const QRectF bus(from.right(), 0, to.left() - from.right(), 28);
    add(name + " Bus RW", "Read/Write", bus.translated(0, 190));
    add(name + " Bus Add", "Address", bus.translated(0, 280));
    add(name + " Bus Data", "Data", bus.translated(0, 370));
  };
  addBuses("IO", PORTS, CPU);
  addBuses("Memory", CPU, MEMORY);

  add("Flag E", "E", QRectF(276, 98, 24, 28));
  add("Flag F", "F", QRectF(300, 98, 24, 28));
  add("Register MBR", "MBR", QRectF(688, 98, 130, 28));
  add("Register A", "A", QRectF(567, 194, 130, 28));
  add("Register PC", "PC", QRectF(276, 194, 100, 28));

  // The flags are the bits of SW, which has no cell of its own
  int flag = 0;
  for (const char *name : {"M", "Z", "O", "C", "S"})
    add(QString("Flag ") + name, name, QRectF(276 + 24 * flag++, 276, 24, 28));

  add("Register X", "X", QRectF(276, 358, 100, 28));
  add("Register MAR", "MAR", QRectF(276, 440, 100, 28));
  add("Register IR", "", QRectF(276, 540, 60, 28), Part::COMMAND);
  add("Register IR", "IR", QRectF(336, 540, 24, 28), Part::INDEX);
  add("Register IR", "", QRectF(360, 540, 70, 28), Part::ADDRESS);
  add("Register ICODE", "ICODE", QRectF(530, 540, 70, 28));

  add("ALU Register A", "A", QRectF(486, 306, 292, 26), Part::BITS);
  add("ALU Register MBR", "MBR", QRectF(486, 362, 292, 26), Part::BITS);
  add("ALU Register Result", "Result", QRectF(486, 418, 292, 26), Part::BITS);
}


void ComputerView::setState(const StateEvent &state)
{
  removeLights();
  m_memory->clear();
  for (const ElementValue &element : state.values)
    setValue(element);

  m_cycle = getCycleName(state.cycle);
  if (state.tickCount == 0)
  {
    m_cycle.clear();
    m_tick = -1;
  }

  m_memory->setCurrent(state.commandAddress);
  if (state.commandAddress >= 0)
    m_memoryTable->scrollTo(m_memory->index(state.commandAddress, 0));

  if (state.status == RunStatus::READY)   // a new program, or back at its beginning
  {

    const auto first = std::find_if(state.values.begin(), state.values.end(), [](const ElementValue &element)
    {
      return getAddress(QString::fromStdString(element.name)).has_value();
    });
    if (first != state.values.end())
      m_memoryTable->scrollTo(m_memory->index(*getAddress(QString::fromStdString(first->name)), 0),
        QAbstractItemView::PositionAtTop);
  }
  update();
}


void ComputerView::showTick(const TickStarted &tick)
{
  m_cycle = getCycleName(tick.cycle);
  m_tick = tick.time;
  removeLights();

  if (tick.cycle == Cycle::FETCH && tick.time == 0)
  {
    const int address = m_cells[m_cellsOfElement.value("Register PC")].value.toInt();
    m_memory->setCurrent(address);
    m_memoryTable->scrollTo(m_memory->index(address, 0));
  }
  update();
}


void ComputerView::showMovement(const MovementEvent &movement)
{
  removeLights();
  setValue(movement.to);
  for (const std::string &source : movement.from)
    setLight(source, Light::SOURCE);
  setLight(movement.to.name, Light::TARGET);
  update();
}


void ComputerView::setOperation(const QString &text)
{
  m_operation = text;
  update();
}


void ComputerView::setValue(const ElementValue &element)
{
  const QString name = QString::fromStdString(element.name);
  const QString value = QString::fromStdString(element.value);

  if (const auto address = getAddress(name))
  {
    m_memory->setCell(*address, value);
    return;
  }

  if (name == INTERRUPT_REGISTER)
  {
    for (int bit = 0; bit < value.size(); ++bit)
      if (m_interrupts->index(bit, 1).data().toString() != value.mid(bit, 1))
        m_interrupts->setCell(bit, value.mid(bit, 1));
    return;
  }

  // "LDA 0 98", "JMP 100", "HLT", or a number before the first command
  const QStringList words = value.split(' ');
  for (int index : m_cellsOfElement.values(name))
  {
    Cell &cell = m_cells[index];
    switch (cell.part)
    {
      case Part::VALUE:   cell.value = value; break;
      case Part::BITS:    cell.value = QString::fromStdString(element.bits); break;
      case Part::COMMAND: cell.value = words.first(); break;
      case Part::INDEX:   cell.value = words.size() > 2 ? words[1] : QString(); break;
      case Part::ADDRESS: cell.value = words.size() > 1 ? words.last() : QString(); break;
    }
  }
}


void ComputerView::setLight(const std::string &element, Light light)
{
  const QString name = QString::fromStdString(element);
  const QColor color = light == Light::SOURCE ? SOURCE : TARGET;

  if (const auto address = getAddress(name))
  {
    m_memory->setLight(*address, *address, color);
    m_memoryTable->scrollTo(m_memory->index(*address, 0));
  }
  else if (name == INTERRUPT_REGISTER)
    m_interrupts->setLight(0, INTERRUPT_COUNT - 1, color);
  else if (name == "Register SW")
    for (const char *flag : {"Flag M", "Flag Z", "Flag O", "Flag C", "Flag S"})
      setLight(flag, light);
  else
    for (int index : m_cellsOfElement.values(name))
      m_cells[index].light = light;
}


void ComputerView::removeLights()
{
  for (Cell &cell : m_cells)
    cell.light = Light::NONE;
  m_memory->removeLight();
  m_interrupts->removeLight();
}


QRectF ComputerView::toWidget(const QRectF &place) const
{
  const double x = width() / WIDTH;
  const double y = height() / HEIGHT;
  return QRectF(place.x() * x, place.y() * y, place.width() * x, place.height() * y);
}


QFont ComputerView::getFont(double height, bool bold) const
{
  QFont result = font();
  const double scale = std::min(width() / WIDTH, this->height() / HEIGHT);
  result.setPixelSize(std::max(9, qRound(height * scale)));
  result.setBold(bold);
  return result;
}


void ComputerView::resizeEvent(QResizeEvent *event)
{
  QWidget::resizeEvent(event);

  m_memoryTable->setGeometry(toWidget(MEMORY).toRect());
  m_interruptTable->setGeometry(toWidget(INTERRUPTS).toRect());

  for (QTableView *table : {m_memoryTable, m_interruptTable})
  {
    table->setFont(getFont(15));
    table->verticalHeader()->setMinimumSectionSize(1);
    table->verticalHeader()->setDefaultSectionSize(table->fontMetrics().height() + 4);
    table->setColumnWidth(0, table->width() * 2 / 5);
  }
}


void ComputerView::paintEvent(QPaintEvent *)
{
  QPainter painter(this);
  painter.fillRect(rect(), BACKGROUND);

  drawBlock(painter, PORTS, "I/O", BLOCK);
  drawBlock(painter, CPU, "CPU", BLOCK);
  drawBlock(painter, ALU, "ALU", ALU_BLOCK);
  drawBlock(painter, MEMORY, "MEMORY", BLOCK);
  drawBlock(painter, INTERRUPTS, "INT", BLOCK);
  drawTicks(painter);

  for (const Cell &cell : m_cells)
    drawCell(painter, cell);

  painter.setPen(OPERATION_TEXT);
  painter.setFont(getFont(24, true));
  painter.drawText(toWidget(OPERATION), Qt::AlignLeft | Qt::AlignVCenter, m_operation);
}


void ComputerView::drawBlock(QPainter &painter, const QRectF &place, const QString &title, const QColor &color) const
{
  painter.setPen(QColor("gray"));
  painter.setBrush(color);
  painter.drawRect(toWidget(place));

  painter.setPen(Qt::black);
  painter.setFont(getFont(16, true));
  painter.drawText(toWidget(QRectF(place.x(), place.y() - 26, place.width(), 24)), Qt::AlignCenter, title);
}


void ComputerView::drawCell(QPainter &painter, const Cell &cell) const
{
  const bool isLit = cell.light != Light::NONE;
  const QColor color = cell.light == Light::SOURCE ? SOURCE : cell.light == Light::TARGET ? TARGET : CELL;

  painter.setPen(QColor("steelblue"));
  painter.setBrush(color);
  painter.drawRect(toWidget(cell.place));

  painter.setPen(isLit ? Qt::white : Qt::black);
  painter.setFont(getFont(16, isLit));
  painter.drawText(toWidget(cell.place), Qt::AlignCenter, cell.value);

  // The label may be wider than the cell
  painter.setPen(Qt::black);
  painter.setFont(getFont(15));
  painter.drawText(toWidget(cell.place.adjusted(-30, -24, 30, -cell.place.height())),
    Qt::AlignHCenter | Qt::AlignBottom, cell.label);
}


void ComputerView::drawTicks(QPainter &painter) const
{
  painter.setPen(Qt::black);
  painter.setFont(getFont(16, true));
  painter.drawText(toWidget(QRectF(352, 68, 260, 24)), Qt::AlignLeft | Qt::AlignVCenter, m_cycle.isEmpty() ? QString() : "Cycle: " + m_cycle);

  for (int tick = 0; tick < TICKS_IN_CYCLE; ++tick)
  {
    const bool isCurrent = tick == m_tick;
    const QRectF place = toWidget(QRectF(352 + tick * 52, 98, 46, 28));

    painter.setPen(isCurrent ? QColor("darkgreen") : QColor("tan"));
    painter.setBrush(isCurrent ? QColor("forestgreen") : QColor("cornsilk"));
    painter.drawRect(place);

    painter.setPen(isCurrent ? Qt::white : QColor("gray"));
    painter.setFont(getFont(16, isCurrent));
    painter.drawText(place, Qt::AlignCenter, QString("t%1").arg(tick));
  }
}
