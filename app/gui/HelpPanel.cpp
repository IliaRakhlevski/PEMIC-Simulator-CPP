#include "HelpPanel.h"

#include <QDesktopServices>
#include <QHBoxLayout>
#include <QImage>
#include <QLabel>
#include <QPushButton>
#include <QTextBlock>
#include <QTextBrowser>
#include <QVBoxLayout>


namespace
{
  const QString CONTENTS = "contents";
  const QString INTERRUPT_REGISTER = "Register INT";
  const int PICTURE_SCALE = 3;
  const QString EXAMPLE_LINK = "example";   // <a href="example:open">

  const char *const STYLE =
    "h2 { color: darkblue; }"
    "pre { background-color: #f0f0f0; font-family: Consolas, 'Courier New', monospace; }"
    "td { padding: 2px 10px 2px 0px; }";


  QUrl getUrl(const QString &page)
  {
    return QUrl("qrc:/help/" + page + ".html");
  }


  // The pictures are drawn three times larger, for sharp screens. The browser itself
  // makes them smaller roughly, and thin lines disappear, so it gets them in the right size.
  class HelpBrowser : public QTextBrowser
  {
  public:
    QVariant loadResource(int type, const QUrl &name) override
    {
      const QVariant resource = QTextBrowser::loadResource(type, name);
      if (name.path().endsWith(".txt"))   // a license; the browser takes every page for HTML
        return "<p style=\"margin: 0; white-space: pre-wrap\">" +
               QString::fromUtf8(resource.toByteArray()).remove('\r').toHtmlEscaped() + "</p>";
      if (type != QTextDocument::ImageResource)
        return resource;

      const QImage picture = QImage::fromData(resource.toByteArray());
      if (picture.isNull())
        return resource;
      return picture.scaledToWidth(qRound(picture.width() * devicePixelRatioF() / PICTURE_SCALE), Qt::SmoothTransformation);
    }
  };


  // "waiting 5, 7", from 256 characters 0 and 1
  QString getWaitingInterrupts(const QString &bits)
  {
    QStringList numbers;
    for (qsizetype number = bits.indexOf('1'); number >= 0; number = bits.indexOf('1', number + 1))
      numbers += QString::number(number);
    return numbers.isEmpty() ? "no interrupt waits" : "waiting " + numbers.join(", ");
  }
}


HelpPanel::HelpPanel(QWidget *parent) : QWidget(parent)
{
  auto *contents = new QPushButton("Contents");
  auto *previous = new QPushButton("Previous page");
  previous->setEnabled(false);

  m_value = new QLabel;
  m_value->setStyleSheet("background: lightskyblue; padding: 6px; font-size: 15px;");
  m_value->setTextInteractionFlags(Qt::TextSelectableByMouse);
  m_value->setWordWrap(true);
  m_value->hide();

  m_reason = new QLabel;
  m_reason->setStyleSheet("background: lightyellow; border: 1px solid darkgray; padding: 6px; font-size: 15px;");
  m_reason->setTextInteractionFlags(Qt::TextSelectableByMouse);
  m_reason->setWordWrap(true);
  m_reason->hide();

  m_page = new HelpBrowser;
  m_page->document()->setDefaultStyleSheet(STYLE);
  m_page->setOpenLinks(false);
  QFont font = m_page->font();
  font.setPointSize(11);
  m_page->setFont(font);

  auto *buttons = new QHBoxLayout;
  buttons->addWidget(contents);
  buttons->addWidget(previous);
  buttons->addStretch();

  auto *layout = new QVBoxLayout(this);
  layout->setContentsMargins(6, 6, 6, 6);
  layout->addLayout(buttons);
  layout->addWidget(m_value);
  layout->addWidget(m_reason);
  layout->addWidget(m_page, 1);

  connect(contents, &QPushButton::clicked, this, &HelpPanel::showContents);
  connect(previous, &QPushButton::clicked, m_page, &QTextBrowser::backward);
  connect(m_page, &QTextBrowser::backwardAvailable, previous, &QPushButton::setEnabled);
  connect(m_page, &QTextBrowser::anchorClicked, this, &HelpPanel::openLink);
  connect(m_page, &QTextBrowser::sourceChanged, this, [this](const QUrl &url)
  {
    setElement(getElementOfPage(url.fileName().section('.', 0, 0)));
  });

  m_questionTimer.setSingleShot(true);
  connect(&m_questionTimer, &QTimer::timeout, this, [this]
  {
    if (!m_element.isEmpty())
      emit originNeeded(m_element);
  });
}


