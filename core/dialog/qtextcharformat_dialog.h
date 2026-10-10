#ifndef QTEXTCHARFORMAT_DIALOG_H
#define QTEXTCHARFORMAT_DIALOG_H

#include <QDialog>
#include <QTextCharFormat>
#include <QFont>
#include <QColor>
#include <functional>
#include <QFontDatabase>

class QPushButton;
class QCheckBox;
class QLabel;

class QTextCharFormat_Dialog : public QDialog
{
    Q_OBJECT
public:
    explicit QTextCharFormat_Dialog(QWidget *parent = nullptr);

    static void showDialog(
        QWidget *parent,
        QTextCharFormat &format,
        std::function<void(QTextCharFormat)> onAccepted = nullptr,
        std::function<void()> onRejected = nullptr
    );

private slots:
    void translateUI();
    void onFontButtonClicked();
    void onBoldToggled(bool checked);
    void onItalicToggled(bool checked);
    void onUnderlineToggled(bool checked);
    void onStrikeOutToggled(bool checked);
    void onForegroundColorClicked();
    void onBackgroundColorClicked();

private:
    void initUI();
    void updateColorButton(QPushButton *button, const QColor &color);
    void syncFontToFormat();
    void syncFormatToFont();
    void updateWidgets();

    QTextCharFormat m_format;
    QFont m_font = QFontDatabase::systemFont(QFontDatabase::FixedFont);

    QPushButton *m_fontBtn = nullptr;
    QCheckBox *m_boldCheck = nullptr;
    QCheckBox *m_italicCheck = nullptr;
    QCheckBox *m_underlineCheck = nullptr;
    QCheckBox *m_strikeOutCheck = nullptr;
    QPushButton *m_fgColorBtn = nullptr;
    QPushButton *m_bgColorBtn = nullptr;

    QLabel *m_fontLabel = nullptr;
    QLabel *m_boldLabel = nullptr;
    QLabel *m_italicLabel = nullptr;
    QLabel *m_underlineLabel = nullptr;
    QLabel *m_strikeOutLabel = nullptr;
    QLabel *m_fgLabel = nullptr;
    QLabel *m_bgLabel = nullptr;
};

#endif // QTEXTCHARFORMAT_DIALOG_H
