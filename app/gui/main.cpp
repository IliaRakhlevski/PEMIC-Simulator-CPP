#include "MainWindow.h"
#include "RunController.h"

#include "../../Simulator/Simulator.h"

#include <QApplication>
#include <QIcon>


int main(int argc, char *argv[])
{
  QApplication app(argc, argv);
  QApplication::setStyle("fusion");  // looks the same on every system
  QApplication::setWindowIcon(QIcon(":/computer.ico"));

  // Everything is created here and passed inside. It is destroyed in the opposite
  // order: the thread of the simulator ends while the channel still exists.
  Computer computer;
  Channel channel;
  Simulator simulator(computer, channel);

  RunController controller(channel);
  MainWindow window(controller);
  window.showMaximized();

  return app.exec();
}
