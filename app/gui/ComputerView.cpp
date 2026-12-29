#include "ComputerView.h"

#include "MemoryModel.h"

#include <QContextMenuEvent>
#include <QHeaderView>
#include <QHelpEvent>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMenu>
#include <QMouseEvent>
#include <QRegularExpressionValidator>
#include <QPainter>
#include <QScrollBar>
#include <QTableView>
#include <QToolTip>

#include <algorithm>
#include <optional>
#include <utility>
#include <variant>


namespace
{
  // The size of the drawing
  const double WIDTH = 1253;
  const double HEIGHT = 690;

  const int MEMORY_SIZE = 32768;
  const int INTERRUPT_COUNT = 256;
  const int PORT_COUNT_ON_SCREEN = 4;
  const int TICKS_IN_CYCLE = 4;

  const QRectF PORTS(8, 60, 125, 440);
  const QRectF CPU(258, 40, 570, 570);
  const QRectF ALU(446, 262, 372, 200);
  const QRectF MEMORY(945, 40, 300, 570);
  const QRectF INTERRUPTS(668, 492, 150, 108);
  const QRectF IR(276, 548, 262, 28);
  const QRectF OPERATION(8, 632, 1237, 44);

  // The colours of the C# version
  const QColor BACKGROUND("lavender");
  const QColor BLOCK("wheat");
  const QColor ALU_BLOCK("bisque");
  const QColor CELL("lightskyblue");
  const QColor SOURCE("blue");
  const QColor TARGET("red");
  const QColor OPERATION_TEXT("darkred");

  const QString INTERRUPT_REGISTER = "Register INT";
  const QString HELP_HINT = "Right-click for help";

  // The fields of a command: 8 bits of the opcode, 1 of the addressing mode, 15 of the address
  const int COMMAND_BITS = 8;
  const int MODE_BITS = 1;
  const QString NO_FIELD = QChar(0x2013);   // a dash: the command does not have this field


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
  setMinimumSize(600, 360);   // with the editor and Help the window still fits in 1280

  m_memory = new MemoryModel(MEMORY_SIZE, QString(), "Double-click to change the cell\n" + HELP_HINT, this);
  m_interrupts = new MemoryModel(INTERRUPT_COUNT, "0", "Click to set or to cancel the interrupt\n" + HELP_HINT, this);
  m_memoryTable = createTable(m_memory);
  m_interruptTable = createTable(m_interrupts);

  connect(m_memory, &MemoryModel::edited, this, &ComputerView::cellEdited);

  // Qt reports a double click as one click, so it does not set and cancel at once
  m_interruptTable->viewport()->setCursor(Qt::PointingHandCursor);
  connect(m_interruptTable, &QTableView::clicked, this, [this](const QModelIndex &index)
  {
    if (m_status != RunStatus::EMPTY)
      emit interruptClicked(index.row(), index.siblingAtColumn(1).data().toString() != "1");
  });

