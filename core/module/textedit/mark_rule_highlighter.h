#ifndef MARK_RULE_HIGHLIGHTER_H
#define MARK_RULE_HIGHLIGHTER_H
#include <QSyntaxHighlighter>
#include <QRegularExpression>
#include <QTextCharFormat>
#include <QVector>
#include <QString>
struct Mark_Rule
{
    QString            name;
    bool               multiline = false;
    int                capture   = 0;
    QRegularExpression pattern;
    QRegularExpression endPattern;
    QTextCharFormat    format;
};
class Mark_Rule_Highlighter : public QSyntaxHighlighter
{
    Q_OBJECT
public:
    explicit Mark_Rule_Highlighter(QTextDocument *parent = nullptr);
    // 自动按扩展名选择 .json / .ini
    bool load_from_file(const QString &path, QString *error = nullptr);
    bool load_from_json_file(const QString &path, QString *error = nullptr);
    bool load_from_json(const QJsonObject &root, QString *error = nullptr);
    bool load_from_ini_file(const QString &path, QString *error = nullptr);
    void clear_rules();
    bool    is_empty() const;
    QString language_name() const;
    QString rule_version() const;
protected:
    void highlightBlock(const QString &text) override;
private:
    QVector<Mark_Rule> m_rules;
    QString            m_language;
    QString            m_version;
};
#endif // MARK_RULE_HIGHLIGHTER_H
