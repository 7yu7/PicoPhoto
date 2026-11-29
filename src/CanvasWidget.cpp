#include "CanvasWidget.h"

#include <QCursor>
#include <QGuiApplication>
#include <QMouseEvent>
#include <QNativeGestureEvent>
#include <QPainter>
#include <algorithm>
#include <cmath>

CanvasWidget::CanvasWidget(QWidget *parent, Brush* brush) : QWidget(parent), brush(brush) {
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::CrossCursor);
    setMinimumSize(100, 100);
    rebuildBrush();
}

void CanvasWidget::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    QPainter painter(this);

    painter.translate(x_pos, y_pos);
    painter.scale(scale, scale);
    painter.drawImage(0, 0, document.image);

    // draws in-progress stroke
    if (isDrawing) {
        painter.drawImage(0, 0, strokeLayer);
    }
    
    // draw brush preview
    if (underMouse()) {
        QPen previewPen(Qt::white, 0);
        previewPen.setCosmetic(true);
        painter.setPen(previewPen);
        painter.setCompositionMode(QPainter::CompositionMode_Difference);
        painter.setRenderHint(QPainter::Antialiasing, false);

        painter.translate(std::floor((mouse_pos.x() - x_pos) / scale), std::floor((mouse_pos.y() - y_pos) / scale));
        painter.drawLines(brushOutline);
    }
}

void CanvasWidget::centerView() {
    scale = 0.95 * std::min(((double) width())/document.image.width(), ((double) height())/document.image.height());
    x_pos = width() / 2 - scale * document.image.width() / 2;
    y_pos = height() / 2 - scale * document.image.height() / 2;
    update();
}

QPointF CanvasWidget::screenToDocument(const QPointF &screenPos) const {
    double offset = (brush->size % 2 == 0) ? 0 : 0.5; // Keep brush on pixel center whether its even or odd sized
    return QPointF(std::floor((screenPos.x() - x_pos) / scale) + offset,
                   std::floor((screenPos.y() - y_pos) / scale) + offset);
}

void CanvasWidget::mouseMoveEvent(QMouseEvent *event) {
    QPointF new_mouse_pos = event->position();
    if (event->buttons() & Qt::MiddleButton) {
        x_pos += new_mouse_pos.x() - mouse_pos.x();
        y_pos += new_mouse_pos.y() - mouse_pos.y();
    } else if (event->buttons() & Qt::LeftButton) {
        drawStroke(screenToDocument(mouse_pos), screenToDocument(new_mouse_pos));
    }

    mouse_pos = new_mouse_pos;
    update();
}

void CanvasWidget::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        if (strokeLayer.size() != document.image.size()) {
            strokeLayer = QImage(document.image.size(), QImage::Format_ARGB32_Premultiplied);
        }
        strokeLayer.fill(Qt::transparent);
        isDrawing = true;
        dirtyRect = QRect();
        stampAt(screenToDocument(mouse_pos));
        update();
    }
}

void CanvasWidget::mouseReleaseEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton && isDrawing) {
        document.commitStroke(dirtyRect, strokeLayer);
        isDrawing = false;
        update();
    }
}

void CanvasWidget::showEvent(QShowEvent *event) {
    Q_UNUSED(event);
    mouse_pos = mapFromGlobal(QCursor::pos());
    update();
}
void CanvasWidget::leaveEvent(QEvent *event) {
    Q_UNUSED(event);
    update();
}

void CanvasWidget::wheelEvent(QWheelEvent *event) {
    bool isTrackpad = event->source() == Qt::MouseEventSynthesizedBySystem;
    bool ctrlModifier = QGuiApplication::queryKeyboardModifiers() & Qt::ControlModifier;

    // Mouse wheels zoom by default (Ctrl pans); trackpads pan by default (Ctrl zooms)
    if (ctrlModifier ^ isTrackpad) {
        x_pos += event->angleDelta().x();
        y_pos += event->angleDelta().y();
        update();
    } else {
        zoom(event->angleDelta().y() * 0.001);
    }
}

