#include "zip_treeview.h"
#include <QScrollBar>
#include <cmath>
#include <QMimeDatabase>
#include <QWheelEvent>
#include <QGuiApplication>
#include <QDateTime>
#include <QHeaderView>
#include <QFontDatabase>
#include <QApplication>
#include <QMimeData>
#include <QDrag>
#include <QClipboard>

#include "core/tools/trans/trans_sender.h"

#include "core/dialog/file_tree_style_dialog.h"

#include "core/dialog/double_font_dialog.h"
#include "core/dialog/single_int_dialog.h"
#include "core/module/treeview/my_header_view.h"

#include <QtConcurrent/QtConcurrent>

#include "core/libraryload/archive_loader.h"

Zip_TreeView * Zip_TreeView::catch_ptr;

//辅助函数,自动补全目录
static void injectMissingDirEntries(QList<Paths_File_Info> &paths)
{
    QSet<QString> existingDirs;   // 原始 path 中已经存在的目录（不带尾部 /）
    QSet<QString> neededDirs;     // 所有出现过的中间目录（不带尾部 /）

    for (const Paths_File_Info &info : qAsConst(paths))
    {
        QString p = info.name;
        bool isFolder = p.endsWith('/');
        QString clean = isFolder ? p.left(p.size() - 1) : p;
        if (clean.isEmpty()) continue;

        if (isFolder) existingDirs.insert(clean);

        // 把每一级祖先都记下来：a/b/c/d.dll -> a, a/b, a/b/c
        QStringList parts = clean.split('/', Qt::SkipEmptyParts);
        for (int i = 1; i < parts.size(); ++i)
        {
            neededDirs.insert(parts.mid(0, i).join('/'));
        }
    }

    // 补齐缺失的目录条目（保持 "xxx/" 结尾的约定）
    QList<Paths_File_Info> injected;
    for (const QString &dir : qAsConst(neededDirs))
    {
        if (!existingDirs.contains(dir))
        {
            Paths_File_Info fi;
            fi.name   = dir + "/";
            fi.date   = "";
            fi.time   = "";
            fi.length = "0";
            injected.append(fi);
        }
    }

    if (!injected.isEmpty())
    {
        paths.append(injected);
    }
}
//将路径列表构建为QStandardItemModel
void Zip_TreeView::buildTreeModelFromPaths(Zip_View_Model *model, const QList<Paths_File_Info> &paths)
{
    if (!model)
    {
        return;
    }
    model->clearLoadedPaths();
    model->beginResetModel();
    model->clear();
    model->setHorizontalHeaderLabels(QStringList() << tr("名称") << tr("大小") << tr("类型") << tr("修改日期"));

    QStandardItem *root = model->invisibleRootItem();

    for (const Paths_File_Info &info : paths)
    {
        QString stdPath = info.name;
        if (stdPath.endsWith('/'))
        {
            stdPath.chop(1);
        }
        if (stdPath.isEmpty())
        {
            continue;
        }
        QStringList parts = stdPath.split('/', Qt::SkipEmptyParts);
        if (parts.isEmpty())
        {
            continue;
        }

        //只构建顶层节点
        if (parts.size() != 1)
        {
            continue;
        }

        bool isFolder = info.name.endsWith('/');
        QString namePart = parts[0];
        QStandardItem *item = new QStandardItem(namePart);
        QStandardItem *sizeItem = new QStandardItem;
        QStandardItem *typeItem = new QStandardItem;
        QStandardItem *timeItem = new QStandardItem;

        if (isFolder)
        {
            item->setIcon(QIcon::fromTheme("folder"));
            sizeItem->setText(tr("文件夹"));
            typeItem->setText(tr("文件夹"));
        }
        else
        {
            QMimeDatabase mimeDb;
            QMimeType mimeType = mimeDb.mimeTypeForFile(info.name);
            QString iconName = mimeType.iconName();
            QIcon icon = QIcon::fromTheme(iconName);
            if (icon.isNull())
            {
                iconName = mimeType.genericIconName();
                icon = QIcon::fromTheme(iconName);
            }
            if (icon.isNull()) iconName = "unknown";
            item->setIcon(QIcon::fromTheme(iconName));
            sizeItem->setText(Paths_File_Info::formatSize(info.length.toLongLong()));
            QString suffix = info.name.split(".").last();
            if (suffix.isEmpty() || info.name == suffix)
            {
                typeItem->setText(tr("文件"));
            }
            else
            {
                typeItem->setText(suffix + " " + tr("文件"));
            }
        }
        timeItem->setText(QDateTime::fromString(info.date + " " + info.time, "yyyy-MM-dd hh:mm").toString(Qt::LocalDate));

        item->setData(QList<QVariant>() << "name" << isFolder << info.name << info.length.toLongLong(), Qt::UserRole);
        sizeItem->setData(QList<QVariant>() << "size" << info.length.toLongLong() << isFolder, Qt::UserRole);
        typeItem->setData(QList<QVariant>() << "type" << isFolder, Qt::UserRole);
        timeItem->setData(QList<QVariant>() << "date" << QDateTime::fromString(info.date + " " + info.time, "yyyy-MM-dd hh:mm"), Qt::UserRole);

        root->appendRow({item, sizeItem, typeItem, timeItem});
    }
    model->endResetModel();
}
void Zip_TreeView::buildFlatModelFromPaths(Zip_View_Model *model, const QList<Paths_File_Info> &paths)
{
    if (!model)
    {
        return;
    }
    model->beginResetModel();
    model->clear();
    model->setHorizontalHeaderLabels(QStringList() << tr("名称") << tr("大小") << tr("类型") << tr("修改日期"));

    QStandardItem *root = model->invisibleRootItem();
    for (const Paths_File_Info &info : paths)
    {
        QString stdPath = info.name;
        if (stdPath.endsWith('/'))
        {
            stdPath.chop(1);
        }
        if (stdPath.isEmpty())
        {
            continue;
        }

        bool isFolder = info.name.endsWith('/');

        QStringList parts = stdPath.split('/', Qt::SkipEmptyParts);

        if (parts.count() <= 1)//忽略zip名
        {
            continue;
        }

        QString namePart = parts.last();

        QStandardItem *item = new QStandardItem(namePart);
        QStandardItem *sizeItem = new QStandardItem;
        QStandardItem *typeItem = new QStandardItem;
        QStandardItem *timeItem = new QStandardItem;

        if (isFolder)
        {
            item->setIcon(QIcon::fromTheme("folder"));
        }
        else
        {
            QMimeDatabase mimeDb;
            QMimeType mimeType = mimeDb.mimeTypeForFile(info.name);
            QString iconName = mimeType.iconName();
            QIcon icon = QIcon::fromTheme(iconName);
            if (icon.isNull())
            {
                iconName = mimeType.genericIconName();
                icon = QIcon::fromTheme(iconName);
            }
            if (icon.isNull())
            {
                iconName = "unknown";
            }
            item->setIcon(QIcon::fromTheme(iconName));
        }

        if (isFolder)
        {
            sizeItem->setText(tr("文件夹"));
            typeItem->setText(tr("文件夹"));
        }
        else
        {
            sizeItem->setText(Paths_File_Info::formatSize(info.length.toLongLong()));
            QString suffix = info.name.split(".").last();
            if (suffix.isEmpty() || info.name == suffix)
            {
                typeItem->setText(tr("文件"));
            }
            else
            {
                typeItem->setText(suffix + " " + tr("文件"));
            }
        }
        timeItem->setText(QDateTime::fromString(info.date + " " + info.time, "yyyy-MM-dd hh:mm").toString(Qt::LocalDate));


        item->setData(QList<QVariant>() << "name" << isFolder << info.name << info.length.toLongLong(), Qt::UserRole);
        sizeItem->setData(QList<QVariant>() << "size" << info.length.toLongLong() << isFolder, Qt::UserRole);
        typeItem->setData(QList<QVariant>() << "type" << isFolder, Qt::UserRole);
        timeItem->setData(QList<QVariant>() << "date" << QDateTime::fromString(info.date + " " + info.time, "yyyy-MM-dd hh:mm"), Qt::UserRole);

        root->appendRow({item, sizeItem, typeItem, timeItem});
    }
    model->endResetModel();
}

