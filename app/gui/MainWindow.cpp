#include "MainWindow.h"

#include "ComputerView.h"
#include "ControlPanel.h"
#include "EditorPanel.h"
#include "LogView.h"
#include "RunController.h"

#include <QAction>
#include <QCloseEvent>
#include <QDockWidget>
#include <QHBoxLayout>
#include <QMenuBar>
#include <QSplitter>


namespace
{
  const char *const EXAMPLE =
    "; start address\n100\n; number of lines\n9\n\n"
    "96  1\n97  5\n98  0\n\n"
    "100 LDA 0 98\n101 ADD 0 96\n102 STA 0 98\n103 OUT 0\n104 CMP 0 97\n105 JL 100\n";
}


MainWindow::MainWindow(RunController &usedController, QWidget *parent) :
  QMainWindow(parent), controller(usedController)
{
  setWindowTitle("PEMIC Simulator");
  setMinimumSize(1280, 720);

  createEditor();
  createCentre();
  createMenu();
  connectController();

  m_editor->setProgram(EXAMPLE);
  compile();   // Run works at once
}


void MainWindow::createEditor()
{
  m_editor = new EditorPanel;

  m_editorDock = new QDockWidget("Assembler Editor", this);
  m_editorDock->setObjectName("editorDock");
  m_editorDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
  m_editorDock->setWidget(m_editor);

  connect(m_editorDock, &QDockWidget::topLevelChanged, m_editor, &EditorPanel::setSeparate);
  connect(m_editor, &EditorPanel::returnClicked, m_editorDock, [this] { m_editorDock->setFloating(false); });

  addDockWidget(Qt::LeftDockWidgetArea, m_editorDock);
  resizeDocks({m_editorDock}, {360}, Qt::Horizontal);
}


void MainWindow::createCentre()
{
  m_control = new ControlPanel;
  m_computer = new ComputerView;
  m_log = new LogView;

  // The border between the computer and the log can be moved too
  auto *splitter = new QSplitter(Qt::Vertical);
  splitter->addWidget(m_computer);
  splitter->addWidget(m_log);
  splitter->setChildrenCollapsible(false);
  splitter->setStretchFactor(0, 4);
  splitter->setStretchFactor(1, 1);
  splitter->setSizes({780, 190});

  auto *centre = new QWidget;
  auto *layout = new QHBoxLayout(centre);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->setSpacing(0);
  layout->addWidget(m_control);
  layout->addWidget(splitter, 1);
  setCentralWidget(centre);
}


void MainWindow::createMenu()
{
  // Checked while the editor is visible, shows and hides it
  QAction *editor = m_editorDock->toggleViewAction();
  editor->setText("Assembly Editor");
  editor->setShortcut(QKeySequence("Ctrl+E"));
  menuBar()->addAction(editor);

  connect(menuBar()->addAction("New Run"), &QAction::triggered, &controller, &RunController::restart);

  // These get their work later
  for (const char *name : {"Save Report", "Set Events", "Help"})
    menuBar()->addAction(name)->setEnabled(false);

  connect(m_editorDock, &QDockWidget::visibilityChanged, m_control, [this]
  {
    m_control->setEditorVisible(!m_editorDock->isHidden());
  });
  connect(m_control, &ControlPanel::editCodeClicked, m_editorDock, [this]
  {
    m_editorDock->show();
    m_editorDock->raise();
    m_editor->setFocus();
  });
}


void MainWindow::connectController()
{
  // from the window to the simulator
  connect(m_editor, &EditorPanel::compileClicked, this, &MainWindow::compile);
  connect(m_control, &ControlPanel::runClicked, &controller, &RunController::run);
  connect(m_control, &ControlPanel::pauseClicked, &controller, &RunController::pause);
  connect(m_control, &ControlPanel::forwardClicked, &controller, &RunController::forward);
  connect(m_control, &ControlPanel::backClicked, &controller, &RunController::back);
  connect(m_control, &ControlPanel::delayChanged, &controller, &RunController::setDelay);
  controller.setDelay(m_control->getDelay());

  // from the simulator to the window
  connect(&controller, &RunController::statusChanged, m_control, &ControlPanel::setStatus);
  connect(&controller, &RunController::moved, m_computer, &ComputerView::showMovement);
  connect(&controller, &RunController::operationChanged, m_computer, &ComputerView::setOperation);
  connect(&controller, &RunController::programLoaded, m_log, &LogView::removeAll);
  connect(&controller, &RunController::logged, m_log, &LogView::add);
  connect(&controller, &RunController::ticksCancelled, m_log, &LogView::removeFrom);
  connect(&controller, &RunController::tickStarted, this, [this](const TickStarted &tick)
  {
    m_computer->showTick(tick);
    m_control->setTickCount(tick.number);
  });
  connect(&controller, &RunController::stateReceived, this, [this](const StateEvent &state)
  {
    m_computer->setState(state);
    m_control->setTickCount(state.tickCount);
  });
}


void MainWindow::closeEvent(QCloseEvent *event)
{
  event->setAccepted(m_editor->canLeaveProgram());
}


void MainWindow::compile()
{
  m_editor->showResult(controller.compile(m_editor->getProgram()));
}
