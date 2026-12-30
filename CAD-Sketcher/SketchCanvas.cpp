#include "stdafx.h"
#include "SketchCanvas.h"

#include <algorithm>
#include <cmath>

namespace
{
const double kGridSize = 10.0;        // sketch units
const double kPickDistance = 8.0;     // pixels
const double kMinScale = 0.05;
const double kMaxScale = 100.0;

const QColor kBackground(30, 34, 42);
const QColor kGridColour(48, 54, 66);
const QColor kAxisColour(90, 100, 120);
const QColor kShapeColour(225, 230, 240);
const QColor kSelectedColour(255, 170, 60);
const QColor kPreviewColour(90, 180, 255);

Shape::Type shapeType(SketchCanvas::Tool tool)
{
    switch (tool)
    {
    case SketchCanvas::Tool::Line:      return Shape::Type::Line;
    case SketchCanvas::Tool::Rectangle: return Shape::Type::Rectangle;
    case SketchCanvas::Tool::Circle:    return Shape::Type::Circle;
    default:                            return Shape::Type::Point;
    }
}

// A drag that ends where it began, or a rectangle with no width or height, draws nothing useful
bool isTooSmall(const Shape& shape)
{
    if (shape.type == Shape::Type::Point)
        return false;
    if (shape.type == Shape::Type::Rectangle)
        return shape.start.x() == shape.end.x() || shape.start.y() == shape.end.y();
    return shape.start == shape.end;
}
}

SketchCanvas::SketchCanvas(SketchDocument& document, QWidget* parent)
    : QWidget(parent), mDocument(document)
{
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setMinimumSize(300, 200);
    setCursor(Qt::CrossCursor);

    // Indexes can shift after any edit, so the selection is cleared
    connect(&mDocument, &SketchDocument::changed, this, [this] {
        select(-1);
        update();
    });
}

void SketchCanvas::setTool(Tool tool)
{
    mTool = tool;
    mPreview.reset();
    setCursor(tool == Tool::Select ? Qt::ArrowCursor : Qt::CrossCursor);
    select(-1);
    update();
}

QPointF SketchCanvas::toScreen(const QPointF& p) const
{
    const QPointF origin = QRectF(rect()).center() + mPan;
    return { origin.x() + p.x() * mScale, origin.y() - p.y() * mScale };
}

QPointF SketchCanvas::toSketch(const QPointF& p) const
{
    const QPointF origin = QRectF(rect()).center() + mPan;
    return { (p.x() - origin.x()) / mScale, (origin.y() - p.y()) / mScale };
}

void SketchCanvas::deleteSelected()
{
    if (mSelectedIndex >= 0)
        mDocument.removeShape(mSelectedIndex);
}

void SketchCanvas::resetView()
{
    mScale = 2.0;
    mPan = {};
    update();
}

void SketchCanvas::select(int index)
{
    if (index == mSelectedIndex)
        return;
    mSelectedIndex = index;
    emit selectionChanged();
    update();
}

QPointF SketchCanvas::snapped(const QPointF& p) const
{
    if (!mSnapToGrid)
        return p;
    return { std::round(p.x() / kGridSize) * kGridSize,
             std::round(p.y() / kGridSize) * kGridSize };
}

int SketchCanvas::shapeAt(const QPointF& screenPosition) const
{
    const QPointF position = toSketch(screenPosition);
    int closest = -1;
    double closestDistance = kPickDistance / mScale;

    for (int i = 0; i < mDocument.shapes().size(); ++i)
    {
        const double distance = mDocument.shapes().at(i).distanceTo(position);
        if (distance <= closestDistance)
        {
            closest = i;
            closestDistance = distance;
        }
    }
    return closest;
}

void SketchCanvas::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::MiddleButton)
    {
        mPanning = true;
        mLastPanPosition = event->position();
        return;
    }
    if (event->button() != Qt::LeftButton)
        return;

    if (mTool == Tool::Select)
    {
        select(shapeAt(event->position()));
        if (mSelectedIndex >= 0)
            emit statusChanged(mDocument.shapes().at(mSelectedIndex).description());
        return;
    }

    const QPointF position = snapped(toSketch(event->position()));
    mPreview = Shape{ shapeType(mTool), position, position };
    update();
}

