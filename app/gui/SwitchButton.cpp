#include "SwitchButton.h"

#include <QApplication>
#include <QColor>
#include <QMouseEvent>
#include <QPainter>

#include <cstdlib>
#include <utility>


namespace
{
  const int TRACK_WIDTH = 52;
  const int TRACK_HEIGHT = 26;
  const int GAP = 3;          // between the lever and the edge of the track
  const int NAME_WIDTH = 50;

  // The track shows the chosen side by its colour too
  const QColor LEFT_COLOR("steelblue");
  const QColor RIGHT_COLOR("darkorange");
}


SwitchButton::SwitchButton(const QString &leftName, const QString &rightName, QWidget *parent) :
  QAbstractButton(parent), m_leftName(leftName), m_rightName(rightName)
{
  setCheckable(true);
  setCursor(Qt::PointingHandCursor);
  setFocusPolicy(Qt::StrongFocus);
}


QSize SwitchButton::sizeHint() const
{
  return QSize(TRACK_WIDTH + 2 * NAME_WIDTH, TRACK_HEIGHT + 4);
}


QRect SwitchButton::getTrack() const
{
  return QRect((width() - TRACK_WIDTH) / 2, (height() - TRACK_HEIGHT) / 2, TRACK_WIDTH, TRACK_HEIGHT);
}


void SwitchButton::paintEvent(QPaintEvent *)
{
  QPainter painter(this);
  painter.setRenderHint(QPainter::Antialiasing);

  const QRect track = getTrack();
  painter.setPen(hasFocus() ? QPen(QColor("darkblue"), 2) : QPen(Qt::NoPen));
  painter.setBrush(isChecked() ? RIGHT_COLOR : LEFT_COLOR);
  painter.drawRoundedRect(track, TRACK_HEIGHT / 2.0, TRACK_HEIGHT / 2.0);

  const int size = TRACK_HEIGHT - 2 * GAP;
  const int x = isChecked() ? track.right() + 1 - GAP - size : track.left() + GAP;
  painter.setPen(Qt::NoPen);
  painter.setBrush(Qt::white);
  painter.drawEllipse(x, track.top() + GAP, size, size);

  // The name of the chosen side is bold
  const auto drawName = [&](const QRect &place, Qt::Alignment side, const QString &name, bool isChosen)
  {
    QFont nameFont = font();
    nameFont.setBold(isChosen);
    painter.setFont(nameFont);
    painter.setPen(isChosen ? Qt::black : Qt::darkGray);
    painter.drawText(place, side | Qt::AlignVCenter, name);
  };
  const int space = 8;
  drawName(QRect(0, 0, track.left() - space, height()), Qt::AlignRight, m_leftName, !isChecked());
  drawName(QRect(track.right() + space, 0, width() - track.right() - space, height()), Qt::AlignLeft, m_rightName, isChecked());
}


void SwitchButton::mousePressEvent(QMouseEvent *event)
{
  m_pressedAt = event->position().toPoint().x();
  m_isMoved = false;
  QAbstractButton::mousePressEvent(event);
}


void SwitchButton::mouseMoveEvent(QMouseEvent *event)
{
  const int x = event->position().toPoint().x();
  if ((event->buttons() & Qt::LeftButton) && std::abs(x - m_pressedAt) >= QApplication::startDragDistance())
    m_isMoved = true;
  if (m_isMoved)
    setChecked(x > width() / 2);
  QAbstractButton::mouseMoveEvent(event);
}


bool SwitchButton::hitButton(const QPoint &position) const
{
  return !m_isMoved && rect().contains(position);
}


// A click on a name chooses this name, a click on the lever moves it to the other side
void SwitchButton::nextCheckState()
{
  const int x = std::exchange(m_pressedAt, -1);
  const QRect track = getTrack();
  if (x < 0 || (x >= track.left() && x <= track.right()))
    setChecked(!isChecked());
  else
    setChecked(x > track.right());
}
