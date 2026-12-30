#pragma once

#include "SketchDocument.h"

#include <QWidget>

#include <optional>

// Shows the sketch and turns mouse input into shapes.
// Sketch coordinates have Y pointing up; widget coordinates have Y pointing down.
class SketchCanvas : public QWidget
{
    Q_OBJECT

public:
    enum class Tool { Select, Point, Line, Rectangle, Circle };

    explicit SketchCanvas(SketchDocument& document, QWidget* parent = nullptr);

    void setTool(Tool tool);
    void setSnapToGrid(bool snap) { mSnapToGrid = snap; }
    int selectedIndex() const { return mSelectedIndex; }

    QPointF toScreen(const QPointF& sketchPosition) const;
    QPointF toSketch(const QPointF& screenPosition) const;

    QSize sizeHint() const override { return { 900, 600 }; }

public slots:
    void deleteSelected();
    void resetView();

signals:
    void selectionChanged();
    void statusChanged(const QString& text);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    void drawGrid(QPainter& painter) const;
    void drawShape(QPainter& painter, const Shape& shape) const;
    QPointF snapped(const QPointF& sketchPosition) const;
    int shapeAt(const QPointF& screenPosition) const;
    void select(int index);

    SketchDocument& mDocument;
    Tool mTool = Tool::Line;
    bool mSnapToGrid = true;
    int mSelectedIndex = -1;

    std::optional<Shape> mPreview;   // the shape being dragged out, if any
    bool mPanning = false;
    QPointF mLastPanPosition;

    double mScale = 2.0;             // pixels per sketch unit
    QPointF mPan;                    // offset of the origin from the widget centre, in pixels
};
