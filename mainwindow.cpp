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
#include <QTextCursor>
#include <QString>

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
    connect(ui->codeEditor,     &QPlainTextEdit::textChanged, this, [this]() {
        ui->codeEditor->clearHighlightCurrentLine();
    });
    connect(ui->varTable, &QTableWidget::itemChanged,
            this, &MainWindow::onVariableEdited);

    ui->codeEditor->setPlainText(
        "LET a = 5\n"
        "PRINT a\n"
        );

    ui->statusbar->showMessage("Готово");
    updateWindowTitle();
}

MainWindow::~MainWindow()
{
    delete interpretator;
    delete syntax;
    delete ui;
}

void MainWindow::setupVariableTable()
{
    ui->varTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    ui->varTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    ui->varTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
}

// ---------- Файловые операции ----------
void MainWindow::newFile()
{
    if(!QMessageBox::question(this, "", "Сохранить текущий файл?", "Сохранить", "Не сохранять"))
    {
        saveFile();
    }
    ui->codeEditor->clear();
    m_currentFile.clear();
    updateWindowTitle();
}

void MainWindow::openFile()
{
    if(!QMessageBox::question(this, "", "Сохранить текущий файл?", "Сохранить", "Не сохранять"))
    {
        saveFile();
    }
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



// ---------- Подготовка программы ----------
bool MainWindow::prepareProgram()
{
    delete interpretator; interpretator = nullptr;
    delete syntax;        syntax = nullptr;
    m_postfix.clear();

    ui->outputTextEdit->clear();

    const std::string text = ui->codeEditor->toPlainText().toStdString();

    syntax = new Syntax();
    try {
        if (!syntax->l.lex_analysis(text))
            throw std::runtime_error("Лексический анализ не завершён");

        Lex* p = syntax->l.get_lexical();
        if (!syntax->program(p))
            throw std::runtime_error("Синтаксический анализ не пройден");
    }
    catch (const syntax_error& e)
    {
        ui->outputTextEdit->append(QString::fromStdString(std::string("Ошибка: ") + e.what()));
        ui->codeEditor->highlightCurrentLine(e.where(), QColor(255, 0, 0, 80));
        return false;
    }
    catch (const lex_error& e)
    {
        ui->outputTextEdit->append(QString::fromStdString(std::string("Ошибка: ") + e.what()));
        ui->codeEditor->highlightCurrentLine(e.where(), QColor(255, 0, 0, 80));
        return false;
    }
    catch (const std::exception& e) {
        ui->outputTextEdit->append(QString::fromStdString(std::string("Ошибка: ") + e.what()));
        return false;
    }

    m_postfix = syntax->get_postfix();

    // Входной поток
    m_inputStream.str(ui->inputTextEdit->toPlainText().toStdString());
    m_inputStream.clear();

    interpretator = new Interpretator();
    interpretator->setup(m_postfix);

    interpretator->set_input_callback([this]() -> std::string {
        std::string s;
        if (!(m_inputStream >> s))
            throw std::runtime_error("Недостаточно входных данных");
        return s;
    });
    interpretator->set_output_callback([this](const std::string& s) {
        ui->outputTextEdit->moveCursor(QTextCursor::End);
        ui->outputTextEdit->insertPlainText(QString::fromStdString(s));
        ui->outputTextEdit->moveCursor(QTextCursor::End);
    });

    return true;
}

void MainWindow::onVariableEdited(QTableWidgetItem *item)
{
    if (!syntax || !item) return;
    if (item->column() != 1) return;

    auto *nameItem = ui->varTable->item(item->row(), 0);
    if (!nameItem) return;
    const std::string name = nameItem->text().toStdString();

    auto &table = syntax->l.symbol_table_ref();
    auto it = table.find(name);
    if (it == table.end()) { updateVariableTable(); return; }
    Symbol &sym = it->value;

    const QString text = item->text().trimmed();
    bool ok = false;

    const int asInt = text.toInt(&ok);
    if (ok) {
        sym.value = asInt;
    } else {
        const double asDouble = text.toDouble(&ok);
        if (!ok) {
            QMessageBox::warning(this, "Неверное значение",
                                 "Не удалось разобрать число: \"" + text + "\"");
            updateVariableTable();               // откатить ячейку
            return;
        }
        sym.value = asDouble;
    }

    updateVariableTable();

    ui->varTable->selectRow(item->row());

    ui->statusbar->showMessage(
        QString("Переменная %1 = %2")
            .arg(QString::fromStdString(name))
            .arg(text), 2000);
}

// ---------- Таблица переменных ----------
void MainWindow::updateVariableTable()
{
    if (!syntax) return;

    const QSignalBlocker blocker(ui->varTable);
    ui->varTable->setRowCount(0);

    const auto &table = syntax->l.symbol_table_ref();
    int row = 0;
    for (auto it = table.cbegin(); it != table.cend(); ++it) {
        const Symbol &sym = it->value;
        if (sym.s_type == CONST || !sym.is_declared) continue;

        ui->varTable->insertRow(row);

        auto *nameItem = new QTableWidgetItem(QString::fromStdString(sym.name));
        nameItem->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        ui->varTable->setItem(row, 0, nameItem);

        QString valStr, typeStr;
        if (std::holds_alternative<int>(sym.value)) {
            valStr  = QString::number(std::get<int>(sym.value));
            typeStr = "int";
        } else {
            valStr  = QString::number(std::get<double>(sym.value));
            typeStr = "double";
        }
        auto *valItem = new QTableWidgetItem(valStr);
        valItem->setFlags(Qt::ItemIsEnabled
                          | Qt::ItemIsSelectable
                          | Qt::ItemIsEditable);
        ui->varTable->setItem(row, 1, valItem);

        auto *typeItem = new QTableWidgetItem(typeStr);
        typeItem->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        ui->varTable->setItem(row, 2, typeItem);

        ++row;
    }
}

// ---------- Запуск ----------
void MainWindow::runProgram()
{
    stopDebug();

    if (!prepareProgram()) return;

    ui->statusbar->showMessage("Выполнение…");
    try {
        interpretator->run();
        updateVariableTable();
        ui->statusbar->showMessage("Программа завершена");
    }
    catch (const std::exception& e) {
        ui->outputTextEdit->append(QString::fromStdString(std::string("\nОшибка: ") + e.what()));
        ui->statusbar->showMessage("Ошибка при выполнении");
    }
}

// ---------- Отладка ----------
void MainWindow::startDebug()
{
    stopDebug();
    if (!prepareProgram()) return;

    m_debugging = true;

    ui->actionStep->setVisible(true);
    ui->actionStop->setVisible(true);
    ui->actionContinue->setVisible(true);
    ui->actionStep->setEnabled(true);
    ui->actionStop->setEnabled(true);
    ui->actionContinue->setEnabled(true);
    ui->codeEditor->setReadOnly(true);
    refreshDebugUI();
}

static QString formatPolizEntry(const PostfixEntry &e)
{
    switch (e.type) {
    case etCmd:    return QString::fromStdString(Postfix::postfix_type_name(e.cmd_or_addr));
    case etVar:    return QString("VAR(%1)").arg(QString::fromStdString(e.symbol->name));
    case etConst:  return QString("CONST(%1)").arg(QString::fromStdString(e.symbol->name));
    case etCmdPtr: return QString("ADDR(%1)").arg(e.cmd_or_addr);
    }
    return "?";
}

void MainWindow::refreshDebugUI()
{
    if (!interpretator) return;

    // Переменные
    updateVariableTable();

    // Стек ПОЛИЗ
    ui->stackList->clear();
    const auto &px = m_postfix;
    const int curPos = interpretator->current_pos();
    const bool finished = interpretator->finished();

    if (px.empty()) {
        ui->stackList->addItem("(пусто)");
    } else {
        for (int i = 0; i < (int)px.size(); ++i) {
            auto *item = new QListWidgetItem(
                QString("%1: %2")
                    .arg(i)
                    .arg(formatPolizEntry(px[(size_t)i])));

            if (i == curPos && !finished) {
                QFont f = item->font();
                f.setBold(true);
                item->setFont(f);
                item->setForeground(QColor("#50afef"));
            } else if (i < curPos) {
                item->setForeground(QColor("#808080"));
            }

            ui->stackList->addItem(item);
        }
        if (curPos >= 0 && curPos < ui->stackList->count())
            ui->stackList->scrollToItem(ui->stackList->item(curPos));
    }

    // Подсветка текущей строки
    int line = interpretator->current_line();
    if (line > 0)
        ui->codeEditor->highlightCurrentLine(line);
    else
        ui->codeEditor->clearHighlightCurrentLine();

    // Статус
    if (finished) {
        ui->statusbar->showMessage("Программа завершена");
    } else {
        QString curEntry = (curPos >= 0 && curPos < (int)px.size())
        ? formatPolizEntry(px[curPos])
        : QString("?");
        ui->statusbar->showMessage(
            QString("Строка %1, ПОЛИЗ[%2] %3")
                .arg(line).arg(curPos).arg(curEntry));
    }
}

void MainWindow::stepOver()
{
    if (!m_debugging) { startDebug(); return; }
    if (!interpretator || interpretator->finished()) { stopDebug(); return; }

    try {
        interpretator->step();
        refreshDebugUI();

        if (interpretator->finished())
            stopDebug();
    }
    catch (const std::exception &e) {
        ui->outputTextEdit->append(
            QString::fromStdString(std::string("\nОшибка: ") + e.what()));
        stopDebug();
    }
}

void MainWindow::continueDebug()
{
    if (!m_debugging || !interpretator) return;
    try {
        interpretator->run();
        updateVariableTable();
        ui->statusbar->showMessage("Программа завершена");
    }
    catch (const std::exception& e) {
        ui->outputTextEdit->append(QString::fromStdString(std::string("\nОшибка: ") + e.what()));
    }
    stopDebug();
}

void MainWindow::stopDebug()
{
    m_debugging = false;

    ui->actionStep->setVisible(false);
    ui->actionStop->setVisible(false);
    ui->actionContinue->setVisible(false);
    ui->actionStep->setEnabled(false);
    ui->actionStop->setEnabled(false);
    ui->actionContinue->setEnabled(false);
    ui->codeEditor->setReadOnly(false);
    ui->codeEditor->clearHighlightCurrentLine();
    ui->stackList->clear();
}

// ---------- Масштаб ----------
void MainWindow::zoomInText()  { ui->codeEditor->zoomIn(1); }
void MainWindow::zoomOutText() { ui->codeEditor->zoomOut(1); }