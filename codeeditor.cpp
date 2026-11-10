#include "codeeditor.h"
#include <QPainter>
#include <QTextBlock>
#include <QWheelEvent>

// Вспомогательный виджет для номеров строк
class LineNumberArea : public QWidget
{
public:
    explicit LineNumberArea(CodeEditor *editor) : QWidget(editor), m_editor(editor) {}
    QSize sizeHint() const override {
        return QSize(m_editor->lineNumberAreaWidth(), 0);
    }
protected:
    void paintEvent(QPaintEvent *event) override {
        m_editor->lineNumberAreaPaintEvent(event);
    }
private:
    CodeEditor *m_editor;
};

// --- CodeEditor ---
CodeEditor::CodeEditor(QWidget *parent)
    : QPlainTextEdit(parent)
{
    m_lineNumberArea = new LineNumberArea(this);

    m_lineNumberArea->setFont(QFont("JetBrains Mono", 14));
    connect(this, &CodeEditor::blockCountChanged,
            this, &CodeEditor::updateLineNumberAreaWidth);
    connect(this, &CodeEditor::updateRequest,
            this, &CodeEditor::updateLineNumberArea);
    connect(this, &CodeEditor::cursorPositionChanged,
            this, &CodeEditor::onCursorPositionChanged);

    updateLineNumberAreaWidth(0);
    setTabStopDistance(fontMetrics().horizontalAdvance(' ') * 4);
}

int CodeEditor::lineNumberAreaWidth() const
{
    int digits = 1;
    int max = qMax(1, blockCount());
    while (max >= 10) { max /= 10; ++digits; }

    QFontMetrics fm(m_lineNumberArea->font());
    return 10 + fm.horizontalAdvance(QLatin1Char('9')) * digits;
}

void CodeEditor::updateLineNumberAreaWidth(int /*newBlockCount*/)
{
    setViewportMargins(lineNumberAreaWidth(), 0, 0, 0);
}

void CodeEditor::updateLineNumberArea(const QRect &rect, int dy)
{
    if (dy)
        m_lineNumberArea->scroll(0, dy);
    else
        m_lineNumberArea->update(0, rect.y(), m_lineNumberArea->width(), rect.height());

    if (rect.contains(viewport()->rect()))
        updateLineNumberAreaWidth(0);
}

void CodeEditor::resizeEvent(QResizeEvent *event)
{
    QPlainTextEdit::resizeEvent(event);
    QRect cr = contentsRect();
    m_lineNumberArea->setGeometry(QRect(cr.left(), cr.top(),
                                       lineNumberAreaWidth(), cr.height()));
}

void CodeEditor::lineNumberAreaPaintEvent(QPaintEvent *event)
{
    QPainter painter(m_lineNumberArea);
    painter.fillRect(event->rect(), QColor("#282c34"));

    const QFont lnFont = m_lineNumberArea->font();
    painter.setFont(lnFont);
    QFontMetrics fm(lnFont);
    const int textH = fm.height();

    QTextBlock block = firstVisibleBlock();
    int blockNumber = block.blockNumber();
    int top    = qRound(blockBoundingGeometry(block).translated(contentOffset()).top());
    int bottom = top + qRound(blockBoundingRect(block).height());

    while (block.isValid() && top <= event->rect().bottom()) {
        if (block.isVisible() && bottom >= event->rect().top()) {
            const int yOffset = ((bottom - top) - textH) / 2;
            painter.setPen(QColor("#9bc1cd"));
            painter.drawText(0, top + yOffset,
                             m_lineNumberArea->width() - 6, textH,
                             Qt::AlignRight | Qt::AlignVCenter,
                             QString::number(blockNumber + 1));
        }
        block = block.next();
        top = bottom;
        bottom = top + qRound(blockBoundingRect(block).height());
        ++blockNumber;
    }
}

void CodeEditor::onCursorPositionChanged()
{
    emit cursorLineChanged(textCursor().blockNumber() + 1);
}

// Выделение строки отладчика
void CodeEditor::highlightCurrentLine(int line, QColor color)
{
    m_debugLine = line;
    QList<QTextEdit::ExtraSelection> selections;

    if (line > 0) {
        QTextEdit::ExtraSelection sel;
        sel.format.setBackground(color);
        sel.format.setProperty(QTextFormat::FullWidthSelection, true);

        QTextCursor cursor(document()->findBlockByLineNumber(line - 1));
        sel.cursor = cursor;
        sel.cursor.clearSelection();
        selections.append(sel);

        // Прокрутить к строке
        setTextCursor(cursor);
    }
    setExtraSelections(selections);
}

void CodeEditor::clearHighlightCurrentLine()
{
    m_debugLine = -1;
    setExtraSelections({});
}

void CodeEditor::wheelEvent(QWheelEvent *event)
{
    if (event->modifiers() & Qt::ControlModifier) {
        if (event->angleDelta().y() > 0)
            zoomIn(1);
        else
            zoomOut(1);
        event->accept();
        return;
    }
    QPlainTextEdit::wheelEvent(event);
}