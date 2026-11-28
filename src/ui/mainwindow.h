/* Author: Yuriy Kuzin
 * genarated by qt just a few string are mine
 */
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QToolButton>
#include <settingswindow.h>
#include "adbviewer.h"
#include "qcustomplot.h"
#include "chartmanager.h"
#include "maincontainer.h"
#include "releasecheck.h"

class QLabel;

namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT
    mainContainer *form;

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    QToolButton *settings_toolbutton;
    QToolButton *about_toolbutton;


private:
    Ui::MainWindow *ui;

    //newer releases: asked about once a day, or from the Help menu
    ReleaseCheck *m_releaseCheck = nullptr;
    bool m_updateAsked = false;
    QLabel *m_updateLabel = nullptr;
    QAction *m_updateAction = nullptr;
    ReleaseCheck::Release m_newRelease;


public slots:
    void aboutWindow();
    void settingsWindow();
    //asked - by the user: says what came out, even that nothing did
    void checkForUpdates(bool asked);
    void showNewRelease();
    void updateTo(const ReleaseCheck::Release &release);
};

#endif // MAINWINDOW_H
