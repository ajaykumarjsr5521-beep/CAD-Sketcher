#pragma once


#include <QtWidgets/QMainWindow>


class CADSketcher : public QMainWindow
{
    Q_OBJECT

public:
    CADSketcher(QWidget *parent = nullptr);
    ~CADSketcher();

private slots:
    void changeSecondBtnLable();

private:
    void setupUI();

private:
    QWidget mCentralWidget;
    QGridLayout* mCentralGridLayout;
    QPushButton* mPushBtn;
    QPushButton* mPushBtnFromQt;
    QPushButton* mPushBtn3;
    QToolBar* mToolbar;
    QToolButton* mPointTool;
};