bool CanvasWidget::event(QEvent *event) {
    if (event->type() == QEvent::NativeGesture) {
        auto *gesture = static_cast<QNativeGestureEvent *>(event);

        if (gesture->gestureType() == Qt::ZoomNativeGesture) {
            zoom(gesture->value());
            return true;
        }
    }

    return QWidget::event(event);
}

void CanvasWidget::zoom(double value) {
    double old_scale = scale;
    scale *= std::exp(value);

    x_pos = mouse_pos.x() - (mouse_pos.x() - x_pos) * (scale / old_scale);
    y_pos = mouse_pos.y() - (mouse_pos.y() - y_pos) * (scale / old_scale);

    update();
}

void CanvasWidget::stampAt(const QPointF &pos) {
    const int brushSize = brush->size;
    const int startX = std::floor(pos.x()) - brushSize/2;
    const int startY = std::floor(pos.y()) - brushSize/2;
    const QColor color = brush->color;

    QRect stampRect(startX, startY, brushSize, brushSize);
    dirtyRect = dirtyRect.united(stampRect.intersected(document.image.rect())); // Keep track of the modified area (optimizes undo)

    if (color.alpha() == 0) return;

    for (int maskY = 0; maskY < brushSize; maskY++) {
        int imageY = startY + maskY;
        if (imageY < 0 || imageY >= strokeLayer.height()) continue;

        QRgb *imageRow = (QRgb *)strokeLayer.scanLine(imageY);

        for (int maskX = 0; maskX < brushSize; maskX++) {
            int imageX = startX + maskX;
            if (imageX < 0 || imageX >= strokeLayer.width()) continue;

            uint8_t maskAlpha = brushMask[maskY * brushSize + maskX];
            if (maskAlpha == 0) continue;

            int newAlpha = (color.alpha() * maskAlpha + 127) / 255;
            if (newAlpha > qAlpha(imageRow[imageX])) { // Keep max alpha per pixel so overlapping stamps don't build up opacity
                imageRow[imageX] = qPremultiply(qRgba(color.red(), color.green(), color.blue(), newAlpha));
            }
        }
    }
}

void CanvasWidget::drawStroke(const QPointF &from, const QPointF &to) {
    double dx = to.x() - from.x();
    double dy = to.y() - from.y();
    double dist = std::hypot(dx, dy);
    double stepSize = (dist > 100.0) ? std::max(1.0, brush->size * 0.1) : 1.0; // Larger step size on long, fast strokes for optimization
    int steps = std::max(1, (int)std::ceil(dist / stepSize));

    for (int i = 0; i <= steps; ++i) {
        double t = (double)(i) / steps;
        stampAt(QPointF(from.x() + dx * t, from.y() + dy * t));
    }
}

void CanvasWidget::rebuildBrush() {
    brushOutline.clear();

    const int size = brush->size;
    const double center = (size - 1) / 2.0;
    const double r = brush->size / 2.0;

    // Brush Mask
    brushMask.resize(size * size);
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            double dx = x - center;
            double dy = y - center;
            double dist = std::sqrt(dx * dx + dy * dy);
    
            uint8_t alpha = 0;
            if (!brush->antialiased) {
                alpha = (dx * dx + dy * dy < r*r) ? 255 : 0;
            } else {
                alpha = std::round(std::clamp(r + 0.5 - dist, 0.0, 1.0) * 255.0);
            }
            brushMask[y * size + x] = alpha;
        }
    }

    // Brush Outline
    auto isFilled = [&](int x, int y) {
        if (x < 0 || x >= size || y < 0 || y >= size) return false;
        return brushMask[y * size + x] > 0;
    };

    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            if (!isFilled(x, y)) continue;

            // Coordinates relative to cursor
            int px = x - size / 2;
            int py = y - size / 2;

            // Add outline on edges between filled and empty pixels
            if (!isFilled(x, y - 1)) brushOutline.append(QLineF(px, py, px + 1, py));
            if (!isFilled(x, y + 1)) brushOutline.append(QLineF(px, py + 1, px + 1, py + 1));
            if (!isFilled(x - 1, y)) brushOutline.append(QLineF(px, py, px, py + 1));
            if (!isFilled(x + 1, y)) brushOutline.append(QLineF(px + 1, py, px + 1, py + 1));
        }
    }

    update();
}