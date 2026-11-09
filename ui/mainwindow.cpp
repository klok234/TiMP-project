#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "codeeditor.h"
#include "highlighter.h"

#include <QAction>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QMessageBox>
#include <QListWidget>
#include <QTableWidget>
#include <QHeaderView>
#include <QStatusBar>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    m_highlighter = new Highlighter(ui->codeEditor->document());

    setupVariableTable();

    connect(ui->actionNew,      &QAction::triggered, this, &MainWindow::newFile);
    connect(ui->actionOpen,     &QAction::triggered, this, &MainWindow::openFile);
    connect(ui->actionSave,     &QAction::triggered, this, &MainWindow::saveFile);
    connect(ui->actionSaveAs,   &QAction::triggered, this, &MainWindow::saveFileAs);
    connect(ui->actionRun,      &QAction::triggered, this, &MainWindow::runProgram);
    connect(ui->actionDebug,    &QAction::triggered, this, &MainWindow::startDebug);
    connect(ui->actionStep,     &QAction::triggered, this, &MainWindow::stepOver);
    connect(ui->actionContinue, &QAction::triggered, this, &MainWindow::continueDebug);
    connect(ui->actionStop,     &QAction::triggered, this, &MainWindow::stopDebug);
    connect(ui->actionZoomIn,   &QAction::triggered, this, &MainWindow::zoomInText);
    connect(ui->actionZoomOut,  &QAction::triggered, this, &MainWindow::zoomOutText);

    // Стартовый текст
    ui->codeEditor->setPlainText(
        "LET a = 5\n"
        "PRINT a\n"
        );

    ui->statusbar->showMessage("Готово");
    updateWindowTitle();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::setupVariableTable()
{
    ui->varTable->horizontalHeader()->setSectionResizeMode(
        0, QHeaderView::ResizeToContents);
    ui->varTable->horizontalHeader()->setSectionResizeMode(
        1, QHeaderView::Stretch);
    ui->varTable->horizontalHeader()->setSectionResizeMode(
        2, QHeaderView::ResizeToContents);

    auto makeItem = [](const QString &text, bool editable) {
        auto *item = new QTableWidgetItem(text);
        Qt::ItemFlags flags = Qt::ItemIsEnabled | Qt::ItemIsSelectable;
        if (editable) flags |= Qt::ItemIsEditable;
        item->setFlags(flags);
        return item;
    };

    // ui->varTable->insertRow(0);
    // ui->varTable->setItem(0, 0, makeItem("x", false));
    // ui->varTable->setItem(0, 1, makeItem("10", true));   // редактируемая
    // ui->varTable->setItem(0, 2, makeItem("int", false));

    // ui->varTable->insertRow(1);
    // ui->varTable->setItem(1, 0, makeItem("y", false));
    // ui->varTable->setItem(1, 1, makeItem("20", true));   // редактируемая
    // ui->varTable->setItem(1, 2, makeItem("int", false));
}

// Файловые операции
void MainWindow::newFile()
{
    ui->codeEditor->clear();
    m_currentFile.clear();
    updateWindowTitle();
}

void MainWindow::openFile()
{
    const QString path = QFileDialog::getOpenFileName(
        this, "Открыть файл", QString(),
        "Файлы языка (*.mlb *.txt);;Все файлы (*)");
    if (path.isEmpty()) return;

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось открыть файл.");
        return;
    }
    QTextStream in(&file);
    ui->codeEditor->setPlainText(in.readAll());
    m_currentFile = path;
    updateWindowTitle();
}

void MainWindow::saveFile()
{
    if (m_currentFile.isEmpty()) { saveFileAs(); return; }

    QFile file(m_currentFile);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось сохранить файл.");
        return;
    }
    QTextStream out(&file);
    out << ui->codeEditor->toPlainText();
    ui->statusbar->showMessage("Сохранено: " + m_currentFile, 2000);
}

void MainWindow::saveFileAs()
{
    const QString path = QFileDialog::getSaveFileName(
        this, "Сохранить как", QString(),
        "Файлы языка (*.mlb *.txt);;Все файлы (*)");
    if (path.isEmpty()) return;

    m_currentFile = path;
    saveFile();
    updateWindowTitle();
}

void MainWindow::updateWindowTitle()
{
    QString name = m_currentFile.isEmpty() ? "Без имени" : m_currentFile;
    setWindowTitle(QString("MyLittleBasicIDE — %1").arg(name));
}


// Запуск / отладка
void MainWindow::runProgram()
{
    QMessageBox::information(this, "Запуск",
        "Программа запущена (эмуляция).\n");
}

void MainWindow::startDebug()
{
    ui->actionStep->setVisible(true);
    ui->actionStop->setVisible(true);
    ui->actionContinue->setVisible(true);
    ui->actionStep->setEnabled(true);
    ui->actionStop->setEnabled(true);
    ui->actionContinue->setEnabled(true);
    m_debugging = true;
    m_debugLine = 1;
    ui->codeEditor->setDebugCurrentLine(m_debugLine);

    ui->stackList->clear();
    ui->stackList->addItem("main()");

    ui->statusbar->showMessage("Отладка: строка " + QString::number(m_debugLine));
}

void MainWindow::continueDebug()
{
    stopDebug();
    return;
}


void MainWindow::stepOver()
{
    if (!m_debugging) { startDebug(); return; }

    m_debugLine++;
    if (m_debugLine > ui->codeEditor->blockCount()) {
        stopDebug();
        return;
    }

    ui->codeEditor->setDebugCurrentLine(m_debugLine);

    if (ui->varTable->rowCount() > 0) {
        auto *item = ui->varTable->item(0, 1);
        if (item) item->setText(QString::number(m_debugLine * 10));
    }

    ui->statusbar->showMessage("Отладка: строка " + QString::number(m_debugLine));
}

void MainWindow::stopDebug()
{
    ui->actionStep->setVisible(false);
    ui->actionStop->setVisible(false);
    ui->actionContinue->setVisible(false);
    ui->actionStep->setEnabled(false);
    ui->actionStop->setEnabled(false);
    ui->actionContinue->setEnabled(false);
    m_debugging = false;
    ui->codeEditor->clearDebugCurrentLine();
    ui->statusbar->showMessage("Отладка остановлена");
}

// ------------------------------------------------------------
void MainWindow::zoomInText()  { ui->codeEditor->zoomIn(1); }
void MainWindow::zoomOutText() { ui->codeEditor->zoomOut(1); }