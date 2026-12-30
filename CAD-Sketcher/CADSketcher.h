#pragma once

#include "SketchCanvas.h"
#include "SketchDocument.h"

#include <QMainWindow>

class CADSketcher : public QMainWindow
{
    Q_OBJECT

public:
    CADSketcher(QWidget* parent = nullptr);

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void newSketch();
    void openSketch();
    bool saveSketch();
    bool saveSketchAs();

private:
    void setupUI();
    void addTool(QToolBar* toolbar, QActionGroup* group, const QString& name,
                 const QKeySequence& shortcut, SketchCanvas::Tool tool);
    bool saveTo(const QString& path);
    void setCurrentFile(const QString& path);

    // Offers to save unsaved work. Returns false if the user cancels.
    bool confirmDiscard();

    SketchDocument mDocument;
    SketchCanvas* mCanvas = nullptr;
    QString mCurrentFile;
};
