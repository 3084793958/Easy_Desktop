#include <cmath>
#include "core/easy_desktop_version.h"
#include "preview_file_widget.h"
#include "core/file_tree.h"
#include "core/libraryload/loader_include.hpp"
#include <QtConcurrent/QtConcurrent>
#include "core/tools/rsvg/my_rsvg_support.h"
#include "core/tools/trans/trans_sender.h"
#include "core/dialog/preview_file_style_dialog.h"
#include "core/dialog/audio_wave_style_dialog.h"
#include "core/dialog/single_double_dialog.h"
#include <QContextMenuEvent>
#include <QFileDialog>
#include <QMessageBox>
#include <QScrollBar>
#include "core/dialog/single_int_dialog.h"
#include "core/dialog/single_item_dialog.h"
#include "core/dialog/move_item_dialog.h"
#include "core/tools/my_x11_libs.h"
#include <QColorDialog>
#include <QPluginLoader>
#include "core/nostylecontrol/no_style_scrollbar.h"
#include "core/module/file_icon_provider.h"
Preview_File_Widget::Preview_File_Widget(QWidget *parent, QAction *m_preview_action)
    :Basic_Widget(parent)
    ,preview_action(m_preview_action)
{
    is_attachment = true;

    background_color = QColor(0, 0, 0, 50);
    Update_Background();

    hide();

    m_mediaPlayer = Multimedia_Loader::instance()->createMediaPlayer(this);

    m_textEdit->hide();
    //m_textEdit->setReadOnly(true); //玩就玩吧,反正改不了
    m_textEdit->viewport()->setStyleSheet("QWidget{background:rgba(0,0,0,0)}");
    m_textEdit->setFrameShape(QFrame::NoFrame);

    m_plaintextEdit->hide();
    //m_plaintextEdit->setReadOnly(true); //玩就玩吧,反正改不了
    m_plaintextEdit->viewport()->setStyleSheet("QWidget{background:rgba(0,0,0,0)}");
    m_plaintextEdit->setFrameShape(QFrame::NoFrame);


    m_imageViewer->hide();
    m_pdfViewer->hide();
    m_videoViewer->hide();
    this->auto_close = false;
    menu->addAction(prevAction);
    menu->addAction(nextAction);
    prevButton->setEnabled(false);
    nextButton->setEnabled(false);
    menu->addSeparator();
    Ext_Preview_Plugin_Control_Menu->addAction(Ext_Preview_Plugin_Control_Add_Action);
    Ext_Preview_Plugin_Control_Menu->addAction(Ext_Preview_Plugin_Control_Set_Index_Action);
    Ext_Preview_Plugin_Control_Menu->addAction(Ext_Preview_Plugin_Control_Remove_Action);
    menu->addMenu(Ext_Preview_Plugin_Control_Menu);
    menu->addSeparator();

    textEdit_Mode_TEXT->setCheckable(true);
    textEdit_Mode_TEXT->setChecked(false);
    textEdit_View_Mode_Menu->addAction(textEdit_Mode_TEXT);
    textEdit_Mode_HTML->setCheckable(true);
    textEdit_Mode_HTML->setChecked(false);
    textEdit_View_Mode_Menu->addAction(textEdit_Mode_HTML);
    textEdit_Mode_MARKDOWN->setCheckable(true);
    textEdit_Mode_MARKDOWN->setChecked(false);
    textEdit_View_Mode_Menu->addAction(textEdit_Mode_MARKDOWN);
    textEdit_Mode_SVG->setCheckable(true);
    textEdit_Mode_SVG->setChecked(false);
    textEdit_View_Mode_Menu->addAction(textEdit_Mode_SVG);
    textEdit_Mode_HEX->setCheckable(true);
    textEdit_Mode_HEX->setChecked(false);
    textEdit_View_Mode_Menu->addAction(textEdit_Mode_HEX);
    textEdit_Mode_TEXT_NO_MARK->setCheckable(true);
    textEdit_Mode_TEXT_NO_MARK->setChecked(true);
    textEdit_View_Mode_Menu->addAction(textEdit_Mode_TEXT_NO_MARK);
    textEdit_Mode_HEX_NO_MARK->setCheckable(true);
    textEdit_Mode_HEX_NO_MARK->setChecked(false);
    textEdit_View_Mode_Menu->addAction(textEdit_Mode_HEX_NO_MARK);
    menu->addMenu(textEdit_View_Mode_Menu);
    textEdit_View_Mode_Menu->setEnabled(false);

    image_rendering_Mode_DYNAMIC->setCheckable(true);
    image_rendering_Mode_DYNAMIC->setChecked(true);
    image_rendering_Mode_Menu->addAction(image_rendering_Mode_DYNAMIC);
    image_rendering_Mode_STATIC->setCheckable(true);
    image_rendering_Mode_STATIC->setChecked(false);
    image_rendering_Mode_Menu->addAction(image_rendering_Mode_STATIC);
    menu->addMenu(image_rendering_Mode_Menu);
    image_rendering_Mode_Menu->setEnabled(false);

    svg_rendering_Mode_RSVG->setCheckable(true);
    svg_rendering_Mode_RSVG->setChecked(true);
    svg_rendering_Mode_Menu->addAction(svg_rendering_Mode_RSVG);
    svg_rendering_Mode_QTSVG->setCheckable(true);
    svg_rendering_Mode_QTSVG->setChecked(false);
    svg_rendering_Mode_Menu->addAction(svg_rendering_Mode_QTSVG);
    rendering_backend_Menu->addMenu(svg_rendering_Mode_Menu);
    svg_rendering_Mode_Menu->setEnabled(false);

    pdf_rendering_Mode_QPDF->setCheckable(true);
    pdf_rendering_Mode_QPDF->setChecked(true);
    pdf_rendering_Mode_Menu->addAction(pdf_rendering_Mode_QPDF);
    pdf_rendering_Mode_POPPLER->setCheckable(true);
    pdf_rendering_Mode_POPPLER->setChecked(false);
    pdf_rendering_Mode_Menu->addAction(pdf_rendering_Mode_POPPLER);
    rendering_backend_Menu->addMenu(pdf_rendering_Mode_Menu);
    pdf_rendering_Mode_Menu->setEnabled(false);

    menu->addMenu(rendering_backend_Menu);

    menu->addSeparator();
    menu->addAction(prevPage);
    menu->addAction(nextPage);
    prevPage->setEnabled(false);
    nextPage->setEnabled(false);
    menu->addSeparator();
    menu->addAction(reset_size_action);
    auto_play_action->setCheckable(true);
    auto_play_action->setChecked(false);
    menu->addAction(auto_play_action);
    menu->addAction(force_read_action);
    menu->addSeparator();
    menu->addAction(play_action);
    menu->addAction(stop_action);
    play_action->setEnabled(false);
    stop_action->setEnabled(false);

    menu->addSeparator();

    audio_wave_Mode_Unknown->setCheckable(true);
    audio_wave_Mode_Unknown->setChecked(true);
    audio_wave_View_Mode_Menu->addAction(audio_wave_Mode_Unknown);
    audio_wave_Mode_RMS->setCheckable(true);
    audio_wave_Mode_RMS->setChecked(false);
    audio_wave_View_Mode_Menu->addAction(audio_wave_Mode_RMS);
    audio_wave_Mode_dB->setCheckable(true);
    audio_wave_Mode_dB->setChecked(false);
    audio_wave_View_Mode_Menu->addAction(audio_wave_Mode_dB);
    audio_wave_Mode_peaks->setCheckable(true);
    audio_wave_Mode_peaks->setChecked(false);
    audio_wave_View_Mode_Menu->addAction(audio_wave_Mode_peaks);

    audio_wave_View_Mode_Menu->addSeparator();

    audio_wave_View_Mode_Menu->addAction(set_audio_wave_size_factor);

    audio_wave_View_Mode_Menu->addAction(set_audio_wave_View_style_action);

    menu->addMenu(audio_wave_View_Mode_Menu);

    audio_wave_View_Mode_Menu->setEnabled(false);

    media_control_Menu->addAction(media_control_action);
    media_control_Menu->setEnabled(false);

    menu->addMenu(media_control_Menu);

    menu->addSeparator();

    menu->addAction(set_style_action);
    Basic_Widget::basic_context(menu);

    actions_callBack_ptr = [this](QAction *know_what)
    {
        if (know_what == play_action)
        {
            if (m_imageViewer->isVisible())
            {
                m_imageViewer->get_gif_movie()->setPaused(false);
            }
            if (Multimedia_Loader::instance()->playerHasMedia(m_mediaPlayer))
            {
                Multimedia_Loader::instance()->playerPlay(m_mediaPlayer);
            }
        }
        else if (know_what == stop_action)
        {
            m_imageViewer->get_gif_movie()->setPaused(true);
            Multimedia_Loader::instance()->playerPause(m_mediaPlayer);
        }
    };

    connect(this, &Basic_Widget::close_signals, this, [this]()
    {
        // preview_action 可能已被 detach_owner_association() 置空
        // (例如本控件从 File_Tree 所属的载体里被剥离).
        if (preview_action)
        {
            preview_action->setChecked(false);
        }
    });
    connect(this, &Basic_Widget::size_changed, this, [=](QSize size)
    {
        prevButton->move(size.width() - 75, 5);
        nextButton->move(size.width() - 40, 5);
        m_infoWidget->resize(size.width() - 20, 100);
        m_textModeCombo->move(size.width() - 80 - m_textModeCombo->width(), 5);
        m_textModeCombo->resize(m_textModeCombo->width(), 30);
        nextPageButton->move(prevButton->x() - 5 - nextPageButton->width(), 5);
        prevPageButton->move(nextPageButton->x() - 5 - prevPageButton->width(), 5);
        stopButton->move(prevButton->x() - 5 - stopButton->width(), 5);
        playButton->move(stopButton->x() - 5 - playButton->width(), 5);
        m_audio_wave_ModeCombo->move(playButton->x() - 5 - m_audio_wave_ModeCombo->width(), 5);
        m_audio_wave_ModeCombo->resize(m_audio_wave_ModeCombo->width(), 30);
        m_textEdit->resize(size - QSize(10, 150));
        m_plaintextEdit->resize(size - QSize(10, 150));
        m_imageViewer->resize(size - QSize(10, 150));
        m_pdfViewer->resize(size - QSize(10, 150));
        m_videoViewer->resize(size - QSize(10, 150));
        m_zip_treeview->resize(size - QSize(10, 150));
        m_audio_wave_widget->resize(size - QSize(10, 150));
        for (int i = 0; i < preview_file_plugin_list.count(); ++i)
        {
            if (preview_file_plugin_list[i])
            {
                if (preview_file_plugin_list[i]->Plugin_Version >= P_Version{0, 0, 1})
                {
                    if (preview_file_plugin_list[i]->inited)
                    {
                        if (preview_file_plugin_list[i]->previewItem())
                        {
                            preview_file_plugin_list[i]->previewItem()->resize(size - QSize(10, 150));
                        }
                    }
                }
            }
        }
    });

    prevButton->resize(30, 30);
    nextButton->resize(30, 30);

    prevPageButton->hide();
    prevPageButton->resize(50, 30);
    nextPageButton->hide();
    nextPageButton->resize(50, 30);

    playButton->hide();
    playButton->resize(50, 30);

    stopButton->hide();
    stopButton->resize(50, 30);

    m_infoWidget->move(10, 40);
    m_infoWidget->show();

    force_read_Button->resize(100, 30);
    force_read_Button->move(5, 5);

    m_RenderingModeCombo->move(110, 5);
    m_RenderingModeCombo->resize(100, 30);
    m_RenderingModeCombo->addItem(tr("动态低质量"));
    m_RenderingModeCombo->addItem(tr("静态高质量"));
    m_RenderingModeCombo->setCurrentIndex(0);
    m_RenderingModeCombo->hide();

    m_Rsvg_or_Qt_RenderingCombo->move(5, 5);
    m_Rsvg_or_Qt_RenderingCombo->resize(100, 30);
    m_Rsvg_or_Qt_RenderingCombo->addItem(tr("Rsvg后端"));
    m_Rsvg_or_Qt_RenderingCombo->addItem(tr("QtSvg后端"));
    m_Rsvg_or_Qt_RenderingCombo->setCurrentIndex(0);
    m_Rsvg_or_Qt_RenderingCombo->hide();

    m_pdf_RenderingModeCombo->move(110, 5);
    m_pdf_RenderingModeCombo->resize(120, 30);
    m_pdf_RenderingModeCombo->addItem(tr("QPdf后端"));
    m_pdf_RenderingModeCombo->addItem(tr("Poppler后端"));
    m_pdf_RenderingModeCombo->setCurrentIndex(0);
    m_pdf_RenderingModeCombo->hide();

    //105
    m_textModeCombo->resize(150, 30);
    m_textModeCombo->addItem(tr("纯文本(可标注)"));
    m_textModeCombo->addItem(tr("HTML"));
    m_textModeCombo->addItem(tr("Markdown"));
    m_textModeCombo->addItem(tr("查看svg"));
    m_textModeCombo->addItem(tr("十六进制(可标注)"));
    m_textModeCombo->addItem(tr("纯文本"));
    m_textModeCombo->addItem(tr("十六进制"));
    m_textModeCombo->setCurrentIndex(5);
    m_textModeCombo->hide();
    m_textEdit->move(5, 145);
    m_plaintextEdit->move(5, 145);
    m_imageViewer->move(5, 145);
    m_pdfViewer->move(5, 145);
    m_videoViewer->move(5, 145);
    m_zip_treeview->move(5, 145);
    m_audio_wave_widget->move(5, 145);

    m_audio_wave_ModeCombo->resize(100, 30);
    m_audio_wave_ModeCombo->addItem(tr("不显示波"));
    m_audio_wave_ModeCombo->addItem(tr("RMS图"));
    m_audio_wave_ModeCombo->addItem(tr("dB图"));
    m_audio_wave_ModeCombo->addItem(tr("峰值图"));
    m_audio_wave_ModeCombo->setCurrentIndex(0);
    m_audio_wave_ModeCombo->hide();

    update_stylesheet();

    setScrollBarStyle();

    clearCurrentPreview();

    connect(prevButton, &QPushButton::clicked, this, &Preview_File_Widget::onPrevClicked);
    connect(nextButton, &QPushButton::clicked, this, &Preview_File_Widget::onNextClicked);
    connect(prevPageButton, &QPushButton::clicked, this, &Preview_File_Widget::prevPdfPage);
    connect(nextPageButton, &QPushButton::clicked, this, &Preview_File_Widget::nextPdfPage);
    connect(force_read_Button, &QPushButton::clicked, this, &Preview_File_Widget::force_read_file);
    connect(playButton, &QPushButton::clicked, this, [=]
    {
        if (m_imageViewer->isVisible())
        {
            m_imageViewer->get_gif_movie()->setPaused(false);
        }
        if (Multimedia_Loader::instance()->playerHasMedia(m_mediaPlayer))
        {
            if (Multimedia_Loader::instance()->playerState(m_mediaPlayer) == Multimedia_Loader::StoppedState)
            {
                Multimedia_Loader::instance()->playerSetMedia(m_mediaPlayer, QUrl::fromLocalFile(currentFileInfos[currentIndex].filePath()));
            }
            Multimedia_Loader::instance()->playerPlay(m_mediaPlayer);
        }
    });
    connect(stopButton, &QPushButton::clicked, this, [=]
    {
        m_imageViewer->get_gif_movie()->setPaused(true);
        Multimedia_Loader::instance()->playerPause(m_mediaPlayer);
    });
    connect(m_textModeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [=]
    {
        textEdit_Mode_TEXT->setChecked(m_textModeCombo->currentIndex() == 0);
        textEdit_Mode_HTML->setChecked(m_textModeCombo->currentIndex() == 1);
        textEdit_Mode_MARKDOWN->setChecked(m_textModeCombo->currentIndex() == 2);
        textEdit_Mode_SVG->setChecked(m_textModeCombo->currentIndex() == 3);
        textEdit_Mode_HEX->setChecked(m_textModeCombo->currentIndex() == 4);
        textEdit_Mode_TEXT_NO_MARK->setChecked(m_textModeCombo->currentIndex() == 5);
        textEdit_Mode_HEX_NO_MARK->setChecked(m_textModeCombo->currentIndex() == 6);
        clearCurrentPreview();
        setupTextPreview(currentFileInfos[currentIndex]);
    });
    connect(m_audio_wave_ModeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [=]
    {
        audio_wave_Mode_Unknown->setChecked(m_audio_wave_ModeCombo->currentIndex() == 0);
        audio_wave_Mode_RMS->setChecked(m_audio_wave_ModeCombo->currentIndex() == 1);
        audio_wave_Mode_dB->setChecked(m_audio_wave_ModeCombo->currentIndex() == 2);
        audio_wave_Mode_peaks->setChecked(m_audio_wave_ModeCombo->currentIndex() == 3);
        m_audio_wave_widget->setType(m_audio_wave_ModeCombo->currentIndex(), currentFileInfos[currentIndex]);
    });
    connect(m_RenderingModeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [=]
    {
        image_rendering_Mode_DYNAMIC->setChecked(m_RenderingModeCombo->currentIndex() == 0);
        image_rendering_Mode_STATIC->setChecked(m_RenderingModeCombo->currentIndex() == 1);
        clearCurrentPreview();
        setupImagePreview(currentFileInfos[currentIndex]);
    });
    connect(m_Rsvg_or_Qt_RenderingCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [=]
    {
        svg_rendering_Mode_RSVG->setChecked(m_Rsvg_or_Qt_RenderingCombo->currentIndex() == 0);
        svg_rendering_Mode_QTSVG->setChecked(m_Rsvg_or_Qt_RenderingCombo->currentIndex() == 1);
        clearCurrentPreview();
        setupSvgPreview(currentFileInfos[currentIndex]);
    });
    connect(m_pdf_RenderingModeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [=]
    {
        pdf_rendering_Mode_QPDF->setChecked(m_pdf_RenderingModeCombo->currentIndex() == 0);
        pdf_rendering_Mode_POPPLER->setChecked(m_pdf_RenderingModeCombo->currentIndex() == 1);
        clearCurrentPreview();
        setupPdfPreview(currentFileInfos[currentIndex]);
    });
    connect(media_control_action, &Media_WidgetAction::change_signals_P, this, [=](int value)
    {
        Set_Position(value);
    });
    connect(media_control_action, &Media_WidgetAction::change_signals_V, this, [=](int value)
    {
        Set_Volume(value);
    });
    connect(media_control_action, &Media_WidgetAction::change_signals_S, this, [=](int value)
    {
        Set_Speed(value);
    });
    connect(media_control_action, &Media_WidgetAction::change_signals_Pitch, this, [=](int value)
    {
        Set_Pitch(value);
    });
    connect(media_control_action, &Media_WidgetAction::change_signals_P_qint64, this, [=](qint64 value)
    {
        Set_Position_qint64(value);
    });
    connect(this, &Preview_File_Widget::send_position, this, [=](int value, QString text)
    {
        media_control_action->set_second(value, text);
    });
    holding_pos_timer->setInterval(50);
    connect(holding_pos_timer, &QTimer::timeout, this, [=]
    {
        if (holding_value < 0)
        {
            if (holding_time < holding_max_time && Multimedia_Loader::instance()->playerHasMedia(m_mediaPlayer))
            {
                holding_time++;
                qint64 duration = Multimedia_Loader::instance()->playerDuration(m_mediaPlayer);
                if (duration != 0)
                {
                    Multimedia_Loader::instance()->playerSetPosition(m_mediaPlayer, duration * -holding_value / 100);
                    holding_pos_timer->stop();
                    holding_time = 0;
                }
            }
            else
            {
                holding_pos_timer->stop();
                holding_time = 0;
            }
        }
        else
        {
            if (holding_time < holding_max_time && Multimedia_Loader::instance()->playerHasMedia(m_mediaPlayer))
            {
                holding_time++;
                qint64 duration = Multimedia_Loader::instance()->playerDuration(m_mediaPlayer);
                if (duration != 0)
                {
                    Multimedia_Loader::instance()->playerSetPosition(m_mediaPlayer, holding_value);
                    holding_pos_timer->stop();
                    holding_time = 0;
                }
            }
            else
            {
                holding_pos_timer->stop();
                holding_time = 0;
            }
        }
    });
    connect(m_zip_treeview, &Zip_TreeView_Carrier::loadingFinished, this, [=](bool success)
    {
        if (success)
        {
            m_plaintextEdit->hide();
            m_zip_treeview->show();
            m_zip_treeview->update_statusBar();
        }
        else
        {
            m_plaintextEdit->clear();
            m_plaintextEdit->clear_marks();
            m_plaintextEdit->setPlainText(tr("加载失败或归档为空"));
        }
    });
    connect(m_audio_wave_widget, &Audio_Wave_Widget::setTextToPreviewFileWidgetSignal, this, [this](QString text)
    {
        m_plaintextEdit->clear();
        m_plaintextEdit->clear_marks();
        m_plaintextEdit->setPlainText(text);
        m_plaintextEdit->show();
        m_audio_wave_widget->hide();
    });
    connect(m_audio_wave_widget, &Audio_Wave_Widget::buildChartFinished, this, [this]()
    {
        m_plaintextEdit->clear();
        m_plaintextEdit->clear_marks();
        m_plaintextEdit->hide();
        m_audio_wave_widget->show();
    });
    connect(m_audio_wave_widget, &Audio_Wave_Widget::seekRequested, this, [this](qint64 pos)
    {
        Multimedia_Loader::instance()->playerSetPosition(m_mediaPlayer, pos);
    });
    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, [=]
    {
        m_textModeCombo->setItemText(0, tr("纯文本(可标注)"));
        m_textModeCombo->setItemText(1, tr("HTML"));
        m_textModeCombo->setItemText(2, tr("Markdown"));
        m_textModeCombo->setItemText(3, tr("查看svg"));
        m_textModeCombo->setItemText(4, tr("十六进制(可标注)"));
        m_textModeCombo->setItemText(5, tr("纯文本"));
        m_textModeCombo->setItemText(6, tr("十六进制"));

        m_audio_wave_ModeCombo->setItemText(0, tr("不显示波"));
        m_audio_wave_ModeCombo->setItemText(1, tr("RMS图"));
        m_audio_wave_ModeCombo->setItemText(2, tr("dB图"));
        m_audio_wave_ModeCombo->setItemText(3, tr("峰值图"));

        m_RenderingModeCombo->setItemText(0, tr("动态低质量"));
        m_RenderingModeCombo->setItemText(1, tr("静态高质量"));

        m_Rsvg_or_Qt_RenderingCombo->setItemText(0, tr("Rsvg后端"));
        m_Rsvg_or_Qt_RenderingCombo->setItemText(1, tr("QtSvg后端"));

        m_pdf_RenderingModeCombo->setItemText(0, tr("QPdf后端"));
        m_pdf_RenderingModeCombo->setItemText(1, tr("Poppler后端"));

        if (!currentFileInfos.isEmpty())
        {
            if (currentIndex < 0 || currentIndex >= currentFileInfos.size()) return;
            if (previewing_file_info != currentFileInfos[currentIndex])
            {
                previewing_file_info = currentFileInfos[currentIndex];
            }
            m_infoWidget->Set_Data(previewing_file_info);
        }
        else
        {
            QFileInfo dirInfo(m_parent_dir);
            m_infoWidget->Set_Data(dirInfo);
        }

        for (int i = 0; i < preview_file_plugin_list.count(); ++i)
        {
            if (preview_file_plugin_list[i])
            {
                if (preview_file_plugin_list[i]->Plugin_Version >= P_Version{0, 0, 3})
                {
                    if (preview_file_plugin_list[i]->inited)
                    {
                        preview_file_plugin_list[i]->Trans_Update();
                    }
                }
            }
        }

    });

    connect(m_textEdit, &Basic_TextEdit::window_contextmenu, this, [=](QPoint pos)
    {
        QAction *know_what = menu->exec(pos);
        contextMenuFunc(know_what);
    });

    connect(m_plaintextEdit, &Basic_PlainTextEdit::window_contextmenu, this, [=](QPoint pos)
    {
        QAction *know_what = menu->exec(pos);
        contextMenuFunc(know_what);
    });
    connect(m_imageViewer, &GraphicsViewer::window_contextmenu, this, [=](QPoint pos)
    {
        QAction *know_what = menu->exec(pos);
        contextMenuFunc(know_what);
    });
    connect(m_videoViewer, &GraphicsViewer::window_contextmenu, this, [=](QPoint pos)
    {
        QAction *know_what = menu->exec(pos);
        contextMenuFunc(know_what);
    });

    connect(m_pdfViewer, &QPdf_Viewer::window_contextmenu, this, [=](QPoint pos)
    {
        QAction *know_what = menu->exec(pos);
        contextMenuFunc(know_what);
    });
    connect(m_pdfViewer, &QPdf_Viewer::currentPageChanged, this, [this]()
    {
        prevPage->setEnabled(m_pdfViewer->currentPage() > 0);
        nextPage->setEnabled(m_pdfViewer->currentPage() < m_pdfViewer->pageCount() - 1);
        prevPageButton->setEnabled(m_pdfViewer->currentPage() > 0);
        nextPageButton->setEnabled(m_pdfViewer->currentPage() < m_pdfViewer->pageCount() - 1);
    });
    connect(m_pdfViewer, &QPdf_Viewer::backendUnavailable, this, [=](int render)
    {
        m_plaintextEdit->clear();
        m_plaintextEdit->clear_marks();
        m_plaintextEdit->setPlainText(tr("pdf后端加载失败,失败后端:") + QStringList{"QPdf", "Poppler"}[render]);
        m_plaintextEdit->show();
    });
    connect(loader_seek_sender, &P_Sender::sig_Send_Data, this, [this](QVariant var)
    {
        if (!var.canConvert<QString>())
        {
            loader_recive_sender->Send_Ptr(nullptr);
            return;
        }
        QString loader_name = var.toString();
        if (loader_name == "Alsa_Loader")
        {
            loader_recive_sender->Send_Ptr(static_cast<Alsa_Loader_Interface *>(Alsa_Loader::instance()));
            return;
        }
        else if (loader_name == "Archive_Loader")
        {
            loader_recive_sender->Send_Ptr(static_cast<Archive_Loader_Interface *>(Archive_Loader::instance()));
            return;
        }
        else if (loader_name == "Cairo_Loader")
        {
            loader_recive_sender->Send_Ptr(static_cast<Cairo_Loader_Interface *>(Cairo_Loader::instance()));
            return;
        }
        else if (loader_name == "Ffmpeg_Loader")
        {
            loader_recive_sender->Send_Ptr(static_cast<Ffmpeg_Loader_Interface *>(Ffmpeg_Loader::instance()));
            return;
        }
        else if (loader_name == "Glib_Loader")
        {
            loader_recive_sender->Send_Ptr(static_cast<Glib_Loader_Interface *>(Glib_Loader::instance()));
            return;
        }
        else if (loader_name == "KF5_Loader")
        {
            loader_recive_sender->Send_Ptr(static_cast<KF5_Loader_Interface *>(KF5_Loader::instance()));
            return;
        }
        else if (loader_name == "Multimedia_Loader")
        {
            loader_recive_sender->Send_Ptr(static_cast<Multimedia_Loader_Interface *>(Multimedia_Loader::instance()));
            return;
        }
        else if (loader_name == "Poppler_Loader")
        {
            loader_recive_sender->Send_Ptr(static_cast<Poppler_Loader_Interface *>(Poppler_Loader::instance()));
            return;
        }
        else if (loader_name == "Pulse_Loader")
        {
            loader_recive_sender->Send_Ptr(static_cast<Pulse_Loader_Interface *>(Pulse_Loader::instance()));
            return;
        }
        else if (loader_name == "Dbus_Loader")
        {
            loader_recive_sender->Send_Ptr(static_cast<QDbus_Loader_Interface *>(QDbus_Loader::instance()));
            return;
        }
        else if (loader_name == "QNetwork_Loader")
        {
            loader_recive_sender->Send_Ptr(static_cast<QNetwork_Loader_Interface *>(QNetwork_Loader::instance()));
            return;
        }
        else if (loader_name == "QPdf_Loader")
        {
            loader_recive_sender->Send_Ptr(static_cast<QPdf_Loader_Interface *>(QPdf_Loader::instance()));
            return;
        }
        else if (loader_name == "QSvg_Loader")
        {
            loader_recive_sender->Send_Ptr(static_cast<QSvg_Loader_Interface *>(QSvg_Loader::instance()));
            return;
        }
        else if (loader_name == "Rsvg_Loader")
        {
            loader_recive_sender->Send_Ptr(static_cast<Rsvg_Loader_Interface *>(Rsvg_Loader::instance()));
            return;
        }
        else if (loader_name == "X11_Loader")
        {
            if (!My_X11_Libs::isAvailable())
            {
                loader_recive_sender->Send_Ptr(nullptr);
                return;
            }
            loader_recive_sender->Send_Ptr(static_cast<X11_Loader_Interface *>(X11_Loader::instance()));
            return;
        }
        else if (loader_name == "Wayland_Loader")
        {
            loader_recive_sender->Send_Ptr(static_cast<Wayland_Loader_Interface *>(Wayland_Loader::instance()));
            return;
        }
        loader_recive_sender->Send_Ptr(nullptr);
    });

    resize(350, 400);
}
void Preview_File_Widget::set_attachment_owner(File_Tree *owner)
{
    m_attachment_owner = owner;
}
Basic_Widget *Preview_File_Widget::attachment_owner() const
{
    return m_attachment_owner.data();
}
void Preview_File_Widget::update_stylesheet()
{
    prevButton->setStyleSheet(QString("QPushButton{border-radius:%1px %1px;background:rgba(%2,%3,%4,%5);color:rgba(%14,%15,%16,%17)}"
                                      "QPushButton:hover{border-radius:%1px %1px;background:rgba(%6,%7,%8,%9)}"
                                      "QPushButton:pressed{border-radius:%1px %1px;background:rgba(%10,%11,%12,%13)}"
                                      "QPushButton::disabled{border-radius:%1px %1px;background:rgba(%2,%3,%4,%5);color:rgba(%18,%19,%20,%21)}")
                              .arg(btn_radius)
                              .arg(btn_color.red()).arg(btn_color.green()).arg(btn_color.blue()).arg(btn_color.alpha())
                              .arg(btn_hover_color.red()).arg(btn_hover_color.green()).arg(btn_hover_color.blue()).arg(btn_hover_color.alpha())
                              .arg(btn_pressed_color.red()).arg(btn_pressed_color.green()).arg(btn_pressed_color.blue()).arg(btn_pressed_color.alpha())
                              .arg(btn_text_color.red()).arg(btn_text_color.green()).arg(btn_text_color.blue()).arg(btn_text_color.alpha())
                              .arg(btn_disabled_text_color.red()).arg(btn_disabled_text_color.green()).arg(btn_disabled_text_color.blue()).arg(btn_disabled_text_color.alpha())
                              );


    m_textModeCombo->set_Style(btn_radius, btn_color, btn_hover_color, btn_pressed_color, btn_text_color, btn_disabled_text_color);
    m_audio_wave_ModeCombo->set_Style(btn_radius, btn_color, btn_hover_color, btn_pressed_color, btn_text_color, btn_disabled_text_color);
    m_RenderingModeCombo->set_Style(btn_radius, btn_color, btn_hover_color, btn_pressed_color, btn_text_color, btn_disabled_text_color);
    m_Rsvg_or_Qt_RenderingCombo->set_Style(btn_radius, btn_color, btn_hover_color, btn_pressed_color, btn_text_color, btn_disabled_text_color);
    m_pdf_RenderingModeCombo->set_Style(btn_radius, btn_color, btn_hover_color, btn_pressed_color, btn_text_color, btn_disabled_text_color);


    nextButton->setStyleSheet(prevButton->styleSheet());
    prevPageButton->setStyleSheet(prevButton->styleSheet());
    nextPageButton->setStyleSheet(prevButton->styleSheet());
    playButton->setStyleSheet(prevButton->styleSheet());
    stopButton->setStyleSheet(prevButton->styleSheet());
    force_read_Button->setStyleSheet(prevButton->styleSheet());


    prevButton              ->setFont(m_infoWidget->font());
    m_textModeCombo         ->setFont(m_infoWidget->font());
    nextButton              ->setFont(m_infoWidget->font());
    prevPageButton          ->setFont(m_infoWidget->font());
    nextPageButton          ->setFont(m_infoWidget->font());
    playButton              ->setFont(m_infoWidget->font());
    stopButton              ->setFont(m_infoWidget->font());
    force_read_Button       ->setFont(m_infoWidget->font());
    m_audio_wave_ModeCombo  ->setFont(m_infoWidget->font());
    m_RenderingModeCombo    ->setFont(m_infoWidget->font());
    m_Rsvg_or_Qt_RenderingCombo->setFont(m_infoWidget->font());
    m_pdf_RenderingModeCombo->setFont(m_infoWidget->font());
    m_infoWidget->update_stylesheet();
}
void Preview_File_Widget::Set_Speed(int value)
{
    qreal result = static_cast<qreal>(value) / 100;
    Multimedia_Loader::instance()->playerSetPlaybackRate(m_mediaPlayer, result);
    m_imageViewer->get_gif_movie()->setSpeed(value);
}
void Preview_File_Widget::Set_Volume(int value)
{
    Multimedia_Loader::instance()->playerSetVolume(m_mediaPlayer, value);
}
void Preview_File_Widget::Set_Position(int value)
{
    holding_value = -value;
    holding_time = 0;
    holding_pos_timer->start();
    m_imageViewer->get_gif_movie()->jumpToFrame(static_cast<int>(static_cast<double>(m_imageViewer->get_gif_movie()->frameCount() * value) / 100));
}
void Preview_File_Widget::Set_Pitch(int value)
{
    qreal result = static_cast<qreal>(value) / 100;
    Multimedia_Loader::instance()->playerSetPitch(m_mediaPlayer, result);
}
void Preview_File_Widget::Set_Position_qint64(qint64 value)
{
    holding_value = value;
    holding_time = 0;
    holding_pos_timer->start();
    m_imageViewer->get_gif_movie()->jumpToFrame(static_cast<int>(value));
}
Preview_File_Widget::~Preview_File_Widget()
{
    int count = preview_file_plugin_list.count();
    for (int i = 0; i < count; ++i)
    {
        if (preview_file_plugin_list[0]->Plugin_Version >= P_Version{0, 0, 1})
        {
            QPluginLoader *loader = preview_file_plugin_list[0]->your_plugin_loader;
            preview_file_plugin_list[0]->RemovePlugin();
            if (loader)
            {
                loader->unload();
                loader->deleteLater();
            }
        }
        preview_file_plugin_list.removeAt(0);
    }

    if (holding_pos_timer)
    {
        disconnect(holding_pos_timer, &QTimer::timeout, this, nullptr);
        holding_pos_timer->stop();
    }

    if (m_mediaPlayer)
    {
        Multimedia_Loader::instance()->playerStop(m_mediaPlayer);
        Multimedia_Loader::instance()->playerSetVideoOutput(m_mediaPlayer, nullptr);
        Multimedia_Loader::instance()->removePlayerPositionChangedCallback(m_mediaPlayer);
        Multimedia_Loader::instance()->removePlayerStateChangedCallback(m_mediaPlayer);
        Multimedia_Loader::instance()->removePlayerMediaStatusChangedCallback(m_mediaPlayer);
        Multimedia_Loader::instance()->removePlayerCurrentIndexChangedCallback(m_mediaPlayer);
        Multimedia_Loader::instance()->destroyMediaPlayer(m_mediaPlayer);
        m_mediaPlayer = nullptr;
    }
}
void Preview_File_Widget::onPrevClicked()
{
    if (currentIndex > 0)
    {
        --currentIndex;
        updateCurrentPreview();
    }
    prevButton->setEnabled(currentIndex > 0);
    nextButton->setEnabled(currentIndex < currentFileInfos.size() - 1);
    prevAction->setEnabled(currentIndex > 0);
    nextAction->setEnabled(currentIndex < currentFileInfos.size() - 1);
}
void Preview_File_Widget::onNextClicked()
{
    if (currentIndex + 1 < currentFileInfos.size())
    {
        ++currentIndex;
        updateCurrentPreview();
    }
    prevButton->setEnabled(currentIndex > 0);
    nextButton->setEnabled(currentIndex < currentFileInfos.size() - 1);
    prevAction->setEnabled(currentIndex > 0);
    nextAction->setEnabled(currentIndex < currentFileInfos.size() - 1);
}
void Preview_File_Widget::save(QSettings *settings, QString Token)
{
    Basic_Widget::save(settings, Token);

    if (btn_radius != 10) settings->setValue(Token + "preview_STY_btn_radius", btn_radius);
    if (btn_text_color          .rgba() != QColor(0, 0, 0)           .rgba()) settings->setValue(Token + "preview_STY_btn_text_color", btn_text_color          .rgba());
    if (btn_disabled_text_color .rgba() != QColor(120, 120, 120)     .rgba()) settings->setValue(Token + "preview_STY_btn_disabled_text_color", btn_disabled_text_color .rgba());
    if (btn_color               .rgba() != QColor(255, 255, 255, 150).rgba()) settings->setValue(Token + "preview_STY_btn_color", btn_color               .rgba());
    if (btn_hover_color         .rgba() != QColor(255, 255, 255, 200).rgba()) settings->setValue(Token + "preview_STY_btn_hover_color", btn_hover_color         .rgba());
    if (btn_pressed_color       .rgba() != QColor(255, 255, 255, 150).rgba()) settings->setValue(Token + "preview_STY_btn_pressed_color", btn_pressed_color       .rgba());

    settings->setValue(Token + "preview_STY_font", m_infoWidget->font());

    if (m_infoWidget->info_radius != 7) settings->setValue(Token + "preview_STY_info_radius", m_infoWidget->info_radius);
    if (m_infoWidget->info_bg_color .rgba() != QColor(255,255,255,25).rgba()) settings->setValue(Token + "preview_STY_info_bg_color", m_infoWidget->info_bg_color .rgba());
    if (m_infoWidget->icon_radius != 10) settings->setValue(Token + "preview_STY_icon_radius", m_infoWidget->icon_radius);
    if (m_infoWidget->icon_bg_color .rgba() != QColor(255,255,255,50).rgba()) settings->setValue(Token + "preview_STY_icon_bg_color", m_infoWidget->icon_bg_color .rgba());

    m_textEdit->H_save_no_text(settings, Token + "preview_textedit_");
    m_plaintextEdit->H_save_no_text(settings, Token + "preview_plaintextedit_");
    m_zip_treeview->save(settings, Token + "preview_zip_treeview_");
    m_audio_wave_widget->save(settings, Token + "preview_audio_wave_view_");
    m_pdfViewer->save(settings, Token + "preview_pdf_view_");
    m_imageViewer->save(settings, Token + "preview_image_view_");
    m_videoViewer->save(settings, Token + "preview_video_view_");
    if (auto_play_action->isChecked() != false) settings->setValue("auto_play_action", auto_play_action->isChecked());
    QStringList plugin_path_list = {};
    for (int i = 0; i < preview_file_plugin_list.count(); ++i)
    {
        if (preview_file_plugin_list[i])
        {
            if (preview_file_plugin_list[i]->Plugin_Version >= P_Version{0, 0, 1})
            {
                if (preview_file_plugin_list[i]->inited)
                {
                    plugin_path_list << preview_file_plugin_list[i]->plugin_path;
                }
            }
            if (preview_file_plugin_list[i]->Plugin_Version >= P_Version{0, 0, 4})
            {
                if (Trans_Sender::save_from_button) preview_file_plugin_list[i]->call_plugin_save();
            }
        }
    }
    settings->setValue("plugin_path_list", plugin_path_list);
}
void Preview_File_Widget::load(QSettings *settings, QString Token)
{
    Basic_Widget::load(settings, Token);

    btn_radius                     =                  settings->value(Token + "preview_STY_btn_radius"              , 10                               ).toInt();
    btn_text_color                 = QColor::fromRgba(settings->value(Token + "preview_STY_btn_text_color"          , QColor(0, 0, 0)           .rgba()).toUInt());
    btn_disabled_text_color        = QColor::fromRgba(settings->value(Token + "preview_STY_btn_disabled_text_color" , QColor(120, 120, 120)     .rgba()).toUInt());
    btn_color                      = QColor::fromRgba(settings->value(Token + "preview_STY_btn_color"               , QColor(255, 255, 255, 150).rgba()).toUInt());
    btn_hover_color                = QColor::fromRgba(settings->value(Token + "preview_STY_btn_hover_color"         , QColor(255, 255, 255, 200).rgba()).toUInt());
    btn_pressed_color              = QColor::fromRgba(settings->value(Token + "preview_STY_btn_pressed_color"       , QColor(255, 255, 255, 150).rgba()).toUInt());

    m_infoWidget->setFont(settings->value(Token + "preview_STY_font", QFontDatabase::systemFont(QFontDatabase::FixedFont)).value<QFont>());

    m_infoWidget->info_radius   =                  settings->value(Token + "preview_STY_info_radius"   , 7                            ).toInt();
    m_infoWidget->info_bg_color = QColor::fromRgba(settings->value(Token + "preview_STY_info_bg_color" , QColor(255,255,255,25).rgba()).toUInt());
    m_infoWidget->icon_radius   =                  settings->value(Token + "preview_STY_icon_radius"   , 10                           ).toInt();
    m_infoWidget->icon_bg_color = QColor::fromRgba(settings->value(Token + "preview_STY_icon_bg_color" , QColor(255,255,255,50).rgba()).toUInt());


    m_textEdit->H_load_no_text(settings, Token + "preview_textedit_");
    m_plaintextEdit->H_load_no_text(settings, Token + "preview_plaintextedit_");
    m_zip_treeview->load(settings, Token + "preview_zip_treeview_");
    m_audio_wave_widget->load(settings, Token + "preview_audio_wave_view_");
    m_pdfViewer->load(settings, Token + "preview_pdf_view_");
    m_imageViewer->load(settings, Token + "preview_image_view_");
    m_videoViewer->load(settings, Token + "preview_video_view_");
    auto_play_action->setChecked(settings->value("auto_play_action", false).toBool());
    QStringList plugin_path_list = settings->value("plugin_path_list").toStringList();
    for (int i = 0; i < plugin_path_list.count(); ++i)
    {
        load_plugin(plugin_path_list[i]);
    }

    update_stylesheet();
}
void Preview_File_Widget::updatePreview(QStringList selectionFileList, QString parent_dir, bool force_update)
{
    if (!isVisible() && !force_update)
    {
        return;
    }
    m_parent_dir = parent_dir;
    currentFileInfos.clear();
    for (const QString &fileName : selectionFileList)
    {
        currentFileInfos.append(QFileInfo(fileName));
    }
    currentIndex = 0;
    prevButton->setEnabled(currentIndex > 0);
    nextButton->setEnabled(currentIndex < currentFileInfos.size() - 1);
    prevAction->setEnabled(currentIndex > 0);
    nextAction->setEnabled(currentIndex < currentFileInfos.size() - 1);
    updateCurrentPreview();
}
void Preview_File_Widget::updateCurrentPreview()
{
    if (!currentFileInfos.isEmpty())
    {
        if (currentIndex < 0 || currentIndex >= currentFileInfos.size()) return;
        if (previewing_file_info == currentFileInfos[currentIndex])
        {
            return;
        }
        previewing_file_info = currentFileInfos[currentIndex];
    }
    else
    {
        previewing_file_info = QFileInfo(m_parent_dir);
    }
    clearCurrentPreview();
    if (currentFileInfos.isEmpty())
    {
        QFileInfo dirInfo(m_parent_dir);
        m_infoWidget->Set_Data(dirInfo);
        return;
    }
    QFileInfo &info = currentFileInfos[currentIndex];
    m_infoWidget->Set_Data(info);

    for (int i = 0; i < preview_file_plugin_list.count(); ++i)
    {
        if (preview_file_plugin_list[i])
        {
            if (preview_file_plugin_list[i]->Plugin_Version >= P_Version{0, 0, 1})
            {
                if (preview_file_plugin_list[i]->inited)
                {
                    if (preview_file_plugin_list[i]->previewFile(info))
                    {
                        if (preview_file_plugin_list[i]->previewItem())
                        {
                            preview_file_plugin_list[i]->previewItem()->setParent(this->get_self());
                            preview_file_plugin_list[i]->previewItem()->move(5, 145);
                            preview_file_plugin_list[i]->previewItem()->resize(this->get_self()->size() - QSize(10, 150));
                            preview_file_plugin_list[i]->previewItem()->show();
                        }
                        if (!preview_file_plugin_list[i]->willThrowFileToNextPreview())
                        {
                            return;
                        }
                    }
                }
            }
        }
    }

    ContentType type = getContentType(info);
    prevPage->setEnabled(false);
    nextPage->setEnabled(false);
    switch (type)
    {
    case ContentType::TypeText:
    {
        setupTextPreview(info);
        break;
    }
    case ContentType::TypeImage:
    {
        setupImagePreview(info);
        break;
    }
    case ContentType::TypeVideo:
    {
        setupVideoPreview(info);
        break;
    }
    case ContentType::TypeAudio:
    {
        setupAudioPreview(info);
        break;
    }
    case ContentType::TypePdf:
    {
        setupPdfPreview(info);
        break;
    }
    case ContentType::TypeFolder:
    {
        break;
    }
    case ContentType::TypeFont:
    {
        setupFontPreview(info);
        break;
    }
    case ContentType::TypeTar:
    {
        setupTarPreview(info);
        break;
    }
    default:
    {
        break;
    }
    }
}
void Preview_File_Widget::clearCurrentPreview()
{
    media_control_Menu->setEnabled(false);
    m_textEdit->hide();
    m_textEdit->clear();

    m_plaintextEdit->hide();
    m_plaintextEdit->clear();

    m_textModeCombo->hide();//此处本应将m_textModeCombo的currentIndex设为0,但考虑到连续性,故先在此放置标记
    m_audio_wave_ModeCombo->hide();
    m_RenderingModeCombo->hide();
    m_Rsvg_or_Qt_RenderingCombo->hide();
    m_pdf_RenderingModeCombo->hide();

    m_imageViewer->clear();
    m_imageViewer->hide();
    m_pdfViewer->clear();
    m_pdfViewer->hide();
    prevPageButton->hide();
    nextPageButton->hide();
    prevPage->setEnabled(false);
    nextPage->setEnabled(false);
    play_action->setEnabled(false);
    stop_action->setEnabled(false);
    playButton->hide();
    stopButton->hide();
    Multimedia_Loader::instance()->playerStop(m_mediaPlayer);
    Multimedia_Loader::instance()->playerClearMedia(m_mediaPlayer);
    Multimedia_Loader::instance()->playerSetVideoOutput(m_mediaPlayer, nullptr);
    Multimedia_Loader::instance()->removePlayerPositionChangedCallback(m_mediaPlayer);
    Multimedia_Loader::instance()->removePlayerStateChangedCallback(m_mediaPlayer);
    Multimedia_Loader::instance()->removePlayerMediaStatusChangedCallback(m_mediaPlayer);
    Multimedia_Loader::instance()->removePlayerCurrentIndexChangedCallback(m_mediaPlayer);

    m_videoViewer->clear();
    m_videoViewer->hide();

    m_zip_treeview->clear();
    m_zip_treeview->hide();

    m_audio_wave_widget->clear();
    m_audio_wave_widget->hide();

    textEdit_View_Mode_Menu->setEnabled(false);
    audio_wave_View_Mode_Menu->setEnabled(false);
    image_rendering_Mode_Menu->setEnabled(false);
    svg_rendering_Mode_Menu->setEnabled(false);
    pdf_rendering_Mode_Menu->setEnabled(false);

    force_read_action->setEnabled(false);
    force_read_Button->hide();
    if (!currentFileInfos.isEmpty())
    {
        if (currentFileInfos[currentIndex].isFile() && getContentType(currentFileInfos[currentIndex]) != ContentType::TypeText)
        {
            force_read_action->setEnabled(true);
            force_read_Button->show();
        }
    }
    if (m_currentFontId != -1)
    {
        QFontDatabase::removeApplicationFont(m_currentFontId);
        m_currentFontId = -1;
        m_textEdit->reset_Cursor_Format();
    }
    for (int i = 0; i < preview_file_plugin_list.count(); ++i)
    {
        if (preview_file_plugin_list[i])
        {
            if (preview_file_plugin_list[i]->Plugin_Version >= P_Version{0, 0, 1})
            {
                if (preview_file_plugin_list[i]->inited)
                {
                    if (preview_file_plugin_list[i]->previewItem())
                    {
                        preview_file_plugin_list[i]->previewItem()->hide();
                    }
                    preview_file_plugin_list[i]->clear();
                }
            }
        }
    }
}
void Preview_File_Widget::setupTextPreview(const QFileInfo &info)
{
    bool use_plain = false;

    m_textEdit->clear();
    m_textEdit->clear_marks();
    m_plaintextEdit->clear();
    m_plaintextEdit->clear_marks();
    QFile file(info.filePath());
    if (file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        QTextStream stream(&file);
        QString text = stream.readAll();
        switch (m_textModeCombo->currentIndex())
        {
        case 5:
        default:
        {
            m_plaintextEdit->setPlainText(text);
            use_plain = true;
            break;
        }
        case 1:
        {
            m_textEdit->force_use_basic_format();
            m_textEdit->setHtml(text);
            break;
        }
        case 2:
        {
            m_textEdit->force_use_basic_format();
            m_textEdit->setMarkdown(text);
            break;
        }
        case 3:
        {
            setupSvgPreview(info);
            m_textModeCombo->show();
            return;
            break;
        }
        case 6:
        {
            file.close();
            if (file.open(QIODevice::ReadOnly))
            {
                QByteArray data = file.readAll();
                QString hexText;
                const int bytesPerLine = 16;
                for (int i = 0; i < data.size(); i += bytesPerLine)
                {
                    QString hexLine;
                    QString asciiLine;
                    for (int j = 0; j < bytesPerLine && i + j < data.size(); ++j)
                    {
                        unsigned char byte = static_cast<unsigned char>(data[i + j]);
                        hexLine.append(QString("%1 ").arg(byte, 2, 16, QChar('0')));
                        if (byte >= 0x20 && byte <= 0x7E)
                        {
                            asciiLine.append(static_cast<char>(byte));
                        }
                        else
                        {
                            asciiLine.append('.');
                        }
                    }
                    hexLine = hexLine.leftJustified(bytesPerLine * 3, ' ');
                    hexText += QString("%1: %2 | %3\n").arg(i, 8, 16, QChar('0')).arg(hexLine).arg(asciiLine);
                }
                m_plaintextEdit->setPlainText(hexText);
            }
            else
            {
                m_plaintextEdit->setPlainText(tr("无法读取文件:%1").arg(file.errorString()));
            }
            use_plain = true;
            break;
        }
        case 0:
        {
            m_textEdit->force_use_basic_format();
            m_textEdit->setPlainText(text);
            break;
        }
        case 4:
        {
            file.close();
            if (file.open(QIODevice::ReadOnly))
            {
                QByteArray data = file.readAll();
                QString hexText;
                const int bytesPerLine = 16;
                for (int i = 0; i < data.size(); i += bytesPerLine)
                {
                    QString hexLine;
                    QString asciiLine;
                    for (int j = 0; j < bytesPerLine && i + j < data.size(); ++j)
                    {
                        unsigned char byte = static_cast<unsigned char>(data[i + j]);
                        hexLine.append(QString("%1 ").arg(byte, 2, 16, QChar('0')));
                        if (byte >= 0x20 && byte <= 0x7E)
                        {
                            asciiLine.append(static_cast<char>(byte));
                        }
                        else
                        {
                            asciiLine.append('.');
                        }
                    }
                    hexLine = hexLine.leftJustified(bytesPerLine * 3, ' ');
                    hexText += QString("%1: %2 | %3\n").arg(i, 8, 16, QChar('0')).arg(hexLine).arg(asciiLine);
                }
                m_textEdit->force_use_basic_format();
                m_textEdit->setPlainText(hexText);
            }
            else
            {
                m_plaintextEdit->setPlainText(tr("无法读取文件:%1").arg(file.errorString()));
                use_plain = true;
            }
            break;
        }
        }
        if(file.isOpen()) file.close();
    }
    else
    {
        m_plaintextEdit->setPlainText(tr("无法读取文件:%1").arg(file.errorString()));
        use_plain = true;
    }

    m_textModeCombo->show();
    textEdit_View_Mode_Menu->setEnabled(true);

    if (use_plain)
    {
        m_plaintextEdit->textCursor().setPosition(0);
        m_plaintextEdit->show();
        m_plaintextEdit->updateStatusBar_style();
        m_plaintextEdit->updateLineNumberAreaWidth();
        m_plaintextEdit->updateStatusBar();
    }
    else
    {
        m_textEdit->textCursor().setPosition(0);
        m_textEdit->show();
        m_textEdit->updateStatusBar_style();
        m_textEdit->updateLineNumberAreaWidth();
        m_textEdit->updateStatusBar();
    }
}
void Preview_File_Widget::setupPdfPreview(const QFileInfo &info)
{
    m_pdf_RenderingModeCombo->show();
    pdf_rendering_Mode_Menu->setEnabled(true);

    m_pdfViewer->setFilePath(info.filePath());
    if (m_pdfViewer->pageCount() == 0)
    {
        m_plaintextEdit->clear();
        m_plaintextEdit->setPlainText(tr("无法加载 PDF 文件或文件为空"));
        m_plaintextEdit->show();
        return;
    }

    prevPageButton->show();
    nextPageButton->show();
    prevPage->setEnabled(m_pdfViewer->currentPage() > 0);
    nextPage->setEnabled(m_pdfViewer->currentPage() < m_pdfViewer->pageCount() - 1);
    prevPageButton->setEnabled(m_pdfViewer->currentPage() > 0);
    nextPageButton->setEnabled(m_pdfViewer->currentPage() < m_pdfViewer->pageCount() - 1);

    m_pdfViewer->show();
}
void Preview_File_Widget::setupImagePreview(const QFileInfo &info)
{
    QMimeDatabase db;
    QMimeType mime = db.mimeTypeForFile(info);
    QString mimeName = mime.name();
    if (mimeName == "image/svg+xml")
    {
        setupSvgPreview(info);
        return;
    }
    m_RenderingModeCombo->show();
    image_rendering_Mode_Menu->setEnabled(true);
    if (mimeName == "image/gif")
    {
        play_action->setEnabled(true);
        stop_action->setEnabled(true);
        playButton->show();
        stopButton->show();
        media_control_Menu->setEnabled(true);
        m_imageViewer->setGif(info);
        m_imageViewer->show();
        return;
    }
    QImageReader reader(info.filePath());
    QImage image = reader.read();
    if (image.isNull())
    {
        m_plaintextEdit->clear();
        m_plaintextEdit->clear_marks();
        m_plaintextEdit->setPlainText(tr("无法加载图片:%1").arg(reader.errorString()));
        m_plaintextEdit->show();
        return;
    }
    m_imageViewer->setImage(image);
    m_imageViewer->show();
}
void Preview_File_Widget::setupVideoPreview(const QFileInfo &info)
{
    play_action->setEnabled(true);
    stop_action->setEnabled(true);
    playButton->show();
    stopButton->show();
    media_control_Menu->setEnabled(true);

    // 1. 清掉旧 item 引用
    Multimedia_Loader::instance()->playerSetVideoOutput(m_mediaPlayer, nullptr);
    Multimedia_Loader::instance()->playerStop(m_mediaPlayer);
    Multimedia_Loader::instance()->playerClearMedia(m_mediaPlayer);
    Multimedia_Loader::instance()->removePlayerPositionChangedCallback(m_mediaPlayer);
    Multimedia_Loader::instance()->removePlayerMediaStatusChangedCallback(m_mediaPlayer);

    // 2. 先建 item 并加入 view，让解码线程的首帧投递有目标
    void *video_item = Multimedia_Loader::instance()->createVideoItem();
    m_videoViewer->clear();
    m_videoViewer->setGraphicsItem(static_cast<Ffmpeg_Video_Item *>(video_item));
    m_videoViewer->show();

    // 3. 把 item 挂到 player 上
    Multimedia_Loader::instance()->playerSetVideoOutput(m_mediaPlayer, video_item);

    // 4. 设置回调
    Multimedia_Loader::instance()->setPlayerPositionChangedCallback(m_mediaPlayer, [this](qint64 position)
    {
        qint64 all_position = Multimedia_Loader::instance()->playerDuration(m_mediaPlayer);
        media_control_action->set_dialog_using_qint64(position, all_position);
        if (all_position <= 0)
        {
            emit send_position(0, tr("无意义"));
            return;
        }
        int result = static_cast<int>(position * 100 / all_position);
        position /= 1000;
        int sec = position % 60;
        int min = static_cast<int>(position / 60);
        QString text;
        if (min < 10)
        {
            text = "0";
        }
        text += QString::number(min);
        text += ":";
        if (sec < 10)
        {
            text += "0";
        }
        text += QString::number(sec);
        emit send_position(result, text);
    });

    Multimedia_Loader::instance()->setPlayerMediaStatusChangedCallback(m_mediaPlayer, [this](int status)
    {
        if (status == Multimedia_Loader::MediaStatus::LoadedMedia)
        {
            Multimedia_Loader::instance()->playerPause(m_mediaPlayer);
            media_control_action->set_dialog_using_qint64(0, Multimedia_Loader::instance()->playerDuration(m_mediaPlayer));
        }
    });

    Multimedia_Loader::instance()->playerSetPlaybackOption(m_mediaPlayer, 0);

    // 5. 最后启动解码线程
    Multimedia_Loader::instance()->playerSetMedia(m_mediaPlayer, QUrl::fromLocalFile(info.filePath()));

    if (auto_play_action->isChecked())
    {
        Multimedia_Loader::instance()->playerPlay(m_mediaPlayer);
    }
}
void Preview_File_Widget::setupAudioPreview(const QFileInfo &info)
{
    play_action->setEnabled(true);
    stop_action->setEnabled(true);
    playButton->show();
    stopButton->show();
    media_control_Menu->setEnabled(true);
    audio_wave_View_Mode_Menu->setEnabled(true);

    Multimedia_Loader::instance()->playerStop(m_mediaPlayer);
    Multimedia_Loader::instance()->removePlayerPositionChangedCallback(m_mediaPlayer);
    Multimedia_Loader::instance()->removePlayerCurrentIndexChangedCallback(m_mediaPlayer);
    Multimedia_Loader::instance()->removePlayerMediaStatusChangedCallback(m_mediaPlayer);

    Multimedia_Loader::instance()->playerSetMedia(m_mediaPlayer, QUrl::fromLocalFile(info.filePath()));

    Multimedia_Loader::instance()->setPlayerPositionChangedCallback(m_mediaPlayer, [this](qint64 position)
    {
        m_audio_wave_widget->setPosition(position);

        qint64 all_position = Multimedia_Loader::instance()->playerDuration(m_mediaPlayer);

        m_audio_wave_widget->setMediaDurationMs(all_position);

        media_control_action->set_dialog_using_qint64(position, all_position);

        if (all_position <= 0)
        {
            emit send_position(0, tr("无意义"));
            return;
        }

        int result = static_cast<int>(position * 100 / all_position);
        position /= 1000;
        int sec = position % 60;
        int min = static_cast<int>(position / 60);
        QString text;
        if (min < 10)
        {
            text = "0";
        }
        text += QString::number(min);
        text += ":";
        if (sec < 10)
        {
            text += "0";
        }
        text += QString::number(sec);
        emit send_position(result, text);
    });

    Multimedia_Loader::instance()->setPlayerMediaStatusChangedCallback(m_mediaPlayer, [this](int status)
    {
        if (status == Multimedia_Loader::MediaStatus::LoadedMedia)
        {
            Multimedia_Loader::instance()->playerPause(m_mediaPlayer);
            media_control_action->set_dialog_using_qint64(0, Multimedia_Loader::instance()->playerDuration(m_mediaPlayer));
        }
    });

    if (auto_play_action->isChecked())
    {
        Multimedia_Loader::instance()->playerPlay(m_mediaPlayer);
    }

    m_audio_wave_ModeCombo->show();
    m_audio_wave_widget->setType(m_audio_wave_ModeCombo->currentIndex(), currentFileInfos[currentIndex]);
    m_audio_wave_widget->setFileInfo(info);
}
void Preview_File_Widget::setupSvgPreview(const QFileInfo &info)
{
    m_Rsvg_or_Qt_RenderingCombo->show();
    svg_rendering_Mode_Menu->setEnabled(true);
    m_textModeCombo->show();
    textEdit_View_Mode_Menu->setEnabled(true);
    auto Item = new RsvgGraphicsItem(info.filePath(), nullptr, m_Rsvg_or_Qt_RenderingCombo->currentIndex() == 1);
    if (!Item->isValid())
    {
        delete Item;
        Item = nullptr;
        m_plaintextEdit->clear();
        m_plaintextEdit->clear_marks();
        m_plaintextEdit->setPlainText(tr("无法加载SVG文件:%1").arg(info.fileName()));
        m_plaintextEdit->show();
        return;
    }
    m_imageViewer->setGraphicsItem(Item);
    m_imageViewer->show();
}
void Preview_File_Widget::setupFontPreview(const QFileInfo &info)
{
    clearCurrentPreview();
    m_textEdit->clear();
    m_textEdit->clear_marks();
    m_textEdit->show();
    int fontId = QFontDatabase::addApplicationFont(info.filePath());
    if (fontId == -1)
    {
        m_textEdit->force_use_basic_format();
        m_textEdit->setPlainText(tr("无法加载字体文件"));
        return;
    }
    m_currentFontId = fontId;
    QStringList families = QFontDatabase::applicationFontFamilies(fontId);
    if (families.isEmpty())
    {
        m_textEdit->force_use_basic_format();
        m_textEdit->setPlainText(tr("字体文件未包含任何有效字体族"));
        return;
    }
    QString primaryFamily = families.first();
    QTextCursor cursor = m_textEdit->textCursor();
    QTextCharFormat defaultFormat;
    QFont sampleFont(primaryFamily);
    defaultFormat.setFont(sampleFont);
    cursor.insertText(tr("文件名: %1\n").arg(info.fileName()), defaultFormat);
    cursor.insertText(tr("文件大小: %1\n").arg(Info_Widget::formatSize(info.size())), defaultFormat);
    cursor.insertText(tr("字体族名称: %1\n").arg(primaryFamily), defaultFormat);
    if (families.size() > 1)
    {
        QString allFamilies = families.join(", ");
        cursor.insertText(tr("其他族名: %1\n").arg(allFamilies), defaultFormat);
    }
    QFontDatabase fontDb;
    QStringList styles = fontDb.styles(primaryFamily);
    if (!styles.isEmpty())
    {
        cursor.insertText(tr("可用样式: %1\n").arg(styles.join(", ")), defaultFormat);
    }
    cursor.insertText(tr("示例:\n"
                         "void Info_Widget::updateFolderSize()"
                         "\n" "{"
                         "\n" "    if (!this->isVisible())"
                         "\n" "    {"
                         "\n" "        if (m_futureWatcher->isRunning())"
                         "\n" "        {"
                         "\n" "            m_cancelCalculation = true;"
                         "\n" "            m_futureWatcher->setPaused(true);"
                         "\n" "            m_futureWatcher->cancel();"
                         "\n" "            m_futureWatcher->future().cancel();"
                         "\n" "        }"
                         "\n" "        return;"
                         "\n" "    }"
                         "\n" "    if (m_currentDirPath.isEmpty())"
                         "\n" "    {"
                         "\n" "        return;"
                         "\n" "    }"
                         "\n" "    m_cancelCalculation = false;"
                         "\n" "    // 异步计算"
                         "\n" "    QFuture<qint64> future = QtConcurrent::run([this]() -> qint64"
                         "\n" "    {"
                         "\n" "        temp_folder_total_size = 0;"
                         "\n" "        QDirIterator it(m_currentDirPath, QDir::Files | QDir::Hidden | QDir::NoSymLinks, QDirIterator::Subdirectories);"
                         "\n" "        while (it.hasNext())"
                         "\n" "        {"
                         "\n" "            if (m_cancelCalculation.load())"
                         "\n" "            {"
                         "\n" "                return temp_folder_total_size;"
                         "\n" "            }"
                         "\n" "            it.next();//QDirIterator特性"
                         "\n" "            temp_folder_total_size += it.fileInfo().size();"
                         "\n" "        }"
                         "\n" "        return temp_folder_total_size;"
                         "\n" "    });"
                         "\n" "    m_futureWatcher->setFuture(future);"
                         "\n" "}"), defaultFormat);
    cursor.insertBlock();
    cursor.setPosition(0);
    m_textEdit->setTextCursor(cursor);
    m_textEdit->update_stylesheet();
    m_textEdit->updateStatusBar();
}
void Preview_File_Widget::setupTarPreview(const QFileInfo &info)
{
    m_plaintextEdit->clear();
    m_plaintextEdit->clear_marks();
    m_plaintextEdit->setPlainText(tr("加载中..."));
    m_plaintextEdit->show();
    m_zip_treeview->setupTar(info);
}
void Preview_File_Widget::resizeEvent(QResizeEvent *event)
{
    Basic_Widget::resizeEvent(event);
}
void Preview_File_Widget::showEvent(QShowEvent *event)
{
    Basic_Widget::showEvent(event);
}
void Preview_File_Widget::hideEvent(QHideEvent *event)
{
    clearCurrentPreview();
    Basic_Widget::hideEvent(event);
}
void Preview_File_Widget::contextMenuEvent(QContextMenuEvent *event)
{
    QAction *know_what = menu->exec(mapToGlobal(event->pos()));
    contextMenuFunc(know_what);
}
void Preview_File_Widget::contextMenuFunc(QAction *know_what)
{
    if (know_what == prevAction)
    {
        onPrevClicked();
    }
    else if (know_what == nextAction)
    {
        onNextClicked();
    }
    else if (know_what == textEdit_Mode_TEXT)
    {
        textEdit_Mode_TEXT->setChecked(true);
        textEdit_Mode_HTML->setChecked(false);
        textEdit_Mode_MARKDOWN->setChecked(false);
        textEdit_Mode_SVG->setChecked(false);
        textEdit_Mode_HEX->setChecked(false);
        textEdit_Mode_TEXT_NO_MARK->setChecked(false);
        textEdit_Mode_HEX_NO_MARK->setChecked(false);
        m_textModeCombo->setCurrentIndex(0);
        clearCurrentPreview();
        setupTextPreview(currentFileInfos[currentIndex]);
    }
    else if (know_what == textEdit_Mode_HTML)
    {
        textEdit_Mode_TEXT->setChecked(false);
        textEdit_Mode_HTML->setChecked(true);
        textEdit_Mode_MARKDOWN->setChecked(false);
        textEdit_Mode_SVG->setChecked(false);
        textEdit_Mode_HEX->setChecked(false);
        textEdit_Mode_TEXT_NO_MARK->setChecked(false);
        textEdit_Mode_HEX_NO_MARK->setChecked(false);
        m_textModeCombo->setCurrentIndex(1);
        clearCurrentPreview();
        setupTextPreview(currentFileInfos[currentIndex]);
    }
    else if (know_what == textEdit_Mode_MARKDOWN)
    {
        textEdit_Mode_TEXT->setChecked(false);
        textEdit_Mode_HTML->setChecked(false);
        textEdit_Mode_MARKDOWN->setChecked(true);
        textEdit_Mode_SVG->setChecked(false);
        textEdit_Mode_HEX->setChecked(false);
        textEdit_Mode_TEXT_NO_MARK->setChecked(false);
        textEdit_Mode_HEX_NO_MARK->setChecked(false);
        m_textModeCombo->setCurrentIndex(2);
        clearCurrentPreview();
        setupTextPreview(currentFileInfos[currentIndex]);
    }
    else if (know_what == textEdit_Mode_SVG)
    {
        textEdit_Mode_TEXT->setChecked(false);
        textEdit_Mode_HTML->setChecked(false);
        textEdit_Mode_MARKDOWN->setChecked(false);
        textEdit_Mode_SVG->setChecked(true);
        textEdit_Mode_HEX->setChecked(false);
        textEdit_Mode_TEXT_NO_MARK->setChecked(false);
        textEdit_Mode_HEX_NO_MARK->setChecked(false);
        m_textModeCombo->setCurrentIndex(3);
        clearCurrentPreview();
        setupTextPreview(currentFileInfos[currentIndex]);
    }
    else if (know_what == textEdit_Mode_HEX)
    {
        textEdit_Mode_TEXT->setChecked(false);
        textEdit_Mode_HTML->setChecked(false);
        textEdit_Mode_MARKDOWN->setChecked(false);
        textEdit_Mode_SVG->setChecked(false);
        textEdit_Mode_HEX->setChecked(true);
        textEdit_Mode_TEXT_NO_MARK->setChecked(false);
        textEdit_Mode_HEX_NO_MARK->setChecked(false);
        m_textModeCombo->setCurrentIndex(4);
        clearCurrentPreview();
        setupTextPreview(currentFileInfos[currentIndex]);
    }
    else if (know_what == textEdit_Mode_TEXT_NO_MARK)
    {
        textEdit_Mode_TEXT->setChecked(false);
        textEdit_Mode_HTML->setChecked(false);
        textEdit_Mode_MARKDOWN->setChecked(false);
        textEdit_Mode_SVG->setChecked(false);
        textEdit_Mode_HEX->setChecked(false);
        textEdit_Mode_TEXT_NO_MARK->setChecked(true);
        textEdit_Mode_HEX_NO_MARK->setChecked(false);
        m_textModeCombo->setCurrentIndex(5);
        clearCurrentPreview();
        setupTextPreview(currentFileInfos[currentIndex]);
    }
    else if (know_what == textEdit_Mode_HEX_NO_MARK)
    {
        textEdit_Mode_TEXT->setChecked(false);
        textEdit_Mode_HTML->setChecked(false);
        textEdit_Mode_MARKDOWN->setChecked(false);
        textEdit_Mode_SVG->setChecked(false);
        textEdit_Mode_HEX->setChecked(false);
        textEdit_Mode_TEXT_NO_MARK->setChecked(false);
        textEdit_Mode_HEX_NO_MARK->setChecked(true);
        m_textModeCombo->setCurrentIndex(6);
        clearCurrentPreview();
        setupTextPreview(currentFileInfos[currentIndex]);
    }

    else if (know_what == audio_wave_Mode_Unknown)
    {
        audio_wave_Mode_Unknown->setChecked(true);
        audio_wave_Mode_RMS->setChecked(false);
        audio_wave_Mode_dB->setChecked(false);
        audio_wave_Mode_peaks->setChecked(false);
        m_audio_wave_ModeCombo->setCurrentIndex(0);
        m_audio_wave_widget->setType(0, currentFileInfos[currentIndex]);
    }
    else if (know_what == audio_wave_Mode_RMS)
    {
        audio_wave_Mode_Unknown->setChecked(false);
        audio_wave_Mode_RMS->setChecked(true);
        audio_wave_Mode_dB->setChecked(false);
        audio_wave_Mode_peaks->setChecked(false);
        m_audio_wave_ModeCombo->setCurrentIndex(1);
        m_audio_wave_widget->setType(1, currentFileInfos[currentIndex]);
    }
    else if (know_what == audio_wave_Mode_dB)
    {
        audio_wave_Mode_Unknown->setChecked(false);
        audio_wave_Mode_RMS->setChecked(false);
        audio_wave_Mode_dB->setChecked(true);
        audio_wave_Mode_peaks->setChecked(false);
        m_audio_wave_ModeCombo->setCurrentIndex(2);
        m_audio_wave_widget->setType(2, currentFileInfos[currentIndex]);
    }
    else if (know_what == audio_wave_Mode_peaks)
    {
        audio_wave_Mode_Unknown->setChecked(false);
        audio_wave_Mode_RMS->setChecked(false);
        audio_wave_Mode_dB->setChecked(false);
        audio_wave_Mode_peaks->setChecked(true);
        m_audio_wave_ModeCombo->setCurrentIndex(3);
        m_audio_wave_widget->setType(3, currentFileInfos[currentIndex]);
    }

    else if (know_what == image_rendering_Mode_DYNAMIC)
    {
        image_rendering_Mode_DYNAMIC->setChecked(true);
        image_rendering_Mode_STATIC->setChecked(false);
        m_RenderingModeCombo->setCurrentIndex(0);
        clearCurrentPreview();
        setupImagePreview(currentFileInfos[currentIndex]);
    }
    else if (know_what == image_rendering_Mode_STATIC)
    {
        image_rendering_Mode_DYNAMIC->setChecked(false);
        image_rendering_Mode_STATIC->setChecked(true);
        m_RenderingModeCombo->setCurrentIndex(1);
        clearCurrentPreview();
        setupImagePreview(currentFileInfos[currentIndex]);
    }

    else if (know_what == svg_rendering_Mode_RSVG)
    {
        svg_rendering_Mode_RSVG->setChecked(true);
        svg_rendering_Mode_QTSVG->setChecked(false);
        m_Rsvg_or_Qt_RenderingCombo->setCurrentIndex(0);
        clearCurrentPreview();
        setupSvgPreview(currentFileInfos[currentIndex]);
    }
    else if (know_what == svg_rendering_Mode_QTSVG)
    {
        svg_rendering_Mode_RSVG->setChecked(false);
        svg_rendering_Mode_QTSVG->setChecked(true);
        m_Rsvg_or_Qt_RenderingCombo->setCurrentIndex(1);
        clearCurrentPreview();
        setupSvgPreview(currentFileInfos[currentIndex]);
    }
    else if (know_what == pdf_rendering_Mode_QPDF)
    {
        pdf_rendering_Mode_QPDF->setChecked(true);
        pdf_rendering_Mode_POPPLER->setChecked(false);
        m_pdf_RenderingModeCombo->setCurrentIndex(0);
        clearCurrentPreview();
        setupPdfPreview(currentFileInfos[currentIndex]);
    }
    else if (know_what == pdf_rendering_Mode_POPPLER)
    {
        pdf_rendering_Mode_QPDF->setChecked(false);
        pdf_rendering_Mode_POPPLER->setChecked(true);
        m_pdf_RenderingModeCombo->setCurrentIndex(1);
        clearCurrentPreview();
        setupPdfPreview(currentFileInfos[currentIndex]);
    }

    else if (know_what == set_audio_wave_size_factor)
    {
        Single_Double_Dialog::showDialog(nullptr, {"获取数值", "设置音频示波图绘制数据量限制", "限制大小:(MiB)", staticMetaObject.className()}, {tr("获取数值"), tr("设置音频示波图绘制数据量限制"), tr("限制大小:(MiB)")},
        {0.0, m_audio_wave_widget->max_samples_size_factor, 1.0, 2147483647.0}, [this](double num)
        {
            m_audio_wave_widget->max_samples_size_factor = num;
            m_audio_wave_widget->setFileInfo(currentFileInfos[currentIndex]);
        }, nullptr);
    }
    else if (know_what == set_audio_wave_View_style_action)
    {
        Audio_Wave_Style_Dialog::showDialog(nullptr
                                            , m_audio_wave_widget->left_color
                                            , m_audio_wave_widget->right_color
                                            , m_audio_wave_widget->currentPos_color
                                            , m_audio_wave_widget->bar_color
                                            , m_audio_wave_widget->arrow_color
                                            , m_audio_wave_widget->arrow_hover_color
                                            , [this](
                                              QColor m_left_color
                                            , QColor m_right_color
                                            , QColor m_currentPos_color
                                            , QColor m_bar_color
                                            , QColor m_arrow_color
                                            , QColor m_arrow_hover_color
                                            )
        {
            // left/right 颜色绘制在缓存 pixmap 中，变化时需要重建缓存
            bool should_force_update = (m_audio_wave_widget->left_color != m_left_color) || (m_audio_wave_widget->right_color != m_right_color);

            m_audio_wave_widget->left_color         = m_left_color        ;
            m_audio_wave_widget->right_color        = m_right_color       ;
            m_audio_wave_widget->currentPos_color   = m_currentPos_color  ;
            m_audio_wave_widget->bar_color          = m_bar_color         ;
            m_audio_wave_widget->arrow_color        = m_arrow_color       ;
            m_audio_wave_widget->arrow_hover_color  = m_arrow_hover_color ;

            if (should_force_update)
            {
                m_audio_wave_widget->force_update();//颜色在缓存中绘制,要刷新缓存
            }
            else
            {
                // currentPos_color / bar_color / arrow_color / arrow_hover_color
                // 均在 paintEvent 中实时绘制，不进缓存，直接重绘即可
                m_audio_wave_widget->update();
            }
        }, nullptr);
    }
    else if (know_what == set_style_action)
    {
        QFont mI_font = m_infoWidget->font();
        Preview_File_Style_Dialog::showDialog(nullptr
                                              , btn_radius
                                              , btn_text_color
                                              , btn_disabled_text_color
                                              , btn_color
                                              , btn_hover_color
                                              , btn_pressed_color
                                              , m_infoWidget->info_radius
                                              , m_infoWidget->info_bg_color
                                              , m_infoWidget->icon_radius
                                              , m_infoWidget->icon_bg_color
                                              , mI_font
                                              , [this](
                                                int    m_btn_radius
                                              , QColor m_btn_text_color
                                              , QColor m_btn_disabled_text_color
                                              , QColor m_btn_color
                                              , QColor m_btn_hover_color
                                              , QColor m_btn_pressed_color
                                              , int    m_info_radius
                                              , QColor m_info_bg_color
                                              , int    m_icon_radius
                                              , QColor m_icon_bg_color
                                              , QFont  m_font
                                              )
        {
            btn_radius              = m_btn_radius             ;
            btn_text_color          = m_btn_text_color         ;
            btn_disabled_text_color = m_btn_disabled_text_color;
            btn_color               = m_btn_color              ;
            btn_hover_color         = m_btn_hover_color        ;
            btn_pressed_color       = m_btn_pressed_color      ;
            m_infoWidget->info_radius   = m_info_radius  ;
            m_infoWidget->info_bg_color = m_info_bg_color;
            m_infoWidget->icon_radius   = m_icon_radius  ;
            m_infoWidget->icon_bg_color = m_icon_bg_color;
            m_infoWidget->setFont(m_font);
            update_stylesheet();
        });
    }
    else if (know_what == prevPage)
    {
        prevPdfPage();
    }
    else if (know_what == nextPage)
    {
        nextPdfPage();
    }
    else if (know_what == play_action)
    {
        if (m_imageViewer->isVisible())
        {
            m_imageViewer->get_gif_movie()->setPaused(false);
        }
        if (Multimedia_Loader::instance()->playerHasMedia(m_mediaPlayer))
        {
            Multimedia_Loader::instance()->playerPlay(m_mediaPlayer);
        }
    }
    else if (know_what == stop_action)
    {
        m_imageViewer->get_gif_movie()->setPaused(true);
        Multimedia_Loader::instance()->playerPause(m_mediaPlayer);
    }
    else if (know_what == reset_size_action)
    {
        if (m_imageViewer->isVisible())
        {
            m_imageViewer->resetZoom();
        }
        else if (m_audio_wave_widget->isVisible())
        {
            m_audio_wave_widget->resetZoom();
        }
        else if (m_pdfViewer->isVisible())
        {
            m_pdfViewer->resetZoom();
        }
        else if (m_videoViewer->isVisible())
        {
            m_videoViewer->resetZoom();
        }
        for (int i = 0; i < preview_file_plugin_list.count(); ++i)
        {
            if (preview_file_plugin_list[i])
            {
                if (preview_file_plugin_list[i]->Plugin_Version >= P_Version{0, 0, 1})
                {
                    if (preview_file_plugin_list[i]->inited)
                    {
                        preview_file_plugin_list[i]->resetZoom();
                    }
                }

            }
        }
    }
    else if (know_what == force_read_action)
    {
        Preview_File_Widget::force_read_file();
    }
    else if (know_what == Ext_Preview_Plugin_Control_Add_Action)
    {
        QString plugin_filename = QFileDialog::getOpenFileName(nullptr, tr("获取插件"), QDir::homePath(), tr("插件") + "(*.so);;" + tr("所有文件") + "(*.*)");
        My_X11_Libs::X11_Raise();
        if (!plugin_filename.isEmpty())
        {
            QFileInfo fileinfo(plugin_filename);
            if (fileinfo.isReadable())
            {
                load_plugin(plugin_filename);
            }
        }
    }
    else if (know_what == Ext_Preview_Plugin_Control_Set_Index_Action)
    {
        if (preview_file_plugin_list.isEmpty())
        {
            return;
        }
        QStringList items = {};
        for (int i = 0; i < preview_file_plugin_list.count(); ++i)
        {
            QString name = "[无效项]";
            if (preview_file_plugin_list[i])
            {
                if (preview_file_plugin_list[i]->Plugin_Version >= P_Version{0, 0, 1})
                {
                    if (preview_file_plugin_list[i]->inited)
                    {
                        name = preview_file_plugin_list[i]->Plugin_Name();
                    }
                }
            }
            name += "[" + QString::number(i) + "]";
            items << name;
        }
        Move_Item_Dialog::showDialog(nullptr, {"移动插件", "移动插件", "请选择要移动的插件:", "移动到索引(0始):", staticMetaObject.className()},
        {tr("移动插件"), tr("移动插件"), tr("请选择要移动的插件:"), tr("移动到索引(0始):")}, items, 0, [this](int selectedIdx, int targetIdx)
        {
            if (selectedIdx != targetIdx)
            {
                preview_file_plugin_list.move(selectedIdx, targetIdx);
            }
        }, nullptr);
    }
    else if (know_what == Ext_Preview_Plugin_Control_Remove_Action)
    {
        if (preview_file_plugin_list.isEmpty())
        {
            return;
        }
        QStringList items = {};
        for (int i = 0; i < preview_file_plugin_list.count(); ++i)
        {
            QString name = "[无效项]";
            if (preview_file_plugin_list[i])
            {
                if (preview_file_plugin_list[i]->Plugin_Version >= P_Version{0, 0, 1})
                {
                    if (preview_file_plugin_list[i]->inited)
                    {
                        name = preview_file_plugin_list[i]->Plugin_Name();
                    }
                }
            }
            name += "[" + QString::number(i) + "]";
            items << name;
        }
        Single_Item_Dialog::showDialog(nullptr, {"移除插件", "移除插件", "请选择要移除的插件:", staticMetaObject.className()}, {tr("移除插件"), tr("移除插件"), tr("请选择要移除的插件:")},
                                       items, 0, [this](int remove_index)
        {
            if (preview_file_plugin_list[remove_index]->Plugin_Version >= P_Version{0, 0, 1})
            {
                QPluginLoader *loader = preview_file_plugin_list[remove_index]->your_plugin_loader;
                preview_file_plugin_list[remove_index]->RemovePlugin();
                if (loader)
                {
                    loader->unload();
                    loader->deleteLater();
                }
            }
            preview_file_plugin_list.removeAt(remove_index);
        }, nullptr);
    }
    else
    {
        Basic_Widget::basic_action_func(know_what);
    }
}
void Preview_File_Widget::prevPdfPage()
{
    m_pdfViewer->goToPreviousPage();
    pdf_currentIndex = m_pdfViewer->currentPage();
    prevPage->setEnabled(pdf_currentIndex > 0);
    nextPage->setEnabled(pdf_currentIndex < m_pdfViewer->pageCount() - 1);
    prevPageButton->setEnabled(pdf_currentIndex > 0);
    nextPageButton->setEnabled(pdf_currentIndex < m_pdfViewer->pageCount() - 1);
}
void Preview_File_Widget::nextPdfPage()
{
    m_pdfViewer->goToNextPage();
    pdf_currentIndex = m_pdfViewer->currentPage();
    prevPage->setEnabled(pdf_currentIndex > 0);
    nextPage->setEnabled(pdf_currentIndex < m_pdfViewer->pageCount() - 1);
    prevPageButton->setEnabled(pdf_currentIndex > 0);
    nextPageButton->setEnabled(pdf_currentIndex < m_pdfViewer->pageCount() - 1);
}
void Preview_File_Widget::force_read_file()
{
    if (currentFileInfos.isEmpty())
    {
        return;
    }
    if (currentFileInfos[currentIndex].isDir())
    {
        return;
    }
    QMessageBox::StandardButton _ans = QMessageBox::question(nullptr, tr("是否强制读取?"), tr("是否强制读取?"));
    if (_ans == QMessageBox::Yes)
    {
        m_textModeCombo->setCurrentIndex(6);
        clearCurrentPreview();
        QFileInfo &info = currentFileInfos[currentIndex];
        setupTextPreview(info);
    }
}
QSize Preview_File_Widget::get_Image_Size(QString path)
{
    QImageReader reader(path);
    if (!reader.canRead())
    {
        return QSize(0,0);
    }
    QSize size = reader.size();
    if (!size.isValid())
    {
        QImage image =reader.read();
        if (!image.isNull())
        {
            size = image.size();
        }
    }
    return size;
}
static const QStringList textMimeTypes =
{
    "application/xml", "text/xml", "application/json",
    "application/x-shellscript", "application/x-python", "application/x-perl",
    "application/x-php", "application/javascript", "application/x-javascript",
    "application/x-qmake", "application/x-desktop",
    "application/x-awk", "application/x-csh",
    "text/x-c", "text/x-c++", "text/x-java", "text/x-python",
    "application/x-ms-dos-executable"
};
static const QStringList tarMimeTypes =
{
    "application/x-tar", "application/tar", "application/gzip",
    "application/x-bzip2", "application/x-xz", "application/x-lzip",
    "application/x-lz4-compressed-tar", "application/x-zstd-compressed-tar",
    "application/x-lzma-compressed-tar", "application/x-compress",
    "application/zip", "application/x-zip-compressed",
    "application/x-cpio", "application/x-iso9660-image", "application/x-7z-compressed",
    "application/vnd.rar", "application/x-rar-compressed", "application/x-xar",
    "application/x-lha", "application/x-lzh", "application/x-archive", // for .a
    "application/x-mtree", "application/x-shar", "application/x-warc",
    "application/zstd", "application/x-lz4", "application/x-lzip", "application/x-lzma"
};
Preview_File_Widget::ContentType Preview_File_Widget::getContentType(const QFileInfo &info)
{
    if (info.isDir())
    {
        return ContentType::TypeFolder;
    }
    QMimeDatabase db;
    QMimeType mime = db.mimeTypeForFile(info);
    QString mimeName = mime.name();
    QString suffix = info.suffix().toLower();
    if (suffix == "exe")
    {
        return ContentType::TypeUnKnown;
    }
    if (mimeName.startsWith("text/"))
    {
        return ContentType::TypeText;
    }
    if (mime.inherits("text/plain"))
    {
        return ContentType::TypeText;
    }
    if (textMimeTypes.contains(mimeName))
    {
        return ContentType::TypeText;
    }
    if (mime.inherits("application/xml") || mime.inherits("text/xml"))
    {
        return ContentType::TypeText;
    }
    if (suffix == "qrc" || suffix == "json" || suffix == "pro" || suffix == "sh" ||
        suffix == "xml" || suffix == "cpp" || suffix == "h" || suffix == "txt" ||
        suffix == "md" || suffix == "py" || suffix == "js" || suffix == "html" ||
        suffix == "css" || suffix == "conf" || suffix == "ini")
    {
        return ContentType::TypeText;
    }
    if (mimeName.startsWith("image/"))
    {
        return ContentType::TypeImage;
    }
    if (mimeName.startsWith("video/"))
    {
        return ContentType::TypeVideo;
    }
    if (mimeName.startsWith("audio/"))
    {
        return ContentType::TypeAudio;
    }
    if (mimeName == "application/pdf")
    {
        return ContentType::TypePdf;
    }
    if (mimeName == "font/ttf" || mimeName == "font/otf" ||
        mimeName == "application/x-font-ttf" || mimeName == "application/x-font-otf" ||
        mimeName == "font/collection" || mimeName == "application/font-woff" ||
        mimeName == "application/font-woff2")
    {
        return ContentType::TypeFont;
    }
    if (suffix == "ttf" || suffix == "otf" || suffix == "ttc" ||
        suffix == "woff" || suffix == "woff2")
    {
        return ContentType::TypeFont;
    }
    if (tarMimeTypes.contains(mimeName))
    {
        return ContentType::TypeTar;
    }

    QString fileName = info.fileName().toLower();

    if (suffix == "tar" || suffix == "tgz" || suffix == "tbz" || suffix == "tbz2" || suffix == "txz" || suffix == "zip" || suffix == "cpio" || suffix == "iso" ||
        suffix == "7z" || suffix == "rar" || suffix == "xar" || suffix == "lha" || suffix == "lzh" || suffix == "a" || suffix == "mtree" || suffix == "shar" || suffix == "warc" ||
        fileName.endsWith(".tar.gz") || fileName.endsWith(".tar.bz2") || fileName.endsWith(".tar.xz") || fileName.endsWith(".tar.zst") ||
        fileName.endsWith(".tar.lz") || fileName.endsWith(".tar.lz4") || fileName.endsWith(".tar.lzma") || fileName.endsWith(".tar.Z") ||
        fileName.endsWith(".tar.lzo") || fileName.endsWith(".tar.grz") || fileName.endsWith(".tar.lrz"))
    {
        return ContentType::TypeTar;
    }

    return ContentType::TypeUnKnown;
}
QIcon Preview_File_Widget::get_icon(const QFileInfo &info)
{
    return FileIcon_Provider::instance()->icon(info);
}
void Preview_File_Widget::update_style(QColor  *m_theme_color,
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
                                       QColor  *m_highlight_color)
{
    theme_color                    = m_theme_color                   ;
    theme_background_color         = m_theme_background_color        ;
    theme_text_color               = m_theme_text_color              ;
    select_text_color              = m_select_text_color             ;
    disabled_text_color            = m_disabled_text_color           ;
    checked_icon_path              = m_checked_icon_path             ;
    checked_and_selected_icon_path = m_checked_and_selected_icon_path;
    radius                         = m_radius                        ;
    icon_size                      = m_icon_size                     ;
    separator_color                = m_separator_color               ;
    min_width                      = m_min_width                     ;
    on_blurring_type               = m_on_blurring_type              ;
    text_font                      = m_text_font                     ;
    menu_outline_color             = m_menu_outline_color            ;
    menu_outline_width             = m_menu_outline_width            ;
    blur_radius                    = m_blur_radius                   ;
    highlight_color                = m_highlight_color               ;

    if (theme_color)
    {
        this->media_control_action->set_color(*theme_text_color);
        for (int i = 0; i < preview_file_plugin_list.count(); ++i)
        {
            if (preview_file_plugin_list[i])
            {
                if (preview_file_plugin_list[i]->Plugin_Version >= P_Version{0, 0, 1})
                {
                    if (preview_file_plugin_list[i]->inited && theme_color)
                    {
                        preview_file_plugin_list[i]->update_style(*theme_color,
                                                                  *theme_background_color,
                                                                  *theme_text_color,
                                                                  *select_text_color,
                                                                  *disabled_text_color,
                                                                  *checked_icon_path);
                    }
                }
                if (preview_file_plugin_list[i]->Plugin_Version >= P_Version{0, 0, 4})
                {
                    if (preview_file_plugin_list[i]->inited && theme_color)
                    {
                        preview_file_plugin_list[i]->update_style_V2(  *theme_color
                                                                     , *theme_background_color
                                                                     , *theme_text_color
                                                                     , *select_text_color
                                                                     , *disabled_text_color
                                                                     , *checked_icon_path
                                                                     , *checked_and_selected_icon_path
                                                                     , *radius
                                                                     , *icon_size
                                                                     , *separator_color
                                                                     , *min_width
                                                                     , *on_blurring_type
                                                                     , *text_font
                                                                     , *menu_outline_color
                                                                     , *menu_outline_width
                                                                     , *blur_radius
                                                                     , *highlight_color
                                                                       );
                    }
                }
            }
        }
    }
}
void Preview_File_Widget::setScrollBarStyle()
{
    m_textEdit->verticalScrollBar()->setStyleSheet("QScrollBar:vertical{border:none;background:rgba(0,0,0,0);width:8px;margin:0px0px0px0px;}"
                                                 "QScrollBar::handle:vertical{background:rgba(0,0,0,75);border-radius:4px;min-height:20px;}"
                                                 "QScrollBar::handle:vertical:hover{background:rgba(0,0,0,125);}"
                                                 "QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0px;}"
                                                 "QScrollBar::add-page:vertical,QScrollBar::sub-page:vertical{background:none;}");
    m_textEdit->horizontalScrollBar()->setStyleSheet("QScrollBar:horizontal{border:none;background:rgba(0,0,0,0);height:8px;margin:0px0px0px0px;}"
                                                   "QScrollBar::handle:horizontal{background:rgba(0,0,0,75);border-radius:4px;min-width:20px;}"
                                                   "QScrollBar::handle:horizontal:hover{background:rgba(0,0,0,125);}"
                                                   "QScrollBar::add-line:horizontal,QScrollBar::sub-line:horizontal{width:0px;}"
                                                   "QScrollBar::add-page:horizontal,QScrollBar::sub-page:horizontal{background:none;}");
    m_plaintextEdit->verticalScrollBar()->setStyleSheet("QScrollBar:vertical{border:none;background:rgba(0,0,0,0);width:8px;margin:0px0px0px0px;}"
                                                 "QScrollBar::handle:vertical{background:rgba(0,0,0,75);border-radius:4px;min-height:20px;}"
                                                 "QScrollBar::handle:vertical:hover{background:rgba(0,0,0,125);}"
                                                 "QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0px;}"
                                                 "QScrollBar::add-page:vertical,QScrollBar::sub-page:vertical{background:none;}");
    m_plaintextEdit->horizontalScrollBar()->setStyleSheet("QScrollBar:horizontal{border:none;background:rgba(0,0,0,0);height:8px;margin:0px0px0px0px;}"
                                                   "QScrollBar::handle:horizontal{background:rgba(0,0,0,75);border-radius:4px;min-width:20px;}"
                                                   "QScrollBar::handle:horizontal:hover{background:rgba(0,0,0,125);}"
                                                   "QScrollBar::add-line:horizontal,QScrollBar::sub-line:horizontal{width:0px;}"
                                                   "QScrollBar::add-page:horizontal,QScrollBar::sub-page:horizontal{background:none;}");
    m_imageViewer->verticalScrollBar()->setStyleSheet("QScrollBar:vertical{border:none;background:rgba(0,0,0,0);width:8px;margin:0px0px0px0px;}"
                                                 "QScrollBar::handle:vertical{background:rgba(0,0,0,75);border-radius:4px;min-height:20px;}"
                                                 "QScrollBar::handle:vertical:hover{background:rgba(0,0,0,125);}"
                                                 "QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0px;}"
                                                 "QScrollBar::add-page:vertical,QScrollBar::sub-page:vertical{background:none;}");
    m_imageViewer->horizontalScrollBar()->setStyleSheet("QScrollBar:horizontal{border:none;background:rgba(0,0,0,0);height:8px;margin:0px0px0px0px;}"
                                                   "QScrollBar::handle:horizontal{background:rgba(0,0,0,75);border-radius:4px;min-width:20px;}"
                                                   "QScrollBar::handle:horizontal:hover{background:rgba(0,0,0,125);}"
                                                   "QScrollBar::add-line:horizontal,QScrollBar::sub-line:horizontal{width:0px;}"
                                                   "QScrollBar::add-page:horizontal,QScrollBar::sub-page:horizontal{background:none;}");
    m_videoViewer->verticalScrollBar()->setStyleSheet("QScrollBar:vertical{border:none;background:rgba(0,0,0,0);width:8px;margin:0px0px0px0px;}"
                                                 "QScrollBar::handle:vertical{background:rgba(0,0,0,75);border-radius:4px;min-height:20px;}"
                                                 "QScrollBar::handle:vertical:hover{background:rgba(0,0,0,125);}"
                                                 "QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0px;}"
                                                 "QScrollBar::add-page:vertical,QScrollBar::sub-page:vertical{background:none;}");
    m_videoViewer->horizontalScrollBar()->setStyleSheet("QScrollBar:horizontal{border:none;background:rgba(0,0,0,0);height:8px;margin:0px0px0px0px;}"
                                                   "QScrollBar::handle:horizontal{background:rgba(0,0,0,75);border-radius:4px;min-width:20px;}"
                                                   "QScrollBar::handle:horizontal:hover{background:rgba(0,0,0,125);}"
                                                   "QScrollBar::add-line:horizontal,QScrollBar::sub-line:horizontal{width:0px;}"
                                                        "QScrollBar::add-page:horizontal,QScrollBar::sub-page:horizontal{background:none;}");
}
Info_Widget::Info_Widget(QWidget *parent)
    :QWidget(parent)
{
    this->setFont(QFontDatabase::systemFont(QFontDatabase::SystemFont::GeneralFont));
    icon_showing->move(5, 5);
    icon_showing->setAlignment(Qt::AlignCenter);
    m_sizeUpdateTimer->setInterval(1000);
    connect(m_sizeUpdateTimer, &QTimer::timeout, this, [=]()
    {
        Info_Widget::onSizeCalculated();
    });
    connect(m_futureWatcher, &QFutureWatcher<qint64>::finished, this, &Info_Widget::onSizeCalculated);
}
void Info_Widget::update_stylesheet()
{
    setStyleSheet(QString("border-radius: %1px; background:rgba(%2,%3,%4,%5)")
                  .arg(info_radius)
                  .arg(info_bg_color.red()).arg(info_bg_color.green()).arg(info_bg_color.blue()).arg(info_bg_color.alpha())
                  );

    icon_showing->setStyleSheet(QString("background:rgba(%2,%3,%4,%5);border-radius: %1px;")
                                .arg(icon_radius)
                                .arg(icon_bg_color.red()).arg(icon_bg_color.green()).arg(icon_bg_color.blue()).arg(icon_bg_color.alpha())
                                );

    icon_showing       ->setFont(this->font());
    file_name_label    ->setFont(this->font());
    size_label         ->setFont(this->font());
    change_time_label  ->setFont(this->font());
    type_name_label    ->setFont(this->font());

    QFont font = file_name_label->font();
    font.setBold(true);
    file_name_label->setFont(font);
}
Info_Widget::~Info_Widget()
{
    if (m_sizeUpdateTimer)
    {
        disconnect(m_sizeUpdateTimer, &QTimer::timeout, this, nullptr);
        m_sizeUpdateTimer->stop();
    }
    if (m_futureWatcher->isRunning())
    {
        m_cancelCalculation = true;
        m_futureWatcher->cancel();
    }
}
void Info_Widget::Set_Data(QFileInfo &info)
{
    if (!this->isVisible())
    {
        return;
    }
    QIcon icon = Preview_File_Widget::get_icon(info);//icon不可能为空
    QPixmap pixmap = icon.pixmap(icon_showing->size());
    QSize pic_size = Preview_File_Widget::get_Image_Size(info.filePath());
    if (Preview_File_Widget::get_Image_Size(info.filePath()) != QSize(0, 0) && pic_size.width() != pic_size.height())
    {
        icon_showing->setScaledContents(false);
        if (pic_size.width() < pic_size.height())
        {
            pixmap.scaled(QSize(static_cast<int>(pic_size.width() * (90.0 / pic_size.height())), 90));
        }
        else
        {
            pixmap.scaled(QSize(90, static_cast<int>(pic_size.height() * (90.0 / pic_size.width()))));
        }
    }
    else
    {
        icon_showing->setScaledContents(true);
    }
    icon_showing->setPixmap(pixmap);
    file_name_label->setText(tr("名称:%1").arg(info.fileName()));
    QFont font = file_name_label->font();
    font.setBold(true);
    file_name_label->setFont(font);

    qint64 size = info.size();
    QString sizeStr;
    if (info.isDir())
    {
        if (m_currentDirPath != info.filePath())
        {
            m_cancelCalculation = false;
            temp_folder_total_size = 0;
            m_currentDirPath = info.filePath();
            if (m_futureWatcher->isRunning())
            {
                m_cancelCalculation = true;
                m_futureWatcher->setPaused(true);
                m_futureWatcher->cancel();
                m_futureWatcher->future().cancel();
                //m_futureWatcher->waitForFinished(); //delay no more [doge]
            }
            size_label->setText(tr("大小:文件夹"));
            updateFolderSize();
            m_sizeUpdateTimer->start();
        }
    }
    else
    {
        m_sizeUpdateTimer->stop();
        if (m_futureWatcher->isRunning())
        {
            m_cancelCalculation = true;
            m_futureWatcher->setPaused(true);
            m_futureWatcher->cancel();
            m_futureWatcher->future().cancel();
        }
        m_currentDirPath.clear();
        sizeStr = Info_Widget::formatSize(size);
        size_label->setText(tr("大小:%1").arg(sizeStr));
    }
    QString timeStr = info.lastModified().toString(Qt::SystemLocaleShortDate);
    change_time_label->setText(tr("修改时间:%1").arg(timeStr));

    QString typeStr;
    if (info.isDir())
    {
        typeStr = tr("文件夹");
    }
    else if (info.isSymLink())
    {
        typeStr = tr("符号链接");
    }
    else if (info.isFile())
    {
        QString suffix = info.suffix().toUpper();
        if (suffix.isEmpty())
        {
            typeStr = tr("文件");
        }
        else
        {
            typeStr = tr("%1 文件").arg(suffix);
        }
    }
    else
    {
        typeStr = tr("未知");
    }
    type_name_label->setText(tr("类型:%1").arg(typeStr));
}
void Info_Widget::updateFolderSize()
{
    if (!this->isVisible())
    {
        if (m_futureWatcher->isRunning())
        {
            m_cancelCalculation = true;
            m_futureWatcher->setPaused(true);
            m_futureWatcher->cancel();
            m_futureWatcher->future().cancel();
        }
        return;
    }
    if (m_currentDirPath.isEmpty())
    {
        return;
    }
    m_cancelCalculation = false;
    // 异步计算
    QFuture<qint64> future = QtConcurrent::run([this]() -> qint64
    {
        temp_folder_total_size = 0;
        QDirIterator it(m_currentDirPath, QDir::Files | QDir::Hidden | QDir::NoSymLinks, QDirIterator::Subdirectories);
        while (it.hasNext())
        {
            if (m_cancelCalculation.load())
            {
                return temp_folder_total_size;
            }
            it.next();//QDirIterator特性
            temp_folder_total_size += it.fileInfo().size();
        }
        return temp_folder_total_size;
    });
    m_futureWatcher->setFuture(future);
}
void Info_Widget::onSizeCalculated()
{
    if (!this->isVisible())
    {
        return;
    }
    if (!m_futureWatcher)
    {
        return;
    }
    if (m_currentDirPath.isEmpty() || !QDir(m_currentDirPath).exists())
    {
        return;
    }
    if (!m_futureWatcher->isFinished())
    {
        QString sizeStr = formatSize(temp_folder_total_size.loadRelaxed());
        size_label->setText(tr("大小:%1(计算中)").arg(sizeStr));
        return;
    }
    QFuture<long long> future = m_futureWatcher->future();
    if (!future.isResultReadyAt(0))
    {
        return;
    }
    m_sizeUpdateTimer->stop();
    QString sizeStr = formatSize(future.result());
    size_label->setText(tr("大小:%1").arg(sizeStr));
}
QString Info_Widget::formatSize(qint64 bytes)
{
    const char* units[] = {"B", "KiB", "MiB", "GiB"};
    double value = bytes;
    int unitIdx = 0;
    while (unitIdx < 3 && value > 2048.0)
    {
        value /= 1024.0;
        ++unitIdx;
    }
    return QString("%1 %2").arg(::round(value * 100) / 100).arg(units[unitIdx]);
}
void Info_Widget::resizeEvent(QResizeEvent *event)
{
    icon_showing->resize(event->size().height() - 10, event->size().height() - 10);
    file_name_label->move(icon_showing->geometry().topRight() + QPoint(5, 0));
    file_name_label->resize(event->size().width() - file_name_label->x() - 5, (event->size().height() - 25) / 4);
    size_label->move(icon_showing->geometry().topRight() + QPoint(5, ((event->size().height() - 25) / 4 + 5)));
    size_label->resize(event->size().width() - size_label->x() - 5, (event->size().height() - 25) / 4);
    change_time_label->move(icon_showing->geometry().topRight() + QPoint(5, 2 * ((event->size().height() - 25) / 4 + 5)));
    change_time_label->resize(event->size().width() - change_time_label->x() - 5, (event->size().height() - 25) / 4);
    type_name_label->move(icon_showing->geometry().topRight() + QPoint(5, 3 * ((event->size().height() - 25) / 4 + 5)));
    type_name_label->resize(event->size().width() - type_name_label->x() - 5, (event->size().height() - 25) / 4);
}
void Preview_File_Widget::load_plugin(QString filepath)
{
    if (filepath.isEmpty()) return;
    QPluginLoader *plugin_loader = new QPluginLoader(this);
    plugin_loader->setFileName(filepath);
    if (!plugin_loader->load())
    {
        QMessageBox::critical(nullptr, tr("错误"), tr("插件导入失败:") + " " + plugin_loader->errorString());
        return;
    }
    if (!is_Ext_plugin(plugin_loader))
    {
        QMessageBox::StandardButton name_ans = QMessageBox::question(nullptr, tr("是否加载"), filepath + "\n" + tr("该插件元数据不匹配,是否继续加载?"));
        if (name_ans != QMessageBox::Yes)
        {
            plugin_loader->unload();
            return;
        }
    }
    QObject *pluginInstance = plugin_loader->instance();
    if (!pluginInstance)
    {
        plugin_loader->unload();
        return;
    }
    Ext_Preview_PluginInterface *plugin_interface = qobject_cast<Ext_Preview_PluginInterface *>(pluginInstance);
    if (plugin_interface)
    {
        if (is_Ext_plugin(plugin_loader))
        {
            if (Preview_File_Widget::Contains_Ext_Plugin(plugin_interface->Ext_Name, "Easy_Desktop_Preview"))
            {
                if (plugin_interface->Plugin_Version >= P_Version{0, 0, 1})
                {
                    plugin_interface->init(this, this->get_self());
                    if (plugin_interface->Plugin_Version >= P_Version{0, 0, 2})
                    {
                        plugin_interface->init_V_0_0_2(this);
                    }
                    if (plugin_interface->Plugin_Version >= P_Version{0, 0, 3})
                    {
                        plugin_interface->init_V_0_0_3(this);
                    }
                    if (plugin_interface->Plugin_Version >= P_Version{0, 0, 4})
                    {
                        plugin_interface->init_V_0_0_4(this, {"Alsa_Loader",
                                                              "Archive_Loader",
                                                              "Cairo_Loader",
                                                              "Ffmpeg_Loader",
                                                              "Glib_Loader",
                                                              "KF5_Loader",
                                                              "Multimedia_Loader",
                                                              "Poppler_Loader",
                                                              "Pulse_Loader",
                                                              "Dbus_Loader",
                                                              "QNetwork_Loader",
                                                              "QPdf_Loader",
                                                              "QSvg_Loader",
                                                              "Rsvg_Loader",
                                                              "X11_Loader",
                                                              "Wayland_Loader"}, loader_seek_sender, loader_recive_sender);
                        plugin_interface->easy_desktop_version(Easy_Desktop_Version::easy_desktop_version(), Easy_Desktop_Version::AKA_name());
                    }
                    plugin_interface->your_plugin_loader = plugin_loader;
                    plugin_interface->plugin_path = filepath;
                    plugin_interface->inited = true;
                    if (theme_color)
                    {
                        plugin_interface->update_style(*theme_color,
                                                       *theme_background_color,
                                                       *theme_text_color,
                                                       *select_text_color,
                                                       *disabled_text_color,
                                                       *checked_icon_path);
                    }
                    if (plugin_interface->Plugin_Version >= P_Version{0, 0, 4})
                    {
                        if (theme_color)
                        {
                            plugin_interface->update_style_V2(  *theme_color
                                                              , *theme_background_color
                                                              , *theme_text_color
                                                              , *select_text_color
                                                              , *disabled_text_color
                                                              , *checked_icon_path
                                                              , *checked_and_selected_icon_path
                                                              , *radius
                                                              , *icon_size
                                                              , *separator_color
                                                              , *min_width
                                                              , *on_blurring_type
                                                              , *text_font
                                                              , *menu_outline_color
                                                              , *menu_outline_width
                                                              , *blur_radius
                                                              , *highlight_color
                                                                );
                        }
                    }
                }
                preview_file_plugin_list << plugin_interface;
                return;
            }
        }
    }
    plugin_loader->unload();
    return;
}
bool Preview_File_Widget::is_Ext_plugin(QPluginLoader *plugin_loader)
{
    QJsonObject root_obj = plugin_loader->metaData();
    if (!root_obj.contains("MetaData")) return false;
    QJsonValue meta_value = root_obj.value("MetaData");
    if (!meta_value.isObject()) return false;
    QJsonObject meta_obj = meta_value.toObject();
    return meta_obj.contains("Ext_Preview_Plugin");
}
bool Preview_File_Widget::Contains_Ext_Plugin(QString Ext_name, QString plugin_controller_name)
{
    QStringList ext_list = Ext_name.split("|");
    return ext_list.contains(plugin_controller_name);
}