void HelpPanel::showContents()
{
  m_page->setSource(getUrl(CONTENTS));
  setElement(QString());
}


void HelpPanel::showTopic(const HelpTopic &topic)
{
  m_page->setSource(getUrl(topic.isWritten() ? topic.page : CONTENTS));
  setElement(topic.element);   // a page may tell about several elements, this one was clicked
}


void HelpPanel::showOrigin(const OriginEvent &origin)
{
  if (QString::fromStdString(origin.element.name) != m_element)
    return;   // it is late: something else is shown already

  const QString name = QString::fromStdString(getReadableName(origin.element.name));
  const QString value = QString::fromStdString(origin.element.value);
  const QString bits = QString::fromStdString(origin.element.bits);
  const bool isInterrupts = m_element == INTERRUPT_REGISTER;   // 256 bits, too many to show

  QString now = value.isEmpty() ? "empty" : value;
  if (isInterrupts)
    now = getWaitingInterrupts(value);
  now = QString("<b>%1 now: %2</b>").arg(name.left(1).toUpper() + name.mid(1), now);
  if (!isInterrupts && bits.size() > 1 && !value.isEmpty())
    now += "<br>Bits: " + bits;
  m_value->setText(now);
  m_value->show();

  QString question = QString(name.contains(" bus ") ? "Why %1 on %2?" : "Why %1 in %2?").arg(value, name);
  if (value.isEmpty())
    question = QString("Why is %1 empty?").arg(name);
  else if (isInterrupts)
    question = QString("Why is %1 like this?").arg(name);

  const QString answer = QString::fromStdString(explain(origin.element.name, origin.element.value, origin.origin));
  m_reason->setText("<b>" + question + "</b><br>" + answer.toHtmlEscaped().replace("\n", "<br>"));
  m_reason->show();
}


void HelpPanel::openLink(const QUrl &link)
{
  if (link.scheme() == EXAMPLE_LINK)
    emit exampleClicked(getProgramOfPage());
  else if (link.scheme() == "https")
    QDesktopServices::openUrl(link);   // in the real browser
  else
    m_page->setSource(link);
}


// The program is written on the page itself, between <pre> and </pre>
QString HelpPanel::getProgramOfPage() const
{
  QStringList lines;
  for (QTextBlock block = m_page->document()->begin(); block.isValid(); block = block.next())
    if (block.blockFormat().nonBreakableLines())
      lines += block.text();
  return lines.join('\n') + '\n';
}


// After a step back the value may be the same, but not the reason
void HelpPanel::setState(const StateEvent&)
{
  m_questionTimer.start(0);
}


void HelpPanel::showMovement(const MovementEvent &movement)
{
  askAgain(movement.to);
}


void HelpPanel::showChangeByHand(const ChangedByHand &change)
{
  for (const ElementValue &value : change.elements)
    askAgain(value);
}


void HelpPanel::askAgain(const ElementValue &changed)
{
  if (QString::fromStdString(changed.name) == m_element && !m_questionTimer.isActive())
    m_questionTimer.start(0);
}


void HelpPanel::setElement(const QString &element)
{
  if (element != m_element)   // the answer about the new one comes soon
  {
    m_value->hide();
    m_reason->hide();
  }
  m_element = element;
  m_questionTimer.start(0);
}
