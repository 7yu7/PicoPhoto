#pragma once

#include <QWidget>

#include "Document.h"
#include "Brush.h"

class CanvasWidget : public QWidget {
    Q_OBJECT

    public:
        CanvasWidget(QWidget *parent, Brush* brush);
        void centerView();
        void rebuildBrush();
        
        Document document;
        Brush* brush;
        bool isDrawing = false;

    protected:
        void paintEvent(QPaintEvent *event) override;
        void mouseMoveEvent(QMouseEvent *event) override;
        void mousePressEvent(QMouseEvent *event) override;
        void mouseReleaseEvent(QMouseEvent *event) override;
        void showEvent(QShowEvent *event) override;
        void leaveEvent(QEvent *event) override;
        void wheelEvent(QWheelEvent *event) override;
        bool event(QEvent *event) override;
        
    private:
        void zoom(double value);
        QPointF screenToDocument(const QPointF &screenPos) const;
        void stampAt(const QPointF &pos);
        void drawStroke(const QPointF &from, const QPointF &to);

        int x_pos = 0;
        int y_pos = 0;
        double scale = 1.0;
        QPointF mouse_pos;
        QImage strokeLayer;
        QVector<uint8_t> brushMask;
        QVector<QLineF> brushOutline;
        QRect dirtyRect;
};
