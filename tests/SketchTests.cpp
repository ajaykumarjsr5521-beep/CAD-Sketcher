#include "stdafx.h"
#include "CADSketcher.h"

#include <QtTest>

class SketchTests : public QObject
{
    Q_OBJECT

private:
    static void drag(SketchCanvas& canvas, const QPointF& from, const QPointF& to)
    {
        const QPoint start = canvas.toScreen(from).toPoint();
        const QPoint end = canvas.toScreen(to).toPoint();
        QTest::mousePress(&canvas, Qt::LeftButton, {}, start);
        QTest::mouseMove(&canvas, end);
        QTest::mouseRelease(&canvas, Qt::LeftButton, {}, end);
    }

private slots:
    void distanceToEachShape()
    {
        const Shape line{ Shape::Type::Line, { 0, 0 }, { 10, 0 } };
        QCOMPARE(line.distanceTo({ 5, 3 }), 3.0);
        QCOMPARE(line.distanceTo({ 13, 4 }), 5.0);

        const Shape rectangle{ Shape::Type::Rectangle, { 0, 0 }, { 20, 10 } };
        QCOMPARE(rectangle.distanceTo({ 10, 4 }), 4.0);
        QCOMPARE(rectangle.distanceTo({ 20, 5 }), 0.0);

        const Shape circle{ Shape::Type::Circle, { 0, 0 }, { 3, 4 } };
        QCOMPARE(circle.radius(), 5.0);
        QCOMPARE(circle.distanceTo({ 0, 0 }), 5.0);
        QCOMPARE(circle.distanceTo({ 7, 0 }), 2.0);
    }

    void undoAndRedoKeepOrder()
    {
        SketchDocument document;
        for (int i = 0; i < 3; ++i)
            document.addShape({ Shape::Type::Point, { double(i), 0 }, { double(i), 0 } });

        document.removeShape(1);
        QCOMPARE(document.shapes().size(), 2);
        document.undoStack()->undo();
        QCOMPARE(document.shapes().size(), 3);
        QCOMPARE(document.shapes().at(1).start.x(), 1.0);
        document.undoStack()->redo();
        QCOMPARE(document.shapes().at(1).start.x(), 2.0);

        document.removeShape(99);
        QCOMPARE(document.shapes().size(), 2);
    }

    void saveThenLoad()
    {
        QTemporaryDir folder;
        const QString path = folder.filePath("test.cadsketch");
        QString error;

        SketchDocument original;
        original.addShape({ Shape::Type::Line, { 1.25, -2 }, { 3, 4 } });
        original.addShape({ Shape::Type::Circle, { 0, 0 }, { 5, 0 } });
        QVERIFY(!original.undoStack()->isClean());
        QVERIFY2(original.save(path, &error), qPrintable(error));
        QVERIFY(original.undoStack()->isClean());

        SketchDocument loaded;
        QVERIFY2(loaded.load(path, &error), qPrintable(error));
        QCOMPARE(loaded.shapes().size(), 2);
        QCOMPARE(loaded.shapes().at(0).start, QPointF(1.25, -2));
        QVERIFY(loaded.shapes().at(1).type == Shape::Type::Circle);
        QVERIFY(loaded.undoStack()->isClean());
    }

    void badFilesLeaveTheSketchAlone_data()
    {
        QTest::addColumn<QByteArray>("contents");
        QTest::newRow("not json") << QByteArray("hello");
        QTest::newRow("other json") << QByteArray(R"({"shapes": []})");
        QTest::newRow("newer version") << QByteArray(R"({"format":"cad-sketch","version":2,"shapes":[]})");
        QTest::newRow("unknown shape") << QByteArray(
            R"({"format":"cad-sketch","version":1,"shapes":[{"type":"star","x1":0,"y1":0,"x2":1,"y2":1}]})");
        QTest::newRow("missing number") << QByteArray(
            R"({"format":"cad-sketch","version":1,"shapes":[{"type":"line","x1":0,"y1":0,"x2":1}]})");
    }

