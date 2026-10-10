#include "mark_rule_highlighter.h"
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonParseError>
#include <QJsonValue>
#include <QColor>
#include <QFont>
#include <QHash>
#include <QObject>
#include <QStringList>
Mark_Rule_Highlighter::Mark_Rule_Highlighter(QTextDocument *parent)
    : QSyntaxHighlighter(parent)
{}
static bool build_rule_from_pairs(const QString &section,
                                  const QHash<QString, QString> &robj,
                                  Mark_Rule *out,
                                  QString *error)
{
    Mark_Rule rule;
    rule.name = robj.value("name", section);
    const QString kind = robj.value("kind", "singleline");
    if (kind == "multiline")
    {
        rule.multiline = true;
        const QString start = robj.value("start");
        const QString end   = robj.value("end");
        if (start.isEmpty() || end.isEmpty())
        {
            if (error != nullptr)
            {
                *error = QObject::tr("段 [%1] 缺少 start 或 end 字段").arg(section);
            }
            return false;
        }
        rule.pattern    = QRegularExpression(start);
        rule.endPattern = QRegularExpression(end);
    }
    else
    {
        const QString pattern = robj.value("pattern");
        if (pattern.isEmpty())
        {
            if (error != nullptr)
            {
                *error = QObject::tr("段 [%1] 缺少 pattern 字段").arg(section);
            }
            return false;
        }
        rule.pattern = QRegularExpression(pattern);
    }
    if (!rule.pattern.isValid())
    {
        if (error != nullptr)
        {
            *error = QObject::tr("段 [%1] 的正则表达式无效: %2").arg(section, rule.pattern.errorString());
        }
        return false;
    }
    if (robj.contains("capture"))
    {
        bool ok = false;
        const int cap = robj.value("capture").toInt(&ok);
        if (ok && cap >= 0)
        {
            rule.capture = cap;
        }
    }
    QTextCharFormat fmt;
    const QString colorStr = robj.value("color");
    if (!colorStr.isEmpty())
    {
        QColor c(colorStr);
        if (c.isValid())
        {
            fmt.setForeground(c);
        }
    }
    const QString bgStr = robj.value("background");
    if (!bgStr.isEmpty())
    {
        QColor c(bgStr);
        if (c.isValid())
        {
            fmt.setBackground(c);
        }
    }
    if (robj.value("bold") == "true")
    {
        fmt.setFontWeight(QFont::Bold);
    }
    if (robj.value("italic") == "true")
    {
        fmt.setFontItalic(true);
    }
    if (robj.value("underline") == "true")
    {
        fmt.setFontUnderline(true);
    }
    if (robj.value("strikeout") == "true")
    {
        fmt.setFontStrikeOut(true);
    }
    rule.format = fmt;
    *out = rule;
    return true;
}
bool Mark_Rule_Highlighter::load_from_json(const QJsonObject &root, QString *error)
{
    if (!root.contains("version") || !root.value("version").isString())
    {
        if (error != nullptr)
        {
            *error = QObject::tr("缺少 version 字段或其类型不是字符串");
        }
        return false;
    }
    if (!root.contains("rules") || !root.value("rules").isArray())
    {
        if (error != nullptr)
        {
            *error = QObject::tr("缺少 rules 字段或其类型不是数组");
        }
        return false;
    }
    QVector<Mark_Rule> new_rules;
    const QJsonArray arr = root.value("rules").toArray();
    for (int i = 0; i < arr.size(); ++i)
    {
        if (!arr[i].isObject())
        {
            continue;
        }
        const QJsonObject robj = arr[i].toObject();
        QHash<QString, QString> pairs;
        for (auto it = robj.begin(); it != robj.end(); ++it)
        {
            if (it.value().isBool())
            {
                pairs.insert(it.key(), it.value().toBool() ? "true" : "false");
            }
            else if (it.value().isDouble())
            {
                pairs.insert(it.key(), QString::number(it.value().toInt()));
            }
            else
            {
                pairs.insert(it.key(), it.value().toString());
            }
        }
        Mark_Rule rule;
        if (!build_rule_from_pairs(QString("rule_%1").arg(i), pairs, &rule, error))
        {
            return false;
        }
        new_rules.append(rule);
    }
    m_rules    = new_rules;
    m_version  = root.value("version").toString();
    m_language = root.value("language").toString();
    rehighlight();
    return true;
}
bool Mark_Rule_Highlighter::load_from_json_file(const QString &path, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
    {
        if (error != nullptr)
        {
            *error = QObject::tr("无法打开文件: %1").arg(path);
        }
        return false;
    }
    const QByteArray data = file.readAll();
    file.close();
    QJsonParseError perr;
    const QJsonDocument doc = QJsonDocument::fromJson(data, &perr);
    if (perr.error != QJsonParseError::NoError)
    {
        if (error != nullptr)
        {
            *error = QObject::tr("JSON 解析失败: %1").arg(perr.errorString());
        }
        return false;
    }
    if (!doc.isObject())
    {
        if (error != nullptr)
        {
            *error = QObject::tr("JSON 根节点不是对象");
        }
        return false;
    }
    return load_from_json(doc.object(), error);
}
// ---------- 极简 INI 解析器 ----------
// 支持 [section]、key=value、注释以 ; 或 # 开头，整行剥除
// 值内的 \ 与 # 原样保留，交给 QRegularExpression 处理
static QHash<QString, QHash<QString, QString>> parse_ini(const QString &text)
{
    QHash<QString, QHash<QString, QString>> result;
    QString section;
    QStringList lines = text.split(QChar('\n'));
    for (QString line : lines)
    {
        if (line.endsWith(QChar('\r')))
        {
            line.chop(1);
        }
        const QString trimmed = line.trimmed();
        if (trimmed.isEmpty() || trimmed.startsWith(QChar(';')) || trimmed.startsWith(QChar('#')))
        {
            continue;
        }
        if (trimmed.startsWith(QChar('[')) && trimmed.endsWith(QChar(']')))
        {
            section = trimmed.mid(1, trimmed.length() - 2).trimmed();
            continue;
        }
        const int eq = trimmed.indexOf(QChar('='));
        if (eq < 0)
        {
            continue;
        }
        const QString key = trimmed.left(eq).trimmed();
        QString value = trimmed.mid(eq + 1).trimmed();
        if (value.length() >= 2 && value.startsWith(QChar('"')) && value.endsWith(QChar('"')))
        {
            value = value.mid(1, value.length() - 2);
        }
        result[section].insert(key, value);
    }
    return result;
}
bool Mark_Rule_Highlighter::load_from_ini_file(const QString &path, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        if (error != nullptr)
        {
            *error = QObject::tr("无法打开文件: %1").arg(path);
        }
        return false;
    }
    QString text = QString::fromUtf8(file.readAll());
    file.close();
    if (!text.isEmpty() && text.at(0) == QChar(0xFEFF))
    {
        text.remove(0, 1);
    }
    const QHash<QString, QHash<QString, QString>> ini = parse_ini(text);
    if (!ini.contains("meta"))
    {
        if (error != nullptr)
        {
            *error = QObject::tr("INI 缺少 [meta] 段");
        }
        return false;
    }
    const QHash<QString, QString> &meta = ini.value("meta");
    const QString version = meta.value("version");
    if (version.isEmpty())
    {
        if (error != nullptr)
        {
            *error = QObject::tr("[meta] 段缺少 version 字段");
        }
        return false;
    }
    bool ok = false;
    const int ruleCount = meta.value("rule_count").toInt(&ok);
    if (!ok || ruleCount <= 0)
    {
        if (error != nullptr)
        {
            *error = QObject::tr("[meta] 段缺少或非法 rule_count 字段");
        }
        return false;
    }
    QVector<Mark_Rule> new_rules;
    new_rules.reserve(ruleCount);
    for (int i = 0; i < ruleCount; ++i)
    {
        const QString section = QString("rule_%1").arg(i);
        if (!ini.contains(section))
        {
            if (error != nullptr)
            {
                *error = QObject::tr("INI 缺少段 [%1]").arg(section);
            }
            return false;
        }
        Mark_Rule rule;
        if (!build_rule_from_pairs(section, ini.value(section), &rule, error))
        {
            return false;
        }
        new_rules.append(rule);
    }
    m_rules    = new_rules;
    m_version  = version;
    m_language = meta.value("language");
    rehighlight();
    return true;
}
bool Mark_Rule_Highlighter::load_from_file(const QString &path, QString *error)
{
    const QString suffix = QFileInfo(path).suffix().toLower();
    if (suffix == "ini" || suffix == "conf" || suffix == "cfg")
    {
        return load_from_ini_file(path, error);
    }
    return load_from_json_file(path, error);
}
void Mark_Rule_Highlighter::clear_rules()
{
    m_rules.clear();
    m_language.clear();
    m_version.clear();
    rehighlight();
}
bool Mark_Rule_Highlighter::is_empty() const
{
    return m_rules.isEmpty();
}
QString Mark_Rule_Highlighter::language_name() const
{
    return m_language;
}
QString Mark_Rule_Highlighter::rule_version() const
{
    return m_version;
}
void Mark_Rule_Highlighter::highlightBlock(const QString &text)
{
    // 先铺单行规则：后应用的会覆盖先应用的，所以顺序就是优先级
    for (const Mark_Rule &rule : m_rules)
    {
        if (rule.multiline)
        {
            continue;
        }
        QRegularExpressionMatchIterator it = rule.pattern.globalMatch(text);
        while (it.hasNext())
        {
            const QRegularExpressionMatch m = it.next();
            int start  = m.capturedStart(rule.capture);
            int length = m.capturedLength(rule.capture);
            if (start >= 0 && length > 0)
            {
                setFormat(start, length, rule.format);
            }
        }
    }
    // 再铺多行规则：覆盖上面
    for (int idx = 0; idx < m_rules.size(); ++idx)
    {
        const Mark_Rule &rule = m_rules[idx];
        if (!rule.multiline)
        {
            continue;
        }
        const int state = idx + 1;
        int startPos = 0;
        bool inside = (previousBlockState() == state);
        if (inside)
        {
            const QRegularExpressionMatch endM = rule.endPattern.match(text, 0);
            if (endM.hasMatch())
            {
                setFormat(0, endM.capturedEnd(), rule.format);
                startPos = endM.capturedEnd();
                inside = false;
            }
            else
            {
                setFormat(0, text.length(), rule.format);
                setCurrentBlockState(state);
                return;
            }
        }
        while (startPos < text.length())
        {
            const QRegularExpressionMatch startM = rule.pattern.match(text, startPos);
            if (!startM.hasMatch())
            {
                break;
            }
            const int s = startM.capturedStart();
            const QRegularExpressionMatch endM = rule.endPattern.match(text, startM.capturedEnd());
            if (endM.hasMatch())
            {
                setFormat(s, endM.capturedEnd() - s, rule.format);
                startPos = endM.capturedEnd();
            }
            else
            {
                setFormat(s, text.length() - s, rule.format);
                setCurrentBlockState(state);
                return;
            }
        }
    }
}
