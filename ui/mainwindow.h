#pragma once
#include <QMainWindow>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class Highlighter;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void newFile();
    void openFile();
    void saveFile();
    void saveFileAs();

    void runProgram();
    void startDebug();
    void stepOver();
    void stopDebug();
    void continueDebug();

    void zoomInText();
    void zoomOutText();

private:
    void setupVariableTable();
    void updateWindowTitle();

    Ui::MainWindow *ui;
    Highlighter    *m_highlighter = nullptr;

    QString m_currentFile;
    bool    m_debugging = false;
    int     m_debugLine = 1;
};