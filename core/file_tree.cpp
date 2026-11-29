#include "file_tree.h"

#include <QtConcurrent/QtConcurrent>
#include <QHeaderView>
#include <QApplication>
#include <QContextMenuEvent>
#include <QFileDialog>

#include "core/tools/trans/trans_sender.h"
#include "dialog/single_int_dialog.h"
#include "dialog/two_int_dialog.h"
#include "core/dialog/file_tree_style_dialog.h"
#include "core/dialog/double_font_dialog.h"
#include "core/tools/file/file_control.h"
#include "core/tools/my_x11_libs.h"
#include "core/tools/my_linux_libs.h"

#include <QMessageBox>
#include <QClipboard>
#include <QHeaderView>

#include "core/carrier_geometry/carrier_geometry_host.h"

namespace
{
Qt::DropAction file_tree_wanted_action(QDropEvent *event, bool from_self)
{
    Qt::KeyboardModifiers modifiers = event->keyboardModifiers();
    if (modifiers & Qt::AltModifier)
    {
        return Qt::LinkAction;
    }
    if (modifiers & Qt::ShiftModifier)
    {
        return Qt::MoveAction;
    }
    if (modifiers & Qt::ControlModifier)
    {
        return Qt::CopyAction;
    }
    return from_self ? Qt::MoveAction : Qt::CopyAction;
}
Qt::DropAction file_tree_possible_action(QDropEvent *event, Qt::DropAction wanted)
{
    Qt::DropActions possible = event->possibleActions();
    if (possible & wanted)
    {
        return wanted;
    }
    if (possible & Qt::CopyAction)
    {
        return Qt::CopyAction;
    }
    if (possible & Qt::MoveAction)
    {
        return Qt::MoveAction;
    }
    if (possible & Qt::LinkAction)
    {
        return Qt::LinkAction;
    }
    return Qt::IgnoreAction;
}
}

