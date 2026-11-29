#include "MainWindow.h"

#include <QMenuBar>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QSpinBox>
#include <QLabel>
#include <QPushButton>
#include <QCheckBox>
#include <QShortcut>
#include <QColorDialog>
#include <QInputDialog>
#include <QLineEdit>
#include <QGuiApplication>
#include <QMessageBox>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("PicoPhoto");
    resize(800, 600);
    
    setupTabs();
    setupMenus();
    show();
    newTab();
}

CanvasWidget* MainWindow::getCanvas() {
    return qobject_cast<CanvasWidget *>(tabs->currentWidget());
}

void MainWindow::setupMenus() {

    // File Menu
    QMenu *fileMenu = menuBar()->addMenu("File");

    QAction *openAction = fileMenu->addAction("Open");
    openAction->setShortcut(QKeySequence::Open);

    QAction *saveAction = fileMenu->addAction("Save as");
    saveAction->setShortcut(QKeySequence::Save);

    connect(openAction, &QAction::triggered, this, [this]() {
        QString path = QFileDialog::getOpenFileName(
            this,
            "Select an Image",
            QString(),
            "Images (*.png *.jpg *.jpeg *.bmp)"
        );

        CanvasWidget* canvas = getCanvas();
        if (!path.isEmpty()) {
            if (canvas->document.loadImage(path)) {
                tabs->setTabText(tabs->currentIndex(), QFileInfo(path).fileName());
                canvas->centerView();
            } else {
                QMessageBox::warning(this, "Error", "Failed to open image.");
            }
        }
    });

    connect(saveAction, &QAction::triggered, this, [this]() {
        QString path = QFileDialog::getSaveFileName(
            this,
            "Save Image",
            QString(),
            "PNG Image (*.png);;JPEG Image (*.jpg *.jpeg)"
        );

        CanvasWidget* canvas = getCanvas();
        if (!path.isEmpty()) {
            if (!canvas->document.saveImage(path)) {
                QMessageBox::warning(this, "Error", "Failed to save image.");
            }
        }
    });

    QAction *newTabAction = fileMenu->addAction("New Tab");
    newTabAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_T));
    connect(newTabAction, &QAction::triggered, this, &MainWindow::newTab);

    // Edit Menu
    QMenu *editMenu = menuBar()->addMenu("Edit");

    QAction *undoAction = undoGroup.createUndoAction(this, "Undo");
    undoAction->setShortcut(QKeySequence::Undo);
    editMenu->addAction(undoAction);

    QAction *redoAction = undoGroup.createRedoAction(this, "Redo");
    redoAction->setShortcut(QKeySequence::Redo);
    editMenu->addAction(redoAction);

    connect(&undoGroup, &QUndoGroup::indexChanged, this, [this]() {
        getCanvas()->update();
    });

    // Brush Menu
    QWidget *brushBar = new QWidget(this);
    auto *layout = new QHBoxLayout(brushBar);
    layout->setContentsMargins(6, 2, 6, 2);
    layout->setSpacing(8);

    layout->addWidget(new QLabel("Color:", brushBar));
    QPushButton *colorButton = new QPushButton(brushBar);
    colorButton->setFixedSize(20, 20);
    colorButton->setStyleSheet("background-color: black; border: 1px solid #666;");
    layout->addWidget(colorButton);

    QObject::connect(colorButton, &QPushButton::clicked, this, [this, colorButton]() {
        QColor newColor = QColorDialog::getColor(brush.color, this, "Select Color", QColorDialog::ShowAlphaChannel);
        if (newColor.isValid()) {
            brush.color = newColor;
            colorButton->setStyleSheet(
                QString("background-color: %1; border: 1px solid #666;").arg(newColor.name(QColor::HexArgb))
            );
        }
    });

    layout->addWidget(new QLabel("Size:", brushBar));
    QSpinBox *sizeSpin = new QSpinBox(brushBar);
    sizeSpin->setRange(1, 200);
    sizeSpin->setValue(5);
    sizeSpin->setSuffix(" px");
    layout->addWidget(sizeSpin);

    connect(sizeSpin, &QSpinBox::valueChanged, this, [this](int value) {
        brush.size = value;
        getCanvas()->rebuildBrush();
    });

    auto *decSize = new QShortcut(QKeySequence(Qt::Key_BracketLeft), this);
    connect(decSize, &QShortcut::activated, this, [sizeSpin]() {sizeSpin->setValue(sizeSpin->value() - 1);});

    auto *incSize = new QShortcut(QKeySequence(Qt::Key_BracketRight), this);
    connect(incSize, &QShortcut::activated, this, [sizeSpin]() {sizeSpin->setValue(sizeSpin->value() + 1);});

    QCheckBox *aaCheck = new QCheckBox("Antialiasing", brushBar);
    layout->addWidget(aaCheck);

    connect(aaCheck , &QCheckBox::toggled, this, [this](bool checked) {
        brush.antialiased = checked;
        getCanvas()->rebuildBrush();
    });

    menuBar()->setCornerWidget(brushBar, Qt::TopRightCorner);
}

void MainWindow::setupTabs() {
    tabs = new QTabWidget(this);
    tabs->setTabsClosable(true);
    tabs->setMovable(true);
    tabs->setDocumentMode(true);
    tabs->setUsesScrollButtons(true);
    tabs->setTabBarAutoHide(true);
    setCentralWidget(tabs);

    connect(tabs, &QTabWidget::tabCloseRequested, this, &MainWindow::closeTab);

    auto *closeTabShortcut = new QShortcut(QKeySequence::Close, this);
    connect(closeTabShortcut, &QShortcut::activated, this, [this]() {closeTab(tabs->currentIndex());});

    connect(tabs, &QTabWidget::currentChanged, this, [this]() {
        undoGroup.setActiveStack(&getCanvas()->document.undoStack);
        getCanvas()->rebuildBrush();
    });

    connect(tabs, &QTabWidget::tabBarDoubleClicked, this, [this](int index) {
        if (!(QGuiApplication::mouseButtons() & Qt::LeftButton)) return;
        
        if (index == -1) newTab(); // double-clicking empty space on the tab bar
        else {
            bool ok = false;
            QString name = QInputDialog::getText(
                this, "Rename Tab", "Tab name:",
                QLineEdit::Normal, tabs->tabText(index), &ok
            );
            if (ok && !name.trimmed().isEmpty()) {
                tabs->setTabText(index, name.trimmed());
            }
        }
    });
}

void MainWindow::newTab() {
    CanvasWidget* newCanvas = new CanvasWidget(this, &brush);
    int index = tabs->addTab(newCanvas, QString("Untitled %1").arg(tabs->count() + 1));
    tabs->setCurrentIndex(index);
    newCanvas->centerView();
}

void MainWindow::closeTab(int index) {
    if (tabs->count() == 1) return;
    QWidget *w = tabs->widget(index);
    tabs->removeTab(index);
    w->deleteLater();
}