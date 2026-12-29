#pragma once

#include "../../Simulator/Events.h"
#include "HelpTopics.h"

#include <QTimer>
#include <QWidget>

class QLabel;
class QTextBrowser;


// The pages of Help. They are inside the program, in the resources. Over a page
// about a part of the computer there is what this part holds now, and why. Both
// come in one answer from the simulator, which is asked again after every change.
class HelpPanel : public QWidget
{
  Q_OBJECT

public:
  explicit HelpPanel(QWidget *parent = nullptr);

  void showContents();
  void showTopic(const HelpTopic &topic);
  void showOrigin(const OriginEvent &origin);      // the answer to originNeeded

  void setState(const StateEvent &state);
  void showMovement(const MovementEvent &movement);
  void showChangeByHand(const ChangedByHand &change);

signals:
  void exampleClicked(const QString &program);
  void originNeeded(const QString &element);

private:
  void openLink(const QUrl &link);
  QString getProgramOfPage() const;
  void setElement(const QString &element);
  void askAgain(const ElementValue &changed);

  QString m_element;        // the page is about it, may be empty
  QTimer m_questionTimer;   // at full speed many changes come at once, one question is enough

  QLabel *m_value = nullptr;
  QLabel *m_reason = nullptr;
  QTextBrowser *m_page = nullptr;
};
