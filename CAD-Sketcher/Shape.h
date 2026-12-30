#pragma once

#include <QJsonObject>
#include <QPointF>
#include <QString>

#include <optional>

// One drawn item. The two points mean different things for each type:
//   Point      start only (end equals start)
//   Line       the two ends
//   Rectangle  two opposite corners
//   Circle     the centre, then any point on the edge
struct Shape
{
    enum class Type { Point, Line, Rectangle, Circle };

    Type type = Type::Point;
    QPointF start;
    QPointF end;

    double radius() const;

    // Shortest distance from a position to the drawn outline
    double distanceTo(const QPointF& position) const;

    // Text for the status bar, such as "Line, length 50.00"
    QString description() const;

    QJsonObject toJson() const;

    // Returns nothing if the object does not describe a valid shape
    static std::optional<Shape> fromJson(const QJsonObject& object);
};
