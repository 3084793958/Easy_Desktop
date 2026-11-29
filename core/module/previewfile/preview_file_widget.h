#ifndef PREVIEW_FILE_WIDGET_H
#define PREVIEW_FILE_WIDGET_H

#include <QAtomicInteger>
#include <QAction>
#include <QPointer>
#include <atomic>

#include "core/basic_widget.h"
#include "core/my_lineedit.h"
#include "core/plain_my_lineedit.h"
#include <QStackedWidget>
#include <QGraphicsItem>
#include "media_widgetaction.h"

#include "core/module/previewfile/pdf_viewer/qpdf_viewer.h"

#include "interfaces/file-preview/preview_file_interface.h"
#include "interfaces/file-preview/file_preview_plugin.h"

#include "core/module/previewfile/zip_view/zip_treeview.h"
#include "core/module/previewfile/audio_wave/audio_wave_preview.h"
#include "core/module/previewfile/graphics_viewer/graphicsviewer.h"

#include "core/nostylecontrol/toolbutton_style_combobox.h"

#include <QGraphicsView>
#include <QMovie>
#include <QFutureWatcher>

class File_Tree;

class Info_Widget : public QWidget
{
    Q_OBJECT
public:
    explicit Info_Widget(QWidget *parent);
    ~Info_Widget() override;
    void Set_Data(QFileInfo &info);
    static QString formatSize(qint64 bytes);
    void update_stylesheet();
    int info_radius = 7;
    QColor info_bg_color = QColor(255,255,255,25);
    int icon_radius = 10;
    QColor icon_bg_color = QColor(255,255,255,50);
protected:
    void resizeEvent(QResizeEvent *event) override;
private:
    QLabel *icon_showing = new QLabel(this);
    QLabel *file_name_label = new QLabel(this);
    QLabel *size_label = new QLabel(this);
    QLabel *change_time_label = new QLabel(this);
    QLabel *type_name_label = new QLabel(this);
private:
    QTimer *m_sizeUpdateTimer = new QTimer(this);
    QFutureWatcher<qint64> *m_futureWatcher = new QFutureWatcher<qint64>(this);
    QString m_currentDirPath = QString();
    QAtomicInteger<qint64> temp_folder_total_size{0};
    std::atomic<bool> m_cancelCalculation{false};
    char m_padding[7];
private slots:
    void updateFolderSize();
    void onSizeCalculated();
};
class Preview_File_Widget : public Basic_Widget, public Preview_File_Interface,
        public Preview_File_Interface_V_0_0_2, public Preview_File_Interface_V_0_0_3,
        public Preview_File_Interface_V_0_0_4
{
    Q_OBJECT
public:
    enum class ContentType
    {
        TypeText,
        TypeImage,
        TypeVideo,
        TypeAudio,
        TypePdf,
        TypeFolder,
        TypeFont,
        TypeTar,
        TypeUnKnown
    };
    explicit Preview_File_Widget(QWidget *parent, QAction *m_preview_action);
    ~Preview_File_Widget() override;

    /// 记录拥有者 File_Tree, 用于生命周期绑定.
    /// File_Tree 构造 Preview_File_Widget 后应调用此函数.
    /// detach_attachments 会通过 attachment_owner() 判断是否需要
    /// 跳过本控件, 让本控件跟随拥有者一起消失.
    void set_attachment_owner(File_Tree *owner);

    /// 覆盖 Basic_Widget 的虚函数, 见 basic_widget.h 注释.
    Basic_Widget *attachment_owner() const override;
    virtual void save(QSettings *settings, QString Token) override;
    virtual void load(QSettings *settings, QString Token) override;
    void updatePreview(QStringList selectionFileList, QString parent_dir, bool force_update = false);
    static QIcon get_icon(const QFileInfo &info);
    static QSize get_Image_Size(QString path);
    static ContentType getContentType(const QFileInfo &info);
    void update_style(QColor  *m_theme_color,
                      QColor  *m_theme_background_color,
                      QColor  *m_theme_text_color,
                      QColor  *m_select_text_color,
                      QColor  *m_disabled_text_color,
                      QString *m_checked_icon_path,
                      QString *m_checked_and_selected_icon_path,
                      int     *m_radius,
                      int     *m_icon_size,
                      QColor  *m_separator_color,
                      int     *m_min_width,
                      int     *m_on_blurring_type,
                      QFont   *m_text_font,
                      QColor  *m_menu_outline_color,
                      int     *m_menu_outline_width,
                      int     *m_blur_radius,
                      QColor  *m_highlight_color);
signals:
    void send_position(int value, QString text);
private:
    QColor  *theme_color                    = nullptr;
    QColor  *theme_background_color         = nullptr;
    QColor  *theme_text_color               = nullptr;
    QColor  *select_text_color              = nullptr;
    QColor  *disabled_text_color            = nullptr;
    QString *checked_icon_path              = nullptr;
    QString *checked_and_selected_icon_path = nullptr;
    int     *radius                         = nullptr;
    int     *icon_size                      = nullptr;
    QColor  *separator_color                = nullptr;
    int     *min_width                      = nullptr;
    int     *on_blurring_type               = nullptr;
    QFont   *text_font                      = nullptr;
    QColor  *menu_outline_color             = nullptr;
    int     *menu_outline_width             = nullptr;
    int     *blur_radius                    = nullptr;
    QColor  *highlight_color                = nullptr;
private:
    void setScrollBarStyle();
    void update_stylesheet();

    int    btn_radius              = 10                        ; //控件圆角
    QColor btn_text_color          = QColor(0, 0, 0)           ; //按钮文字颜色
    QColor btn_disabled_text_color = QColor(120, 120, 120)     ; //不可用按钮文字颜色
    QColor btn_color               = QColor(255, 255, 255, 150); //控件颜色
    QColor btn_hover_color         = QColor(255, 255, 255, 200); //按钮悬浮颜色
    QColor btn_pressed_color       = QColor(255, 255, 255, 150); //按钮按下颜色
protected:
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
private:
    void contextMenuFunc(QAction *);
private slots:
    void onPrevClicked() override;
    void onNextClicked() override;
private:
    void updateCurrentPreview() override;
    void clearCurrentPreview() override;
    void setupTextPreview(const QFileInfo &info) override;
    void setupPdfPreview(const QFileInfo &info) override;
    void setupImagePreview(const QFileInfo &info) override;
    void setupVideoPreview(const QFileInfo &info) override;
    void setupAudioPreview(const QFileInfo &info) override;
    void setupSvgPreview(const QFileInfo &info) override;
    void setupFontPreview(const QFileInfo &info) override;
    void setupTarPreview(const QFileInfo &info) override;
private:
    QPointer<QAction> preview_action;
    QPointer<File_Tree> m_attachment_owner;
private slots:
    void prevPdfPage() override;
    void nextPdfPage() override;
    void force_read_file() override;
private:
    QMenu *menu = new QMenu(this);
    QAction *prevAction = new Trans_Action(tr("上一个"), "上一个", this->metaObject()->className(), this);
    QAction *nextAction = new Trans_Action(tr("下一个"), "下一个", this->metaObject()->className(), this);

    QMenu *textEdit_View_Mode_Menu = new Trans_Menu(tr("文本查看方式"), "文本查看方式", this->metaObject()->className(), this);
    QAction *textEdit_Mode_TEXT = new Trans_Action(tr("纯文本(可标注)"), "纯文本(可标注)", this->metaObject()->className(), this);
    QAction *textEdit_Mode_HTML = new Trans_Action(tr("HTML"), "HTML", this->metaObject()->className(), this);
    QAction *textEdit_Mode_MARKDOWN = new Trans_Action(tr("Markdown"), "Markdown", this->metaObject()->className(), this);
    QAction *textEdit_Mode_SVG = new Trans_Action(tr("查看svg"), "查看svg", this->metaObject()->className(), this);
    QAction *textEdit_Mode_HEX = new Trans_Action(tr("十六进制(可标注)"), "十六进制(可标注)", this->metaObject()->className(), this);
    QAction *textEdit_Mode_TEXT_NO_MARK = new Trans_Action(tr("纯文本"), "纯文本", this->metaObject()->className(), this);
    QAction *textEdit_Mode_HEX_NO_MARK = new Trans_Action(tr("十六进制"), "十六进制", this->metaObject()->className(), this);

    QMenu *image_rendering_Mode_Menu = new Trans_Menu(tr("图像渲染方式"), "图像渲染方式", this->metaObject()->className(), this);
    QAction *image_rendering_Mode_DYNAMIC = new Trans_Action(tr("动态低质量"), "动态低质量", this->metaObject()->className(), this);
    QAction *image_rendering_Mode_STATIC = new Trans_Action(tr("静态高质量"), "静态高质量", this->metaObject()->className(), this);

    QMenu *rendering_backend_Menu = new Trans_Menu(tr("渲染后端"), "渲染后端", this->metaObject()->className(), this);

    QMenu *svg_rendering_Mode_Menu = new Trans_Menu(tr("svg渲染后端"), "svg渲染后端", this->metaObject()->className(), this);
    QAction *svg_rendering_Mode_RSVG = new Trans_Action(tr("Rsvg后端"), "Rsvg后端", this->metaObject()->className(), this);
    QAction *svg_rendering_Mode_QTSVG = new Trans_Action(tr("QtSvg后端"), "QtSvg后端", this->metaObject()->className(), this);

    QMenu *pdf_rendering_Mode_Menu = new Trans_Menu(tr("pdf渲染后端"), "pdf渲染后端", this->metaObject()->className(), this);
    QAction *pdf_rendering_Mode_QPDF = new Trans_Action(tr("QPdf后端"), "QPdf后端", this->metaObject()->className(), this);
    QAction *pdf_rendering_Mode_POPPLER = new Trans_Action(tr("Poppler后端"), "Poppler后端", this->metaObject()->className(), this);

    QAction *prevPage = new Trans_Action(tr("上一页"), "上一页", this->metaObject()->className(), this);
    QAction *nextPage = new Trans_Action(tr("下一页"), "下一页", this->metaObject()->className(), this);
    QAction *reset_size_action = new Trans_Action(tr("重置大小"), "重置大小", this->metaObject()->className(), this);
    QAction *auto_play_action = new Trans_Action(tr("音视频自动播放"), "音视频自动播放", this->metaObject()->className(), this);
    QAction *force_read_action = new Trans_Action(tr("强制文本读取"), "强制文本读取", this->metaObject()->className(), this);
    QAction *play_action = new Trans_Action(tr("播放"), "播放", this->metaObject()->className(), this);
    QAction *stop_action = new Trans_Action(tr("暂停"), "暂停", this->metaObject()->className(), this);

    QMenu *audio_wave_View_Mode_Menu = new Trans_Menu(tr("音频示波图"), "音频示波图", this->metaObject()->className(), this);
    QAction *audio_wave_Mode_Unknown = new Trans_Action(tr("不显示波"), "不显示波", this->metaObject()->className(), this);
    QAction *audio_wave_Mode_RMS = new Trans_Action(tr("RMS图"), "RMS图", this->metaObject()->className(), this);
    QAction *audio_wave_Mode_dB = new Trans_Action(tr("dB图"), "dB图", this->metaObject()->className(), this);
    QAction *audio_wave_Mode_peaks = new Trans_Action(tr("峰值图"), "峰值图", this->metaObject()->className(), this);

    QAction *set_audio_wave_size_factor = new Trans_Action(tr("设置最大波数据大小"), "设置最大波数据大小", this->metaObject()->className(), this);

    QAction *set_audio_wave_View_style_action = new Trans_Action(tr("设置示波图外观"), "设置示波图外观", this->metaObject()->className(), this);

    QMenu *media_control_Menu = new Trans_Menu(tr("进度条菜单"), "进度条菜单", this->metaObject()->className(), this);
    Media_WidgetAction *media_control_action = new Media_WidgetAction(this);

    QAction *set_style_action = new Trans_Action(tr("设置控件外观"), "设置控件外观", this->metaObject()->className(), this);


    QPushButton *prevButton = new Trans_PushButton(tr("<"), "<", this->metaObject()->className(), this->get_self());
    QPushButton *nextButton = new Trans_PushButton(tr(">"), ">", this->metaObject()->className(), this->get_self());
    QPushButton *prevPageButton = new Trans_PushButton(tr("上一页"), "上一页", this->metaObject()->className(), this->get_self());
    QPushButton *nextPageButton = new Trans_PushButton(tr("下一页"), "下一页", this->metaObject()->className(), this->get_self());
    QPushButton *playButton = new Trans_PushButton(tr("播放"), "播放", this->metaObject()->className(), this->get_self());
    QPushButton *stopButton = new Trans_PushButton(tr("暂停"), "暂停", this->metaObject()->className(), this->get_self());

    ToolButton_Style_ComboBox *m_audio_wave_ModeCombo = new ToolButton_Style_ComboBox(this->get_self());

    QPushButton *force_read_Button = new Trans_PushButton(tr("强制文本读取"), "强制文本读取", this->metaObject()->className(), this->get_self());
    QList<QFileInfo> currentFileInfos = {};
    QString m_parent_dir = "";
    int currentIndex = 0;
    int pdf_currentIndex = 0;

    Basic_TextEdit *m_textEdit = new Basic_TextEdit(this->get_self());
    Basic_PlainTextEdit *m_plaintextEdit = new Basic_PlainTextEdit(this->get_self());
    ToolButton_Style_ComboBox *m_textModeCombo = new ToolButton_Style_ComboBox(this->get_self());

    ToolButton_Style_ComboBox *m_pdf_RenderingModeCombo = new ToolButton_Style_ComboBox(this->get_self());
    QPdf_Viewer *m_pdfViewer = new QPdf_Viewer(this->get_self(), [this]() -> int { return m_pdf_RenderingModeCombo->currentIndex(); });


    GraphicsViewer *m_imageViewer = new GraphicsViewer(this->get_self(),
                                                       [this]() -> int {return get_m_RenderingModeCombo_currentIndex(); },
                                                       [this](int arg1, QString arg2) -> void { emit send_position(arg1, arg2); },
                                                       [this](qint64 position, qint64 duration) -> void { media_control_action->set_dialog_using_qint64(position, duration); },
                                                       [this]() -> QString { return previewing_file_info.absoluteFilePath(); });
    ToolButton_Style_ComboBox *m_RenderingModeCombo = new ToolButton_Style_ComboBox(this->get_self());

    ToolButton_Style_ComboBox *m_Rsvg_or_Qt_RenderingCombo = new ToolButton_Style_ComboBox(this->get_self());

    void *m_mediaPlayer = nullptr;
    std::function<void(QAction *)> actions_callBack_ptr = nullptr;
    GraphicsViewer *m_videoViewer = new GraphicsViewer(this->get_self(), nullptr, nullptr, nullptr,
                                                       [this]() -> QString { return previewing_file_info.absoluteFilePath(); },
                                                       {QVariant::fromValue(play_action), QVariant::fromValue(stop_action), QVariant::fromValue(media_control_Menu)},
                                                       &actions_callBack_ptr);

    Info_Widget *m_infoWidget = new Info_Widget(this->get_self());

    Zip_TreeView_Carrier *m_zip_treeview = new Zip_TreeView_Carrier(this->get_self());

    Audio_Wave_Widget *m_audio_wave_widget = new Audio_Wave_Widget(this->get_self());
private:
    QTimer *holding_pos_timer = new QTimer(this);
    int holding_time = 0;
    qint64 holding_value = 0;
    int holding_max_time = 10;
private:
    void Set_Speed(int value) override;
    void Set_Volume(int value) override;
    void Set_Position(int value) override;
    void Set_Pitch(int value);
    void Set_Position_qint64(qint64 value);
private:
    int m_currentFontId = -1;
private:
     QList<Ext_Preview_PluginInterface *> preview_file_plugin_list = {};
     QMenu *Ext_Preview_Plugin_Control_Menu = new Trans_Menu(tr("插件控制"), "插件控制", this->metaObject()->className(), this);
     QAction *Ext_Preview_Plugin_Control_Add_Action = new Trans_Action(tr("载入插件"), "载入插件", this->metaObject()->className(), this);
     QAction *Ext_Preview_Plugin_Control_Set_Index_Action = new Trans_Action(tr("设置插件索引"), "设置插件索引", this->metaObject()->className(), this);
     QAction *Ext_Preview_Plugin_Control_Remove_Action = new Trans_Action(tr("移除插件"), "移除插件", this->metaObject()->className(), this);
     void load_plugin(QString filepath);
     static bool Contains_Ext_Plugin(QString Ext_name, QString plugin_controller_name);
     bool is_Ext_plugin(QPluginLoader *plugin_loader);
     QFileInfo previewing_file_info;
public:
     int get_m_RenderingModeCombo_currentIndex();
private:
    P_Sender *loader_seek_sender = new P_Sender(this, true, false);
    P_Sender *loader_recive_sender = new P_Sender(this, false, true);


public:
    //V_0_0_1
    QAction *get_prevAction() override;
    QAction *get_nextAction() override;
    QMenu *get_textEdit_View_Mode_Menu() override;
    QAction *get_textEdit_Mode_TEXT() override;
    QAction *get_textEdit_Mode_HTML() override;
    QAction *get_textEdit_Mode_MARKDOWN() override;
    QAction *get_textEdit_Mode_SVG() override;
    QAction *get_textEdit_Mode_HEX() override;
    QAction *get_prevPage() override;
    QAction *get_nextPage() override;
    QAction *get_reset_size_action() override;
    QAction *get_auto_play_action() override;
    QAction *get_force_read_action() override;
    QAction *get_play_action() override;
    QAction *get_stop_action() override;
    Media_WidgetAction_Interface *get_media_control_action() override;

    QPushButton *get_prevButton() override;
    QPushButton *get_nextButton() override;
    QPushButton *get_prevPageButton() override;
    QPushButton *get_nextPageButton() override;
    QPushButton *get_playButton() override;
    QPushButton *get_stopButton() override;
    QPushButton *get_force_read_Button() override;

    QTextEdit *get_m_textEdit() override;
    QComboBox *get_m_textModeCombo() override;
    QPdfDocument *get_m_pdfDocument() override;
    PdfViewer_Interface *get_m_pdfViewer() override;
    GraphicsViewer_Interface *get_m_imageViewer() override;
    QMediaPlayer *get_m_mediaPlayer() override;
    GraphicsViewer_Interface *get_m_videoViewer() override;

    ///
    /// \brief get_m_pdfViewer_as_QPdfView
    /// 在V_0_0_4版本后,不再使用QPdfView,改为使用QAbstractScrollArea,这里返回的是QAbstractScrollArea *强转为QPdfView *
    /// \return
    ///
    QPdfView *get_m_pdfViewer_as_QPdfView() override;
    QGraphicsView *get_m_imageViewer_as_QGraphicsView() override;
    QGraphicsView *get_m_videoViewer_as_QGraphicsView() override;

    QWidget *get_m_infoWidget() override;
    //V_0_0_1
public:
     //V_0_0_2
     Zip_TreeView_Carrier_Interface *get_m_zip_treeview() override;
     QWidget *get_m_zip_treeview_as_QWidget() override;
     //V_0_0_2
public:
    //V_0_0_3
    QMenu                       *get_audio_wave_View_Mode_Menu      () override;
    QAction                     *get_audio_wave_Mode_Unknown        () override;
    QAction                     *get_audio_wave_Mode_RMS            () override;
    QAction                     *get_audio_wave_Mode_dB             () override;
    QAction                     *get_audio_wave_Mode_peaks          () override;
    QAction                     *get_set_audio_wave_left_color      () override;
    QAction                     *get_set_audio_wave_right_color     () override;
    QComboBox                   *get_m_audio_wave_ModeCombo         () override;
    Audio_Wave_Widget_Interface *get_m_audio_wave_widget            () override;
    QWidget                     *get_m_audio_wave_widget_as_QWidget () override;
    QAction                     *get_set_audio_wave_size_factor     () override;
    QAction                     *get_set_audio_wave_currentPos_color() override;
    //V_0_0_3
public:
    //V_0_0_4
    QAction     *get_set_audio_wave_View_style_action      () override;
    QAction     *get_set_style_action                      () override;
    QMenu       *get_image_rendering_Mode_Menu             () override;
    QAction     *get_image_rendering_Mode_DYNAMIC          () override;
    QAction     *get_image_rendering_Mode_STATIC           () override;
    QComboBox   *get_m_RenderingModeCombo                  () override;
    QMenu       *get_svg_rendering_Mode_Menu               () override;
    QAction     *get_svg_rendering_Mode_RSVG               () override;
    QAction     *get_svg_rendering_Mode_QTSVG              () override;
    QComboBox   *get_m_Rsvg_or_Qt_RenderingCombo           () override;
    QPlainTextEdit *get_m_plaintextEdit() override;
    QMenu     *get_rendering_backend_Menu     () override;
    QMenu     *get_pdf_rendering_Mode_Menu    () override;
    QAction   *get_pdf_rendering_Mode_QPDF    () override;
    QAction   *get_pdf_rendering_Mode_POPPLER () override;
    QComboBox *get_m_pdf_RenderingModeCombo   () override;
    PdfViewer_Interface_V_0_0_2 *get_m_pdfViewer_V_0_0_2() override;
    void *get_PopplerDocument() override;
    QAbstractScrollArea *get_PopplerView() override;
    QAction *get_textEdit_Mode_TEXT_NO_MARK() override;
    QAction *get_textEdit_Mode_HEX_NO_MARK() override;
    QMenu *get_media_control_Menu() override;
    void *get_m_mediaPlayer_as_FFmpeg_Player() override;
    QAbstractScrollArea *get_m_pdfViewer_as_QAbstractScrollArea() override;
    //V_0_0_4
};

#endif // PREVIEW_FILE_WIDGET_H
