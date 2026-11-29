#pragma once

#include <QImage>
#include <QRect>
#include <QString>
#include <QUndoStack>

class Document {
public:
    Document();
    bool loadImage(const QString &path);
    bool saveImage(const QString &path) const;
    void commitStroke(const QRect &rect, const QImage &strokeLayer);

    QImage image;
    QUndoStack undoStack;
};