void Zip_TreeView::refreshTreeModel(Zip_View_Model *model, const QList<Paths_File_Info> &paths)
{
    if (!model) return;

    model->beginResetModel();
    model->clear();

    buildTreeModelFromPaths(model, paths);

    model->endResetModel();
}
void Zip_TreeView::refreshFlatModel(Zip_View_Model *model, const QList<Paths_File_Info> &paths)
{
    if (!model)
    {
        return;
    }
    buildFlatModelFromPaths(model, paths);
}
void Zip_TreeView::load(QSettings *settings, QString Token)
{
    column_width1 = settings->value(Token + "column_width1", 150).toInt();
    column_width2 = settings->value(Token + "column_width2", 150).toInt();
    column_width3 = settings->value(Token + "column_width3", 150).toInt();
    column_width4 = settings->value(Token + "column_width4", 150).toInt();
    header_visual_index1 = settings->value(Token + "header_visual_index1", 0).toInt();
    header_visual_index2 = settings->value(Token + "header_visual_index2", 1).toInt();
    header_visual_index3 = settings->value(Token + "header_visual_index3", 2).toInt();
    header_visual_index4 = settings->value(Token + "header_visual_index4", 3).toInt();
    sort_section = settings->value(Token + "sort_section", 0).toInt();
    sort_order = settings->value(Token + "sort_order", true).toBool();

    int indentation_num = settings->value(Token + "indentation", 24).toInt();
    this->setIconSize(QSize(indentation_num, indentation_num));
    this->setIndentation(indentation_num);
    this->setFont(settings->value(Token + "text_font", QFontDatabase::systemFont(QFontDatabase::FixedFont)).value<QFont>());

    QFont default_ctrl_font = this->font();
    default_ctrl_font.setPixelSize(15);
    m_lineEdit_font = settings->value(Token + "lineEdit_font", default_ctrl_font).value<QFont>();
    m_btn_font = settings->value(Token + "btn_font", default_ctrl_font).value<QFont>();
    m_header_font = settings->value(Token + "header_font", default_ctrl_font).value<QFont>();
    m_statusBar_font = settings->value(Token + "statusBar_font", default_ctrl_font).value<QFont>();

    set_show_status_bar->setChecked(settings->value(Token + "set_show_status_bar", false).toBool());
    this->m_statusBar->setVisible(set_show_status_bar->isChecked());

    bool single_press_mode = settings->value(Token + "single_press_mode", false).toBool();
    single_press_mode_action->setChecked(single_press_mode);


    hover_color                    = QColor::fromRgba(settings->value(Token + "hover_color"                           , QColor(227, 242, 253, 255).rgba()).toUInt());
    select_color                   = QColor::fromRgba(settings->value(Token + "select_color"                          , QColor(0, 170, 255, 255)  .rgba()).toUInt());
    alternate_background_color     = QColor::fromRgba(settings->value(Token + "alternate_background_color"            , QColor(0, 0, 0, 15)       .rgba()).toUInt());
    radius                         =                  settings->value(Token + "treeview_radius"                       , 10                               ).toInt();

    first_color                    = QColor::fromRgba(settings->value(Token + "zip_view_STY_first_color"             , QColor(0, 0, 0)           .rgba()).toUInt());
    second_color                   = QColor::fromRgba(settings->value(Token + "zip_view_STY_second_color"            , QColor(60, 60, 60)        .rgba()).toUInt());
    selected_text_color            = QColor::fromRgba(settings->value(Token + "zip_view_STY_selected_text_color"     , QColor(255, 255, 255)     .rgba()).toUInt());
    header_color                   = QColor::fromRgba(settings->value(Token + "zip_view_STY_header_color"            , QColor(230, 230, 230)     .rgba()).toUInt());
    header_bg_color                = QColor::fromRgba(settings->value(Token + "zip_view_STY_header_bg_color"         , QColor(60, 60, 60, 200)   .rgba()).toUInt());
    btn_radius                     =                  settings->value(Token + "zip_view_STY_btn_radius"              , 10                               ).toInt();
    btn_text_color                 = QColor::fromRgba(settings->value(Token + "zip_view_STY_btn_text_color"          , QColor(0, 0, 0)           .rgba()).toUInt());
    btn_disabled_text_color        = QColor::fromRgba(settings->value(Token + "zip_view_STY_btn_disabled_text_color" , QColor(120, 120, 120)     .rgba()).toUInt());
    btn_color                      = QColor::fromRgba(settings->value(Token + "zip_view_STY_btn_color"               , QColor(0, 0, 0, 25)       .rgba()).toUInt());
    btn_hover_color                = QColor::fromRgba(settings->value(Token + "zip_view_STY_btn_hover_color"         , QColor(0, 0, 0, 50)       .rgba()).toUInt());
    btn_pressed_color              = QColor::fromRgba(settings->value(Token + "zip_view_STY_btn_pressed_color"       , QColor(0, 0, 0, 25)       .rgba()).toUInt());
    lineEdit_hover_color           = QColor::fromRgba(settings->value(Token + "zip_view_STY_lineEdit_hover_color"    , QColor(0, 170, 255, 255)  .rgba()).toUInt());
    hover_border                   =                  settings->value(Token + "zip_view_STY_hover_border"            , 1                                ).toInt();
    lineEdit_text_color            = QColor::fromRgba(settings->value(Token + "zip_view_STY_lineEdit_text_color"     , QColor(40, 40, 40)        .rgba()).toUInt());

    statusBar_text_color           = QColor::fromRgba(settings->value(Token + "statusBar_text_color"                  , QColor(50, 50, 50, 255)   .rgba()).toUInt());
    statusBar_radius               =                  settings->value(Token + "statusBar_radius"                      , 7                                ).toInt();
    statusBar_bg_color             = QColor::fromRgba(settings->value(Token + "statusBar_bg_color"                    , QColor(240,240,240,150)   .rgba()).toUInt());



    statusBar_text_color = QColor::fromRgba(settings->value(Token + "statusBar_text_color", QColor(50, 50, 50, 255).rgba()).toUInt());

    update_stylesheet();

    apply_fonts();

    updateStatusBar();
}
void Zip_TreeView::apply_fonts()
{
    lineEdit_ptr->setFont(m_lineEdit_font);
    flat_search_button->setFont(m_btn_font);
    deeply_search_button->setFont(m_btn_font);
    this->header()->setFont(m_header_font);
    this->statusLabel->setFont(m_statusBar_font);
    setHeaderHidden(false);
    this->header()->updateGeometry();
}
void Zip_TreeView::save(QSettings *settings, QString Token)
{
    if (m_model)
    {
        column_width1 = this->columnWidth(0);
        column_width2 = this->columnWidth(1);
        column_width3 = this->columnWidth(2);
        column_width4 = this->columnWidth(3);

        header_visual_index1 = this->header()->logicalIndex(0);
        header_visual_index2 = this->header()->logicalIndex(1);
        header_visual_index3 = this->header()->logicalIndex(2);
        header_visual_index4 = this->header()->logicalIndex(3);

        sort_section = this->header()->sortIndicatorSection();

        sort_order = this->header()->sortIndicatorOrder() == Qt::SortOrder::AscendingOrder;
    }
    if (column_width1 != 150) settings->setValue(Token + "column_width1", column_width1);
    if (column_width2 != 150) settings->setValue(Token + "column_width2", column_width2);
    if (column_width3 != 150) settings->setValue(Token + "column_width3", column_width3);
    if (column_width4 != 150) settings->setValue(Token + "column_width4", column_width4);
    if (header_visual_index1 != 0) settings->setValue(Token + "header_visual_index1", header_visual_index1);
    if (header_visual_index2 != 1) settings->setValue(Token + "header_visual_index2", header_visual_index2);
    if (header_visual_index3 != 2) settings->setValue(Token + "header_visual_index3", header_visual_index3);
    if (header_visual_index4 != 3) settings->setValue(Token + "header_visual_index4", header_visual_index4);
    if (sort_section != 0) settings->setValue(Token + "sort_section", sort_section);
    if (sort_order != true) settings->setValue(Token + "sort_order", sort_order);
    settings->setValue(Token + "text_font", font());
    settings->setValue(Token + "lineEdit_font", m_lineEdit_font);
    settings->setValue(Token + "btn_font", m_btn_font);
    settings->setValue(Token + "header_font", m_header_font);
    settings->setValue(Token + "statusBar_font", m_statusBar_font);
    if (indentation() != 24) settings->setValue(Token + "indentation", indentation());
    if (set_show_status_bar->isChecked() != false) settings->setValue(Token + "set_show_status_bar", set_show_status_bar->isChecked());

    if (single_press_mode_action->isChecked() != false) settings->setValue(Token + "single_press_mode", single_press_mode_action->isChecked());


    if (hover_color.rgba() != QColor(227, 242, 253, 255).rgba()) settings->setValue(Token + "hover_color", hover_color.rgba());
    if (select_color.rgba() != QColor(0, 170, 255, 255)  .rgba()) settings->setValue(Token + "select_color", select_color.rgba());
    if (alternate_background_color.rgba() != QColor(0, 0, 0, 15)       .rgba()) settings->setValue(Token + "alternate_background_color", alternate_background_color.rgba());
    if (radius != 10) settings->setValue(Token + "treeview_radius", radius);

    if (first_color             .rgba() != QColor(0, 0, 0)           .rgba()) settings->setValue(Token + "zip_view_STY_first_color", first_color             .rgba());
    if (second_color            .rgba() != QColor(60, 60, 60)        .rgba()) settings->setValue(Token + "zip_view_STY_second_color", second_color            .rgba());
    if (selected_text_color     .rgba() != QColor(255, 255, 255)     .rgba()) settings->setValue(Token + "zip_view_STY_selected_text_color", selected_text_color     .rgba());
    if (header_color            .rgba() != QColor(230, 230, 230)     .rgba()) settings->setValue(Token + "zip_view_STY_header_color", header_color            .rgba());
    if (header_bg_color         .rgba() != QColor(60, 60, 60, 200)   .rgba()) settings->setValue(Token + "zip_view_STY_header_bg_color", header_bg_color         .rgba());
    if (btn_radius != 10) settings->setValue(Token + "zip_view_STY_btn_radius", btn_radius);
    if (btn_text_color          .rgba() != QColor(0, 0, 0)           .rgba()) settings->setValue(Token + "zip_view_STY_btn_text_color", btn_text_color          .rgba());
    if (btn_disabled_text_color .rgba() != QColor(120, 120, 120)     .rgba()) settings->setValue(Token + "zip_view_STY_btn_disabled_text_color", btn_disabled_text_color .rgba());
    if (btn_color               .rgba() != QColor(0, 0, 0, 25)       .rgba()) settings->setValue(Token + "zip_view_STY_btn_color", btn_color               .rgba());
    if (btn_hover_color         .rgba() != QColor(0, 0, 0, 50)       .rgba()) settings->setValue(Token + "zip_view_STY_btn_hover_color", btn_hover_color         .rgba());
    if (btn_pressed_color       .rgba() != QColor(0, 0, 0, 25)       .rgba()) settings->setValue(Token + "zip_view_STY_btn_pressed_color", btn_pressed_color       .rgba());
    if (lineEdit_hover_color    .rgba() != QColor(0, 170, 255, 255)  .rgba()) settings->setValue(Token + "zip_view_STY_lineEdit_hover_color", lineEdit_hover_color    .rgba());
    if (hover_border != 1) settings->setValue(Token + "zip_view_STY_hover_border", hover_border);
    if (lineEdit_text_color     .rgba() != QColor(40, 40, 40)        .rgba()) settings->setValue(Token + "zip_view_STY_lineEdit_text_color", lineEdit_text_color     .rgba());

    if (statusBar_text_color .rgba() != QColor(50, 50, 50, 255).rgba()) settings->setValue(Token + "statusBar_text_color", statusBar_text_color .rgba());
    if (statusBar_radius != 7) settings->setValue(Token + "statusBar_radius", statusBar_radius);
    if (statusBar_bg_color   .rgba() != QColor(240,240,240,150)   .rgba()) settings->setValue(Token + "statusBar_bg_color", statusBar_bg_color   .rgba());
}

