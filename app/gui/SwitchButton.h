#pragma once

#include <QAbstractButton>
#include <QRect>
#include <QString>


// A lever between two names: "Text (o  ) Bits". Checked means the right one.
// It can be moved with the mouse, clicked, or switched with the space key.
class SwitchButton : public QAbstractButton
{
  Q_OBJECT

public:
  SwitchButton(const QString &leftName, const QString &rightName, QWidget *parent = nullptr);

  QSize sizeHint() const override;

protected:
  void paintEvent(QPaintEvent *event) override;
  void mousePressEvent(QMouseEvent *event) override;
  void mouseMoveEvent(QMouseEvent *event) override;
  bool hitButton(const QPoint &position) const override;
  void nextCheckState() override;

private:
  QRect getTrack() const;

  QString m_leftName;
  QString m_rightName;
  int m_pressedAt = -1;       // x of the mouse, -1 for the keyboard
  bool m_isMoved = false;     // the lever is moved, so the end of it is not a click
};
