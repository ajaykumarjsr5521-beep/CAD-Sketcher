#include "stdafx.h"
#include "SketchDocument.h"

namespace
{
const char* const kFormatName = "cad-sketch";
const int kFormatVersion = 1;
}

class AddShapeCommand : public QUndoCommand
{
public:
    AddShapeCommand(SketchDocument& document, const Shape& shape)
        : QUndoCommand("add shape"), mDocument(document), mShape(shape),
          mIndex(int(document.shapes().size()))
    {}

    void redo() override { mDocument.insertAt(mIndex, mShape); }
    void undo() override { mDocument.takeAt(mIndex); }

private:
    SketchDocument& mDocument;
    Shape mShape;
    int mIndex;
};

class RemoveShapeCommand : public QUndoCommand
{
public:
    RemoveShapeCommand(SketchDocument& document, int index)
        : QUndoCommand("delete shape"), mDocument(document),
          mShape(document.shapes().at(index)), mIndex(index)
    {}

    void redo() override { mDocument.takeAt(mIndex); }
    void undo() override { mDocument.insertAt(mIndex, mShape); }

private:
    SketchDocument& mDocument;
    Shape mShape;
    int mIndex;
};

SketchDocument::SketchDocument(QObject* parent)
    : QObject(parent)
{}

void SketchDocument::addShape(const Shape& shape)
{
    mUndoStack.push(new AddShapeCommand(*this, shape));
}

void SketchDocument::removeShape(int index)
{
    if (index >= 0 && index < mShapes.size())
        mUndoStack.push(new RemoveShapeCommand(*this, index));
}

void SketchDocument::clear()
{
    mShapes.clear();
    mUndoStack.clear();
    emit changed();
}

bool SketchDocument::save(const QString& path, QString* error)
{
    QJsonArray array;
    for (const Shape& shape : mShapes)
        array.append(shape.toJson());

    const QJsonObject root{ { "format", kFormatName },
                            { "version", kFormatVersion },
                            { "shapes", array } };

    // QSaveFile replaces the old file only after everything has been written
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)
        || file.write(QJsonDocument(root).toJson()) < 0
        || !file.commit())
    {
        *error = file.errorString();
        return false;
    }

    mUndoStack.setClean();
    return true;
}

bool SketchDocument::load(const QString& path, QString* error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
    {
        *error = file.errorString();
        return false;
    }

    const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
    if (root["format"].toString() != kFormatName || !root["shapes"].isArray())
    {
        *error = "This is not a CAD Sketcher file.";
        return false;
    }
    if (root["version"].toInt() != kFormatVersion)
    {
        *error = "This file was saved by a different version of CAD Sketcher.";
        return false;
    }

    QVector<Shape> loaded;
    for (const QJsonValue& value : root["shapes"].toArray())
    {
        const std::optional<Shape> shape = Shape::fromJson(value.toObject());
        if (!shape)
        {
            *error = QString("Shape %1 in this file is not valid.").arg(loaded.size() + 1);
            return false;
        }
        loaded.append(*shape);
    }

    mShapes = loaded;
    mUndoStack.clear();
    emit changed();
    return true;
}

void SketchDocument::insertAt(int index, const Shape& shape)
{
    mShapes.insert(index, shape);
    emit changed();
}

void SketchDocument::takeAt(int index)
{
    mShapes.removeAt(index);
    emit changed();
}
