#pragma once

#include <QMainWindow>

class ComputerView;
class ControlPanel;
class EditorPanel;
class HelpPanel;
class QAction;
class QDockWidget;
class LogView;
class RunController;


// The main window: the editor on the left, then the control panel, the computer
// and the log under it, and Help on the right when it is needed. The editor and
// Help can be resized, hidden or taken out of the window.
class MainWindow : public QMainWindow
{
  Q_OBJECT

public:
  // The controller must live longer than the window
  explicit MainWindow(RunController &usedController, QWidget *parent = nullptr);

protected:
  void closeEvent(QCloseEvent *event) override;

private:
  void createEditor();
  void createHelp();
  void createCentre();
  void createMenu();
  void connectController();
  void compile();
  void updateSaveReport();
  void saveReport();
  void openExample(const QString &program);

  RunController &controller;

  // Qt deletes these objects together with the window
  QDockWidget *m_editorDock = nullptr;
  EditorPanel *m_editor = nullptr;
  QDockWidget *m_helpDock = nullptr;
  HelpPanel *m_help = nullptr;
  ControlPanel *m_control = nullptr;
  ComputerView *m_computer = nullptr;
  LogView *m_log = nullptr;
  QAction *m_saveReport = nullptr;
};
