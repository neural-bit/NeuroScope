#include "NeuroScope.h"
#include <QtWidgets/QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setWindowIcon(QIcon(":/NeuroScope/icon.png"));
    NeuroScope window;
    window.setWindowTitle("NeuroScope");
    window.show();
    return app.exec();
}
