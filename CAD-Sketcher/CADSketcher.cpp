#include "stdafx.h"
#include "CADSketcher.h"

CADSketcher::CADSketcher(QWidget *parent)
    : QMainWindow(parent)
{
    setupUI();
}

CADSketcher::~CADSketcher()
{}

void CADSketcher::setupUI()
{
    mCentralWidget = new QWidget(this);
    mCentralGridLayout = new QGridLayout(mCentralWidget);

    setCentralWidget(mCentralWidget);

    mPushBtn = new QPushButton("Hello", mCentralWidget);
    mCentralGridLayout->addWidget(mPushBtn);

    mPushBtn->setFixedSize(100, 50);

    mPushBtnFromQt = new QPushButton("Hello", mCentralWidget);
    mCentralGridLayout->addWidget(mPushBtnFromQt, 0, 1);

    mPushBtn3 = new QPushButton("hello2", mCentralWidget);
    mCentralGridLayout->addWidget(mPushBtn3,1, 0, 1,2);

    mToolbar = new QToolbar(this);

    mPointTool = new QToolButton(mToolbar);
    mPointTool->setText("Tool");
    mToolbar->addWidget(mPointTool);

    addTool(mToolbar);

    connect(mPushBtn, &QPushButton::clicked, this, &Sketcher::changeSecondBtnLabel())
}
void Sketcher::changeSecondBtnLabel() 
{
    mPushBtnFromQt->setText("Hello clicked");
}
