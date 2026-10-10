#ifndef DOUBLE_FONT_DIALOG_H
#define DOUBLE_FONT_DIALOG_H

#include <QDialog>
#include <QFont>
#include <functional>

class QFontComboBox;
class QDoubleSpinBox;
class QCheckBox;
class QLabel;
class QPlainTextEdit;

class Double_Font_Dialog : public QDialog
{
    Q_OBJECT
public:
    explicit Double_Font_Dialog(QWidget *parent = nullptr);

    static void showDialog(
        QWidget *parent,
        QFont &font,
        std::function<void(QFont)> onAccepted = nullptr,
        std::function<void()> onRejected = nullptr
    );

private slots:
    void translateUI();
    void onFontChanged();

private:
    void initUI();
    void updateExample();

    QFont m_font;

    QFontComboBox *m_familyCombo = nullptr;
    QDoubleSpinBox *m_sizeSpin = nullptr;
    QCheckBox *m_boldCheck = nullptr;
    QCheckBox *m_italicCheck = nullptr;
    QCheckBox *m_strikeOutCheck = nullptr;
    QCheckBox *m_underlineCheck = nullptr;
    QPlainTextEdit *m_plain_textEdit = nullptr;

    QLabel *m_familyLabel = nullptr;
    QLabel *m_sizeLabel = nullptr;
    QLabel *m_styleLabel = nullptr;
    QLabel *m_effectLabel = nullptr;
};

#endif // DOUBLE_FONT_DIALOG_H