  setMouseTracking(true);   // for the cursor over the ports
  createPortEditor();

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


// One field for all the ports, it is put over the port that is edited
void ComputerView::createPortEditor()
{
  m_portEditor = new QLineEdit(this);
  m_portEditor->setAccessibleName("Port value");
  m_portEditor->setAlignment(Qt::AlignCenter);
  // Only digits. If the number is too big, the controller explains it, as with the memory.
  m_portEditor->setValidator(new QRegularExpressionValidator(QRegularExpression("[0-9]{1,3}"), m_portEditor));
  m_portEditor->installEventFilter(this);
  m_portEditor->hide();
  connect(m_portEditor, &QLineEdit::returnPressed, this, [this] { closePortEditor(true); });
}


void ComputerView::closePortEditor(bool isAccepted)
{
  const int port = std::exchange(m_editedPort, -1);   // hiding takes the focus away and leads here again
  if (port < 0)
    return;

  const QString text = m_portEditor->text();
  const bool isRight = m_portEditor->hasAcceptableInput();
  m_portEditor->hide();
  if (isAccepted && isRight)
    emit portEdited(port, text.toInt());
}


// Escape cancels the new value, a click somewhere else accepts it, as in the memory
bool ComputerView::eventFilter(QObject *object, QEvent *event)
{
  if (object == m_portEditor && event->type() == QEvent::FocusOut)
    closePortEditor(true);
  if (object == m_portEditor && event->type() == QEvent::KeyPress && static_cast<QKeyEvent*>(event)->key() == Qt::Key_Escape)
  {
    closePortEditor(false);
    return true;
  }
  return QWidget::eventFilter(object, event);
}


// The number of the port, -1 if there is no port
int ComputerView::findPort(const QPointF &position) const
{
  for (int port = 0; port < PORT_COUNT_ON_SCREEN; ++port)
    if (toWidget(m_cells[m_cellsOfElement.value(QString("Port %1").arg(port))].place).contains(position))
      return port;
  return -1;
}


void ComputerView::mouseMoveEvent(QMouseEvent *event)
{
  const Qt::CursorShape shape = findPort(event->position()) >= 0 ? Qt::PointingHandCursor : Qt::ArrowCursor;
  if (cursor().shape() != shape)
    setCursor(shape);
  QWidget::mouseMoveEvent(event);
}


void ComputerView::mouseDoubleClickEvent(QMouseEvent *event)
{
  const int port = findPort(event->position());
  if (port < 0 || m_status == RunStatus::EMPTY)
    return;

  const Cell &cell = m_cells[m_cellsOfElement.value(QString("Port %1").arg(port))];
  m_editedPort = port;
  m_portEditor->setGeometry(toWidget(cell.place).toRect());
  m_portEditor->setFont(getFont(16));
  m_portEditor->setText(cell.value);
  m_portEditor->selectAll();
  m_portEditor->show();
  m_portEditor->setFocus();
}


// Several topics are possible: in a cell of the memory there is also a command
QVector<HelpTopic> ComputerView::getHelpTopics(const QPoint &position) const
{
  QVector<HelpTopic> topics;
  const auto addCommand = [&topics](const QString &text)
  {
    if (!text.isEmpty() && text.front().isLetter())   // not a number
      topics += getCommandTopic(text.section(' ', 0, 0));
  };

  if (toWidget(MEMORY).contains(position))
  {
    const QModelIndex cell = m_memoryTable->indexAt(m_memoryTable->viewport()->mapFrom(this, position));
    addCommand(cell.siblingAtColumn(1).data(Qt::EditRole).toString());
    if (cell.isValid())
      topics += getCellTopic(cell.row());
    else
      topics += { QString(), "the memory", "memory" };
    return topics;
  }

  if (toWidget(INTERRUPTS).contains(position))
    return { getElementTopic(INTERRUPT_REGISTER) };

  for (const Cell &cell : m_cells)
  {
    if (!toWidget(cell.place).contains(position))
      continue;
    if (cell.part == Part::COMMAND)
      addCommand(cell.value);
    topics += getElementTopic(cell.element);
    return topics;
  }

  if (toWidget(ALU).contains(position))
    topics += { QString(), "the ALU", "alu" };
  else if (toWidget(CPU).contains(position))
    topics += { QString(), "the CPU", "cpu" };
  else if (toWidget(PORTS).contains(position))
    topics += { QString(), "the I/O device", "ports" };
  return topics;
}


void ComputerView::contextMenuEvent(QContextMenuEvent *event)
{
  const QVector<HelpTopic> topics = getHelpTopics(event->pos());
  if (topics.isEmpty())
    return;

  auto *menu = new QMenu(this);
  menu->setAttribute(Qt::WA_DeleteOnClose);
  for (const HelpTopic &topic : topics)
  {
    // Without a page there is still the value of the element and its reason
    const bool isUseful = topic.isWritten() || !topic.element.isEmpty();
    const QString question = QString("What is %1?").arg(topic.title);
    QAction *action = menu->addAction(isUseful ? question : question + "  (not written yet)");
    action->setEnabled(isUseful);
    connect(action, &QAction::triggered, this, [this, topic] { emit helpRequested(topic); });
  }
  menu->popup(event->globalPos());
}


void ComputerView::createCells()
{
  const auto add = [this](const QString &element, const QString &label, const QRectF &place, Part part = Part::VALUE)
  {
    m_cellsOfElement.insert(element, static_cast<int>(m_cells.size()));
    m_cells.push_back({ element, label, place, part });
  };

  for (int port = 0; port < PORT_COUNT_ON_SCREEN; ++port)
  {
    const QString name = QString("Port %1").arg(port);
    add(name, name, QRectF(25, 118 + port * 100, 91, 28));
  }

  const auto addBuses = [&add](const QString &name, const QRectF &from, const QRectF &to)
  {
    const QRectF bus(from.right(), 0, to.left() - from.right(), 28);
    add(name + " Bus RW", "Read/Write", bus.translated(0, 190));
    // higher, because the bits take two lines
    add(name + " Bus Add", "Address", bus.translated(0, 271).adjusted(0, 0, 0, 18));
    add(name + " Bus Data", "Data", bus.translated(0, 361).adjusted(0, 0, 0, 18));
  };
  addBuses("IO", PORTS, CPU);
  addBuses("Memory", CPU, MEMORY);

  add("Flag E", "E", QRectF(276, 98, 24, 28));
  add("Flag F", "F", QRectF(300, 98, 24, 28));
  add("Register MBR", "MBR", QRectF(594, 98, 224, 28));
  add("Register A", "A", QRectF(520, 194, 224, 28));
  add("Register PC", "PC", QRectF(276, 194, 146, 28));

  // The flags are the bits of SW, which has no cell of its own
  int flag = 0;
  for (const char *name : {"M", "Z", "O", "C", "S"})
    add(QString("Flag ") + name, name, QRectF(276 + 24 * flag++, 276, 24, 28));

  add("Register X", "X", QRectF(276, 358, 146, 28));
  add("Register MAR", "MAR", QRectF(276, 440, 146, 28));
  add("Register IR", "Command", QRectF(IR.x(), IR.y(), 80, 28), Part::COMMAND);
  add("Register IR", "Mode", QRectF(IR.x() + 80, IR.y(), 40, 28), Part::MODE);
  add("Register IR", "Address", QRectF(IR.x() + 120, IR.y(), 142, 28), Part::ADDRESS);
  add("Register ICODE", "ICODE", QRectF(560, 548, 84, 28));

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


void ComputerView::setShowBits(bool showBits)
{
  m_showBits = showBits;
  m_memory->setShowBits(showBits);
  update();
}


void ComputerView::setStatus(RunStatus status)
{
  m_status = status;
  m_memory->setEditable(status != RunStatus::EMPTY && status != RunStatus::RUNNING);
}


void ComputerView::showChangeByHand(const ChangedByHand &change)
{
  removeLights();
  for (const ElementValue &element : change.elements)
    setValue(element);

  if (const auto *interrupt = std::get_if<InterruptInput>(&change.input))
    m_interrupts->setLight(interrupt->number, interrupt->number, TARGET);   // not the whole register
  else if (change.elements.size() == 1)
    setLight(change.elements.front().name, Light::TARGET);
  update();
}


void ComputerView::setValue(const ElementValue &element)
{
  const QString name = QString::fromStdString(element.name);
  const QString value = QString::fromStdString(element.value);

  if (const auto address = getAddress(name))
  {
    m_memory->setCell(*address, value, QString::fromStdString(element.bits));
    return;
  }

  if (name == INTERRUPT_REGISTER)
  {
    for (int bit = 0; bit < value.size(); ++bit)
      if (m_interrupts->index(bit, 1).data().toString() != value.mid(bit, 1))
        m_interrupts->setCell(bit, value.mid(bit, 1));
    return;
  }

  const QString bits = QString::fromStdString(element.bits);
  for (int index : m_cellsOfElement.values(name))
  {
    Cell &cell = m_cells[index];
    switch (cell.part)
    {
      case Part::VALUE:   cell.bits = bits; break;
      case Part::BITS:    cell.bits = bits; break;
      case Part::COMMAND: cell.bits = bits.left(COMMAND_BITS); break;
      case Part::MODE:    cell.bits = bits.mid(COMMAND_BITS, MODE_BITS); break;
      case Part::ADDRESS: cell.bits = bits.mid(COMMAND_BITS + MODE_BITS); break;
    }
    cell.value = getValue(cell, value);
  }
}


// What a cell shows when the bits are switched off
QString ComputerView::getValue(const Cell &cell, const QString &value)
{
  if (cell.part == Part::VALUE)
    return value;
  if (cell.part == Part::BITS)
    return cell.bits;

  bool isNumber = false;
  value.toInt(&isNumber);
  if (isNumber)   // before the first command
    return QString::number(cell.bits.toInt(nullptr, 2));

  const QStringList words = value.split(' ');   // "LDA 0 98", "JMP 100" or "HLT"
  switch (cell.part)
  {
    case Part::COMMAND: return words.first();
    case Part::MODE:    return words.size() > 2 ? words[1] : NO_FIELD;
    default:            return words.size() > 1 ? words.last() : NO_FIELD;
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


// In a small window it is smaller than the others, so that all the bits of a cell fit
QFont ComputerView::getTableFont(const QTableView *table) const
{
  QFont result = getFont(15);
  const QString widest = "32767" + QString(24, '0');
  const int space = table->width() - table->verticalScrollBar()->sizeHint().width() - 24;   // 24 for the margins
  while (table == m_memoryTable && result.pixelSize() > 6 && QFontMetrics(result).horizontalAdvance(widest) > space)
    result.setPixelSize(result.pixelSize() - 1);
  return result;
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
  closePortEditor(false);

  m_memoryTable->setGeometry(toWidget(MEMORY).toRect());
  m_interruptTable->setGeometry(toWidget(INTERRUPTS).toRect());

  for (QTableView *table : {m_memoryTable, m_interruptTable})
  {
    table->setFont(getTableFont(table));
    table->verticalHeader()->setMinimumSectionSize(1);
    table->verticalHeader()->setDefaultSectionSize(table->fontMetrics().height() + 4);
    table->setColumnWidth(0, table->fontMetrics().horizontalAdvance("32767") + 10);
  }
}


bool ComputerView::event(QEvent *event)
{
  if (event->type() != QEvent::ToolTip)
    return QWidget::event(event);

  const auto *help = static_cast<QHelpEvent*>(event);
  const QString text = getToolTip(help->pos());
  if (!text.isEmpty())
  {
    QToolTip::showText(help->globalPos(), text, this);
    return true;
  }

  QToolTip::hideText();
  event->ignore();
  return true;
}


// How to change a port, why some fields of IR are empty, and where the help is
QString ComputerView::getToolTip(const QPointF &position) const
{
  if (findPort(position) >= 0)
    return "Double-click to change the port\n" + HELP_HINT;

  for (const Cell &cell : m_cells)
  {
    if (!toWidget(cell.place).contains(position))
      continue;
    if (cell.value != NO_FIELD)
      return HELP_HINT;
    if (cell.part == Part::MODE)
      return (m_showBits ? "This command does not use this bit\n" : "This command has no addressing mode\n") + HELP_HINT;
    return (m_showBits ? "This command does not use these bits\n" : "This command has no address\n") + HELP_HINT;
  }
  return QString();
}


void ComputerView::paintEvent(QPaintEvent *)
{
  QPainter painter(this);
  painter.fillRect(rect(), BACKGROUND);

  drawBlock(painter, PORTS, "I/O", BLOCK);
  drawBlock(painter, CPU, "CPU", BLOCK);
  drawBlock(painter, ALU, "ALU", ALU_BLOCK);
  drawBlock(painter, MEMORY, "MEMORY", BLOCK);
  drawTicks(painter);

  for (const Cell &cell : m_cells)
    drawCell(painter, cell);

  // These registers are not one cell: INT is a table, IR has three fields with their own names
  drawName(painter, INTERRUPTS, "INT");
  drawName(painter, IR.translated(0, -24), "IR");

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

  const bool isNoField = !m_showBits && cell.value == NO_FIELD;
  painter.setPen(isLit ? QColor("white") : isNoField ? QColor("slategray") : QColor("black"));
  painter.setFont(getFont(16, isLit));
  painter.drawText(toWidget(cell.place), Qt::AlignCenter, m_showBits ? getBitLines(cell) : cell.value);

  drawName(painter, cell.place, cell.label);
}


// Only the big blocks have bold names, a register or a bus has a plain one
void ComputerView::drawName(QPainter &painter, const QRectF &place, const QString &name) const
{
  // The name may be wider than the place
  painter.setPen(Qt::black);
  painter.setFont(getFont(15));
  painter.drawText(toWidget(place.adjusted(-30, -24, 30, -place.height())), Qt::AlignHCenter | Qt::AlignBottom, name);
}


// A bus is too narrow for all its bits, so they take two lines
QString ComputerView::getBitLines(const Cell &cell)
{
  if (!cell.element.contains(" Bus ") || cell.bits.size() == 1)
    return cell.bits;
  const int half = static_cast<int>(cell.bits.size() + 1) / 2;
  return cell.bits.left(half) + '\n' + cell.bits.mid(half);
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