File_Tree::File_Tree(QWidget *parent, bool m_use_TreeView)
    :Basic_Widget(parent)
    ,use_treeView(m_use_TreeView)
{
    preview_file_widget = new Preview_File_Widget(parent, preview_file_action);
    // 生命周期绑定: File_Tree 死, Preview_File_Widget 必须死.
    // 同时告知容器: detach_attachments 时若 File_Tree 仍与 pfw 同页
    // 则跳过 pfw(拥有者会跟着页一起销毁, pfw 随之).
    preview_file_widget->set_attachment_owner(this);

    setAcceptDrops(true);
    treeView->setFileSystemModel(model);
    treeView->setProxyModel(proxyModel);
    show();
    this->background_color = QColor(255,255,255,50);
    Update_Background();

    // 自绘 QHeaderView: 用 My_Header_View 替换默认 header
    {
        My_Header_View *customHeader = new My_Header_View(
            Qt::Horizontal,
            treeView->treeView(),
            &header_color,
            &header_bg_color,
            &first_color,
            &second_color,
            &select_color,
            &hover_color,
            &alternate_background_color,
            &radius);
        treeView->treeView()->setHeader(customHeader);
    }

    setMenu();

    setShortcut();

    carrier_widget->move(10, 10);
    search_edit->move(0, 5);
    treeView->move(0, 50);

    deeply_search_button->resize(70, 40);

    flat_search_button->resize(70, 40);

    btnUp->setFixedSize(40, 40);
    btnBack->setFixedSize(40, 40);
    btnForward->setFixedSize(40, 40);

    btnTreeView->setFixedSize(40, 40);
    btnTableView->setFixedSize(40, 40);
    btnTreeView->setIcon(QIcon(":/base/tree.svg"));
    btnTableView->setIcon(QIcon(":/base/table.svg"));

    QFont default_ctrl_font = this->treeView->treeView()->font();
    default_ctrl_font.setPixelSize(15);
    m_lineEdit_font = default_ctrl_font;
    m_btn_font = default_ctrl_font;
    m_header_font = default_ctrl_font;
    m_statusBar_font = default_ctrl_font;

    apply_fonts();

    update_stylesheet();

    search_edit->setPlaceholderText(tr("搜索"));
    search_img_action->setIcon(QIcon(":/base/search.svg"));
    search_edit->addAction(search_img_action, QLineEdit::LeadingPosition);
    search_del_action->setIcon(QIcon(":/base/del.svg"));
    model->setFilter(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot | QDir::Hidden);
    model->setRootPath(QDir::rootPath());
    proxyModel->setSourceModel(model);
    proxyModel->setShowHidden(false);
    treeView->setModel(proxyModel);
    treeView->setRootIndex(proxyModel->mapFromSource(model->index(QDir::rootPath())));

    carrier_widget->setMouseTracking(true);
    search_edit->setMouseTracking(true);

    installEventFilter(treeView);
    connect(search_del_action, &QAction::triggered, this, [=]
    {
        search_edit->removeAction(search_del_action);
        search_edit->clear();
    });
    connect(search_edit, &QLineEdit::textChanged, this, [=]
    {
        if (treeView->selectionModel())
        {
            treeView->selectionModel()->clear();
        }
        if (search_edit->text().isEmpty())
        {
            proxyModel->setSearchPattern("", 0);
            if (treeView->model() != proxyModel)
            {
                goToPath(root_path, false, QString());
            }
            search_edit->removeAction(search_del_action);
        }
        else
        {
            search_edit->addAction(search_del_action, QLineEdit::TrailingPosition);
            if (treeView->model() == proxyModel)
            {
                proxyModel->setSearchPattern(search_edit->text());
            }
        }
    });
    connect(deeply_search_button, &QPushButton::pressed, this, [=]
    {
        if (treeView->model() != proxyModel)
        {
            treeView->setModel(proxyModel);
            treeView->setRootIndex(proxyModel->mapFromSource(model->index(root_path)));
            setupSelectionConnections();
            model->refreshAll();
            proxyModel->refreshAll();
        }
        if (treeView->selectionModel())
        {
            treeView->selectionModel()->clear();
        }
        if (search_edit->text().isEmpty())
        {
            return;
        }
        proxyModel->setSearchPattern(search_edit->text(), true);
    });
    connect(flat_search_button, &QPushButton::pressed, this, [=]
    {
        if (search_edit->text().isEmpty())
        {
            return;
        }
        goToPath(root_path, true, search_edit->text());
    });

    connect(btnUp, &QPushButton::clicked, this, [=]
    {
        QDir dir(root_path);
        if (dir.cdUp())
        {
            goToPath(dir.absolutePath(), false, QString());
        }
    });
    connect(btnBack, &QPushButton::clicked, this, &File_Tree::goBack);
    connect(btnForward, &QPushButton::clicked, this, &File_Tree::goForward);
    connect(btnTreeView, &QPushButton::clicked, treeView, &View_Wrapper::switchToTree);
    connect(btnTableView, &QPushButton::clicked, treeView, &View_Wrapper::switchToTable);

    connect(this, &Basic_Widget::size_changed, this, [=](QSize size)
    {
        carrier_widget->resize(size - QSize(20, 20));
        const int top = 5;
        const int height = 40;
        const int spacing = 5;
        int x = 0;

        btnUp->setGeometry(x, top, 40, height);
        x += 40 + spacing;
        btnBack->setGeometry(x, top, 40, height);
        x += 40 + spacing;
        btnForward->setGeometry(x, top, 40, height);
        x += 40 + spacing;

        int rightWidth = 70 + spacing + 70 + spacing + 40 + spacing + 40;
        int rightX = carrier_widget->width() - rightWidth;

        flat_search_button->setGeometry(rightX, top, 70, height);
        rightX += 70 + spacing;
        deeply_search_button->setGeometry(rightX, top, 70, height);
        rightX += 70 + spacing;
        btnTreeView->setGeometry(rightX, top, 40, height);
        rightX += 40 + spacing;
        btnTableView->setGeometry(rightX, top, 40, height);

        int searchLeft = x;
        int searchRight = flat_search_button->x() - spacing;
        search_edit->setGeometry(searchLeft, top, searchRight - searchLeft, height);

        treeView->resize(size - QSize(20, 70));
    });

    connect(this->treeView, &View_Wrapper::clicked, this, [=]
    {
        if (single_press_mode_action->isChecked())
        {
            Pressed();
        }
    });
    connect(this->treeView, &View_Wrapper::doubleClicked, this, [=]
    {
        if (!single_press_mode_action->isChecked())
        {
            Pressed(!treeView->isTreeView());
        }
    });
    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, [=]
    {
        search_edit->setPlaceholderText(tr("搜索"));
        model->refreshAll();
        proxyModel->refreshAll();
    });

    connect(treeView, &View_Wrapper::reConnect, this, [=]
    {
        setupSelectionConnections(false);

        if (treeView->isTreeView())
        {
            treeView->treeView()->header()->setSortIndicator(proxyModel->m_sortColumn, proxyModel->m_sortOrder);
        }
        else
        {
            proxyModel->sort(proxyModel->m_sortColumn, proxyModel->m_sortOrder);
        }
    });

    connect(treeView->treeView()->header(), &QHeaderView::sortIndicatorChanged, this, [this](int column, Qt::SortOrder order)
    {
        this->setSort(column, order);
    });

    if (m_use_TreeView)
    {
        treeView->switchToTree();
    }
    else
    {
        treeView->switchToTable();
    }

    setupSelectionConnections(true);

    treeView->treeView()->setColumnWidth(0, 230);

    HistoryItem current;
    current.path = root_path;
    current.searchPattern = QString();
    m_history << current;
    m_historyIndex = 0;
    updateNavButtons();

    resize(600, 300);
    show();
}
void File_Tree::setupSelectionConnections(bool update_preview)
{
    if (m_selectionChangedConn)
    {
        disconnect(m_selectionChangedConn);
        m_selectionChangedConn = QMetaObject::Connection();
    }
    if (m_currentChangedConn)
    {
        disconnect(m_currentChangedConn);
        m_currentChangedConn = QMetaObject::Connection();
    }

    if (!treeView->selectionModel())
    {
        return;
    }

    if (update_preview)
    {
        this->treeView->updateStatusBar();
        preview_file_widget->updatePreview({}, root_path);
    }

    auto updateFunc = [this]()
    {
        this->treeView->updateStatusBar();
        if (treeView->selectionModel())
        {
            QModelIndexList selectedList = treeView->getSelections();
            QStringList filelist = {};
            for (int i = 0; i < selectedList.count(); ++i)
            {
                QString filePath = model->filePath(proxyModel->mapToSource(selectedList[i]));
                filelist << filePath;
                model->refreshFile(filePath);
                proxyModel->refreshFile(filePath);
            }
            if (filelist != last_file_tree)
            {
                last_file_tree = filelist;
                preview_file_widget->updatePreview(filelist, root_path);
            }
        }
    };

    m_selectionChangedConn = connect(treeView->selectionModel(), &QItemSelectionModel::selectionChanged, this, updateFunc);
    m_currentChangedConn = connect(treeView->selectionModel(), &QItemSelectionModel::currentChanged, this, updateFunc);
}
void File_Tree::Pressed(bool from_key)
{
    if (treeView->selectionModel() && !(QApplication::keyboardModifiers() & Qt::ControlModifier || QApplication::keyboardModifiers() & Qt::ShiftModifier))
    {
        QModelIndexList selectedList = treeView->getSelections();
        if (!selectedList.isEmpty())
        {
            for (int i = 0; i < selectedList.count(); ++i)
            {
                if (model->hasChildren(proxyModel->mapToSource(selectedList[i])))
                {
                    if (single_press_mode_action->isChecked() || from_key)
                    {
                        if (treeView->isTreeView())
                        {
                            if (treeView->treeView()->isExpanded(selectedList[i]))
                            {
                                treeView->treeView()->setExpanded(selectedList[i], false);
                            }
                            else
                            {
                                treeView->treeView()->expand(selectedList[i]);
                            }
                        }
                        else
                        {
                            goToPath(model->filePath(proxyModel->mapToSource(selectedList[i])), false, QString());
                        }
                    }
                    return;
                }

                QString this_file_path = model->filePath(proxyModel->mapToSource(selectedList[i]));

                My_Linux_Libs::make_command(QFileInfo(this_file_path).dir().path(), My_Linux_Libs::get_command_by_file(this_file_path));
            }
        }
    }
}
void File_Tree::setSort(int column, Qt::SortOrder order)
{
    sort_type_name        ->setChecked(column == 0 && order == Qt::SortOrder::AscendingOrder );
    sort_type_size        ->setChecked(column == 1 && order == Qt::SortOrder::AscendingOrder );
    sort_type_file_type   ->setChecked(column == 2 && order == Qt::SortOrder::AscendingOrder );
    sort_type_date        ->setChecked(column == 3 && order == Qt::SortOrder::AscendingOrder );
    sort_type_name_Z      ->setChecked(column == 0 && order == Qt::SortOrder::DescendingOrder);
    sort_type_size_Z      ->setChecked(column == 1 && order == Qt::SortOrder::DescendingOrder);
    sort_type_file_type_Z ->setChecked(column == 2 && order == Qt::SortOrder::DescendingOrder);
    sort_type_date_Z      ->setChecked(column == 3 && order == Qt::SortOrder::DescendingOrder);
    if (treeView->isTreeView())
    {
        if (treeView->treeView()->header()->sortIndicatorSection() != column || treeView->treeView()->header()->sortIndicatorOrder() != order)
        {
            treeView->treeView()->header()->setSortIndicator(column, order);
        }
    }
    proxyModel->sort(column, order);
}
void File_Tree::setMenu()
{
    menu->addAction(open_it);
    menu->addSeparator();
    menu->addAction(open_way);
    menu->addAction(open_path_way);
    menu->addSeparator();
    menu->addAction(open_in_Terminal_action);
    compress_menu->addAction(compressor_action);
    compress_menu->addAction(save_as_zip_action);
    compress_menu->addAction(save_as_7z_action);
    compress_menu->addSeparator();
    compress_menu->addAction(compressor_extract_action);
    compress_menu->addAction(extract_here_action);
    compress_menu->addAction(extract_to_specifypath_action);
    menu->addMenu(compress_menu);
    menu->addSeparator();
    create_menu->addAction(create_new_file);
    create_menu->addAction(create_new_folder);
    menu->addMenu(create_menu);
    control_menu->addAction(set_as_path_way);
    control_menu->addAction(set_parent_as_path_way);
    control_menu->addSeparator();
    control_menu->addAction(go_forward_action);
    control_menu->addAction(go_back_action);
    control_menu->addSeparator();
    show_hidden_action->setCheckable(true);
    show_hidden_action->setChecked(false);
    control_menu->addAction(show_hidden_action);
    preview_file_action->setCheckable(true);
    preview_file_action->setChecked(false);
    control_menu->addAction(preview_file_action);
    control_menu->addSeparator();
    control_menu->addAction(select_all_action);
    control_menu->addAction(clean_selection_action);
    control_menu->addAction(clean_history_action);
    control_menu->addAction(refresh_action);
    menu->addMenu(control_menu);

    single_press_mode_action->setCheckable(true);
    single_press_mode_action->setChecked(false);
    tree_setting->addAction(single_press_mode_action);
    tree_setting->addAction(set_dir_path);
    tree_setting->addSeparator();
    set_show_status_bar->setCheckable(true);
    set_show_status_bar->setChecked(false);
    tree_setting->addAction(set_show_status_bar);

    sort_type_name->setCheckable(true);
    sort_type_size->setCheckable(true);
    sort_type_file_type->setCheckable(true);
    sort_type_date->setCheckable(true);
    sort_type_name->setChecked(true);
    sort_type_size->setChecked(false);
    sort_type_file_type->setChecked(false);
    sort_type_date->setChecked(false);
    sort_type_menu->addAction(sort_type_name);
    sort_type_menu->addAction(sort_type_size);
    sort_type_menu->addAction(sort_type_file_type);
    sort_type_menu->addAction(sort_type_date);
    sort_type_name_Z->setCheckable(true);
    sort_type_size_Z->setCheckable(true);
    sort_type_file_type_Z->setCheckable(true);
    sort_type_date_Z->setCheckable(true);
    sort_type_name_Z->setChecked(false);
    sort_type_size_Z->setChecked(false);
    sort_type_file_type_Z->setChecked(false);
    sort_type_date_Z->setChecked(false);
    sort_type_menu->addAction(sort_type_name_Z);
    sort_type_menu->addAction(sort_type_size_Z);
    sort_type_menu->addAction(sort_type_file_type_Z);
    sort_type_menu->addAction(sort_type_date_Z);
    tree_setting->addMenu(sort_type_menu);
    tree_setting->addSeparator();

    tree_setting->addAction(set_icon_size_action);
    set_font_menu->addAction(set_view_font_action);
    set_font_menu->addAction(set_lineEdit_font_action);
    set_font_menu->addAction(set_btn_font_action);
    set_font_menu->addAction(set_header_font_action);
    set_font_menu->addAction(set_statusBar_font_action);
    tree_setting->addMenu(set_font_menu);
    tree_setting->addAction(set_style_menu);

    menu->addMenu(tree_setting);
    menu->addSeparator();
    menu->addAction(cut_action);
    menu->addAction(copy_action);
    menu->addAction(paste_action);
    menu->addAction(paste_as_links_action);
    menu->addAction(rename_action);
    menu->addAction(delete_action);
    menu->addSeparator();
    menu->addAction(show_info);
    menu->addSeparator();
    basic_context(menu);
}
void File_Tree::setShortcut()
{
    //shortcut
    shortcut_copy_action->setShortcut(QKeySequence::Copy);
    shortcut_copy_action->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    connect(shortcut_copy_action, &QAction::triggered, this, [=]
    {
        if (treeView->selectionModel() && treeView == View_Wrapper::catch_ptr)
        {
            QModelIndexList selectedList = treeView->getSelections();
            if (!selectedList.isEmpty())
            {
                QList<QUrl> urls;
                QByteArray gnomeData;
                QString file_text = "";
                gnomeData.append("copy\n");
                for (int i = 0; i < selectedList.count(); ++i)
                {
                    QString this_file_path = model->filePath(proxyModel->mapToSource(selectedList[i]));
                    if (!file_text.isEmpty())
                    {
                        file_text.append("\n");
                    }
                    file_text.append(this_file_path);
                    urls.append(QUrl::fromLocalFile(this_file_path));
                    gnomeData.append(QUrl::fromLocalFile(this_file_path).toEncoded() + "\n");
                }
                QMimeData *mimeData = new QMimeData;
                mimeData->setUrls(urls);
                mimeData->setData("x-special/gnome-copied-files", gnomeData);//添加此项用于激活dde-file-manager的"粘贴"
                mimeData->setText(file_text);
                QApplication::clipboard()->setMimeData(mimeData, QClipboard::Mode::Clipboard);
            }
        }
    });
    shortcut_show_info->setShortcut(Qt::Key_Space);
    shortcut_show_info->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    connect(shortcut_show_info, &QAction::triggered, this, [=]
    {
        if (treeView->selectionModel() && treeView == View_Wrapper::catch_ptr)
        {
            QModelIndexList selectedList = treeView->getSelections();
            if (!selectedList.isEmpty())
            {
                QString m_process_str = "dde-file-manager -p";
                if (file_open_info_process)
                {
                    m_process_str = *file_open_info_process;
                }
                if (!m_process_str.contains("%F"))
                {
                    m_process_str += " %F";
                }
                QString files_str = "";
                for (int i = 0; i < selectedList.count(); ++i)
                {
                    files_str += " ";
                    files_str += File_Control::FilenameForBash(model->filePath(proxyModel->mapToSource(selectedList[i])));
                }

                m_process_str.replace("%F", files_str);

                My_Linux_Libs::make_command(root_path, m_process_str);
            }
        }
    });
    shortcut_enter->setShortcut(Qt::Key_Return);
    shortcut_enter->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    connect(shortcut_enter, &QAction::triggered, this, [=]
    {
        if (treeView->selectionModel() && treeView == View_Wrapper::catch_ptr)
        {
            Pressed(true);
        }
    });
    shortcut_cut_action->setShortcut(QKeySequence::Cut);
    shortcut_cut_action->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    connect(shortcut_cut_action, &QAction::triggered, this, [=]
    {
        if (treeView->selectionModel() && treeView == View_Wrapper::catch_ptr)
        {
            QModelIndexList selectedList = treeView->getSelections();
            if (!selectedList.isEmpty())
            {
                QList<QUrl> urls;
                QByteArray gnomeData;
                QString file_text = "";
                gnomeData.append("cut\n");
                for (int i = 0; i < selectedList.count(); ++i)
                {
                    QString this_file_path = model->filePath(proxyModel->mapToSource(selectedList[i]));
                    if (!file_text.isEmpty())
                    {
                        file_text.append("\n");
                    }
                    file_text.append(this_file_path);
                    urls.append(QUrl::fromLocalFile(this_file_path));
                    gnomeData.append(QUrl::fromLocalFile(this_file_path).toEncoded() + "\n");
                }
                QMimeData *mimeData = new QMimeData;
                mimeData->setUrls(urls);
                mimeData->setData("x-special/gnome-copied-files", gnomeData);//添加此项用于激活dde-file-manager的"粘贴"
                mimeData->setText(file_text);
                QApplication::clipboard()->setMimeData(mimeData, QClipboard::Mode::Clipboard);
            }
        }
    });
    shortcut_paste_action->setShortcut(QKeySequence::Paste);
    shortcut_paste_action->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    connect(shortcut_paste_action, &QAction::triggered, this, [=]
    {
        if (treeView->selectionModel() && treeView == View_Wrapper::catch_ptr)
        {
            const QMimeData *mimeData = QApplication::clipboard()->mimeData();
            QList<QUrl> urls = mimeData->urls();
            if (urls.isEmpty())
            {
                return;
            }
            bool is_cut = false;
            if (mimeData->hasFormat("x-special/gnome-copied-files"))
            {
                QByteArray gnomeData = mimeData->data("x-special/gnome-copied-files");
                if (!gnomeData.isEmpty())
                {
                    QList<QByteArray> lines = gnomeData.split('\n');
                    if (lines.size() > 0)
                    {
                        if (lines[0] == "cut")
                        {
                            is_cut = true;
                        }
                    }
                }
            }
            QModelIndexList selectedList = treeView->getSelections();
            QFileInfo to_file_info(root_path);
            if (!selectedList.isEmpty())
            {
                for (int i = 0; i < selectedList.count(); ++i)
                {
                    QFileInfo file_info(model->filePath(proxyModel->mapToSource(selectedList[i])));
                    if (file_info.isDir())
                    {
                        to_file_info = file_info;
                    }
                    else
                    {
                        to_file_info = QFileInfo(file_info.dir().path());
                    }
                    QString targetDir = to_file_info.filePath();
                    for (const QUrl& url : urls)
                    {
                        QString srcPath = url.toLocalFile();
                        if (srcPath.isEmpty())
                        {
                            continue;
                        }
                        QFileInfo srcInfo(srcPath);
                        QString destPath = targetDir + QDir::separator() + srcInfo.fileName();
                        int copy_file_asking = -1;
                        File_Control::Copy_File(srcPath, destPath, is_cut, &copy_file_asking);
                        QModelIndex idx = proxyModel->mapFromSource(model->index(destPath));
                        if (idx.isValid())
                        {
                            model->data(idx, Qt::DisplayRole);
                            treeView->update(idx);
                        }
                    }
                }
            }
            else
            {
                QString targetDir = to_file_info.filePath();
                for (const QUrl& url : urls)
                {
                    QString srcPath = url.toLocalFile();
                    if (srcPath.isEmpty())
                    {
                        continue;
                    }
                    QFileInfo srcInfo(srcPath);
                    QString destPath = targetDir + QDir::separator() + srcInfo.fileName();
                    int copy_file_asking = -1;
                    File_Control::Copy_File(srcPath, destPath, is_cut, &copy_file_asking);
                    QModelIndex idx = proxyModel->mapFromSource(model->index(destPath));
                    if (idx.isValid())
                    {
                        model->data(idx, Qt::DisplayRole);
                        treeView->update(idx);
                    }
                }
            }
        }
    });
    shortcut_find_action->setShortcut(QKeySequence::Find);
    shortcut_find_action->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    connect(shortcut_find_action, &QAction::triggered, this, [=]
    {
        if (treeView->selectionModel() && treeView == View_Wrapper::catch_ptr)
        {
            search_edit->setFocus();
        }
    });
    shortcut_delete_action->setShortcut(Qt::Key_Delete);
    shortcut_delete_action->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    connect(shortcut_delete_action, &QAction::triggered, this, [=]
    {
        if (treeView->selectionModel() && treeView == View_Wrapper::catch_ptr)
        {
            QModelIndexList selectedList = treeView->getSelections();
            if (!selectedList.isEmpty())
            {
                QList<QUrl> urls;
                for (int i = 0; i < selectedList.count(); ++i)
                {
                    QString this_file_path = model->filePath(proxyModel->mapToSource(selectedList[i]));
                    urls.append(QUrl::fromLocalFile(this_file_path));
                }
                for (const QUrl& url : urls)
                {
                    QString srcPath = url.toLocalFile();
                    if (srcPath.isEmpty())
                    {
                        continue;
                    }
                    QFile::moveToTrash(srcPath);
                }
            }
        }
    });
    shortcut_force_delete_action->setShortcut(QKeySequence("Shift+Del"));
    shortcut_force_delete_action->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    connect(shortcut_force_delete_action, &QAction::triggered, this, [=]
    {
        if (treeView->selectionModel() && treeView == View_Wrapper::catch_ptr)
        {
            QModelIndexList selectedList = treeView->getSelections();
            if (!selectedList.isEmpty())
            {
                QList<QUrl> urls;
                for (int i = 0; i < selectedList.count(); ++i)
                {
                    QString this_file_path = model->filePath(proxyModel->mapToSource(selectedList[i]));
                    urls.append(QUrl::fromLocalFile(this_file_path));
                }
                QMessageBox::StandardButton name_ans = QMessageBox::question(nullptr, tr("确认删除"), QString(tr("将要强制删除%1个文件或文件夹\n请确认是否执行")).arg(urls.count()));
                if (name_ans == QMessageBox::Yes)
                {
                    QSet<QString> affectedDirs;
                    for (const QUrl &url : urls)
                    {
                        QString srcPath = url.toLocalFile();
                        if (srcPath.isEmpty())
                        {
                            continue;
                        }
                        QFileInfo srcInfo(srcPath);
                        QString parentDir = srcInfo.absolutePath();
                        if (!parentDir.isEmpty())
                        {
                            affectedDirs.insert(parentDir);
                        }
                        if (srcInfo.isDir())
                        {
                            QDir(srcPath).removeRecursively();
                        }
                        else
                        {
                            QFile::remove(srcPath);
                        }
                    }
                    if (treeView->selectionModel())
                    {
                        treeView->selectionModel()->clear();
                    }
                    //QDir::removeRecursively 会在瞬间产生大量 inotify 事件,可能溢出队列
                    //导致 QFileSystemModel 漏掉部分事件,模型与磁盘不同步(表现为重复/缺失行)
                    //这里强制让模型丢弃内部状态并重扫一遍,保证一致
                    if (!affectedDirs.isEmpty())
                    {
                        QString savedRoot = model->rootPath();
                        model->setRootPath(QString());
                        model->setRootPath(savedRoot);
                    }
                    model->refreshAll();
                    proxyModel->refreshAll();
                }
            }
        }
    });
    shortcut_show_hidden_action->setShortcut(QKeySequence(Qt::CTRL + Qt::Key_H));
    shortcut_show_hidden_action->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    connect(shortcut_show_hidden_action, &QAction::triggered, this, [=]
    {
        if (treeView->selectionModel() && treeView == View_Wrapper::catch_ptr)
        {
            show_hidden_action->setChecked(!show_hidden_action->isChecked());
            proxyModel->setShowHidden(show_hidden_action->isChecked());
        }
    });
    shortcut_rename_action->setShortcut(Qt::Key_F2);
    shortcut_rename_action->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    connect(shortcut_rename_action, &QAction::triggered, this, [=]
    {
        if (treeView->selectionModel() && treeView == View_Wrapper::catch_ptr)
        {
            QModelIndexList selectedList = treeView->getSelections();
            if (!selectedList.isEmpty())
            {
                QString name_list_str = "";
                for (int i = 0; i < selectedList.count(); ++i)
                {
                    if (!name_list_str.isEmpty())
                    {
                        name_list_str += "\n";
                    }
                    name_list_str += model->fileName(proxyModel->mapToSource(selectedList[i]));
                }

                m_dialog->Setup({"重命名", "获取新名称:(请勿添加\\n)", staticMetaObject.className()}, {tr("重命名"), tr("获取新名称:(请勿添加\\n)")}, name_list_str,
                                [this, selectedList]()
                {
                    QStringList name_list = m_dialog->getLines();
                    if (name_list.count() != selectedList.count())
                    {
                        return;
                    }
                    model->setReadOnly(false);
                    for (int i = 0; i < selectedList.count(); ++i)
                    {
                        QModelIndex proxyIndex = selectedList[i];
                        proxyModel->Rename_File(proxyIndex, name_list[i]);
                    }
                    model->setReadOnly(true);
                }, nullptr);
            }
        }
    });
    shortcut_refresh->setShortcut(Qt::Key_F5);
    shortcut_refresh->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    connect(shortcut_refresh, &QAction::triggered, this, [=]
    {
        if (treeView->selectionModel())
        {
            treeView->selectionModel()->clear();
        }
        model->refreshAll();
        proxyModel->refreshAll();
    });

    treeView->addAction(shortcut_copy_action);
    treeView->addAction(shortcut_show_info);
    treeView->addAction(shortcut_enter);
    treeView->addAction(shortcut_cut_action);
    treeView->addAction(shortcut_paste_action);
    treeView->addAction(shortcut_delete_action);
    treeView->addAction(shortcut_force_delete_action);
    treeView->addAction(shortcut_find_action);
    treeView->addAction(shortcut_show_hidden_action);
    treeView->addAction(shortcut_refresh);
    //shortcut
}
void File_Tree::goToPath(const QString &newPath, bool isFlatSearch, const QString &searchPattern)
{
    QString newSearch = isFlatSearch ? searchPattern : QString();

    if (!m_history.isEmpty() && m_historyIndex >= 0)
    {
        const HistoryItem &current = m_history[m_historyIndex];
        if (current.path == newPath && current.searchPattern == newSearch)
        {
            applyHistoryItem(m_history[m_historyIndex]);//刷新用
            return;
        }
    }

    //检查前一项,若等效,则后退
    if (m_historyIndex - 1 >= 0 && m_history[m_historyIndex - 1].path == newPath && m_history[m_historyIndex - 1].searchPattern == newSearch)
    {
        --m_historyIndex;
        applyHistoryItem(m_history[m_historyIndex]);
        updateNavButtons();
        return;
    }

    //检查后一项,若等效,则前进
    if (m_historyIndex + 1 < m_history.size() && m_history[m_historyIndex + 1].path == newPath && m_history[m_historyIndex + 1].searchPattern == newSearch)
    {
        ++m_historyIndex;
        applyHistoryItem(m_history[m_historyIndex]);
        updateNavButtons();
        return;
    }

    //否则作为新路径追加(截断后续)
    if (m_historyIndex < m_history.size() - 1)
    {
        m_history.erase(m_history.begin() + m_historyIndex + 1, m_history.end());
    }

    HistoryItem item;
    item.path = newPath;
    item.searchPattern = newSearch;
    m_history << item;
    m_historyIndex = m_history.size() - 1;

    applyHistoryItem(item);
    updateNavButtons();
}
void File_Tree::applyHistoryItem(const HistoryItem &item)
{
    root_path = item.path;

    if (!item.searchPattern.isEmpty())
    {
        proxyModel->setSearchPattern(item.searchPattern, 2);
        FlatFileListModel *flat = proxyModel->flatModel();
        if (flat)
        {
            treeView->setModel(flat);
            setupSelectionConnections();
            search_edit->setText(item.searchPattern);//因为model已经不一样了,lamdba内会忽略的
        }
    }
    else
    {
        if (treeView->model() != proxyModel)
        {
            treeView->setModel(proxyModel);
        }
        treeView->setRootIndex(proxyModel->mapFromSource(model->index(root_path)));
        proxyModel->setSearchPattern(search_edit->text());
        model->refreshAll();
        proxyModel->refreshAll();
    }

    setupSelectionConnections();
    if (treeView->selectionModel())
    {
        treeView->selectionModel()->clear();
    }
    treeView->updateStatusBar();
}
void File_Tree::goBack()
{
    if (m_historyIndex > 0)
    {
        --m_historyIndex;
        applyHistoryItem(m_history[m_historyIndex]);
        updateNavButtons();
    }
}
void File_Tree::goForward()
{
    if (m_historyIndex < m_history.size() - 1)
    {
        ++m_historyIndex;
        applyHistoryItem(m_history[m_historyIndex]);
        updateNavButtons();
    }
}
void File_Tree::updateNavButtons()
{
    bool canBack = m_historyIndex > 0;
    bool canForward = m_historyIndex < m_history.size() - 1;
    btnBack->setEnabled(canBack);
    btnForward->setEnabled(canForward);
    go_back_action->setEnabled(canBack);
    go_forward_action->setEnabled(canForward);
}
void File_Tree::first_set_preview_pos()
{
    if (preview_file_widget == nullptr)
    {
        return;
    }
    preview_file_widget->move(this->pos());
    preview_file_widget->setParent(this->parentWidget());
    preview_file_widget->set_now_page(now_page);
    preview_file_widget->set_desktop_number(desktop_number);
    preview_file_widget->set_basic_list(basic_list);
}
void File_Tree::update_stylesheet()
{
    carrier_widget->setStyleSheet(QString("QWidget{background:rgba(0,0,0,0);color:rgba(%1,%2,%3,%4)}")
                                  .arg(header_color.red()).arg(header_color.green()).arg(header_color.blue()).arg(header_color.alpha())
                                  );

    search_edit->setStyleSheet(QString("QLineEdit{border: 0px solid rgba(%1,%2,%3,%4);border-radius:%6px %6px;background:rgba(%11,%12,%13,%14);color:rgba(%7,%8,%9,%10)}"
                                       "QLineEdit:hover{border: %5px solid rgba(%1,%2,%3,%4)}")
                               .arg(lineEdit_hover_color.red()).arg(lineEdit_hover_color.green()).arg(lineEdit_hover_color.blue()).arg(lineEdit_hover_color.alpha())
                               .arg(hover_border)
                               .arg(btn_radius)
                               .arg(lineEdit_text_color.red()).arg(lineEdit_text_color.green()).arg(lineEdit_text_color.blue()).arg(lineEdit_text_color.alpha())
                               .arg(btn_color.red()).arg(btn_color.green()).arg(btn_color.blue()).arg(btn_color.alpha())
                               );

    deeply_search_button->setStyleSheet(QString("QPushButton{border-radius:%1px %1px;background:rgba(%2,%3,%4,%5);color:rgba(%14,%15,%16,%17)}"
                                                "QPushButton:hover{border-radius:%1px %1px;background:rgba(%6,%7,%8,%9)}"
                                                "QPushButton:pressed{border-radius:%1px %1px;background:rgba(%10,%11,%12,%13)}")
                                        .arg(btn_radius)
                                        .arg(btn_color.red()).arg(btn_color.green()).arg(btn_color.blue()).arg(btn_color.alpha())
                                        .arg(btn_hover_color.red()).arg(btn_hover_color.green()).arg(btn_hover_color.blue()).arg(btn_hover_color.alpha())
                                        .arg(btn_pressed_color.red()).arg(btn_pressed_color.green()).arg(btn_pressed_color.blue()).arg(btn_pressed_color.alpha())
                                        .arg(btn_text_color.red()).arg(btn_text_color.green()).arg(btn_text_color.blue()).arg(btn_text_color.alpha())
                                        );


    flat_search_button->setStyleSheet(deeply_search_button->styleSheet());


    btnUp->setStyleSheet(QString("QPushButton{border-radius:%1px %1px;background:rgba(%2,%3,%4,%5);color:rgba(%14,%15,%16,%17)}"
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

    btnBack->setStyleSheet(btnUp->styleSheet());
    btnForward->setStyleSheet(btnUp->styleSheet());


    btnTreeView->setStyleSheet(deeply_search_button->styleSheet());
    btnTableView->setStyleSheet(btnTreeView->styleSheet());

    set_tree_view_style();
    treeView->updateStatusBar_style();
    if (treeView != nullptr && treeView->treeView() != nullptr)
    {
        QHeaderView *header = treeView->treeView()->header();
        if (header != nullptr)
        {
            header->update();
        }
    }
}
void File_Tree::set_tree_view_style()
{
    treeView->treeView()->setStyleSheet(QString("QTreeView{background:rgba(255,255,255,0);color:rgba(%7,%8,%9,%10);selection-background-color:rgba(0,0,0,0);}"
                                                "QTreeView::item:first{color:rgba(%11,%12,%13,%14)}"
                                                "QTreeView::item:selected{color:rgba(%15,%16,%17,%18);border: 0px solid rgba(255,255,255,0)}"
                                                "QToolTip {color: rgba(%7,%8,%9,%10); background: rgba(%1,%2,%3,175);font-family: '%4';font-size: %5pt;font-weight: %6;}")
                                        .arg(hover_color.red()).arg(hover_color.green()).arg(hover_color.blue())
                                        .arg(treeView->treeView()->font().family()).arg(treeView->treeView()->font().pointSize()).arg(treeView->treeView()->font().weight())
                                        .arg(second_color.red()).arg(second_color.green()).arg(second_color.blue()).arg(second_color.alpha())
                                        .arg(first_color.red()).arg(first_color.green()).arg(first_color.blue()).arg(first_color.alpha())
                                        .arg(selected_text_color.red()).arg(selected_text_color.green()).arg(selected_text_color.blue()).arg(selected_text_color.alpha())
                                        );
    treeView->tableView()->setStyleSheet(QString("QListView{background:rgba(255,255,255,0);color:rgba(%7,%8,%9,%10);selection-background-color:rgba(0,0,0,0);}"
                                                 "QListView::item:selected{color:rgba(%11,%12,%13,%14);border: 0px solid rgba(255,255,255,0)}"
                                                 "QToolTip {color: rgba(%7,%8,%9,%10); background: rgba(%1,%2,%3,175);font-family: '%4';font-size: %5pt;font-weight: %6;}")
                                         .arg(hover_color.red()).arg(hover_color.green()).arg(hover_color.blue())
                                         .arg(treeView->tableView()->font().family()).arg(treeView->tableView()->font().pointSize()).arg(treeView->tableView()->font().weight())
                                         .arg(second_color.red()).arg(second_color.green()).arg(second_color.blue()).arg(second_color.alpha())
                                         .arg(selected_text_color.red()).arg(selected_text_color.green()).arg(selected_text_color.blue()).arg(selected_text_color.alpha())
                                         );
}
File_Tree::~File_Tree()
{
    if (m_dialog)
    {
        m_dialog->deleteLater();
        m_dialog = nullptr;
    }
    if (preview_file_widget)
    {
        // 生命周期绑定: File_Tree 死, Preview_File_Widget 必须死.
        // 无论 pfw 当前在何处(同一页 / 已被 detach 到别处), 都要跟着
        // File_Tree 一起销毁.
        // QPointer 保护: 若 pfw 已先于 File_Tree 被删除, 此处 operator bool
        // 会返回 false, 自动跳过.
        preview_file_widget->deleteLater();
        preview_file_widget = nullptr;
    }
    if (file_tree_list)
    {
        file_tree_list->removeOne(this);
    }
}
void File_Tree::contextMenuEvent(QContextMenuEvent *event)
{
    paste_action->setEnabled(!QApplication::clipboard()->mimeData()->urls().isEmpty());
    paste_as_links_action->setEnabled(!QApplication::clipboard()->mimeData()->urls().isEmpty());
    clean_history_action->setEnabled(m_history.count() > 1);
    if (treeView->selectionModel())
    {
        QModelIndexList selectedList = treeView->getSelections(false);
        bool has_selected = !selectedList.isEmpty();
        cut_action->setEnabled(has_selected);
        clean_selection_action->setEnabled(has_selected);
        rename_action->setEnabled(has_selected);
        delete_action->setEnabled(has_selected);
        set_as_path_way->setEnabled(has_selected);
        compress_menu->setEnabled(has_selected);

        if (has_selected)
        {
            compressor_extract_action->setEnabled(true);
            extract_here_action->setEnabled(true);
            extract_to_specifypath_action->setEnabled(true);
            for (int i = 0; i < selectedList.count(); ++i)
            {
                if (Preview_File_Widget::getContentType(model->fileInfo(proxyModel->mapToSource(selectedList[i]))) != Preview_File_Widget::ContentType::TypeTar)
                {
                    compressor_extract_action->setEnabled(false);
                    extract_here_action->setEnabled(false);
                    extract_to_specifypath_action->setEnabled(false);
                    break;
                }
            }
        }
    }
    set_parent_as_path_way->setEnabled(!QDir(root_path).isRoot());

    QAction *know_what = menu->exec(mapToGlobal(event->pos()));
    if (know_what == open_it)
    {
        if (treeView->selectionModel())
        {
            QModelIndexList selectedList = treeView->getSelections();
            QStringList file_list = {};
            if (!selectedList.isEmpty())
            {
                for (int i = 0; i < selectedList.count(); ++i)
                {
                    QString this_file_path = model->filePath(proxyModel->mapToSource(selectedList[i]));
                    file_list << this_file_path;
                }
            }
            else
            {
                file_list << root_path;
            }
            for (int i = 0; i < file_list.count(); i++)
            {
                QString this_file_path = file_list[i];

                My_Linux_Libs::make_command(QFileInfo(this_file_path).dir().path(), My_Linux_Libs::get_command_by_file(this_file_path));
            }
        }
    }
    else if (know_what == open_way)
    {
        if (treeView->selectionModel())
        {
            QModelIndexList selectedList = treeView->getSelections();
            if (!selectedList.isEmpty())
            {
                for (int i = 0; i < selectedList.count(); ++i)
                {
                    QString m_process_str = "dde-file-manager -d -o";
                    if (file_open_way_process)
                    {
                        m_process_str = *file_open_way_process;
                    }
                    if (!m_process_str.contains("%F"))
                    {
                        m_process_str += " %F";
                    }

                    m_process_str.replace("%F", File_Control::FilenameForBash(model->filePath(proxyModel->mapToSource(selectedList[i]))));

                    My_Linux_Libs::make_command(root_path, m_process_str);
                }
            }
            else
            {
                QString m_process_str = "dde-file-manager -d -o";
                if (file_open_way_process)
                {
                    m_process_str = *file_open_way_process;
                }
                if (!m_process_str.contains("%F"))
                {
                    m_process_str += " %F";
                }

                m_process_str.replace("%F", File_Control::FilenameForBash(root_path));

                My_Linux_Libs::make_command(root_path, m_process_str);
            }
        }
    }
    else if (know_what == open_path_way)
    {
        if (treeView->selectionModel())
        {
            QModelIndexList selectedList = treeView->getSelections();
            if (!selectedList.isEmpty())
            {
                for (int i = 0; i < selectedList.count(); ++i)
                {
                    QString m_process_str = "dde-file-manager --show-item";
                    if (file_open_path_process)
                    {
                        m_process_str = *file_open_path_process;
                    }
                    if (!m_process_str.contains("%F"))
                    {
                        m_process_str += " %F";
                    }

                    m_process_str.replace("%F", File_Control::FilenameForBash(model->filePath(proxyModel->mapToSource(selectedList[i]))));

                    My_Linux_Libs::make_command(root_path, m_process_str);
                }
            }
            else
            {
                QString m_process_str = "dde-file-manager --show-item";
                if (file_open_path_process)
                {
                    m_process_str = *file_open_path_process;
                }
                if (!m_process_str.contains("%F"))
                {
                    m_process_str += " %F";
                }

                m_process_str.replace("%F", File_Control::FilenameForBash(root_path));

                My_Linux_Libs::make_command(root_path, m_process_str);
            }
        }
    }
    else if (know_what == open_in_Terminal_action)
    {
        if (treeView->selectionModel())
        {
            QModelIndexList selectedList = treeView->getSelections();
            if (!selectedList.isEmpty())
            {
                QString this_file_path = model->filePath(proxyModel->mapToSource(selectedList.first()));
                QFileInfo file_path_info(this_file_path);
                if (file_path_info.isFile())
                {
                    this_file_path = file_path_info.dir().path();
                }
                QString m_process_str = "deepin-terminal -w";
                if (terminal_process)
                {
                    m_process_str = *terminal_process;
                }
                if (!m_process_str.contains("%F"))
                {
                    m_process_str += " %F";
                }

                m_process_str.replace("%F", File_Control::FilenameForBash(this_file_path));

                My_Linux_Libs::make_command(root_path, m_process_str);
            }
            else
            {
                QString m_process_str = "deepin-terminal -w";
                if (terminal_process)
                {
                    m_process_str = *terminal_process;
                }
                if (!m_process_str.contains("%F"))
                {
                    m_process_str += " %F";
                }

                m_process_str.replace("%F", File_Control::FilenameForBash(root_path));

                My_Linux_Libs::make_command(root_path, m_process_str);
            }
        }
    }
    else if (know_what == compressor_action)
    {
        if (treeView->selectionModel())
        {
            QModelIndexList selectedList = treeView->getSelections();
            if (!selectedList.isEmpty())
            {
                QString m_process_str = "deepin-compressor %F compress";
                if (compressor_process)
                {
                    m_process_str = *compressor_process;
                }
                if (!m_process_str.contains("%F"))
                {
                    m_process_str += " %F";
                }

                QString files_str = "";
                for (int i = 0; i < selectedList.count(); ++i)
                {
                    files_str += " ";
                    files_str += File_Control::FilenameForBash(model->filePath(proxyModel->mapToSource(selectedList[i])));
                }

                m_process_str.replace("%F", files_str);

                My_Linux_Libs::make_command(root_path, m_process_str);
            }
            else
            {
                QString m_process_str = "deepin-compressor %F compress";
                if (compressor_process)
                {
                    m_process_str = *compressor_process;
                }
                if (!m_process_str.contains("%F"))
                {
                    m_process_str += " %F";
                }

                m_process_str.replace("%F", File_Control::FilenameForBash(root_path));

                My_Linux_Libs::make_command(root_path, m_process_str);
            }
        }
    }
    else if (know_what == save_as_zip_action)
    {
        if (treeView->selectionModel())
        {
            QModelIndexList selectedList = treeView->getSelections();
            if (!selectedList.isEmpty())
            {
                QString m_process_str = "deepin-compressor %F compress_to_zip";
                if (compressor_zip_process)
                {
                    m_process_str = *compressor_zip_process;
                }
                if (!m_process_str.contains("%F"))
                {
                    m_process_str += " %F";
                }

                QString files_str = "";
                for (int i = 0; i < selectedList.count(); ++i)
                {
                    files_str += " ";
                    files_str += File_Control::FilenameForBash(model->filePath(proxyModel->mapToSource(selectedList[i])));
                }
                m_process_str.replace("%F", files_str);
                My_Linux_Libs::make_command(root_path, m_process_str);
            }
            else
            {
                QString m_process_str = "deepin-compressor %F compress_to_zip";
                if (compressor_zip_process)
                {
                    m_process_str = *compressor_zip_process;
                }
                if (!m_process_str.contains("%F"))
                {
                    m_process_str += " %F";
                }

                m_process_str.replace("%F", File_Control::FilenameForBash(root_path));

                My_Linux_Libs::make_command(root_path, m_process_str);
            }
        }
    }
    else if (know_what == save_as_7z_action)
    {
        if (treeView->selectionModel())
        {
            QModelIndexList selectedList = treeView->getSelections();
            if (!selectedList.isEmpty())
            {
                QString m_process_str = "deepin-compressor %F compress_to_7z";
                if (compressor_7z_process)
                {
                    m_process_str = *compressor_7z_process;
                }
                if (!m_process_str.contains("%F"))
                {
                    m_process_str += " %F";
                }

                QString files_str = "";
                for (int i = 0; i < selectedList.count(); ++i)
                {
                    files_str += " ";
                    files_str += File_Control::FilenameForBash(model->filePath(proxyModel->mapToSource(selectedList[i])));
                }
                m_process_str.replace("%F", files_str);

                My_Linux_Libs::make_command(root_path, m_process_str);
            }
            else
            {
                QString m_process_str = "deepin-compressor %F compress_to_7z";
                if (compressor_7z_process)
                {
                    m_process_str = *compressor_7z_process;
                }
                if (!m_process_str.contains("%F"))
                {
                    m_process_str += " %F";
                }

                m_process_str.replace("%F", File_Control::FilenameForBash(root_path));

                My_Linux_Libs::make_command(root_path, m_process_str);
            }
        }
    }
    else if (know_what == compressor_extract_action)
    {
        if (treeView->selectionModel())
        {
            QModelIndexList selectedList = treeView->getSelections();
            if (!selectedList.isEmpty())
            {
                QString m_process_str = "deepin-compressor %F extract";
                if (compressor_extract_process)
                {
                    m_process_str = *compressor_extract_process;
                }
                if (!m_process_str.contains("%F"))
                {
                    m_process_str += " %F";
                }

                QString files_str = "";
                for (int i = 0; i < selectedList.count(); ++i)
                {
                    files_str += " ";
                    files_str += File_Control::FilenameForBash(model->filePath(proxyModel->mapToSource(selectedList[i])));
                }
                m_process_str.replace("%F", files_str);

                My_Linux_Libs::make_command(root_path, m_process_str);
            }
        }
    }
    else if (know_what == extract_here_action)
    {
        if (treeView->selectionModel())
        {
            QModelIndexList selectedList = treeView->getSelections();
            if (!selectedList.isEmpty())
            {
                QString m_process_str = "deepin-compressor %F extract_here";
                if (compressor_extract_here_process)
                {
                    m_process_str = *compressor_extract_here_process;
                }
                if (!m_process_str.contains("%F"))
                {
                    m_process_str += " %F";
                }

                QString files_str = "";
                for (int i = 0; i < selectedList.count(); ++i)
                {
                    files_str += " ";
                    files_str += File_Control::FilenameForBash(model->filePath(proxyModel->mapToSource(selectedList[i])));
                }
                m_process_str.replace("%F", files_str);

                My_Linux_Libs::make_command(root_path, m_process_str);
            }
        }
    }
    else if (know_what == extract_to_specifypath_action)
    {
        if (treeView->selectionModel())
        {
            QModelIndexList selectedList = treeView->getSelections();
            if (!selectedList.isEmpty())
            {
                QString m_process_str = "deepin-compressor %F extract_to_specifypath";
                if (compressor_extract_to_specifypath_process)
                {
                    m_process_str = *compressor_extract_to_specifypath_process;
                }
                if (!m_process_str.contains("%F"))
                {
                    m_process_str += " %F";
                }

                QString files_str = "";
                for (int i = 0; i < selectedList.count(); ++i)
                {
                    files_str += " ";
                    files_str += File_Control::FilenameForBash(model->filePath(proxyModel->mapToSource(selectedList[i])));
                }
                m_process_str.replace("%F", files_str);

                My_Linux_Libs::make_command(root_path, m_process_str);
            }
        }
    }
    else if (know_what == create_new_file)
    {
        if (treeView->selectionModel())
        {
            m_dialog->Setup({"新建文件", "获取文件名:(一行一文件)", staticMetaObject.className()}, {tr("新建文件"), tr("获取文件名:(一行一文件)")}, "new_file",
                            [this]()
            {
                QStringList name_list = m_dialog->getLines();
                QModelIndexList selectedList = treeView->getSelections();
                QString tmp_file_top_path = "";
                if (!selectedList.isEmpty())
                {
                    for (int i = 0; i < selectedList.count(); ++i)
                    {
                        QString this_file_path = model->filePath(proxyModel->mapToSource(selectedList[i]));
                        if (QFileInfo(this_file_path).isDir())
                        {
                            tmp_file_top_path = this_file_path;
                            break;
                        }
                    }
                }
                else
                {
                    tmp_file_top_path = root_path;
                }
                QString file_top_path = QFileInfo(tmp_file_top_path).filePath();
                for (int i = 0; i < name_list.count(); i++)
                {
                    QString full_path = file_top_path + QDir::separator() + name_list[i];
                    QFile file(full_path);
                    if (file.exists())
                    {
                        full_path += ".copy";
                        file.setFileName(full_path);
                    }
                    unsigned int copy_add_num = 0;
                    QString sec_dst_path = full_path;
                    while (file.exists())
                    {
                        copy_add_num++;
                        full_path = sec_dst_path + QString::number(copy_add_num);
                        file.setFileName(full_path);
                        if (copy_add_num == 0)
                        {
                            return;
                        }
                    }
                    file.open(QIODevice::WriteOnly);
                    file.close();
                }
            }, nullptr);
        }
    }
    else if (know_what == create_new_folder)
    {
        if (treeView->selectionModel())
        {
            m_dialog->Setup({"新建文件夹", "获取文件夹名:(一行一文件夹)", staticMetaObject.className()}, {tr("新建文件夹"), tr("获取文件夹名:(一行一文件夹)")}, "new_folder",
                            [this]()
            {
                QStringList name_list = m_dialog->getLines();
                QModelIndexList selectedList = treeView->getSelections();
                QString tmp_file_top_path = "";
                if (!selectedList.isEmpty())
                {
                    for (int i = 0; i < selectedList.count(); ++i)
                    {
                        QString this_file_path = model->filePath(proxyModel->mapToSource(selectedList[i]));
                        if (QFileInfo(this_file_path).isDir())
                        {
                            tmp_file_top_path = this_file_path;
                            break;
                        }
                    }
                }
                else
                {
                    tmp_file_top_path = root_path;
                }
                QString file_top_path = QFileInfo(tmp_file_top_path).filePath();
                for (int i = 0; i < name_list.count(); i++)
                {
                    QString full_path = file_top_path + QDir::separator() + name_list[i];
                    QFileInfo file(full_path);
                    if (file.exists())
                    {
                        full_path += ".copy";
                        file.setFile(full_path);
                    }
                    unsigned int copy_add_num = 0;
                    QString sec_dst_path = full_path;
                    while (file.exists())
                    {
                        copy_add_num++;
                        full_path = sec_dst_path + QString::number(copy_add_num);
                        file.setFile(full_path);
                        if (copy_add_num == 0)
                        {
                            return;
                        }
                    }
                    QDir dir;
                    dir.mkdir(full_path);
                }
            }, nullptr);
        }
    }
    else if (know_what == set_as_path_way)
    {
        if (treeView->selectionModel())
        {
            QModelIndexList selectedList = treeView->getSelections();
            if (!selectedList.isEmpty())
            {
                QString this_file_path = model->filePath(proxyModel->mapToSource(selectedList.first()));
                QFileInfo fileinfo(this_file_path);
                if (!fileinfo.isDir())
                {
                    fileinfo = QFileInfo(fileinfo.dir().path());
                }
                goToPath(fileinfo.filePath(), false, QString());
            }
        }
    }
    else if (know_what == set_parent_as_path_way)
    {
        if (treeView->selectionModel())
        {
            QDir m_dir(root_path);
            if (m_dir.cdUp())
            {
                goToPath(m_dir.absolutePath(), false, QString());
            }
        }
    }
    else if (know_what == go_forward_action)
    {
        goForward();
    }
    else if (know_what == go_back_action)
    {
        goBack();
    }
    else if (know_what == show_hidden_action)
    {
        if (treeView->selectionModel())
        {
            proxyModel->setShowHidden(show_hidden_action->isChecked());
        }
    }
    else if (know_what == preview_file_action)
    {
        if (!preview_file_widget)
        {
            return;
        }
        if (preview_file_action->isChecked())
        {
            if (preview_file_widget->parentWidget() == nullptr)
            {
                preview_file_widget->reattach_to_container();
            }
            if (preview_file_widget->parentWidget() == nullptr)
            {
                preview_file_widget->setParent(this->parentWidget());
            }
            preview_file_widget->show();
            preview_file_widget->raise();
            if (treeView->selectionModel())
            {
                QModelIndexList selectedList = treeView->getSelections();
                if (!selectedList.isEmpty())
                {
                    QStringList filelist = {};
                    for (int i = 0; i < selectedList.count(); ++i)
                    {
                        filelist << model->filePath(proxyModel->mapToSource(selectedList[i]));
                    }
                    preview_file_widget->updatePreview(filelist, root_path);
                }
                else
                {
                    preview_file_widget->updatePreview({}, root_path);
                }
            }
        }
        else
        {
            preview_file_widget->hide();
        }
    }
    else if (know_what == select_all_action)
    {
        if (treeView->selectionModel())
        {
            treeView->selectAll();
        }
    }
    else if (know_what == clean_selection_action)
    {
        if (treeView->selectionModel())
        {
            treeView->selectionModel()->clear();
        }
    }
    else if (know_what == clean_history_action)
    {
        m_history.clear();
        m_historyIndex = -1;

        HistoryItem current;
        current.path = root_path;

        if (treeView->model() != proxyModel)
        {
            current.searchPattern = proxyModel->searchPattern();
        }
        else
        {
            current.searchPattern = QString();
        }
        m_history << current;
        m_historyIndex = 0;
        updateNavButtons();
    }
    else if (know_what == refresh_action)
    {
        if (treeView->selectionModel())
        {
            treeView->selectionModel()->clear();
        }
        model->refreshAll();
        proxyModel->refreshAll();
    }
    else if (know_what == cut_action)
    {
        if (treeView->selectionModel())
        {
            QModelIndexList selectedList = treeView->getSelections();
            QList<QUrl> urls;
            QByteArray gnomeData;
            QString file_text = "";
            gnomeData.append("cut\n");
            if (!selectedList.isEmpty())
            {
                for (int i = 0; i < selectedList.count(); ++i)
                {
                    QString this_file_path = model->filePath(proxyModel->mapToSource(selectedList[i]));
                    if (!file_text.isEmpty())
                    {
                        file_text.append("\n");
                    }
                    file_text.append(this_file_path);
                    urls.append(QUrl::fromLocalFile(this_file_path));
                    gnomeData.append(QUrl::fromLocalFile(this_file_path).toEncoded() + "\n");
                }
                QMimeData *mimeData = new QMimeData;
                mimeData->setUrls(urls);
                mimeData->setData("x-special/gnome-copied-files", gnomeData);//添加此项用于激活dde-file-manager的"粘贴"
                mimeData->setText(file_text);
                QApplication::clipboard()->setMimeData(mimeData, QClipboard::Mode::Clipboard);
            }
        }
    }
    else if (know_what == copy_action)
    {
        if (treeView->selectionModel())
        {
            QModelIndexList selectedList = treeView->getSelections();
            QList<QUrl> urls;
            QByteArray gnomeData;
            QString file_text = "";
            gnomeData.append("copy\n");
            if (!selectedList.isEmpty())
            {
                for (int i = 0; i < selectedList.count(); ++i)
                {
                    QString this_file_path = model->filePath(proxyModel->mapToSource(selectedList[i]));
                    if (!file_text.isEmpty())
                    {
                        file_text.append("\n");
                    }
                    file_text.append(this_file_path);
                    urls.append(QUrl::fromLocalFile(this_file_path));
                    gnomeData.append(QUrl::fromLocalFile(this_file_path).toEncoded() + "\n");
                }
            }
            else
            {
                file_text.append(root_path);
                urls.append(QUrl::fromLocalFile(root_path));
                gnomeData.append(urls.first().toEncoded() + "\n");
            }
            QMimeData *mimeData = new QMimeData;
            mimeData->setUrls(urls);
            mimeData->setData("x-special/gnome-copied-files", gnomeData);//添加此项用于激活dde-file-manager的"粘贴"
            mimeData->setText(file_text);
            QApplication::clipboard()->setMimeData(mimeData, QClipboard::Mode::Clipboard);
        }
    }
    else if (know_what == paste_action)
    {
        const QMimeData *mimeData = QApplication::clipboard()->mimeData();
        QList<QUrl> urls = mimeData->urls();
        if (urls.isEmpty())
        {
            return;
        }
        bool is_cut = false;
        if (mimeData->hasFormat("x-special/gnome-copied-files"))
        {
            QByteArray gnomeData = mimeData->data("x-special/gnome-copied-files");
            if (!gnomeData.isEmpty())
            {
                QList<QByteArray> lines = gnomeData.split('\n');
                if (lines.size() > 0)
                {
                    if (lines[0] == "cut")
                    {
                        is_cut = true;
                    }
                }
            }
        }
        QModelIndexList selectedList = treeView->getSelections();
        QFileInfo to_file_info(root_path);
        if (!selectedList.isEmpty())
        {
            for (int i = 0; i < selectedList.count(); ++i)
            {
                QFileInfo file_info(model->filePath(proxyModel->mapToSource(selectedList[i])));
                if (file_info.isDir())
                {
                    to_file_info = file_info;
                }
                else
                {
                    to_file_info = QFileInfo(file_info.dir().path());
                }
                QString targetDir = to_file_info.filePath();
                for (const QUrl& url : urls)
                {
                    QString srcPath = url.toLocalFile();
                    if (srcPath.isEmpty())
                    {
                        continue;
                    }
                    QFileInfo srcInfo(srcPath);
                    QString destPath = targetDir + QDir::separator() + srcInfo.fileName();
                    int copy_file_asking = -1;
                    File_Control::Copy_File(srcPath, destPath, is_cut, &copy_file_asking);
                    QModelIndex idx = proxyModel->mapFromSource(model->index(destPath));
                    if (idx.isValid())
                    {
                        model->data(idx, Qt::DisplayRole);
                        treeView->update(idx);
                    }
                }
            }
        }
        else
        {
            QString targetDir = to_file_info.filePath();
            for (const QUrl& url : urls)
            {
                QString srcPath = url.toLocalFile();
                if (srcPath.isEmpty())
                {
                    continue;
                }
                QFileInfo srcInfo(srcPath);
                QString destPath = targetDir + QDir::separator() + srcInfo.fileName();
                int copy_file_asking = -1;
                File_Control::Copy_File(srcPath, destPath, is_cut, &copy_file_asking);
                QModelIndex idx = proxyModel->mapFromSource(model->index(destPath));
                if (idx.isValid())
                {
                    model->data(idx, Qt::DisplayRole);
                    treeView->update(idx);
                }
            }
        }
    }
    else if (know_what == paste_as_links_action)
    {
        const QMimeData *mimeData = QApplication::clipboard()->mimeData();
        QList<QUrl> urls = mimeData->urls();
        if (urls.isEmpty())
        {
            return;
        }
        QModelIndexList selectedList = treeView->getSelections();
        QFileInfo to_file_info(root_path);
        if (!selectedList.isEmpty())
        {
            for (int i = 0; i < selectedList.count(); ++i)
            {
                QFileInfo file_info(model->filePath(proxyModel->mapToSource(selectedList[i])));
                if (file_info.isDir())
                {
                    to_file_info = file_info;
                }
                else
                {
                    to_file_info = QFileInfo(file_info.dir().path());
                }
                QString targetDir = to_file_info.filePath();
                for (const QUrl& url : urls)
                {
                    QString srcPath = url.toLocalFile();
                    if (srcPath.isEmpty())
                    {
                        continue;
                    }
                    QFileInfo srcInfo(srcPath);
                    QString destPath = targetDir + QDir::separator() + srcInfo.fileName();
                    int copy_file_asking = -1;
                    File_Control::CreateSymbolicLink(srcPath, destPath, &copy_file_asking);
                    QModelIndex idx = proxyModel->mapFromSource(model->index(destPath));
                    if (idx.isValid())
                    {
                        model->data(idx, Qt::DisplayRole);
                        treeView->update(idx);
                    }
                }
            }
        }
        else
        {
            QString targetDir = to_file_info.filePath();
            for (const QUrl& url : urls)
            {
                QString srcPath = url.toLocalFile();
                if (srcPath.isEmpty())
                {
                    continue;
                }
                QFileInfo srcInfo(srcPath);
                QString destPath = targetDir + QDir::separator() + srcInfo.fileName();
                int copy_file_asking = -1;
                File_Control::CreateSymbolicLink(srcPath, destPath, &copy_file_asking);
                QModelIndex idx = proxyModel->mapFromSource(model->index(destPath));
                if (idx.isValid())
                {
                    model->data(idx, Qt::DisplayRole);
                    treeView->update(idx);
                }
            }
        }
    }
    else if (know_what == rename_action)
    {
        if (treeView->selectionModel())
        {
            QModelIndexList selectedList = treeView->getSelections();
            if (!selectedList.isEmpty())
            {
                QString name_list_str = "";
                for (int i = 0; i < selectedList.count(); ++i)
                {
                    if (!name_list_str.isEmpty())
                    {
                        name_list_str += "\n";
                    }
                    name_list_str += model->fileName(proxyModel->mapToSource(selectedList[i]));
                }
                m_dialog->Setup({"重命名", "获取新名称:(请勿添加\\n)", staticMetaObject.className()}, {tr("重命名"), tr("获取新名称:(请勿添加\\n)")}, name_list_str,
                                [=]()
                {
                    QStringList name_list = m_dialog->getLines();
                    if (name_list.count() != selectedList.count())
                    {
                        return;
                    }
                    model->setReadOnly(false);
                    for (int i = 0; i < selectedList.count(); ++i)
                    {
                        QModelIndex proxyIndex = selectedList[i];
                        proxyModel->Rename_File(proxyIndex, name_list[i]);
                    }
                    model->setReadOnly(true);
                }, nullptr);
            }
        }
    }
    else if (know_what == delete_action)
    {
        if (treeView->selectionModel())
        {
            QModelIndexList selectedList = treeView->getSelections();
            if (!selectedList.isEmpty())
            {
                QList<QUrl> urls;
                for (int i = 0; i < selectedList.count(); ++i)
                {
                    QString this_file_path = model->filePath(proxyModel->mapToSource(selectedList[i]));
                    urls.append(QUrl::fromLocalFile(this_file_path));
                }
                for (const QUrl& url : urls)
                {
                    QString srcPath = url.toLocalFile();
                    if (srcPath.isEmpty())
                    {
                        continue;
                    }
                    QFile::moveToTrash(srcPath);
                }
            }
        }
    }
    else if (know_what == show_info)
    {
        if (treeView->selectionModel())
        {
            QString this_file_path = root_path;
            QString m_process_str = "dde-file-manager -p";
            if (file_open_info_process)
            {
                m_process_str = *file_open_info_process;
            }
            if (!m_process_str.contains("%F"))
            {
                m_process_str += " %F";
            }

            QModelIndexList selectedList = treeView->getSelections();
            QString files_str = "";
            if (!selectedList.isEmpty())
            {
                for (int i = 0; i < selectedList.count(); ++i)
                {
                    QString this_file_path = model->filePath(proxyModel->mapToSource(selectedList[i]));
                    files_str += " ";
                    files_str += File_Control::FilenameForBash(this_file_path);
                }
            }
            else
            {
                files_str += " ";
                files_str += File_Control::FilenameForBash(this_file_path);
            }

            m_process_str.replace("%F", files_str);

            My_Linux_Libs::make_command(root_path, m_process_str);
        }
    }
    else if (know_what == set_dir_path)
    {
        QString filename = QFileDialog::getExistingDirectory(nullptr, tr("获取文件夹"), root_path);
        My_X11_Libs::X11_Raise();
        if (filename.isEmpty() || filename.isNull())
        {
            return;
        }
        goToPath(filename, false, QString());
    }
    else if (know_what == set_icon_size_action)
    {
        if (treeView->isTreeView())
        {
            Single_Int_Dialog::showDialog(nullptr, {"获取数值", "获取大小", "图标大小:", staticMetaObject.className()}, {tr("获取数值"), tr("获取大小"), tr("图标大小:")}, {10, treeView->treeView()->indentation(), 1, 2147483647},
                                          [this](int num)
            {
                treeView->treeView()->setIconSize(QSize(num, num));
                treeView->treeView()->setIndentation(num);
            }, nullptr);
        }
        else
        {
            Two_Int_Dialog::showDialog(nullptr, {"获取数值", "获取大小\n注:网格大小必须大于图标大小", "图标大小:", "网格大小:", staticMetaObject.className()}, {tr("获取数值"), tr("获取大小\n注:网格大小必须大于图标大小"), tr("图标大小:"), tr("网格大小:")}, {4, treeView->tableView()->iconSize().width(), 1, 2147483647}, {4, treeView->tableView()->gridSize().width(), 1, 2147483647},
                                       [this](int num1, int num2)
            {
                treeView->tableView()->setIconSize(QSize(num1, num1));
                treeView->tableView()->setGridSize(QSize(num2, num2));
            }, nullptr);
        }
    }
    else if (know_what == set_view_font_action)
    {
        QFont f = treeView->treeView()->font();
        Double_Font_Dialog::showDialog(nullptr, f, [this](QFont font)
        {
            treeView->treeView()->setFont(font);
            treeView->tableView()->setFont(font);
            apply_fonts();
            set_tree_view_style();
        }, nullptr);
    }
    else if (know_what == set_lineEdit_font_action)
    {
        QFont f = m_lineEdit_font;
        Double_Font_Dialog::showDialog(nullptr, f, [this](QFont new_font)
        {
            m_lineEdit_font = new_font;
            apply_fonts();
        }, nullptr);
    }
    else if (know_what == set_btn_font_action)
    {
        QFont f = m_btn_font;
        Double_Font_Dialog::showDialog(nullptr, f, [this](QFont new_font)
        {
            m_btn_font = new_font;
            apply_fonts();
        }, nullptr);
    }
    else if (know_what == set_header_font_action)
    {
        QFont f = m_header_font;
        Double_Font_Dialog::showDialog(nullptr, f, [this](QFont new_font)
        {
            m_header_font = new_font;
            apply_fonts();
        }, nullptr);
    }
    else if (know_what == set_statusBar_font_action)
    {
        QFont f = m_statusBar_font;
        Double_Font_Dialog::showDialog(nullptr, f, [this](QFont new_font)
        {
            m_statusBar_font = new_font;
            apply_fonts();
        }, nullptr);
    }
    else if (know_what == set_style_menu)
    {
        File_Tree_Style_Dialog::showDialog(nullptr
                                           , hover_color
                                           , select_color
                                           , radius
                                           , first_color
                                           , second_color
                                           , selected_text_color
                                           , header_color
                                           , header_bg_color
                                           , btn_radius
                                           , btn_text_color
                                           , btn_disabled_text_color
                                           , btn_color
                                           , btn_hover_color
                                           , btn_pressed_color
                                           , lineEdit_hover_color
                                           , hover_border
                                           , lineEdit_text_color
                                           , treeView->statusBar_text_color
                                           , treeView->statusBar_radius
                                           , treeView->statusBar_bg_color
                                           , alternate_background_color
                                           , [this](
                                            QColor m_hover_color
                                           ,QColor m_select_color
                                           ,int    m_radius
                                           ,QColor m_first_color
                                           ,QColor m_second_color
                                           ,QColor m_selected_text_color
                                           ,QColor m_header_color
                                           ,QColor m_header_bg_color
                                           ,int    m_btn_radius
                                           ,QColor m_btn_text_color
                                           ,QColor m_btn_disabled_text_color
                                           ,QColor m_btn_color
                                           ,QColor m_btn_hover_color
                                           ,QColor m_btn_pressed_color
                                           ,QColor m_lineEdit_hover_color
                                           ,int    m_hover_border
                                           ,QColor m_lineEdit_text_color
                                           ,QColor m_statusBar_text_color
                                           ,int    m_statusBar_radius
                                           ,QColor m_statusBar_bg_color
                                           ,QColor m_alternate_background_color
                                           )
        {
            hover_color                    = m_hover_color              ;
            select_color                   = m_select_color             ;
            radius                         = m_radius                   ;
            first_color                    = m_first_color              ;
            second_color                   = m_second_color             ;
            selected_text_color            = m_selected_text_color      ;
            header_color                   = m_header_color             ;
            header_bg_color                = m_header_bg_color          ;
            btn_radius                     = m_btn_radius               ;
            btn_text_color                 = m_btn_text_color           ;
            btn_disabled_text_color        = m_btn_disabled_text_color  ;
            btn_color                      = m_btn_color                ;
            btn_hover_color                = m_btn_hover_color          ;
            btn_pressed_color              = m_btn_pressed_color        ;
            lineEdit_hover_color           = m_lineEdit_hover_color     ;
            hover_border                   = m_hover_border             ;
            lineEdit_text_color            = m_lineEdit_text_color      ;
            treeView->statusBar_text_color = m_statusBar_text_color     ;
            treeView->statusBar_radius     = m_statusBar_radius         ;
            treeView->statusBar_bg_color   = m_statusBar_bg_color       ;
            alternate_background_color = m_alternate_background_color;
            update_stylesheet();
        }, nullptr);
    }
    else if (know_what == set_show_status_bar)
    {
        treeView->setStatusBarVisible(set_show_status_bar->isChecked());
        treeView->updateStatusBar();
    }
    else if (know_what == sort_type_name)
    {
        setSort(0, Qt::SortOrder::AscendingOrder);
    }
    else if (know_what == sort_type_size)
    {
        setSort(1, Qt::SortOrder::AscendingOrder);
    }
    else if (know_what == sort_type_file_type)
    {
        setSort(2, Qt::SortOrder::AscendingOrder);
    }
    else if (know_what == sort_type_date)
    {
        setSort(3, Qt::SortOrder::AscendingOrder);
    }
    else if (know_what == sort_type_name_Z)
    {
        setSort(0, Qt::SortOrder::DescendingOrder);
    }
    else if (know_what == sort_type_size_Z)
    {
        setSort(1, Qt::SortOrder::DescendingOrder);
    }
    else if (know_what == sort_type_file_type_Z)
    {
        setSort(2, Qt::SortOrder::DescendingOrder);
    }
    else if (know_what == sort_type_date_Z)
    {
        setSort(3, Qt::SortOrder::DescendingOrder);
    }
    else
    {
        basic_action_func(know_what);
    }
}
void File_Tree::dropEvent(QDropEvent *event)
{
    proposed_action_index = QModelIndex();
    QPoint pos = event->pos() - treeView->pos() - carrier_widget->pos() - this->get_self()->pos() - QPoint(0, 25);
    if (*m_allow_drop && event->mimeData()->hasUrls())
    {
        if (pos.y() <= 0)
        {
            QString filename;
            for (QUrl url : event->mimeData()->urls())
            {
                if (url.isValid())
                {
                    QFileInfo fileinfo(url.path());
                    if (fileinfo.isDir())
                    {
                        filename = url.path();
                        break;
                    }
                }
            }
            if (filename.isNull() || filename.isEmpty())
            {
                return;
            }
            goToPath(filename, false, QString());
        }
        else
        {
            Qt::KeyboardModifiers modifiers = event->keyboardModifiers();
            bool ctrl_pressed = (modifiers & Qt::ControlModifier) != 0;
            bool shift_pressed = (modifiers & Qt::ShiftModifier) != 0;
            bool alt_pressed = (modifiers & Qt::AltModifier) != 0;
            bool is_cut = false;
            bool is_link = false;
            if (!ctrl_pressed && !shift_pressed && !alt_pressed)
            {
                is_cut = (event->source() == this->treeView);
            }
            else if (alt_pressed)
            {
                is_link = true;
            }
            else if (shift_pressed)
            {
                is_cut = true;
            }
            else if (ctrl_pressed)
            {
                is_cut = false;
            }
            QFileInfo to_file_info(root_path);
            QModelIndex proxyIndex = treeView->indexAt(pos);
            if (proxyIndex.isValid())
            {
                QFileInfo file_info(model->filePath(proxyModel->mapToSource(proxyIndex)));
                if (file_info.isDir())
                {
                    to_file_info = file_info;
                }
                else
                {
                    to_file_info = QFileInfo(file_info.dir().path());
                }
            }
            QString targetDir = to_file_info.filePath();
            for (const QUrl &url : event->mimeData()->urls())
            {
                QString srcPath = url.toLocalFile();
                if (srcPath.isEmpty())
                {
                    continue;
                }
                QFileInfo srcInfo(srcPath);
                QString destPath = targetDir + QDir::separator() + srcInfo.fileName();
                if (srcPath == destPath)
                {
                    continue;
                }
                int copy_file_asking = -1;
                if (is_link)
                {
                    File_Control::CreateSymbolicLink(srcPath, destPath, &copy_file_asking);
                }
                else
                {
                    File_Control::Copy_File(srcPath, destPath, is_cut, &copy_file_asking);
                }
                QModelIndex idx = proxyModel->mapFromSource(model->index(destPath));
                if (idx.isValid())
                {
                    model->data(idx, Qt::DisplayRole);
                    treeView->update(idx);
                }
            }
            event->accept();
        }
    }
}
void File_Tree::dragMoveEvent(QDragMoveEvent *event)
{
    proposed_action_index = QModelIndex();
    if (*m_allow_drop && event->mimeData()->hasUrls())
    {
        Qt::DropAction wanted = file_tree_wanted_action(event, event->source() == this->treeView);
        Qt::DropAction action = file_tree_possible_action(event, wanted);
        event->setDropAction(action);
        QPoint pos = event->pos() - treeView->pos() - carrier_widget->pos() - this->get_self()->pos() - QPoint(0, 25);
        proposed_action_index = treeView->indexAt(pos);
        event->accept();
    }
}
void File_Tree::dragEnterEvent(QDragEnterEvent *event)
{
    proposed_action_index = QModelIndex();
    if (*m_allow_drop && event->mimeData()->hasUrls())
    {
        Qt::DropAction wanted = file_tree_wanted_action(event, event->source() == this->treeView);
        Qt::DropAction action = file_tree_possible_action(event, wanted);
        event->setDropAction(action);
        QPoint pos = event->pos() - treeView->pos() - carrier_widget->pos() - this->get_self()->pos() - QPoint(0, 25);
        proposed_action_index = treeView->indexAt(pos);
        event->accept();
    }
}
void File_Tree::dragLeaveEvent(QDragLeaveEvent *event)
{
    proposed_action_index = QModelIndex();
    (void) event;
}
void File_Tree::wheelEvent(QWheelEvent *event)
{
    if (treeView == View_Wrapper::catch_ptr)
    {
        event->accept();
    }
}
void File_Tree::save(QSettings *settings)
{
    Basic_Widget::save(settings);
    settings->setValue("root_path", root_path);

    for (int i = 0; i < 4; ++i)
    {
        if (treeView->treeView()->columnWidth(i) != 150) settings->setValue("column_width" + QString::number(i), treeView->treeView()->columnWidth(i));
        settings->setValue("header_visual_index" + QString::number(i), treeView->treeView()->header()->logicalIndex(i));
    }

    if (proxyModel->m_sortColumn != 0) settings->setValue("sort_section", proxyModel->m_sortColumn);//logical
    if (proxyModel->m_sortOrder != Qt::SortOrder::AscendingOrder) settings->setValue("sort_order", proxyModel->m_sortOrder == Qt::SortOrder::AscendingOrder);//兼容双逻辑,tree,table同时储存

    int sort_type = -1;
    if (proxyModel->m_sortColumn < 2)
    {
        sort_type = 3 * (proxyModel->m_sortOrder != Qt::SortOrder::AscendingOrder) + proxyModel->m_sortColumn;
    }
    else if (proxyModel->m_sortColumn == 3)
    {
        sort_type = 3 * (proxyModel->m_sortOrder != Qt::SortOrder::AscendingOrder) + 2;
    }
    else
    {
        sort_type = proxyModel->m_sortOrder == Qt::SortOrder::AscendingOrder ? 5 : 6;
    }

    if (sort_type != -1) settings->setValue("sort_type", sort_type);

    if (treeView->treeView()->indentation() != 24) settings->setValue("indentation", treeView->treeView()->indentation());

    if (treeView->tableView()->iconSize().width() != 64) settings->setValue("icon_size", treeView->tableView()->iconSize().width());
    settings->setValue("grid_width", treeView->tableView()->gridSize().width());
    settings->setValue("grid_height", treeView->tableView()->gridSize().height());

    settings->setValue("text_font", treeView->treeView()->font());
    settings->setValue("lineEdit_font", m_lineEdit_font);
    settings->setValue("btn_font", m_btn_font);
    settings->setValue("header_font", m_header_font);
    settings->setValue("statusBar_font", m_statusBar_font);

    if (single_press_mode_action->isChecked() != false) settings->setValue("single_press_mode", single_press_mode_action->isChecked());
    if (show_hidden_action->isChecked() != false) settings->setValue("show_hidden_action", show_hidden_action->isChecked());
    if (set_show_status_bar->isChecked() != false) settings->setValue("set_show_status_bar", set_show_status_bar->isChecked());
    if (preview_file_action->isChecked() != false) settings->setValue("preview_file_action", preview_file_action->isChecked());



    if (hover_color.rgba() != QColor(227, 242, 253, 255).rgba()) settings->setValue("hover_color", hover_color.rgba());
    if (select_color.rgba() != QColor(0, 170, 255, 255).rgba()) settings->setValue("select_color", select_color.rgba());
    if (alternate_background_color.rgba() != QColor(0, 0, 0, 15).rgba()) settings->setValue("alternate_background_color", alternate_background_color.rgba());
    if (radius != 10) settings->setValue("treeview_radius", radius);

    if (first_color             .rgba() != QColor(0, 0, 0)         .rgba()) settings->setValue("tree_view_STY_first_color", first_color             .rgba());
    if (second_color            .rgba() != QColor(60, 60, 60)      .rgba()) settings->setValue("tree_view_STY_second_color", second_color            .rgba());
    if (selected_text_color     .rgba() != QColor(255, 255, 255)   .rgba()) settings->setValue("tree_view_STY_selected_text_color", selected_text_color     .rgba());
    if (header_color            .rgba() != QColor(230, 230, 230)   .rgba()) settings->setValue("tree_view_STY_header_color", header_color            .rgba());
    if (header_bg_color         .rgba() != QColor(60, 60, 60, 200) .rgba()) settings->setValue("tree_view_STY_header_bg_color", header_bg_color         .rgba());
    if (btn_radius != 10) settings->setValue("tree_view_STY_btn_radius", btn_radius);
    if (btn_text_color          .rgba() != QColor(0, 0, 0)         .rgba()) settings->setValue("tree_view_STY_btn_text_color", btn_text_color          .rgba());
    if (btn_disabled_text_color .rgba() != QColor(120, 120, 120)   .rgba()) settings->setValue("tree_view_STY_btn_disabled_text_color", btn_disabled_text_color .rgba());
    if (btn_color               .rgba() != QColor(0, 0, 0, 25)     .rgba()) settings->setValue("tree_view_STY_btn_color", btn_color               .rgba());
    if (btn_hover_color         .rgba() != QColor(0, 0, 0, 50)     .rgba()) settings->setValue("tree_view_STY_btn_hover_color", btn_hover_color         .rgba());
    if (btn_pressed_color       .rgba() != QColor(0, 0, 0, 25)     .rgba()) settings->setValue("tree_view_STY_btn_pressed_color", btn_pressed_color       .rgba());
    if (lineEdit_hover_color    .rgba() != QColor(0, 170, 255, 255).rgba()) settings->setValue("tree_view_STY_lineEdit_hover_color", lineEdit_hover_color    .rgba());
    if (hover_border != 1) settings->setValue("tree_view_STY_hover_border", hover_border);
    if (lineEdit_text_color     .rgba() != QColor(40, 40, 40)      .rgba()) settings->setValue("tree_view_STY_lineEdit_text_color", lineEdit_text_color     .rgba());

    if (treeView->statusBar_text_color .rgba() != QColor(50, 50, 50, 255).rgba()) settings->setValue("statusBar_text_color", treeView->statusBar_text_color .rgba());
    if (treeView->statusBar_radius != 7) settings->setValue("statusBar_radius", treeView->statusBar_radius);
    if (treeView->statusBar_bg_color   .rgba() != QColor(240,240,240,150).rgba()) settings->setValue("statusBar_bg_color", treeView->statusBar_bg_color   .rgba());



    treeView->p_save(settings);
    m_dialog->p_save_no_text(settings, treeView->isTreeView() ? "file_tree_dialog_" : "file_table_dialog_");
    preview_file_widget->save(settings, treeView->isTreeView() ? "file_tree_preview_" : "file_table_preview_");
}
void File_Tree::load(QSettings *settings)
{
    Basic_Widget::load(settings);
    root_path = settings->value("root_path", QDir::rootPath()).toString();
    treeView->setRootIndex(proxyModel->mapFromSource(model->index(root_path)));

    QList<int> savedOrder = {};
    for (int i = 0; i < 4; ++i)
    {
        savedOrder << settings->value("header_visual_index" + QString::number(i), i).toInt();
    }
    if (savedOrder.size() != treeView->treeView()->header()->count())
    {
        return;
    }
    bool oldBlock = treeView->treeView()->header()->blockSignals(true);
    for (int targetVisual = 0; targetVisual < savedOrder.size(); ++targetVisual)
    {
        int expectedLogical = savedOrder[targetVisual];
        int currentVisual = treeView->treeView()->header()->visualIndex(expectedLogical);
        if (currentVisual != targetVisual)
        {
            treeView->treeView()->header()->moveSection(currentVisual, targetVisual);
        }
    }
    treeView->treeView()->header()->blockSignals(oldBlock);

    for (int i = 0; i < 4; ++i)
    {
        treeView->treeView()->setColumnWidth(i, settings->value("column_width" + QString::number(i), 150).toInt());
    }

    int indentation_num = settings->value("indentation", 24).toInt();
    treeView->treeView()->setIconSize(QSize(indentation_num, indentation_num));
    treeView->treeView()->setIndentation(indentation_num);

    int iconSize = settings->value("icon_size", 64).toInt();
    int gw = settings->value("grid_width", iconSize + 32).toInt();
    int gh = settings->value("grid_height", iconSize + 32).toInt();
    treeView->tableView()->setIconSize(QSize(iconSize, iconSize));
    treeView->tableView()->setGridSize(QSize(gw, gh));

    QFont s_font = settings->value("text_font", QFontDatabase::systemFont(QFontDatabase::FixedFont)).value<QFont>();
    treeView->treeView()->setFont(s_font);
    treeView->tableView()->setFont(s_font);

    QFont default_ctrl_font = s_font;
    default_ctrl_font.setPixelSize(15);
    m_lineEdit_font = settings->value("lineEdit_font", default_ctrl_font).value<QFont>();
    m_btn_font = settings->value("btn_font", default_ctrl_font).value<QFont>();
    m_header_font = settings->value("header_font", default_ctrl_font).value<QFont>();
    m_statusBar_font = settings->value("statusBar_font", default_ctrl_font).value<QFont>();


    bool single_press_mode = settings->value("single_press_mode", false).toBool();
    single_press_mode_action->setChecked(single_press_mode);
    show_hidden_action->setChecked(settings->value("show_hidden_action", false).toBool());
    proxyModel->setShowHidden(show_hidden_action->isChecked());

    if (use_treeView)
    {
        setSort(settings->value("sort_section", 0).toInt(), settings->value("sort_order", true).toBool() ? Qt::SortOrder::AscendingOrder : Qt::SortOrder::DescendingOrder);
    }
    else
    {
        int sort_type = settings->value("sort_type", -1).toInt();
        switch (sort_type)
        {
        case 0:
        default:
        {
            setSort(0, Qt::SortOrder::AscendingOrder);
            break;
        }
        case 1:
        {
            setSort(1, Qt::SortOrder::AscendingOrder);
            break;
        }
        case 2:
        {
            setSort(3, Qt::SortOrder::AscendingOrder);
            break;
        }
        case 3:
        {
            setSort(0, Qt::SortOrder::DescendingOrder);
            break;
        }
        case 4:
        {
            setSort(1, Qt::SortOrder::DescendingOrder);
            break;
        }
        case 5:
        {
            setSort(3, Qt::SortOrder::DescendingOrder);
            break;
        }
        }
    }

    set_show_status_bar->setChecked(settings->value("set_show_status_bar", false).toBool());
    treeView->setStatusBarVisible(set_show_status_bar->isChecked());



    hover_color                    = QColor::fromRgba(settings->value("hover_color", QColor(227, 242, 253, 255).rgba()).toUInt());
    select_color                   = QColor::fromRgba(settings->value("select_color", QColor(0, 170, 255, 255).rgba()).toUInt());
    alternate_background_color     = QColor::fromRgba(settings->value("alternate_background_color", QColor(0, 0, 0, 15).rgba()).toUInt());
    radius                         = settings->value("treeview_radius", 10).toInt();

    first_color                    = QColor::fromRgba(settings->value("tree_view_STY_first_color"             , QColor(0, 0, 0)         .rgba())     .toUInt());
    second_color                   = QColor::fromRgba(settings->value("tree_view_STY_second_color"            , QColor(60, 60, 60)      .rgba())     .toUInt());
    selected_text_color            = QColor::fromRgba(settings->value("tree_view_STY_selected_text_color"     , QColor(255, 255, 255)   .rgba())     .toUInt());
    header_color                   = QColor::fromRgba(settings->value("tree_view_STY_header_color"            , QColor(230, 230, 230)   .rgba())     .toUInt());
    header_bg_color                = QColor::fromRgba(settings->value("tree_view_STY_header_bg_color"         , QColor(60, 60, 60, 200) .rgba())     .toUInt());
    btn_radius                     =                  settings->value("tree_view_STY_btn_radius"              , 10                             )     .toInt();
    btn_text_color                 = QColor::fromRgba(settings->value("tree_view_STY_btn_text_color"          , QColor(0, 0, 0)         .rgba())     .toUInt());
    btn_disabled_text_color        = QColor::fromRgba(settings->value("tree_view_STY_btn_disabled_text_color" , QColor(120, 120, 120)   .rgba())     .toUInt());
    btn_color                      = QColor::fromRgba(settings->value("tree_view_STY_btn_color"               , QColor(0, 0, 0, 25)     .rgba())     .toUInt());
    btn_hover_color                = QColor::fromRgba(settings->value("tree_view_STY_btn_hover_color"         , QColor(0, 0, 0, 50)     .rgba())     .toUInt());
    btn_pressed_color              = QColor::fromRgba(settings->value("tree_view_STY_btn_pressed_color"       , QColor(0, 0, 0, 25)     .rgba())     .toUInt());
    lineEdit_hover_color           = QColor::fromRgba(settings->value("tree_view_STY_lineEdit_hover_color"    , QColor(0, 170, 255, 255).rgba())     .toUInt());
    hover_border                   =                  settings->value("tree_view_STY_hover_border"            , 1                              )     .toInt();
    lineEdit_text_color            = QColor::fromRgba(settings->value("tree_view_STY_lineEdit_text_color"     , QColor(40, 40, 40)      .rgba())     .toUInt());

    treeView->statusBar_text_color = QColor::fromRgba(settings->value("statusBar_text_color"    , QColor(50, 50, 50, 255).rgba()).toUInt());
    treeView->statusBar_radius     =                  settings->value("statusBar_radius"        , 7                             ).toInt();
    treeView->statusBar_bg_color   = QColor::fromRgba(settings->value("statusBar_bg_color"      , QColor(240,240,240,150).rgba()).toUInt());



    update_stylesheet();

    apply_fonts();

    treeView->p_load(settings);
    m_dialog->p_load_no_text(settings, use_treeView ? "file_tree_dialog_" : "file_table_dialog_");
    preview_file_action->setChecked(settings->value("preview_file_action", false).toBool());
    
    preview_file_widget->set_now_page(now_page);
    preview_file_widget->set_desktop_number(desktop_number);
    preview_file_widget->set_basic_list(basic_list);
    
    // 如果当前 parent 为空，或者已经在别的窗口里，重新找地方附着
    if (preview_file_widget->parentWidget() == nullptr)
    {
        preview_file_widget->setParent(this->parentWidget());
    }
    preview_file_widget->load(settings, use_treeView ? "file_tree_preview_" : "file_table_preview_");
    preview_file_widget->updatePreview({}, root_path, true);

    treeView->updateStatusBar();

    m_history.clear();
    m_historyIndex = -1;

    HistoryItem current;
    current.path = root_path;
    current.searchPattern = QString();
    m_history << current;
    m_historyIndex = 0;
    updateNavButtons();

    treeView->treeView()->setHeaderHidden(false);
}
void File_Tree::apply_fonts()
{
    btnUp->setFont(m_btn_font);
    btnBack->setFont(m_btn_font);
    btnForward->setFont(m_btn_font);
    search_edit->setFont(m_lineEdit_font);
    deeply_search_button->setFont(m_btn_font);
    flat_search_button->setFont(m_btn_font);
    treeView->treeView()->header()->setFont(m_header_font);
    treeView->set_statusBar_font(m_statusBar_font);
    treeView->treeView()->setHeaderHidden(false);
    treeView->treeView()->header()->updateGeometry();
}
void File_Tree::layout_widgets()
{
    QSize size = get_self()->size();
    carrier_widget->resize(size - QSize(20, 20));
    const int top = 5;
    const int height = 40;
    const int spacing = 5;
    int x = 0;

    btnUp->setGeometry(x, top, 40, height);
    x += 40 + spacing;
    btnBack->setGeometry(x, top, 40, height);
    x += 40 + spacing;
    btnForward->setGeometry(x, top, 40, height);
    x += 40 + spacing;

    int rightWidth = 70 + spacing + 70 + spacing + 40 + spacing + 40;
    int rightX = carrier_widget->width() - rightWidth;

    flat_search_button->setGeometry(rightX, top, 70, height);
    rightX += 70 + spacing;
    deeply_search_button->setGeometry(rightX, top, 70, height);
    rightX += 70 + spacing;
    btnTreeView->setGeometry(rightX, top, 40, height);
    rightX += 40 + spacing;
    btnTableView->setGeometry(rightX, top, 40, height);

    int searchLeft = x;
    int searchRight = flat_search_button->x() - spacing;
    search_edit->setGeometry(searchLeft, top, searchRight - searchLeft, height);

    // treeView 是 carrier_widget 的子控件: 按 carrier 实际宽高满铺, 顶部让出工具栏
    const int tree_top = 50;
    treeView->setGeometry(0, tree_top,
                          carrier_widget->width(),
                          qMax(0, carrier_widget->height() - tree_top));

    int lastCol = treeView->treeView()->header()->count() - 1;
    if (lastCol > 0)
    {
        int usedWidth = 0;
        for (int i = 0; i < lastCol; ++i)
        {
            usedWidth += treeView->treeView()->header()->sectionSize(i);
        }
        int remain = treeView->treeView()->viewport()->width() - usedWidth;
        if (remain > 0)
        {
            treeView->treeView()->header()->resizeSection(lastCol, remain);
        }
    }
}
void File_Tree::resizeEvent(QResizeEvent *event)
{
    Basic_Widget::resizeEvent(event);
    layout_widgets();
}
bool File_Tree::is_TreeView()
{
    return treeView ? treeView->isTreeView() : true;
}
void File_Tree::set_geometry_host(Carrier_Geometry_Host *host)
{
    Basic_Widget::set_geometry_host(host);
    if (host == nullptr || preview_file_widget == nullptr)
    {
        return;
    }
    int page = 0;
    if (now_page != nullptr)
    {
        page = *now_page;
    }
    host->register_widget(preview_file_widget, page);
}
void File_Tree::update_style(QColor  *m_theme_color,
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
    preview_file_widget->update_style(m_theme_color,
                                      m_theme_background_color,
                                      m_theme_text_color,
                                      m_select_text_color,
                                      m_disabled_text_color,
                                      m_checked_icon_path,
                                      m_checked_and_selected_icon_path,
                                      m_radius,
                                      m_icon_size,
                                      m_separator_color,
                                      m_min_width,
                                      m_on_blurring_type,
                                      m_text_font,
                                      m_menu_outline_color,
                                      m_menu_outline_width,
                                      m_blur_radius,
                                      m_highlight_color
                                      );
}
