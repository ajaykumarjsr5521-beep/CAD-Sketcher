#include "stdafx.h"
#include "CADSketcher.h"

namespace
{
const char* const kFileFilter = "CAD sketches (*.cadsketch)";
}

CADSketcher::CADSketcher(QWidget* parent)
    : QMainWindow(parent)
{
    setupUI();
    setCurrentFile({});
}

void CADSketcher::setupUI()
{
    mCanvas = new SketchCanvas(mDocument, this);
    setCentralWidget(mCanvas);

    QMenu* fileMenu = menuBar()->addMenu("&File");
    fileMenu->addAction("&New", QKeySequence::New, this, &CADSketcher::newSketch);
    fileMenu->addAction("&Open...", QKeySequence::Open, this, &CADSketcher::openSketch);
    fileMenu->addAction("&Save", QKeySequence::Save, this, &CADSketcher::saveSketch);
    fileMenu->addAction("Save &As...", QKeySequence("Ctrl+Shift+S"), this, &CADSketcher::saveSketchAs);
    fileMenu->addSeparator();
    fileMenu->addAction("E&xit", this, &QWidget::close);

    QUndoStack* undoStack = mDocument.undoStack();
    QAction* undoAction = undoStack->createUndoAction(this, "Undo");
    undoAction->setShortcut(QKeySequence::Undo);
    QAction* redoAction = undoStack->createRedoAction(this, "Redo");
    redoAction->setShortcut(QKeySequence::Redo);

    QAction* deleteAction = new QAction("Delete", this);
    deleteAction->setShortcut(QKeySequence::Delete);
    deleteAction->setEnabled(false);
    connect(deleteAction, &QAction::triggered, mCanvas, &SketchCanvas::deleteSelected);
    connect(mCanvas, &SketchCanvas::selectionChanged, this, [this, deleteAction] {
        deleteAction->setEnabled(mCanvas->selectedIndex() >= 0);
    });

    QMenu* editMenu = menuBar()->addMenu("&Edit");
    editMenu->addActions({ undoAction, redoAction, deleteAction });

    QAction* snapAction = new QAction("Snap to Grid", this);
    snapAction->setCheckable(true);
    snapAction->setChecked(true);
    snapAction->setShortcut(QKeySequence("G"));
    connect(snapAction, &QAction::toggled, mCanvas, &SketchCanvas::setSnapToGrid);

    QMenu* viewMenu = menuBar()->addMenu("&View");
    viewMenu->addAction(snapAction);
    viewMenu->addAction("Reset View", QKeySequence("Home"), mCanvas, &SketchCanvas::resetView);

    QToolBar* toolbar = addToolBar("Tools");
    QActionGroup* tools = new QActionGroup(this);
    addTool(toolbar, tools, "Select", QKeySequence("S"), SketchCanvas::Tool::Select);
    addTool(toolbar, tools, "Point", QKeySequence("P"), SketchCanvas::Tool::Point);
    addTool(toolbar, tools, "Line", QKeySequence("L"), SketchCanvas::Tool::Line);
    addTool(toolbar, tools, "Rectangle", QKeySequence("R"), SketchCanvas::Tool::Rectangle);
    addTool(toolbar, tools, "Circle", QKeySequence("C"), SketchCanvas::Tool::Circle);
    tools->actions().at(2)->trigger();
    toolbar->addSeparator();
    toolbar->addActions({ undoAction, redoAction, deleteAction, snapAction });

    connect(mCanvas, &SketchCanvas::statusChanged, this,
            [this](const QString& text) { statusBar()->showMessage(text); });
    connect(undoStack, &QUndoStack::cleanChanged, this,
            [this](bool clean) { setWindowModified(!clean); });
}

void CADSketcher::addTool(QToolBar* toolbar, QActionGroup* group, const QString& name,
                          const QKeySequence& shortcut, SketchCanvas::Tool tool)
{
    QAction* action = toolbar->addAction(name);
    action->setCheckable(true);
    action->setShortcut(shortcut);
    action->setToolTip(QString("%1 (%2)").arg(name, shortcut.toString()));
    group->addAction(action);
    connect(action, &QAction::triggered, this, [this, tool] { mCanvas->setTool(tool); });
}

void CADSketcher::newSketch()
{
    if (!confirmDiscard())
        return;
    mDocument.clear();
    setCurrentFile({});
}

void CADSketcher::openSketch()
{
    if (!confirmDiscard())
        return;

    const QString path = QFileDialog::getOpenFileName(this, "Open Sketch", {}, kFileFilter);
    if (path.isEmpty())
        return;

    QString error;
    if (mDocument.load(path, &error))
        setCurrentFile(path);
    else
        QMessageBox::warning(this, "Could not open the sketch", error);
}

bool CADSketcher::saveSketch()
{
    return mCurrentFile.isEmpty() ? saveSketchAs() : saveTo(mCurrentFile);
}

bool CADSketcher::saveSketchAs()
{
    QFileDialog dialog(this, "Save Sketch", mCurrentFile, kFileFilter);
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setDefaultSuffix("cadsketch");
    return dialog.exec() == QDialog::Accepted && saveTo(dialog.selectedFiles().first());
}

bool CADSketcher::saveTo(const QString& path)
{
    QString error;
    if (!mDocument.save(path, &error))
    {
        QMessageBox::warning(this, "Could not save the sketch", error);
        return false;
    }
    setCurrentFile(path);
    return true;
}

void CADSketcher::setCurrentFile(const QString& path)
{
    mCurrentFile = path;
    const QString name = path.isEmpty() ? "Untitled" : QFileInfo(path).fileName();
    setWindowTitle(name + "[*] - CAD Sketcher");
    setWindowModified(false);
}

bool CADSketcher::confirmDiscard()
{
    if (mDocument.undoStack()->isClean())
        return true;

    const auto answer = QMessageBox::question(
        this, "Unsaved changes", "Save your changes to this sketch?",
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);

    if (answer == QMessageBox::Save)
        return saveSketch();
    return answer == QMessageBox::Discard;
}

void CADSketcher::closeEvent(QCloseEvent* event)
{
    if (confirmDiscard())
        event->accept();
    else
        event->ignore();
}
