#include "Document.h"

#include <QDebug>
#include <QPainter>

Document::Document() {
    image = QImage(600, 400, QImage::Format_ARGB32);
    image.fill(Qt::white);
    undoStack.setUndoLimit(50);
}

void Document::loadImage(const QString &path) {
    QImage loaded;
    if (loaded.load(path)) {
        undoStack.clear();
        image = loaded;
    } else {
        qDebug() << "Failed to load image from" << path;
    }
}

bool Document::saveImage(const QString &path) const {
    if (!image.save(path)) {
        qDebug() << "Failed to save image to" << path;
        return false;
    }
    return true;
}

class StrokeCommand : public QUndoCommand {
    public:
        StrokeCommand(Document *doc, const QRect &rect, const QImage &before, const QImage &after)
        : QUndoCommand("Brush Stroke"),
        doc(doc), rect(rect), before(before), after(after) {}
        
        void undo() override {
            QPainter p(&doc->image);
            p.setCompositionMode(QPainter::CompositionMode_Source);
            p.drawImage(rect.topLeft(), before);
        }
        void redo() override {
            QPainter p(&doc->image);
            p.setCompositionMode(QPainter::CompositionMode_Source);
            p.drawImage(rect.topLeft(), after);
        }

    private:
        Document *doc;
        QRect rect;
        QImage before;
        QImage after;
};

void Document::commitStroke(const QRect &rect, const QImage &strokeLayer) {
    if (rect.isEmpty()) return;

    QImage before = image.copy(rect);
    QImage after = before;
    {
        QPainter p(&after);
        p.drawImage(0, 0, strokeLayer, rect.x(), rect.y(), rect.width(), rect.height());
    }
    undoStack.push(new StrokeCommand(this, rect, before, after));
}