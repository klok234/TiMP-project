#pragma once
#include <QPlainTextEdit>

class LineNumberArea;

class CodeEditor : public QPlainTextEdit
{
    Q_OBJECT
public:
    explicit CodeEditor(QWidget *parent = nullptr);

    int lineNumberAreaWidth() const;
    void lineNumberAreaPaintEvent(QPaintEvent *event);

    // Подсветка текущей строки отладчика
    void highlightCurrentLine(int line, QColor color = QColor(255, 255, 0, 80));   // 1-based, -1 чтобы убрать
    void clearHighlightCurrentLine();

signals:
    void cursorLineChanged(int line);

protected:
    void resizeEvent(QResizeEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private slots:
    void updateLineNumberAreaWidth(int newBlockCount);
    void updateLineNumberArea(const QRect &rect, int dy);
    void onCursorPositionChanged();

private:
    LineNumberArea *m_lineNumberArea;
    int m_debugLine = -1;
};