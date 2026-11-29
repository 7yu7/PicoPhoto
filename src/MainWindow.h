#pragma once

#include <QMainWindow>
#include <QTabWidget>
#include <QUndoGroup>

#include "CanvasWidget.h"
#include "Document.h"
#include "Brush.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);

private:
    CanvasWidget* getCanvas();
    void setupMenus();
    void setupTabs();
    void newTab();
    void closeTab(int index);

    QTabWidget* tabs;
    QUndoGroup undoGroup;
    Brush brush;
};