    void badFilesLeaveTheSketchAlone()
    {
        QFETCH(QByteArray, contents);
        QTemporaryDir folder;
        QFile file(folder.filePath("bad.cadsketch"));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(contents);
        file.close();

        SketchDocument document;
        document.addShape({ Shape::Type::Point, { 7, 7 }, { 7, 7 } });
        QString error;
        QVERIFY(!document.load(file.fileName(), &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(document.shapes().size(), 1);
    }

    void drawingSnapsToTheGrid()
    {
        SketchDocument document;
        SketchCanvas canvas(document);
        canvas.resize(800, 600);
        canvas.setTool(SketchCanvas::Tool::Rectangle);
        drag(canvas, { 1, 2 }, { 52, 28 });

        QCOMPARE(document.shapes().size(), 1);
        QCOMPARE(document.shapes().at(0).start, QPointF(0, 0));
        QCOMPARE(document.shapes().at(0).end, QPointF(50, 30));
    }

    void emptyDragsDrawNothing()
    {
        SketchDocument document;
        SketchCanvas canvas(document);
        canvas.resize(800, 600);
        canvas.setTool(SketchCanvas::Tool::Line);
        drag(canvas, { 0, 0 }, { 1, 1 });
        canvas.setTool(SketchCanvas::Tool::Rectangle);
        drag(canvas, { 0, 0 }, { 50, 0 });
        QCOMPARE(document.shapes().size(), 0);

        canvas.setTool(SketchCanvas::Tool::Point);
        drag(canvas, { 20, 20 }, { 20, 20 });
        QCOMPARE(document.shapes().size(), 1);
    }

    void selectAndDelete()
    {
        SketchDocument document;
        document.addShape({ Shape::Type::Line, { 0, 0 }, { 100, 0 } });
        document.addShape({ Shape::Type::Circle, { 0, 50 }, { 20, 50 } });
        SketchCanvas canvas(document);
        canvas.resize(800, 600);
        canvas.setTool(SketchCanvas::Tool::Select);

        QTest::mouseClick(&canvas, Qt::LeftButton, {}, canvas.toScreen({ 20, 50 }).toPoint());
        QCOMPARE(canvas.selectedIndex(), 1);
        QTest::mouseClick(&canvas, Qt::LeftButton, {}, canvas.toScreen({ -150, -100 }).toPoint());
        QCOMPARE(canvas.selectedIndex(), -1);

        QTest::mouseClick(&canvas, Qt::LeftButton, {}, canvas.toScreen({ 50, 1 }).toPoint());
        canvas.deleteSelected();
        QCOMPARE(document.shapes().size(), 1);
        QVERIFY(document.shapes().at(0).type == Shape::Type::Circle);
        QCOMPARE(canvas.selectedIndex(), -1);
    }

    void zoomKeepsThePositionUnderTheCursor()
    {
        SketchDocument document;
        SketchCanvas canvas(document);
        canvas.resize(800, 600);
        const QPointF cursor(600, 150);
        const QPointF before = canvas.toSketch(cursor);

        QWheelEvent wheel(cursor, cursor, {}, { 0, 240 }, Qt::NoButton, Qt::NoModifier,
                          Qt::NoScrollPhase, false);
        QApplication::sendEvent(&canvas, &wheel);

        const QPointF after = canvas.toSketch(cursor);
        QVERIFY(qAbs(after.x() - before.x()) < 1e-9 && qAbs(after.y() - before.y()) < 1e-9);
        QVERIFY(canvas.toScreen({ 1, 0 }).x() - canvas.toScreen({ 0, 0 }).x() > 2.0);
    }

    void windowShortcutsWork()
    {
        CADSketcher window;
        window.show();
        window.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&window));
        auto* canvas = window.findChild<SketchCanvas*>();
        QVERIFY(canvas);

        QTest::keyClick(canvas, Qt::Key_C);
        drag(*canvas, { 0, 0 }, { 40, 0 });
        QVERIFY(window.isWindowModified());

        QTest::keyClick(canvas, Qt::Key_S);
        QTest::mouseClick(canvas, Qt::LeftButton, {}, canvas->toScreen({ 40, 0 }).toPoint());
        QCOMPARE(canvas->selectedIndex(), 0);

        QTest::keyClick(canvas, Qt::Key_Z, Qt::ControlModifier);
        QVERIFY(!window.isWindowModified());
        QCOMPARE(canvas->selectedIndex(), -1);
    }
};

QTEST_MAIN(SketchTests)
#include "SketchTests.moc"
