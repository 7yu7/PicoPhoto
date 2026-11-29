#pragma once

#include <QColor>

struct Brush {
    QColor color = Qt::black;
    int size = 5;
    bool antialiased = false;
};