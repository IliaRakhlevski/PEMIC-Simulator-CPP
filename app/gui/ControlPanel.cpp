#include "ControlPanel.h"

#include <QCheckBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QVBoxLayout>


namespace
{
  const int MIN_DELAY = 50;       // milliseconds after every movement
  const int MAX_DELAY = 5000;
  const int DEFAULT_DELAY = 1000;
  const int MAX_ADDRESS = 32767;


  QPushButton* createButton(const QString &text, const QString &toolTip)
  {
    auto *button = new QPushButton(text);
    button->setMinimumHeight(34);
    button->setToolTip(toolTip);
    return button;
  }


  QSpinBox* createAddressBox(int value)
  {
    auto *box = new QSpinBox;
    box->setRange(0, MAX_ADDRESS);
    box->setValue(value);
    return box;
  }

}


ControlPanel::ControlPanel(QWidget *parent) : QWidget(parent)
{
  setFixedWidth(220);

  auto *run = new QGroupBox("Run");
  auto *runLayout = new QVBoxLayout(run);
  m_run = createButton("Run", "Run to the end of the program");
  m_pause = createButton("Pause", "Stop at once, also in the middle of a tick");
  connect(m_run, &QPushButton::clicked, this, &ControlPanel::runClicked);
  connect(m_pause, &QPushButton::clicked, this, &ControlPanel::pauseClicked);

  auto *mainButtons = new QHBoxLayout;
  mainButtons->addWidget(m_run);
  mainButtons->addWidget(m_pause);
  runLayout->addLayout(mainButtons);
  runLayout->addLayout(createSteps());

  m_delayText = new QLabel;
  m_delay = new QSlider(Qt::Horizontal);
  m_delay->setRange(MIN_DELAY, MAX_DELAY);
  m_delay->setValue(DEFAULT_DELAY);
  m_delay->setToolTip("The time between two movements. Can be changed during a run");
  m_fastRun = new QCheckBox("Fast Run");
  m_fastRun->setToolTip("No delay at all");
  m_tickCount = new QLabel;
  connect(m_delay, &QSlider::valueChanged, this, &ControlPanel::showDelay);
  connect(m_fastRun, &QCheckBox::toggled, this, &ControlPanel::showDelay);

  auto *speed = new QGroupBox("Speed");
  auto *speedLayout = new QVBoxLayout(speed);
  speedLayout->addWidget(m_delayText);
  speedLayout->addWidget(m_delay);
  speedLayout->addWidget(m_fastRun);
  speedLayout->addWidget(m_tickCount);

  auto *memory = new QGroupBox("Memory");
  auto *memoryLayout = new QFormLayout(memory);
  memoryLayout->addRow("From", createAddressBox(100));
  memoryLayout->addRow("To", createAddressBox(MAX_ADDRESS));
  memoryLayout->addRow(createButton("Clear Memory", "Clear the cells From - To"));
  memory->setEnabled(false);   // not connected yet

  m_editCode = createButton("Edit Code", "Show the assembler editor");
  connect(m_editCode, &QPushButton::clicked, this, &ControlPanel::editCodeClicked);

  QPushButton *setEvents = createButton("Set Events", "Interrupts and values of the ports");
  setEvents->setEnabled(false);   // not connected yet

  auto *layout = new QVBoxLayout(this);
  layout->addWidget(run);
  layout->addWidget(speed);
  layout->addWidget(memory);
  layout->addWidget(m_editCode);
  layout->addWidget(setEvents);
  layout->addStretch(1);

  showDelay();
  setTickCount(0);
  setStatus(RunStatus::EMPTY);
}


// A table: the row says how much, the column says where to
QGridLayout* ControlPanel::createSteps()
{
  struct Step
  {
    QString name;
    StepSize size;
    QString explanation;
  };
  const QVector<Step> steps = {
    { "Command", StepSize::COMMAND, "one line of the program" },
    { "Tick", StepSize::TICK, "one tick of the clock. A command takes 8: 4 to fetch it, 4 to execute it" },
    { "Movement", StepSize::MOVEMENT, "one value comes to one place" } };

  auto *table = new QGridLayout;
  table->setColumnStretch(0, 1);
  table->addWidget(new QLabel("Back"), 0, 1, Qt::AlignCenter);
  table->addWidget(new QLabel("Forward"), 0, 2, Qt::AlignCenter);

  int row = 1;
  for (const Step &step : steps)
  {
    QPushButton *back = createButton(QChar(0x25C0), "Undo: " + step.explanation +
      "\nWorks in a pause and after the end of the program");
    back->setAccessibleName(step.name + " back");
    back->setFixedWidth(48);
    connect(back, &QPushButton::clicked, this, [this, size = step.size] { emit backClicked(size); });
    m_back.push_back(back);

    QPushButton *forward = createButton(QChar(0x25B6), "Execute: " + step.explanation);
    forward->setAccessibleName(step.name + " forward");
    forward->setFixedWidth(48);
    connect(forward, &QPushButton::clicked, this, [this, size = step.size] { emit forwardClicked(size); });
    m_forward.push_back(forward);

    auto *name = new QLabel(step.name);
    name->setToolTip(step.explanation);
    table->addWidget(name, row, 0);
    table->addWidget(back, row, 1, Qt::AlignCenter);
    table->addWidget(forward, row, 2, Qt::AlignCenter);
    ++row;
  }
  return table;
}


int ControlPanel::getDelay() const
{
  return m_fastRun->isChecked() ? 0 : m_delay->value();
}


void ControlPanel::showDelay()
{
  m_delay->setEnabled(!m_fastRun->isChecked());
  m_delayText->setText(QString("Delay: %1 ms").arg(getDelay()));
  emit delayChanged(getDelay());
}


void ControlPanel::setStatus(RunStatus status)
{
  const bool canGo = status == RunStatus::READY || status == RunStatus::PAUSED;
  m_run->setEnabled(canGo || status == RunStatus::FINISHED);
  m_pause->setEnabled(status == RunStatus::RUNNING);
  for (QPushButton *forward : m_forward)
    forward->setEnabled(canGo);
  for (QPushButton *back : m_back)
    back->setEnabled(status == RunStatus::PAUSED || status == RunStatus::FINISHED);
}


void ControlPanel::setTickCount(std::uint64_t count)
{
  m_tickCount->setText(QString("Ticks: %1").arg(count));
}


void ControlPanel::setEditorVisible(bool isVisible)
{
  m_editCode->setEnabled(!isVisible);
}
