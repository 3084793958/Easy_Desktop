#ifndef MENUSTYLE_H
#define MENUSTYLE_H

#include <QProxyStyle>
#include <QColor>
#include <QIcon>
#include <QFont>
#include <QFontDatabase>
#include <atomic>
#include <mutex>

class QMenu;

class MenuStyle : public QProxyStyle
{
public:
    explicit MenuStyle(QStyle *base = nullptr);

    void setMenuStyle(
        const QColor &theme_color = QColor(0, 129, 255, 255),
        const QColor &theme_background_color = QColor(255, 255, 255, 75),
        const QColor &theme_text_color = QColor(0, 0, 0, 255),
        const QColor &select_text_color = QColor(255, 255, 255, 255),
        const QColor &disabled_text_color = QColor(131, 136, 139, 255),
        const QString &checked_icon_path = ":/base/this.svg",
        const QString &checked_and_selected_icon_path = ":/base/this.svg",
        int radius = 10,
        int icon_size = 20,
        const QColor &separator_color = QColor(150, 150, 150, 125),
        int min_width = 160,
        int on_blurring_type = 0,
        const QFont &text_font = QFontDatabase::systemFont(QFontDatabase::SystemFont::GeneralFont),
        QColor menu_outline_color = QColor(120, 120, 120),
        int menu_outline_width = -1,
        int blur_radius = 4
    );


    static MenuStyle *instance();
    static void cleanup();
    MenuStyle(const MenuStyle &) = delete;
    MenuStyle &operator=(const MenuStyle &) = delete;


    void drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const override;
    void drawControl(ControlElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const override;
    QSize sizeFromContents(ContentsType type, const QStyleOption *option, const QSize &size, const QWidget *widget) const override;
    void polish(QWidget *widget) override;
    int pixelMetric(PixelMetric metric, const QStyleOption *option = nullptr, const QWidget *widget = nullptr) const override;

    const QFont &textFont();

    /// 生成全局 QToolTip 样式表。背景为文字色反色，alpha 固定 255。
    QString toolTipStyleSheet() const;
public:
    QColor  theme_color = QColor(0, 129, 255, 255);
    QColor  theme_background_color = QColor(255, 255, 255, 75);
    QColor  theme_text_color = QColor(0, 0, 0, 255);
    QColor  select_text_color = QColor(255, 255, 255, 255);
    QColor  disabled_text_color = QColor(131, 136, 139, 255);
    QString checked_icon_path = ":/base/this.svg";
    QString checked_and_selected_icon_path = ":/base/this.svg";

    int     radius = 10;
    int     icon_size = 20;
    QColor  separator_color = QColor(150, 150, 150, 125);
    int     min_width = 160;
    int     on_blurring_type = 0;
    QFont   text_font = QFontDatabase::systemFont(QFontDatabase::SystemFont::GeneralFont);

    QColor  menu_outline_color = QColor(120, 120, 120);
    int     menu_outline_width = -1;

    int     blur_radius = 4;

    bool    m_useCustomStyle = false;

    mutable bool m_selfDrawEnabled = false;

    mutable QHash<const QMenu *, QPixmap> m_blurCache;

    mutable bool sucessful_use_systemBlur_in_type_2 = true;

    bool tryEnableSystemBlur(QMenu *menu) const;
    void disableSystemBlur(QMenu *menu) const;
    void captureBlurBackground(QMenu *menu) const;
    void applyBlurForMenu(QMenu *menu) const;

    bool eventFilter(QObject *obj, QEvent *event) override;

    static std::atomic<MenuStyle *> m_instance;
    static std::mutex m_mutex;
};

#endif // MENUSTYLE_H
