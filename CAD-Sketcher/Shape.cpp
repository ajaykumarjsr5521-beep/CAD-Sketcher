#include "stdafx.h"
#include "Shape.h"

#include <algorithm>
#include <cmath>

namespace
{
double length(const QPointF& v)
{
    return std::hypot(v.x(), v.y());
}

double distanceToSegment(const QPointF& p, const QPointF& a, const QPointF& b)
{
    const QPointF ab = b - a;
    const double lengthSquared = QPointF::dotProduct(ab, ab);
    if (lengthSquared == 0.0)
        return length(p - a);

    // t is how far along the segment the closest position lies, from 0 to 1
    const double t = std::clamp(QPointF::dotProduct(p - a, ab) / lengthSquared, 0.0, 1.0);
    return length(p - (a + t * ab));
}

const char* typeName(Shape::Type type)
{
    switch (type)
    {
    case Shape::Type::Point:     return "point";
    case Shape::Type::Line:      return "line";
    case Shape::Type::Rectangle: return "rectangle";
    case Shape::Type::Circle:    return "circle";
    }
    return "";
}
}

double Shape::radius() const
{
    return length(end - start);
}

double Shape::distanceTo(const QPointF& position) const
{
    switch (type)
    {
    case Type::Point:
        return length(position - start);

    case Type::Line:
        return distanceToSegment(position, start, end);

    case Type::Rectangle:
    {
        const QPointF corner2(end.x(), start.y());
        const QPointF corner4(start.x(), end.y());
        return std::min({ distanceToSegment(position, start, corner2),
                          distanceToSegment(position, corner2, end),
                          distanceToSegment(position, end, corner4),
                          distanceToSegment(position, corner4, start) });
    }

    case Type::Circle:
        return std::abs(length(position - start) - radius());
    }
    return 0.0;
}

QString Shape::description() const
{
    const auto number = [](double value) { return QString::number(value, 'f', 2); };

    switch (type)
    {
    case Type::Point:
        return QString("Point at %1, %2").arg(number(start.x()), number(start.y()));
    case Type::Line:
        return QString("Line, length %1").arg(number(length(end - start)));
    case Type::Rectangle:
        return QString("Rectangle, %1 x %2").arg(number(std::abs(end.x() - start.x())),
                                                 number(std::abs(end.y() - start.y())));
    case Type::Circle:
        return QString("Circle, radius %1").arg(number(radius()));
    }
    return {};
}

QJsonObject Shape::toJson() const
{
    return { { "type", typeName(type) },
             { "x1", start.x() }, { "y1", start.y() },
             { "x2", end.x() },   { "y2", end.y() } };
}

std::optional<Shape> Shape::fromJson(const QJsonObject& object)
{
    for (const char* key : { "x1", "y1", "x2", "y2" })
    {
        if (!object.value(key).isDouble())
            return std::nullopt;
    }

    Shape shape;
    shape.start = { object["x1"].toDouble(), object["y1"].toDouble() };
    shape.end = { object["x2"].toDouble(), object["y2"].toDouble() };

    const QString name = object["type"].toString();
    for (Type type : { Type::Point, Type::Line, Type::Rectangle, Type::Circle })
    {
        if (name == typeName(type))
        {
            shape.type = type;
            return shape;
        }
    }
    return std::nullopt;
}
