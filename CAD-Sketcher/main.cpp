#include "stdafx.h"
#include "CADSketcher.h"
#include <QtWidgets/QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    CADSketcher window;
    window.show();
    return app.exec();
}