void SketchCanvas::mouseMoveEvent(QMouseEvent* event)
{
    if (mPanning)
    {
        mPan += event->position() - mLastPanPosition;
        mLastPanPosition = event->position();
        update();
        return;
    }

    const QPointF position = snapped(toSketch(event->position()));
    if (mPreview)
    {
        if (mPreview->type == Shape::Type::Point)
            mPreview->start = position;
        mPreview->end = position;
        emit statusChanged(mPreview->description());
        update();
    }
    else if (mSelectedIndex < 0)
    {
        emit statusChanged(QString("X %1  Y %2").arg(position.x(), 0, 'f', 2)
                                                .arg(position.y(), 0, 'f', 2));
    }
}

void SketchCanvas::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::MiddleButton)
    {
        mPanning = false;
        return;
    }
    if (event->button() != Qt::LeftButton || !mPreview)
        return;

    Shape shape = *mPreview;
    mPreview.reset();

    shape.end = snapped(toSketch(event->position()));
    if (shape.type == Shape::Type::Point)
        shape.start = shape.end;

    if (!isTooSmall(shape))
        mDocument.addShape(shape);
    update();
}

void SketchCanvas::wheelEvent(QWheelEvent* event)
{
    const QPointF cursor = event->position();
    const QPointF before = toSketch(cursor);

    const double factor = std::pow(1.2, event->angleDelta().y() / 120.0);
    mScale = std::clamp(mScale * factor, kMinScale, kMaxScale);

    // Move the view so the position under the cursor stays under it
    mPan += cursor - toScreen(before);
    update();
}

void SketchCanvas::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Escape)
    {
        mPreview.reset();
        select(-1);
        update();
        return;
    }
    QWidget::keyPressEvent(event);
}

void SketchCanvas::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.fillRect(rect(), kBackground);
    drawGrid(painter);

    painter.setRenderHint(QPainter::Antialiasing);
    for (int i = 0; i < mDocument.shapes().size(); ++i)
    {
        const bool selected = i == mSelectedIndex;
        painter.setPen(QPen(selected ? kSelectedColour : kShapeColour, selected ? 3 : 2));
        drawShape(painter, mDocument.shapes().at(i));
    }

    if (mPreview)
    {
        painter.setPen(QPen(kPreviewColour, 2, Qt::DashLine));
        drawShape(painter, *mPreview);
    }
}

void SketchCanvas::drawGrid(QPainter& painter) const
{
    // Widen the spacing when zoomed out so the lines never crowd together
    double spacing = kGridSize;
    while (spacing * mScale < 10.0)
        spacing *= 10.0;

    const QPointF topLeft = toSketch({ 0.0, 0.0 });
    const QPointF bottomRight = toSketch({ double(width()), double(height()) });

    painter.setPen(kGridColour);
    for (double x = std::ceil(topLeft.x() / spacing) * spacing; x <= bottomRight.x(); x += spacing)
    {
        const double screenX = toScreen({ x, 0.0 }).x();
        painter.drawLine(QPointF(screenX, 0.0), QPointF(screenX, height()));
    }
    for (double y = std::ceil(bottomRight.y() / spacing) * spacing; y <= topLeft.y(); y += spacing)
    {
        const double screenY = toScreen({ 0.0, y }).y();
        painter.drawLine(QPointF(0.0, screenY), QPointF(width(), screenY));
    }

    const QPointF origin = toScreen({ 0.0, 0.0 });
    painter.setPen(kAxisColour);
    painter.drawLine(QPointF(origin.x(), 0.0), QPointF(origin.x(), height()));
    painter.drawLine(QPointF(0.0, origin.y()), QPointF(width(), origin.y()));
}

void SketchCanvas::drawShape(QPainter& painter, const Shape& shape) const
{
    const QPointF start = toScreen(shape.start);
    const QPointF end = toScreen(shape.end);

    switch (shape.type)
    {
    case Shape::Type::Point:
        painter.setBrush(painter.pen().color());
        painter.drawEllipse(start, 3.0, 3.0);
        painter.setBrush(Qt::NoBrush);
        break;
    case Shape::Type::Line:
        painter.drawLine(start, end);
        break;
    case Shape::Type::Rectangle:
        painter.drawRect(QRectF(start, end).normalized());
        break;
    case Shape::Type::Circle:
        painter.drawEllipse(start, shape.radius() * mScale, shape.radius() * mScale);
        break;
    }
}
