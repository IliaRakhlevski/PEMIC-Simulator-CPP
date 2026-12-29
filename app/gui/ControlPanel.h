#pragma once

#include "../../Simulator/Channel.h"

#include <QVector>
#include <QWidget>

class QCheckBox;
class QGridLayout;
class QGroupBox;
class QLabel;
class QPushButton;
class QSlider;


// The buttons of a run, the delay, the number of ticks and the memory commands
class ControlPanel : public QWidget
{
  Q_OBJECT

public:
  explicit ControlPanel(QWidget *parent = nullptr);

  int getDelay() const;   // milliseconds, 0 in a fast run

  void setStatus(RunStatus status);   // only the buttons that make sense are enabled
  void setTickCount(std::uint64_t count);
  void setEditorVisible(bool isVisible);   // then there is nothing for Edit Code to open

signals:
  void runClicked();
  void pauseClicked();
  void forwardClicked(StepSize size);
  void backClicked(StepSize size);
  void delayChanged(int milliseconds);
  void editCodeClicked();
  void showBitsToggled(bool showBits);
  void clearMemoryClicked(int from, int to);

private:
  QGridLayout* createSteps();
  void showDelay();

  QPushButton *m_run = nullptr;
  QPushButton *m_pause = nullptr;
  QPushButton *m_editCode = nullptr;
  QVector<QPushButton*> m_forward;
  QVector<QPushButton*> m_back;
  QSlider *m_delay = nullptr;
  QGroupBox *m_memory = nullptr;
  QCheckBox *m_fastRun = nullptr;
  QLabel *m_delayText = nullptr;
  QLabel *m_tickCount = nullptr;
};
