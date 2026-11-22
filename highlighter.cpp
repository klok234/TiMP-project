#include "highlighter.h"

Highlighter::Highlighter(QTextDocument *parent)
    : QSyntaxHighlighter(parent)
{
    // Ключевые слова
    QTextCharFormat keywordFormat;
    keywordFormat.setForeground(QColor::fromRgb(80, 175, 239));
    keywordFormat.setFontWeight(QFont::Bold);

    const QStringList keywords = {
        "IF", "ELSE", "FOR", "STEP", "TO", "END", "ENDIF", "LET", "DO", "PRINT",
        "INPUT", "THEN"
    };
    for (const QString &kw : keywords) {
        Rule rule;
        rule.pattern = QRegularExpression("\\b" + kw + "\\b");
        rule.format = keywordFormat;
        m_rules.append(rule);
    }

    // Числа
    QTextCharFormat numberFormat;
    numberFormat.setForeground(QColor::fromRgb(209, 154, 102));
    Rule numberRule;
    numberRule.pattern = QRegularExpression("\\b\\d+(\\.\\d+)?\\b");
    numberRule.format = numberFormat;
    m_rules.append(numberRule);
}

void Highlighter::highlightBlock(const QString &text)
{
    for (const Rule &rule : m_rules) {
        QRegularExpressionMatchIterator it = rule.pattern.globalMatch(text);
        while (it.hasNext()) {
            QRegularExpressionMatch match = it.next();
            setFormat(match.capturedStart(), match.capturedLength(), rule.format);
        }
    }
}