void Zip_TreeView::setSearchPattern(const QString &pattern, int type)
{
    if (proxyModel)
    {
        proxyModel->setSearchPattern(pattern, type);
    }
}
Zip_TreeView::Zip_TreeView(QWidget *parent, QLineEdit *m_lineEdit_ptr, QPushButton *m_flat_search_button, QPushButton *m_deeply_search_button)
    : QTreeView(parent)
    , lineEdit_ptr(m_lineEdit_ptr)
    , parent_ptr(parent)
    ,flat_search_button(m_flat_search_button)
    ,deeply_search_button(m_deeply_search_button)
{
    setHeaderHidden(false);
    setSelectionBehavior(QAbstractItemView::SelectRows);

    // 自绘 QHeaderView: 完全接管表头绘制, 替代默认样式
    this->setHeader(new My_Header_View(
        Qt::Horizontal,
        this,
        &header_color,
        &header_bg_color,
        &first_color,
        &second_color,
        &select_color,
        &hover_color,
        &alternate_background_color,
        &radius));

    this->setMouseTracking(true);
    this->viewport()->setMouseTracking(true);

    this->setLayoutDirection(Qt::LeftToRight);
    this->setSelectionMode(QAbstractItemView::SelectionMode::ExtendedSelection);
    this->setItemDelegate(my_delegate);
    this->verticalScrollBar()->setStyleSheet("QScrollBar:vertical{border:none;background:rgba(0,0,0,0);width:8px;margin:0px0px0px0px;}"
                                                 "QScrollBar::handle:vertical{background:rgba(0,0,0,75);border-radius:4px;min-height:20px;}"
                                                 "QScrollBar::handle:vertical:hover{background:rgba(0,0,0,125);}"
                                                 "QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0px;}"
                                                 "QScrollBar::add-page:vertical,QScrollBar::sub-page:vertical{background:none;}");
    this->horizontalScrollBar()->setStyleSheet("QScrollBar:horizontal{border:none;background:rgba(0,0,0,0);height:8px;margin:0px0px0px0px;}"
                                                   "QScrollBar::handle:horizontal{background:rgba(0,0,0,75);border-radius:4px;min-width:20px;}"
                                                   "QScrollBar::handle:horizontal:hover{background:rgba(0,0,0,125);}"
                                                   "QScrollBar::add-line:horizontal,QScrollBar::sub-line:horizontal{width:0px;}"
                                                   "QScrollBar::add-page:horizontal,QScrollBar::sub-page:horizontal{background:none;}");

    update_stylesheet();

    setIconSize(QSize(24, 24));
    QFont default_ctrl_font = this->font();
    default_ctrl_font.setPixelSize(15);
    m_lineEdit_font = default_ctrl_font;
    m_btn_font = default_ctrl_font;
    m_header_font = default_ctrl_font;
    m_statusBar_font = default_ctrl_font;
    setIndentation(24);

    this->setAnimated(true);
    this->setSortingEnabled(true);

    this->setEditTriggers(QTreeView::EditTrigger::NoEditTriggers);//不许动

    this->m_statusBar->setFixedHeight(24);
    this->m_statusBar->hide();
    this->updateStatusBar_style();
    this->m_statusBar->setSizeGripEnabled(false);
    this->statusLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    this->m_statusBar->addPermanentWidget(this->statusLabel, 1);
    this->updateStatusBar();

    apply_fonts();

    setMenu();

    proxyModel->setFilterKeyColumn(0);
    proxyModel->setFilterCaseSensitivity(Qt::CaseInsensitive);

    shortcut_copy_name_action->setShortcut(QKeySequence::Copy);
    shortcut_copy_name_action->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    connect(shortcut_copy_name_action, &QAction::triggered, this, [=]
    {
        if (this->selectionModel() && this == Zip_TreeView::catch_ptr)
        {
            QModelIndexList selectedList = this->selectionModel()->selectedRows(0);
            if (!selectedList.isEmpty())
            {
                QString res = "";
                for (int i = 0; i < selectedList.count(); ++i)
                {
                    if (!res.isEmpty()) res += "\n";
                    res += selectedList[i].data(Qt::UserRole).toList()[2].toString();
                }
                QMimeData *mimeData = new QMimeData;
                mimeData->setText(res);
                QApplication::clipboard()->setMimeData(mimeData, QClipboard::Mode::Clipboard);
            }
        }
    });
    shortcut_enter->setShortcut(Qt::Key_Return);
    shortcut_enter->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    connect(shortcut_enter, &QAction::triggered, this, [=]
    {
        if (selectionModel() && this == Zip_TreeView::catch_ptr)
        {
            Pressed(true);
        }
    });
    shortcut_cut_action->setShortcut(QKeySequence::Cut);
    shortcut_cut_action->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    connect(shortcut_cut_action, &QAction::triggered, this, [=]
    {
        if (this->selectionModel() && this == Zip_TreeView::catch_ptr)
        {
            QModelIndexList selectedList = this->selectionModel()->selectedRows(0);
            if (!selectedList.isEmpty())
            {
                QString res = "";
                for (int i = 0; i < selectedList.count(); ++i)
                {
                    if (!res.isEmpty()) res += "\n";
                    res += selectedList[i].data(Qt::UserRole).toList()[2].toString();
                }
                QMimeData *mimeData = new QMimeData;
                mimeData->setText(res);
                QApplication::clipboard()->setMimeData(mimeData, QClipboard::Mode::Clipboard);
            }
        }
    });
    this->addAction(shortcut_copy_name_action);
    this->addAction(shortcut_enter);
    this->addAction(shortcut_cut_action);

    connect(header(), &QHeaderView::sortIndicatorChanged, this, [this](int column, Qt::SortOrder order)
    {
        this->setSort(column, order);
    });

    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, [=]
    {
        if (m_model)
        {
            m_model->setHorizontalHeaderLabels(QStringList() << tr("名称") << tr("大小") << tr("类型") << tr("修改日期"));
        }
        if (m_tempModel)
        {
            m_tempModel->setHorizontalHeaderLabels(QStringList() << tr("名称") << tr("大小") << tr("类型") << tr("修改日期"));
        }
    });

    connect(this, &QTreeView::clicked, this, [=]
    {
        if (single_press_mode_action->isChecked())
        {
            Pressed();
        }
    });
    connect(this, &QTreeView::doubleClicked, this, [=]
    {
        if (!single_press_mode_action->isChecked())
        {
            Pressed(false);
        }
    });
}
void Zip_TreeView::Pressed(bool from_key)
{
    if (selectionModel() && !(QApplication::keyboardModifiers() & Qt::ControlModifier || QApplication::keyboardModifiers() & Qt::ShiftModifier))
    {
        QModelIndexList selectedList = selectionModel()->selectedRows(0);
        if (!selectedList.isEmpty())
        {
            for (int i = 0; i < selectedList.count(); ++i)
            {
                if (m_model->hasChildren(proxyModel->mapToSource(selectedList[i])))
                {
                    if (single_press_mode_action->isChecked() || from_key)
                    {
                        if (isExpanded(selectedList[i]))
                        {
                            setExpanded(selectedList[i], false);
                        }
                        else
                        {
                            expand(selectedList[i]);
                        }
                    }
                    return;
                }
            }
        }
    }
}
void Zip_TreeView::update_stylesheet()
{
    parent_ptr->setStyleSheet(QString("QWidget{background:rgba(0,0,0,0);color:rgba(%1,%2,%3,%4)}")
                              .arg(header_color.red()).arg(header_color.green()).arg(header_color.blue()).arg(header_color.alpha())
                              );

    lineEdit_ptr->setStyleSheet(QString("QLineEdit{border: 0px solid rgba(%1,%2,%3,%4);border-radius:%6px %6px;background:rgba(%11,%12,%13,%14);color:rgba(%7,%8,%9,%10)}"
                                        "QLineEdit:hover{border: %5px solid rgba(%1,%2,%3,%4)}")
                                .arg(lineEdit_hover_color.red()).arg(lineEdit_hover_color.green()).arg(lineEdit_hover_color.blue()).arg(lineEdit_hover_color.alpha())
                                .arg(hover_border)
                                .arg(btn_radius)
                                .arg(lineEdit_text_color.red()).arg(lineEdit_text_color.green()).arg(lineEdit_text_color.blue()).arg(lineEdit_text_color.alpha())
                                .arg(btn_color.red()).arg(btn_color.green()).arg(btn_color.blue()).arg(btn_color.alpha())
                                );

    flat_search_button->setStyleSheet(QString("QPushButton{border-radius:%1px %1px;background:rgba(%2,%3,%4,%5);color:rgba(%14,%15,%16,%17)}"
                                              "QPushButton:hover{border-radius:%1px %1px;background:rgba(%6,%7,%8,%9)}"
                                              "QPushButton:pressed{border-radius:%1px %1px;background:rgba(%10,%11,%12,%13)}")
                                      .arg(btn_radius)
                                      .arg(btn_color.red()).arg(btn_color.green()).arg(btn_color.blue()).arg(btn_color.alpha())
                                      .arg(btn_hover_color.red()).arg(btn_hover_color.green()).arg(btn_hover_color.blue()).arg(btn_hover_color.alpha())
                                      .arg(btn_pressed_color.red()).arg(btn_pressed_color.green()).arg(btn_pressed_color.blue()).arg(btn_pressed_color.alpha())
                                      .arg(btn_text_color.red()).arg(btn_text_color.green()).arg(btn_text_color.blue()).arg(btn_text_color.alpha())
                                      );
    deeply_search_button->setStyleSheet(flat_search_button->styleSheet());

    set_tree_view_style();
    updateStatusBar_style();
    if (header() != nullptr)
    {
        header()->update();
    }
}
void Zip_TreeView::set_tree_view_style()
{
    setStyleSheet(QString("QTreeView{background:rgba(255,255,255,0);color:rgba(%7,%8,%9,%10);selection-background-color:rgba(0,0,0,0);}"
                          "QTreeView::item:first{color:rgba(%11,%12,%13,%14)}"
                          "QTreeView::item:selected{color:rgba(%15,%16,%17,%18);border: 0px solid rgba(255,255,255,0)}"
                          "QToolTip {color: rgba(%7,%8,%9,%10); background: rgba(%1,%2,%3,175);font-family: '%4';font-size: %5pt;font-weight: %6;}")
                  .arg(hover_color.red()).arg(hover_color.green()).arg(hover_color.blue())
                  .arg(font().family()).arg(font().pointSize()).arg(font().weight())
                  .arg(second_color.red()).arg(second_color.green()).arg(second_color.blue()).arg(second_color.alpha())
                  .arg(first_color.red()).arg(first_color.green()).arg(first_color.blue()).arg(first_color.alpha())
                  .arg(selected_text_color.red()).arg(selected_text_color.green()).arg(selected_text_color.blue()).arg(selected_text_color.alpha())
                  );
}
Zip_TreeView::~Zip_TreeView()
{
    if (m_watcher)
    {
        m_cancelCalculation = true;
        m_watcher->cancel();
    }
    if (menu)
    {
        menu->deleteLater();
        menu = nullptr;
    }
}
void Zip_TreeView::setupTar(const QFileInfo &info)
{
    clear();
    m_currentArchivePath = info.absoluteFilePath();
    startArchiveListing(info);
}
void Zip_TreeView::clear()
{
    onListingCanceled();
    if (m_model)
    {
        column_width1 = this->columnWidth(0);
        column_width2 = this->columnWidth(1);
        column_width3 = this->columnWidth(2);
        column_width4 = this->columnWidth(3);

        header_visual_index1 = this->header()->logicalIndex(0);
        header_visual_index2 = this->header()->logicalIndex(1);
        header_visual_index3 = this->header()->logicalIndex(2);
        header_visual_index4 = this->header()->logicalIndex(3);

        sort_section = this->header()->sortIndicatorSection();

        sort_order = this->header()->sortIndicatorOrder() == Qt::SortOrder::AscendingOrder;

        if (selectionModel())
        {
            disconnect(this->selectionModel(), &QItemSelectionModel::selectionChanged, this, nullptr);
            disconnect(this->selectionModel(), &QItemSelectionModel::currentChanged, this, nullptr);
        }
        delete m_model;
        m_model = nullptr;
        setModel(nullptr);
    }

    if (m_tempModel)
    {
        delete m_tempModel;
        m_tempModel = nullptr;
    }
}
void Zip_TreeView::startArchiveListing(const QFileInfo &info)
{
    if (m_isLoading)
    {
        return;
    }

    if (!m_watcher)
    {
        m_watcher = new QFutureWatcher<QList<Paths_File_Info>>(this);
        connect(m_watcher, &QFutureWatcher<QList<Paths_File_Info>>::finished, this, &Zip_TreeView::onListingFinished);
    }

    m_cancelCalculation = false;

    QString filePath = info.absoluteFilePath();

    QFuture<QList<Paths_File_Info>> future = QtConcurrent::run([this, filePath]() -> QList<Paths_File_Info>
    {
        QList<Paths_File_Info> paths;


        auto loader = Archive_Loader::instance();
        if (!loader->isLoaded())
        {
            // 若加载失败，返回空列表（或可记录错误）
            return paths;
        }

        struct archive *a = loader->archive_read_new();
        if (!a)
        {
            return paths;
        }

        loader->archive_read_support_filter_all(a);
        loader->archive_read_support_format_all(a);

        QByteArray pathUtf8 = filePath.toUtf8();
        if (loader->archive_read_open_filename(a, pathUtf8.constData(), 10240) != ARCHIVE_OK)
        {
            loader->archive_read_free(a);
            return paths;
        }

        struct archive_entry *entry;
        while (loader->archive_read_next_header(a, &entry) == ARCHIVE_OK)
        {
            if (m_cancelCalculation.load())
            {
                break;
            }

            const char *name = loader->archive_entry_pathname(entry);
            if (name)
            {
                int64_t size = loader->archive_entry_size(entry);
                time_t mtime = loader->archive_entry_mtime(entry);
                QDateTime dt = QDateTime::fromSecsSinceEpoch(mtime);
                paths.append(Paths_File_Info{
                    QString::fromUtf8(name),
                    dt.toString("yyyy-MM-dd"),
                    dt.toString("hh:mm"),
                    QString::number(size)
                });
            }
            loader->archive_read_data_skip(a);
        }

        loader->archive_read_close(a);
        loader->archive_read_free(a);
        return paths;
    }
    );

    m_watcher->setFuture(future);
    m_isLoading = true;
}
void Zip_TreeView::onListingFinished()
{
    m_isLoading = false;
    if (m_cancelCalculation)
    {
        return;
    }
    QList<Paths_File_Info> paths = m_watcher->result();

    if (!paths.isEmpty())
    {
        buildTreeModel(paths);
        emit loadingFinished(true);
    }
    else
    {
        emit loadingFinished(false);
    }
}
void Zip_TreeView::onListingCanceled()
{
    m_cancelCalculation = true;

    if (m_watcher)
    {
        m_watcher->cancel();
    }
}
void Zip_TreeView::setMenu()
{
    menu->addAction(copy_name_action);
    menu->addSeparator();
    set_show_status_bar->setCheckable(true);
    set_show_status_bar->setChecked(false);
    menu->addAction(set_show_status_bar);
    single_press_mode_action->setCheckable(true);
    single_press_mode_action->setChecked(false);
    menu->addAction(single_press_mode_action);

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
    menu->addMenu(sort_type_menu);

    menu->addSeparator();
    menu->addAction(set_icon_size_action);
    set_font_menu->addAction(set_view_font_action);
    set_font_menu->addAction(set_lineEdit_font_action);
    set_font_menu->addAction(set_btn_font_action);
    set_font_menu->addAction(set_header_font_action);
    set_font_menu->addAction(set_statusBar_font_action);
    menu->addMenu(set_font_menu);
    menu->addAction(set_style_action);
}
void Zip_TreeView::setSort(int column, Qt::SortOrder order)
{
    sort_type_name        ->setChecked(column == 0 && order == Qt::SortOrder::AscendingOrder );
    sort_type_size        ->setChecked(column == 1 && order == Qt::SortOrder::AscendingOrder );
    sort_type_file_type   ->setChecked(column == 2 && order == Qt::SortOrder::AscendingOrder );
    sort_type_date        ->setChecked(column == 3 && order == Qt::SortOrder::AscendingOrder );
    sort_type_name_Z      ->setChecked(column == 0 && order == Qt::SortOrder::DescendingOrder);
    sort_type_size_Z      ->setChecked(column == 1 && order == Qt::SortOrder::DescendingOrder);
    sort_type_file_type_Z ->setChecked(column == 2 && order == Qt::SortOrder::DescendingOrder);
    sort_type_date_Z      ->setChecked(column == 3 && order == Qt::SortOrder::DescendingOrder);
    if (header()->sortIndicatorSection() != column || header()->sortIndicatorOrder() != order)
    {
        header()->setSortIndicator(column, order);
    }
    proxyModel->sort(column, order);
}
void Zip_TreeView::buildTreeModel(const QList<Paths_File_Info> &paths)
{
    if (m_model)
    {
        if (selectionModel())
        {
            disconnect(this->selectionModel(), &QItemSelectionModel::selectionChanged, this, nullptr);
            disconnect(this->selectionModel(), &QItemSelectionModel::currentChanged, this, nullptr);
        }
        m_model->deleteLater();
        m_model = nullptr;
    }
    if (m_tempModel)
    {
        delete m_tempModel;
        m_tempModel = nullptr;
    }
    m_model = new Zip_View_Model(this);

    save_info_list = paths;
    injectMissingDirEntries(save_info_list);//godot的.tpz文件被解码后不带目录,需要自行补充
    m_model->setFullPathList(&save_info_list);

    buildTreeModelFromPaths(m_model, save_info_list);
    proxyModel->setSourceModel(m_model);
    setModel(proxyModel);

    if (selectionModel())
    {
        connect(this->selectionModel(), &QItemSelectionModel::selectionChanged, this, [=]
        {
            this->updateStatusBar();
        });
        connect(this->selectionModel(), &QItemSelectionModel::currentChanged, this, [=]
        {
            this->updateStatusBar();
        });
    }

    QList<int> savedOrder = {};
    savedOrder << header_visual_index1 << header_visual_index2 << header_visual_index3 << header_visual_index4;
    bool oldBlock = this->header()->blockSignals(true);
    for (int targetVisual = 0; targetVisual < savedOrder.size(); ++targetVisual)
    {
        int expectedLogical = savedOrder[targetVisual];
        int currentVisual = this->header()->visualIndex(expectedLogical);
        if (currentVisual != targetVisual)
        {
            this->header()->moveSection(currentVisual, targetVisual);
        }
    }
    this->header()->blockSignals(oldBlock);

    this->setColumnWidth(0, column_width1);
    this->setColumnWidth(1, column_width2);
    this->setColumnWidth(2, column_width3);
    this->setColumnWidth(3, column_width4);

    this->header()->setSortIndicator(sort_section, sort_order ? Qt::SortOrder::AscendingOrder : Qt::SortOrder::DescendingOrder);

    expandToDepth(0);
    updateStatusBar();

    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, [=]
    {
        if (m_model) refreshTreeModel(m_model, save_info_list);

        if (m_tempModel)
        {
            QList<Paths_File_Info> filtered;
            for (const auto& info : getSaveInfoList())
            {
                if (info.name.contains(search_text, Qt::CaseInsensitive))
                {
                    filtered << info;
                }
            }
            refreshFlatModel(m_tempModel, filtered);
        }
    });
}
void Zip_TreeView::wheelEvent(QWheelEvent *event)
{
    if (QGuiApplication::queryKeyboardModifiers() & Qt::ControlModifier)
    {
        if (event->angleDelta().y() != 0)
        {
            int angle = event->angleDelta().ry();
            if (angle < 0)
            {
                if (this->indentation() > 4 && this->font().pointSize() > 4)
                {
                    this->setIndentation(this->indentation() - 4);
                    this->setIconSize(this->iconSize() - QSize(4, 4));
                    QFont new_font = this->font();
                    new_font.setPointSize(new_font.pointSize() - 4);
                    this->setFont(new_font);
                }
            }
            else
            {
                this->setIndentation(this->indentation() + 4);
                this->setIconSize(this->iconSize() + QSize(4, 4));
                QFont new_font = this->font();
                new_font.setPointSize(new_font.pointSize() + 4);
                this->setFont(new_font);
            }
        }
    }
    QTreeView::wheelEvent(event);
}
void Zip_TreeView::contextMenuEvent(QContextMenuEvent *event)
{
    QAction *know_what = menu->exec(mapToGlobal(event->pos()));
    if (know_what == copy_name_action)
    {
        if (this->selectionModel())
        {
            QModelIndexList selectedList = this->selectionModel()->selectedRows(0);
            if (!selectedList.isEmpty())
            {
                QString res = "";
                for (int i = 0; i < selectedList.count(); ++i)
                {
                    if (!res.isEmpty()) res += "\n";
                    res += selectedList[i].data(Qt::UserRole).toList()[2].toString();
                }
                QMimeData *mimeData = new QMimeData;
                mimeData->setText(res);
                QApplication::clipboard()->setMimeData(mimeData, QClipboard::Mode::Clipboard);
            }
        }
    }
    else if (know_what == set_icon_size_action)
    {
        Single_Int_Dialog::showDialog(nullptr, {"获取数值", "获取图标大小", "大小:", staticMetaObject.className()}, {tr("获取数值"), tr("获取图标大小"), tr("大小:")},
        {10, this->indentation(), 1, 2147483647}, [this](int num)
        {
            this->setIconSize(QSize(num, num));
            this->setIndentation(num);
        }, nullptr);
    }
    else if (know_what == set_view_font_action)
    {
        QFont f = this->font();
        Double_Font_Dialog::showDialog(nullptr, f, [this](QFont new_font)
        {
            this->setFont(new_font);
            apply_fonts();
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
    else if (know_what == set_show_status_bar)
    {
        this->m_statusBar->setVisible(set_show_status_bar->isChecked());
        this->updateStatusBar();
    }
    else if (know_what == set_style_action)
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
                                           , statusBar_text_color
                                           , statusBar_radius
                                           , statusBar_bg_color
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
            statusBar_text_color = m_statusBar_text_color     ;
            statusBar_radius     = m_statusBar_radius         ;
            statusBar_bg_color   = m_statusBar_bg_color       ;
            alternate_background_color = m_alternate_background_color;
            update_stylesheet();
        }, nullptr);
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
}
void Zip_TreeView_Carrier::update_statusBar()
{
    m_zip_treeview->updateStatusBar();
}
Zip_TreeView_Carrier::Zip_TreeView_Carrier(QWidget *parent)
    :QWidget(parent)
{
    this->setMouseTracking(true);
    show();
    m_zip_treeview->setColumnWidth(0, 230);
    hide();
    m_searchEdit->setPlaceholderText(tr("搜索"));

    m_searchEdit->setFixedHeight(40);
    m_searchEdit->addAction(m_searchImgAction, QLineEdit::LeadingPosition);
    connect(m_searchDelAction, &QAction::triggered, this, [=]()
    {
        m_searchEdit->clear();
    });


    connect(m_searchEdit, &QLineEdit::textChanged, this, [=](const QString &text)
    {
        if (m_buttonSearchMode)
        {
            if (text.isEmpty())
            {
                m_buttonSearchMode = false;
                m_zip_treeview->restoreOriginalModel();
                m_searchEdit->removeAction(m_searchDelAction);
                m_zip_treeview->expandToDepth(0);
            }
            return;
        }

        m_zip_treeview->setSearchPattern(text, 0);
        if (text.isEmpty())
        {
            m_searchEdit->removeAction(m_searchDelAction);
        }
        else
        {
            m_searchEdit->addAction(m_searchDelAction, QLineEdit::TrailingPosition);
        }
        m_zip_treeview->expandToDepth(0);
    });

    connect(flat_search_button, &QPushButton::pressed, this, [=]()
    {
        QString searchText = m_searchEdit->text();
        if (searchText.isEmpty())
        {
            if (m_buttonSearchMode)
            {
                m_buttonSearchMode = false;
                m_zip_treeview->restoreOriginalModel();
            }
            return;
        }
        m_buttonSearchMode = true;
        m_zip_treeview->setSearchPattern(QString(), 2);
        QList<Paths_File_Info> filtered;
        for (const auto &info : m_zip_treeview->getSaveInfoList())
        {
            if (info.name.contains(searchText, Qt::CaseInsensitive))
            {
                filtered << info;
            }
        }
        Zip_View_Model* newModel = new Zip_View_Model(this);
        Zip_TreeView::buildFlatModelFromPaths(newModel, filtered);
        m_zip_treeview->setTemporaryModel(newModel);
    });

    connect(deeply_search_button, &QPushButton::pressed, this, [=]()
    {
        QString text = m_searchEdit->text();
        if (text.isEmpty())
        {
            return;
        }
        m_buttonSearchMode = false;
        m_zip_treeview->setSearchPattern(text, 1);
        m_zip_treeview->restoreOriginalModel();
        if (m_zip_treeview->selectionModel())
        {
            m_zip_treeview->selectionModel()->clear();
        }
        m_zip_treeview->expandToDepth(0);
    });


    m_zip_treeview->show();
    connect(m_zip_treeview, &Zip_TreeView::loadingFinished, this, [=](bool success)
    {
        emit loadingFinished(success);
    });
    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, [=]
    {
        m_searchEdit->setPlaceholderText(tr("搜索"));
    });
}
void Zip_TreeView_Carrier::setupTar(const QFileInfo &info)
{
    if (m_searchEdit)
    {
        m_searchEdit->clear();
        m_searchEdit->setEnabled(true);
    }
    m_zip_treeview->setupTar(info);
}
void Zip_TreeView_Carrier::clear()
{
    if (m_searchEdit)
    {
        m_searchEdit->clear();
        m_searchEdit->setEnabled(false);
    }
    m_zip_treeview->clear();
}
void Zip_TreeView_Carrier::load(QSettings *settings, QString Token)
{
    m_zip_treeview->load(settings, Token);
}
void Zip_TreeView_Carrier::save(QSettings *settings, QString Token)
{
    m_zip_treeview->save(settings, Token);
}
Zip_TreeView_Carrier::~Zip_TreeView_Carrier()
{
    disconnect();
}
void Zip_TreeView_Carrier::wheelEvent(QWheelEvent *event)
{
    if (m_zip_treeview == Zip_TreeView::catch_ptr)
    {
        event->accept();
        //全部都吃掉
    }
}
void Zip_TreeView_Carrier::resizeEvent(QResizeEvent *)
{
    int btnWidth = 70;
    int spacing = 10;
    int totalBtnWidth = btnWidth * 2 + spacing;
    m_searchEdit->setGeometry(5, 5, width() - 10 - totalBtnWidth - 10, 40);
    flat_search_button->setGeometry(width() - 10 - btnWidth - spacing - btnWidth, 5, btnWidth, 40);
    deeply_search_button->setGeometry(width() - 10 - btnWidth, 5, btnWidth, 40);
    int top = m_searchEdit ? m_searchEdit->y() + m_searchEdit->height() + 5 : 5;
    m_zip_treeview->setGeometry(5, top, width() - 10, height() - top - 5);

    int lastCol = m_zip_treeview->header()->count() - 1;
    if (lastCol > 0)
    {
        int usedWidth = 0;
        for (int i = 0; i < lastCol; ++i)
        {
            usedWidth += m_zip_treeview->header()->sectionSize(i);
        }
        int remain = m_zip_treeview->viewport()->width() - usedWidth;
        if (remain > 0)
        {
            m_zip_treeview->header()->resizeSection(lastCol, remain);
        }
    }
}
void Zip_TreeView::mousePressEvent(QMouseEvent *event)
{
    if (!indexAt(event->pos()).isValid() && !(QApplication::keyboardModifiers() & Qt::ControlModifier || QApplication::keyboardModifiers() & Qt::ShiftModifier))
    {
        if (selectionModel()) this->selectionModel()->clear();
    }
    QTreeView::mousePressEvent(event);
    if (event->button() == Qt::LeftButton)
    {
        if (indexAt(event->pos()) != indexAt(event->pos() + QPoint(0, 3)) || indexAt(event->pos()) != indexAt(event->pos() - QPoint(0, 3))|| (selectionModel() && selectionModel()->selectedRows(0).isEmpty()) || (QApplication::keyboardModifiers() & Qt::ControlModifier || QApplication::keyboardModifiers() & Qt::ShiftModifier))
        {
            setup_rubber = true;
            origin_pos = event->pos();
            m_rubberBand->setGeometry(QRect(origin_pos + QPoint(0, this->header()->height()), QSize()));
            m_rubberBand->show();
        }
        else
        {
            setup_rubber = false;
            m_rubberBand->hide();
        }
    }
}
void Zip_TreeView::mouseReleaseEvent(QMouseEvent *event)
{
    QTreeView::mouseReleaseEvent(event);
    if (event->button() == Qt::LeftButton && setup_rubber)
    {
        setup_rubber = false;
        m_rubberBand->hide();
    }
}
bool Zip_TreeView::yIntersects(const QRect &r1, const QRect &r2)
{
    return !(r1.bottom() < r2.top() || r2.bottom() < r1.top());
}
void Zip_TreeView::mouseMoveEvent(QMouseEvent *event)
{
    if (event->buttons() & Qt::LeftButton && selectionModel())
    {
        if (setup_rubber && m_rubberBand->isVisible())
        {
            QRect rect = QRect(origin_pos + QPoint(0, this->header()->height()), event->pos() + QPoint(0, this->header()->height())).normalized();
            m_rubberBand->setGeometry(rect);
            QTreeView::mouseMoveEvent(event);
            QModelIndexList select_list = this->selectionModel()->selectedRows(0);
            if (select_list.count() == 1)
            {
                QRect item_rect = visualRect(select_list[0]);
                item_rect.translate(0, this->header()->height());
                if (!Zip_TreeView::yIntersects(item_rect, m_rubberBand->geometry()))
                {
                    this->selectionModel()->clear();
                }
            }
        }
        else
        {
            QModelIndexList selectedList = selectionModel()->selectedRows(0);
            if (!selectedList.isEmpty())
            {
                QString res = "";
                for (int i = 0; i < selectedList.count(); ++i)
                {
                    if (!res.isEmpty()) res += "\n";
                    res += selectedList[i].data(Qt::UserRole).toList()[2].toString();
                }
                QMimeData *mimeData = new QMimeData;
                mimeData->setText(res);
                QDrag *drag = new QDrag(this);
                drag->setMimeData(mimeData);
                drag->setPixmap(QIcon::fromTheme("text-x-generic").pixmap(50, 50));
                drag->setHotSpot(QPoint(25,25));
                drag->exec(Qt::MoveAction | Qt::CopyAction, Qt::CopyAction);
            }
        }
    }
    QWidget::mouseMoveEvent(event);//不喜欢QTreeView自实现的移动
}
void Zip_TreeView::enterEvent(QEvent *event)
{
    Zip_TreeView::catch_ptr = this;
    QWidget::enterEvent(event);
}
void Zip_TreeView::resizeEvent(QResizeEvent *event)
{
    QTreeView::resizeEvent(event);
    updateStatusBar();
    if (m_statusBar->isVisible())
    {
        m_statusBar->setGeometry(0, height() - m_statusBar->height(), width(), m_statusBar->height());
    }
}
QList<Paths_File_Info> Zip_TreeView::getSaveInfoList() const
{
    return save_info_list;
}
void Zip_TreeView::setTemporaryModel(Zip_View_Model *model)
{
    if (m_tempModel)
    {
        delete m_tempModel;
        m_tempModel = nullptr;
    }
    m_tempModel = model;
    proxyModel->setSourceModel(model);
}
void Zip_TreeView::restoreOriginalModel()
{
    if (m_tempModel)
    {
        delete m_tempModel;
        m_tempModel = nullptr;
    }
    if (m_model)
    {
        proxyModel->setSourceModel(m_model);
        proxyModel->setFilterFixedString(QString());
    }
}
void Zip_TreeView::updateStatusBar_style()
{
    m_statusBar->setStyleSheet(QString("QStatusBar{background:rgba(%6,%7,%8,%9); color:rgba(%1,%2,%3,%4); border-radius: %5px %5px;}")
                               .arg(statusBar_text_color.red()).arg(statusBar_text_color.green()).arg(statusBar_text_color.blue()).arg(statusBar_text_color.alpha())
                               .arg(statusBar_radius)
                               .arg(statusBar_bg_color.red()).arg(statusBar_bg_color.green()).arg(statusBar_bg_color.blue()).arg(statusBar_bg_color.alpha())
                               );

    statusLabel->setStyleSheet(QString("QLabel{background:rgba(0,0,0,0); color:rgba(%1,%2,%3,%4);}").arg(statusBar_text_color.red()).arg(statusBar_text_color.green()).arg(statusBar_text_color.blue()).arg(statusBar_text_color.alpha()));
}
void Zip_TreeView::updateStatusBar()
{
    QMargins margin = viewportMargins();
    margin.setBottom(m_statusBar->height() * m_statusBar->isVisible());
    m_statusBar->setGeometry(0, height() - m_statusBar->height(), width(), m_statusBar->height());
    this->setViewportMargins(margin);
    if (!m_statusBar->isVisible())
    {
        return;
    }
    if (!selectionModel()) return;
    QModelIndexList selected = selectionModel()->selectedRows(0);
    int dir_num = 0;
    int file_num = 0;
    qint64 file_size = 0;
    for (int i = 0; i < selected.count(); ++i)
    {
        if (selected[i].data(Qt::UserRole).toList()[1].toBool())
        {
            ++dir_num;
        }
        else
        {
            ++file_num;
            file_size += selected[i].data(Qt::UserRole).toList()[3].toLongLong();
        }
    }
    statusLabel->setText(QString(tr("选择: 文件%1个(%2); 文件夹%3个")).arg(file_num).arg(Paths_File_Info::formatSize(file_size)).arg(dir_num));
}
