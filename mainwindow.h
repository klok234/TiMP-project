#pragma once
#include <QMainWindow>
#include <QTableWidgetItem>
#include <sstream>
#include <vector>
#include "Syntax.h"
#include "Interpretator.h"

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
    void continueDebug();
    void stopDebug();

    void zoomInText();
    void zoomOutText();

    void onVariableEdited(QTableWidgetItem *item);


private:
    bool prepareProgram();
    void refreshDebugUI();
    void updateVariableTable();
    void updateWindowTitle();
    void setupVariableTable();

    Ui::MainWindow *ui;
    Highlighter    *m_highlighter = nullptr;

    Syntax         *syntax = nullptr;
    Interpretator  *interpretator = nullptr;

    std::vector<PostfixEntry> m_postfix;
    std::istringstream        m_inputStream;

    QString m_currentFile;
    bool    m_debugging = false;
};