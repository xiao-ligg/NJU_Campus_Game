#include <QApplication>
#include <QDebug>
#include <QPainter>
#include <QWidget>

#include "map.h"
#include "../core/game.h"
#include "../entity/player.h"
#include "mainwindow.h"

/**
 * @brief 一个简单的 Widget，用来测试地图渲染
 */

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);

    MainWindow* mainwindow=new MainWindow();
    mainwindow->show();

    return app.exec();
}
