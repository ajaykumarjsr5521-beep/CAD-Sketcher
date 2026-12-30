#pragma once

#include "Shape.h"

#include <QObject>
#include <QUndoStack>
#include <QVector>

// Holds the shapes. Every edit goes through the undo stack.
class SketchDocument : public QObject
{
    Q_OBJECT

public:
    explicit SketchDocument(QObject* parent = nullptr);

    const QVector<Shape>& shapes() const { return mShapes; }
    QUndoStack* undoStack() { return &mUndoStack; }

    void addShape(const Shape& shape);
    void removeShape(int index);
    void clear();

    bool save(const QString& path, QString* error);

    // If the file cannot be read, the current sketch is left unchanged
    bool load(const QString& path, QString* error);

signals:
    void changed();

private:
    friend class AddShapeCommand;
    friend class RemoveShapeCommand;

    void insertAt(int index, const Shape& shape);
    void takeAt(int index);

    QVector<Shape> mShapes;
    QUndoStack mUndoStack;
};