int Preview_File_Widget::get_m_RenderingModeCombo_currentIndex()
{
    return m_RenderingModeCombo->currentIndex();
}

QAction *Preview_File_Widget::get_prevAction()
{
    return prevAction;
}
QAction *Preview_File_Widget::get_nextAction()
{
    return nextAction;
}
QMenu *Preview_File_Widget::get_textEdit_View_Mode_Menu()
{
    return textEdit_View_Mode_Menu;
}
QAction *Preview_File_Widget::get_textEdit_Mode_TEXT()
{
    return textEdit_Mode_TEXT;
}
QAction *Preview_File_Widget::get_textEdit_Mode_HTML()
{
    return textEdit_Mode_HTML;
}
QAction *Preview_File_Widget::get_textEdit_Mode_MARKDOWN()
{
    return textEdit_Mode_MARKDOWN;
}
QAction *Preview_File_Widget::get_textEdit_Mode_SVG()
{
    return textEdit_Mode_SVG;
}
QAction *Preview_File_Widget::get_textEdit_Mode_HEX()
{
    return textEdit_Mode_HEX;
}
QAction *Preview_File_Widget::get_prevPage()
{
    return prevPage;
}
QAction *Preview_File_Widget::get_nextPage()
{
    return nextPage;
}
QAction *Preview_File_Widget::get_reset_size_action()
{
    return reset_size_action;
}
QAction *Preview_File_Widget::get_auto_play_action()
{
    return auto_play_action;
}
QAction *Preview_File_Widget::get_force_read_action()
{
    return force_read_action;
}
QAction *Preview_File_Widget::get_play_action()
{
    return play_action;
}
QAction *Preview_File_Widget::get_stop_action()
{
    return stop_action;
}
QPushButton *Preview_File_Widget::get_prevButton()
{
    return prevButton;
}
QPushButton *Preview_File_Widget::get_nextButton()
{
    return nextButton;
}
QPushButton *Preview_File_Widget::get_prevPageButton()
{
    return prevPageButton;
}
QPushButton *Preview_File_Widget::get_nextPageButton()
{
    return nextPageButton;
}
QPushButton *Preview_File_Widget::get_playButton()
{
    return playButton;
}
QPushButton *Preview_File_Widget::get_stopButton()
{
    return stopButton;
}
QPushButton *Preview_File_Widget::get_force_read_Button()
{
    return force_read_Button;
}
QTextEdit *Preview_File_Widget::get_m_textEdit()
{
    return m_textEdit;
}
QComboBox *Preview_File_Widget::get_m_textModeCombo()
{
    return m_textModeCombo;
}
QPdfDocument *Preview_File_Widget::get_m_pdfDocument()
{
    return reinterpret_cast<QPdfDocument *>(m_pdfViewer->get_QPdfDocument());
}
PdfViewer_Interface *Preview_File_Widget::get_m_pdfViewer()
{
    return m_pdfViewer;
}
GraphicsViewer_Interface *Preview_File_Widget::get_m_imageViewer()
{
    return m_imageViewer;
}
QMediaPlayer *Preview_File_Widget::get_m_mediaPlayer()
{
    return nullptr;
}
GraphicsViewer_Interface *Preview_File_Widget::get_m_videoViewer()
{
    return m_videoViewer;
}
QPdfView *Preview_File_Widget::get_m_pdfViewer_as_QPdfView()
{
    return nullptr;
}
QGraphicsView *Preview_File_Widget::get_m_imageViewer_as_QGraphicsView()
{
    return m_imageViewer;
}
QGraphicsView *Preview_File_Widget::get_m_videoViewer_as_QGraphicsView()
{
    return m_videoViewer;
}
QWidget *Preview_File_Widget::get_m_infoWidget()
{
    return m_infoWidget;
}
Media_WidgetAction_Interface *Preview_File_Widget::get_media_control_action()
{
    return media_control_action;
}
Zip_TreeView_Carrier_Interface *Preview_File_Widget::get_m_zip_treeview()
{
    return m_zip_treeview;
}
QWidget *Preview_File_Widget::get_m_zip_treeview_as_QWidget()
{
    return m_zip_treeview;
}
QMenu *Preview_File_Widget::get_audio_wave_View_Mode_Menu()
{
    return audio_wave_View_Mode_Menu;
}
QAction *Preview_File_Widget::get_audio_wave_Mode_Unknown()
{
    return audio_wave_Mode_Unknown;
}
QAction *Preview_File_Widget::get_audio_wave_Mode_RMS()
{
    return audio_wave_Mode_RMS;
}
QAction *Preview_File_Widget::get_audio_wave_Mode_dB()
{
    return audio_wave_Mode_dB;
}
QAction *Preview_File_Widget::get_audio_wave_Mode_peaks()
{
    return audio_wave_Mode_peaks;
}
QAction *Preview_File_Widget::get_set_audio_wave_left_color()
{
    return nullptr;
}
QAction *Preview_File_Widget::get_set_audio_wave_right_color()
{
    return nullptr;
}
QComboBox *Preview_File_Widget::get_m_audio_wave_ModeCombo()
{
    return m_audio_wave_ModeCombo;
}
Audio_Wave_Widget_Interface *Preview_File_Widget::get_m_audio_wave_widget()
{
    return m_audio_wave_widget;
}
QWidget *Preview_File_Widget::get_m_audio_wave_widget_as_QWidget()
{
    return m_audio_wave_widget;
}
QAction *Preview_File_Widget::get_set_audio_wave_size_factor()
{
    return set_audio_wave_size_factor;
}
QAction *Preview_File_Widget::get_set_audio_wave_currentPos_color()
{
    return nullptr;
}
QAction *Preview_File_Widget::get_set_audio_wave_View_style_action()
{
    return set_audio_wave_View_style_action;
}
QAction *Preview_File_Widget::get_set_style_action()
{
    return set_style_action;
}
QMenu *Preview_File_Widget::get_image_rendering_Mode_Menu()
{
    return image_rendering_Mode_Menu;
}
QAction *Preview_File_Widget::get_image_rendering_Mode_DYNAMIC()
{
    return image_rendering_Mode_DYNAMIC;
}
QAction *Preview_File_Widget::get_image_rendering_Mode_STATIC()
{
    return image_rendering_Mode_STATIC;
}
QComboBox *Preview_File_Widget::get_m_RenderingModeCombo()
{
    return m_RenderingModeCombo;
}
QMenu *Preview_File_Widget::get_svg_rendering_Mode_Menu()
{
    return svg_rendering_Mode_Menu;
}
QAction *Preview_File_Widget::get_svg_rendering_Mode_RSVG()
{
    return svg_rendering_Mode_RSVG;
}
QAction *Preview_File_Widget::get_svg_rendering_Mode_QTSVG()
{
    return svg_rendering_Mode_QTSVG;
}
QComboBox *Preview_File_Widget::get_m_Rsvg_or_Qt_RenderingCombo()
{
    return m_Rsvg_or_Qt_RenderingCombo;
}
QPlainTextEdit *Preview_File_Widget::get_m_plaintextEdit()
{
    return m_plaintextEdit;
}
QMenu *Preview_File_Widget::get_rendering_backend_Menu()
{
    return rendering_backend_Menu;
}
QMenu *Preview_File_Widget::get_pdf_rendering_Mode_Menu()
{
    return pdf_rendering_Mode_Menu;
}
QAction *Preview_File_Widget::get_pdf_rendering_Mode_QPDF()
{
    return pdf_rendering_Mode_QPDF;
}
QAction *Preview_File_Widget::get_pdf_rendering_Mode_POPPLER()
{
    return pdf_rendering_Mode_POPPLER;
}
QComboBox *Preview_File_Widget::get_m_pdf_RenderingModeCombo()
{
    return m_pdf_RenderingModeCombo;
}
PdfViewer_Interface_V_0_0_2 *Preview_File_Widget::get_m_pdfViewer_V_0_0_2()
{
    return m_pdfViewer;
}
void *Preview_File_Widget::get_PopplerDocument()
{
    return m_pdfViewer->get_PopplerDocument();
}
QAbstractScrollArea *Preview_File_Widget::get_PopplerView()
{
    return m_pdfViewer->get_PopplerView();
}
QAction *Preview_File_Widget::get_textEdit_Mode_TEXT_NO_MARK()
{
    return textEdit_Mode_TEXT_NO_MARK;
}
QAction *Preview_File_Widget::get_textEdit_Mode_HEX_NO_MARK()
{
    return textEdit_Mode_HEX_NO_MARK;
}
QMenu *Preview_File_Widget::get_media_control_Menu()
{
    return media_control_Menu;
}
void *Preview_File_Widget::get_m_mediaPlayer_as_FFmpeg_Player()
{
    return m_mediaPlayer;
}
QAbstractScrollArea *Preview_File_Widget::get_m_pdfViewer_as_QAbstractScrollArea()
{
    return m_pdfViewer->get_QPdfView();
}
