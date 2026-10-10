#include "setting_widget.h"
#include "core/nostylecontrol/no_style_combobox.h"
#include "core/tools/my_x11_libs.h"
#include "core/tools/trans/trans_sender.h"
#include <QLineEdit>
#include <QFileDialog>
#include <QResizeEvent>
#include <QMimeData>
#include <QMimeDatabase>
#include "core/dialog/single_int_dialog.h"

Setting_Widget::Setting_Widget(QWidget *parent)
    : QWidget(parent)
{
    this->setAcceptDrops(true);
    this->setMinimumSize(600, 300);
    setWindowTitle(tr("壁纸设置"));

    table_widget->setColumnCount(16);
    table_widget->setHorizontalHeaderLabels({
        tr("ID"), tr("名称"), tr("壁纸类型"), tr("显示方式(插件专用)"),
        tr("路径"), tr("缩放方式"), tr("居中"), tr("鼠标效果"),
        tr("鼠标效果宽度系数"), tr("鼠标效果高度系数"),
        tr("X轴偏移量"), tr("Y轴偏移量"), tr("抗锯齿"),
        tr("鼠标控制类型"), tr("自定宽"), tr("自定高")
    });
    table_widget->setAlternatingRowColors(true);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(5, 5, 5, 5);
    mainLayout->setSpacing(5);

    mainLayout->addWidget(table_widget, 1);

    QHBoxLayout *row1 = new QHBoxLayout;
    row1->addWidget(load_img_button);
    row1->addWidget(load_video_button);
    row1->addWidget(load_plugin_button);
    row1->addWidget(plugin_settings_button);
    row1->addStretch(1);
    row1->addWidget(new_button);
    row1->addWidget(delete_button);
    mainLayout->addLayout(row1);

    QHBoxLayout *row2 = new QHBoxLayout;
    row2->addWidget(choose_id_text);
    row2->addWidget(choose_id_box);
    row2->addWidget(set_file_button);
    row2->addStretch(1);
    row2->addWidget(load_button);
    row2->addWidget(sort_button);
    row2->addWidget(update_button);
    mainLayout->addLayout(row2);

    resize(600, 380);

    connect(update_button, &QPushButton::pressed, this, &Setting_Widget::List_Update);
    connect(sort_button, &QPushButton::pressed, this, [=]()
    {
        path_list.clear();
        for (int i = 0; i < id_box_list.count(); ++i)
        {
            path_list << Ext_Path_Info_V_0_0_1(
                static_cast<uint>(id_box_list[i]->value()),
                name_box_list[i]->text(),
                !image_box_list[i]->currentIndex(),
                wallpaper_type_box_list[i]->currentIndex(),
                path_box_list[i]->text(),
                static_cast<Scale_Type>(scale_box_list[i]->currentIndex()),
                !center_box_list[i]->currentIndex(),
                !mouse_effect_box_list[i]->currentIndex(),
                mouse_width_box_list[i]->value(),
                mouse_height_box_list[i]->value(),
                delta_x_box_list[i]->value(),
                delta_y_box_list[i]->value(),
                !on_Antialiasing_box_list[i]->currentIndex(),
                static_cast<Mouse_Control_Type>(mouse_control_type_box_list[i]->currentIndex()),
                wallpaper_width_box_list[i]->value(),
                wallpaper_height_box_list[i]->value()
            );
        }
        path_list.Sort();
        int id_number = id_box_list.count();
        for (int i = 0; i < id_number; ++i)
        {
            id_box_list[i]->setValue(static_cast<int>(path_list[i].id));
            name_box_list[i]->setText(path_list[i].name);
            wallpaper_type_box_list[i]->setCurrentIndex(path_list[i].wallpaper_type);
            image_box_list[i]->setCurrentIndex(!path_list[i].is_image);
            path_box_list[i]->setText(path_list[i].path);
            int index;
            switch (path_list[i].scale_type)
            {
                case Scale_Type::No:
                {
                    index = 0;
                    break;
                }
                case Scale_Type::Each:
                {
                    index = 1;
                    break;
                }
                case Scale_Type::Width:
                {
                    index = 2;
                    break;
                }
                case Scale_Type::Height:
                {
                    index = 3;
                    break;
                }
                case Scale_Type::Short:
                {
                    index = 4;
                    break;
                }
                case Scale_Type::Long:
                {
                    index = 5;
                    break;
                }
                case Scale_Type::Full:
                {
                    index = 6;
                    break;
                }
                case Scale_Type::User:
                {
                    index = 7;
                    break;
                }
            }
            scale_box_list[i]->setCurrentIndex(index);
            center_box_list[i]->setCurrentIndex(!path_list[i].center);
            mouse_effect_box_list[i]->setCurrentIndex(!path_list[i].mouse_effect);
            mouse_width_box_list[i]->setValue(path_list[i].k_mouse_move_width);
            mouse_height_box_list[i]->setValue(path_list[i].k_mouse_move_height);
            delta_x_box_list[i]->setValue(path_list[i].delta_x);
            delta_y_box_list[i]->setValue(path_list[i].delta_y);
            on_Antialiasing_box_list[i]->setCurrentIndex(!path_list[i].on_Antialiasing);
            int idx;
            switch (path_list[i].mouse_control_type)
            {
                case Mouse_Control_Type::Follow_Desktop:
                {
                    idx = 0;
                    break;
                }
                case Mouse_Control_Type::Follow_Wallpaper:
                {
                    idx = 1;
                    break;
                }
            }
            mouse_control_type_box_list[i]->setCurrentIndex(idx);
            wallpaper_width_box_list[i]->setValue(path_list[i].wallpaper_width);
            wallpaper_height_box_list[i]->setValue(path_list[i].wallpaper_height);
        }
    });

    connect(load_button, &QPushButton::pressed, this, &Setting_Widget::Table_Update);

    connect(new_button, &QPushButton::pressed, this, [=]()
    {
        path_list.clear();
        for (int i = 0; i < id_box_list.count(); ++i)
        {
            path_list << Ext_Path_Info_V_0_0_1(
                static_cast<uint>(id_box_list[i]->value()),
                name_box_list[i]->text(),
                !image_box_list[i]->currentIndex(),
                wallpaper_type_box_list[i]->currentIndex(),
                path_box_list[i]->text(),
                static_cast<Scale_Type>(scale_box_list[i]->currentIndex()),
                !center_box_list[i]->currentIndex(),
                !mouse_effect_box_list[i]->currentIndex(),
                mouse_width_box_list[i]->value(),
                mouse_height_box_list[i]->value(),
                delta_x_box_list[i]->value(),
                delta_y_box_list[i]->value(),
                !on_Antialiasing_box_list[i]->currentIndex(),
                static_cast<Mouse_Control_Type>(mouse_control_type_box_list[i]->currentIndex()),
                wallpaper_width_box_list[i]->value(),
                wallpaper_height_box_list[i]->value()
            );
        }
        uint max_id = 0;
        for (int i = 0; i < path_list.count(); ++i)
        {
            if (max_id <= path_list[i].id)
            {
                max_id = path_list[i].id + 1;
            }
        }

        path_list << Ext_Path_Info_V_0_0_1(
            max_id, "", true, 0, "",
            Scale_Type::Full, true, false,
            0, 0, 0, 0, true
        );
        Setting_Widget::private_update();
    });

    connect(delete_button, &QPushButton::released, this, [=]()
    {
        path_list.clear();
        for (int i = 0; i < id_box_list.count(); ++i)
        {
            path_list << Ext_Path_Info_V_0_0_1(
                static_cast<uint>(id_box_list[i]->value()),
                name_box_list[i]->text(),
                !image_box_list[i]->currentIndex(),
                wallpaper_type_box_list[i]->currentIndex(),
                path_box_list[i]->text(),
                static_cast<Scale_Type>(scale_box_list[i]->currentIndex()),
                !center_box_list[i]->currentIndex(),
                !mouse_effect_box_list[i]->currentIndex(),
                mouse_width_box_list[i]->value(),
                mouse_height_box_list[i]->value(),
                delta_x_box_list[i]->value(),
                delta_y_box_list[i]->value(),
                !on_Antialiasing_box_list[i]->currentIndex(),
                static_cast<Mouse_Control_Type>(mouse_control_type_box_list[i]->currentIndex()),
                wallpaper_width_box_list[i]->value(),
                wallpaper_height_box_list[i]->value()
            );
        }
        Single_Int_Dialog::showDialog(nullptr,
            {"删除", "输入删除id", "请输入删除id(重复id删除第一个):", staticMetaObject.className()},
            {tr("删除"), tr("输入删除id"), tr("请输入删除id(重复id删除第一个):")},
            {0, static_cast<int>(path_list[table_widget->currentRow()].id), 1, 2147483647},
            [this](int delete_id_int)
            {
                uint delete_id = static_cast<uint>(delete_id_int);
                for (int i = 0; i < path_list.count(); ++i)
                {
                    if (path_list[i].id == delete_id)
                    {
                        path_list.removeAt(i);
                        break;
                    }
                }
                if (path_list.isEmpty())
                {
                    path_list << Ext_Path_Info_V_0_0_1(
                        0, "", true, 0, "",
                        Scale_Type::Full, true, false,
                        0, 0, 0, 0, true
                    );
                }
                Setting_Widget::private_update();
            },
            nullptr
        );
    });

    connect(set_file_button, &QPushButton::released, this, [=]()
    {
        if (path_box_list.count() == 0)
        {
            return;
        }
        int index = Get_id_to_Index(choose_id_box->value());
        if (index >= path_box_list.count())
        {
            index = path_box_list.count() - 1;
        }
        if (index < 0)
        {
            index = 0;
        }
        if (index >= path_box_list.count())
        {
            return;
        }
        QString file_name = QFileDialog::getOpenFileName(
            nullptr, tr("获取文件"), QDir::homePath(), tr("所有文件") + "(*.*)"
        );
        My_X11_Libs::X11_Raise();
        path_box_list[index]->setText(file_name);
    });

    connect(load_img_button, &QPushButton::released, this, [=]()
    {
        QStringList filenames = QFileDialog::getOpenFileNames(
            nullptr, tr("获取文件"), QDir::homePath(),
            tr("图像文件") + "(*.png *.jpg *.jpeg *.svg *.gif *.bmp);;" + tr("所有文件") + "(*.*)"
        );
        My_X11_Libs::X11_Raise();
        path_list.clear();
        for (int i = 0; i < id_box_list.count(); ++i)
        {
            path_list << Ext_Path_Info_V_0_0_1(
                static_cast<uint>(id_box_list[i]->value()),
                name_box_list[i]->text(),
                !image_box_list[i]->currentIndex(),
                wallpaper_type_box_list[i]->currentIndex(),
                path_box_list[i]->text(),
                static_cast<Scale_Type>(scale_box_list[i]->currentIndex()),
                !center_box_list[i]->currentIndex(),
                !mouse_effect_box_list[i]->currentIndex(),
                mouse_width_box_list[i]->value(),
                mouse_height_box_list[i]->value(),
                delta_x_box_list[i]->value(),
                delta_y_box_list[i]->value(),
                !on_Antialiasing_box_list[i]->currentIndex(),
                static_cast<Mouse_Control_Type>(mouse_control_type_box_list[i]->currentIndex()),
                wallpaper_width_box_list[i]->value(),
                wallpaper_height_box_list[i]->value()
            );
        }
        uint max_id = 0;
        for (int i = 0; i < path_list.count(); ++i)
        {
            if (max_id <= path_list[i].id)
            {
                max_id = path_list[i].id + 1;
            }
        }
        for (int i = 0; i < filenames.count(); ++i)
        {
            path_list << Ext_Path_Info_V_0_0_1(
                max_id + static_cast<unsigned>(i),
                QFileInfo(filenames[i]).fileName(),
                true,
                0,//wallpaper_type = 本地图像
                filenames[i],
                Scale_Type::Full,
                true,
                false,
                0, 0, 0, 0,
                true
            );
        }
        Setting_Widget::private_update();
    });

    connect(load_video_button, &QPushButton::released, this, [=]()
    {
        QStringList filenames = QFileDialog::getOpenFileNames(
            nullptr, tr("获取文件"), QDir::homePath(),
            tr("视频文件") + "(*.*);;" + tr("所有文件") + "(*.*)"
        );
        My_X11_Libs::X11_Raise();
        path_list.clear();
        for (int i = 0; i < id_box_list.count(); ++i)
        {
            path_list << Ext_Path_Info_V_0_0_1(
                static_cast<uint>(id_box_list[i]->value()),
                name_box_list[i]->text(),
                !image_box_list[i]->currentIndex(),
                wallpaper_type_box_list[i]->currentIndex(),
                path_box_list[i]->text(),
                static_cast<Scale_Type>(scale_box_list[i]->currentIndex()),
                !center_box_list[i]->currentIndex(),
                !mouse_effect_box_list[i]->currentIndex(),
                mouse_width_box_list[i]->value(),
                mouse_height_box_list[i]->value(),
                delta_x_box_list[i]->value(),
                delta_y_box_list[i]->value(),
                !on_Antialiasing_box_list[i]->currentIndex(),
                static_cast<Mouse_Control_Type>(mouse_control_type_box_list[i]->currentIndex()),
                wallpaper_width_box_list[i]->value(),
                wallpaper_height_box_list[i]->value()
            );
        }
        uint max_id = 0;
        for (int i = 0; i < path_list.count(); ++i)
        {
            if (max_id <= path_list[i].id)
            {
                max_id = path_list[i].id + 1;
            }
        }
        for (int i = 0; i < filenames.count(); ++i)
        {
            path_list << Ext_Path_Info_V_0_0_1(
                max_id + static_cast<unsigned>(i),
                QFileInfo(filenames[i]).fileName(),
                false,
                1,//wallpaper_type = 本地视频
                filenames[i],
                Scale_Type::Full,
                true,
                false,
                0, 0, 0, 0,
                true
            );
        }
        Setting_Widget::private_update();
    });

    connect(load_plugin_button, &QPushButton::released, this, [=]()
    {
        QStringList filenames = QFileDialog::getOpenFileNames(
            nullptr, tr("获取文件"), QDir::homePath(),
            tr("插件文件") + "(*.so);;" + tr("所有文件") + "(*.*)"
        );
        My_X11_Libs::X11_Raise();
        path_list.clear();
        for (int i = 0; i < id_box_list.count(); ++i)
        {
            path_list << Ext_Path_Info_V_0_0_1(
                static_cast<uint>(id_box_list[i]->value()),
                name_box_list[i]->text(),
                !image_box_list[i]->currentIndex(),
                wallpaper_type_box_list[i]->currentIndex(),
                path_box_list[i]->text(),
                static_cast<Scale_Type>(scale_box_list[i]->currentIndex()),
                !center_box_list[i]->currentIndex(),
                !mouse_effect_box_list[i]->currentIndex(),
                mouse_width_box_list[i]->value(),
                mouse_height_box_list[i]->value(),
                delta_x_box_list[i]->value(),
                delta_y_box_list[i]->value(),
                !on_Antialiasing_box_list[i]->currentIndex(),
                static_cast<Mouse_Control_Type>(mouse_control_type_box_list[i]->currentIndex()),
                wallpaper_width_box_list[i]->value(),
                wallpaper_height_box_list[i]->value()
            );
        }
        uint max_id = 0;
        for (int i = 0; i < path_list.count(); ++i)
        {
            if (max_id <= path_list[i].id)
            {
                max_id = path_list[i].id + 1;
            }
        }
        for (int i = 0; i < filenames.count(); ++i)
        {
            path_list << Ext_Path_Info_V_0_0_1(
                max_id + static_cast<unsigned>(i),
                QFileInfo(filenames[i]).fileName(),
                true,
                2,//wallpaper_type = 插件
                filenames[i],
                Scale_Type::Full,
                true,
                false,
                0, 0, 0, 0,
                true
            );
        }
        Setting_Widget::private_update();
    });

    connect(plugin_settings_button, &QPushButton::released, this, [=]()
    {
        background_path->plugin_settings_event();
    });

    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, [=]()
    {
        Trans_update();
    });

    table_widget->viewport()->installEventFilter(this);
}
void Setting_Widget::Trans_update()
{
    setWindowTitle(tr("壁纸设置"));
    table_widget->setHorizontalHeaderLabels({
        tr("ID"), tr("名称"), tr("壁纸类型"), tr("显示方式(插件专用)"),
        tr("路径"), tr("缩放方式"), tr("居中"), tr("鼠标效果"),
        tr("鼠标效果宽度系数"), tr("鼠标效果高度系数"),
        tr("X轴偏移量"), tr("Y轴偏移量"), tr("抗锯齿"),
        tr("鼠标控制类型"), tr("自定宽"), tr("自定高")
    });

    for (int i = 0; i < name_box_list.count(); ++i)
    {
        name_box_list[i]->setPlaceholderText(tr("输入名称:"));
        wallpaper_type_box_list[i]->setItemText(0, tr("本地图像"));
        wallpaper_type_box_list[i]->setItemText(1, tr("本地视频"));
        wallpaper_type_box_list[i]->setItemText(2, tr("插件"));
        wallpaper_type_box_list[i]->setItemText(3, tr("远程图像"));
        wallpaper_type_box_list[i]->setItemText(4, tr("远程视频"));
        image_box_list[i]->setItemText(0, tr("图像"));
        image_box_list[i]->setItemText(1, tr("视频"));
        path_box_list[i]->setPlaceholderText(tr("输入路径:"));
        scale_box_list[i]->setItemText(0, tr("不缩放"));
        scale_box_list[i]->setItemText(1, tr("全缩放"));
        scale_box_list[i]->setItemText(2, tr("宽基准"));
        scale_box_list[i]->setItemText(3, tr("高基准"));
        scale_box_list[i]->setItemText(4, tr("短基准"));
        scale_box_list[i]->setItemText(5, tr("长基准"));
        scale_box_list[i]->setItemText(6, tr("饱满"));
        scale_box_list[i]->setItemText(7, tr("自定义宽高"));
        center_box_list[i]->setItemText(0, tr("是"));
        center_box_list[i]->setItemText(1, tr("否"));
        mouse_effect_box_list[i]->setItemText(0, tr("是"));
        mouse_effect_box_list[i]->setItemText(1, tr("否"));
        mouse_control_type_box_list[i]->setItemText(0, tr("跟随桌面"));
        mouse_control_type_box_list[i]->setItemText(1, tr("跟随壁纸"));
    }
    choose_id_text->setText(tr("选择id:"));
}
void Setting_Widget::private_update()
{
    if (path_list.count() == 0)
    {
        for (int i = 0; i < id_box_list.count(); ++i)
        {
            delete id_box_list[0];
            id_box_list.removeAt(0);
            delete name_box_list[0];
            name_box_list.removeAt(0);
            delete wallpaper_type_box_list[0];
            wallpaper_type_box_list.removeAt(0);
            delete image_box_list[0];
            image_box_list.removeAt(0);
            delete path_box_list[0];
            path_box_list.removeAt(0);
            delete scale_box_list[0];
            scale_box_list.removeAt(0);
            delete center_box_list[0];
            center_box_list.removeAt(0);
            delete mouse_effect_box_list[0];
            mouse_effect_box_list.removeAt(0);
            delete mouse_width_box_list[0];
            mouse_width_box_list.removeAt(0);
            delete mouse_height_box_list[0];
            mouse_height_box_list.removeAt(0);
            delete delta_x_box_list[0];
            delta_x_box_list.removeAt(0);
            delete delta_y_box_list[0];
            delta_y_box_list.removeAt(0);
            delete on_Antialiasing_box_list[0];
            on_Antialiasing_box_list.removeAt(0);
            delete mouse_control_type_box_list[0];
            mouse_control_type_box_list.removeAt(0);
            delete wallpaper_width_box_list[0];
            wallpaper_width_box_list.removeAt(0);
            delete wallpaper_height_box_list[0];
            wallpaper_height_box_list.removeAt(0);
        }
        return;
    }

    if (path_list_index >= path_list.count())
    {
        path_list_index = path_list.count() - 1;
    }
    if (path_list_index < 0)
    {
        path_list_index = 0;
    }
    choose_id_box->setValue(static_cast<int>(path_list[path_list_index].id));
    table_widget->setRowCount(path_list.count());

    int basic_delta = path_list.count() - id_box_list.count();

    if (basic_delta < 0)
    {
        for (int i = 0; i < -basic_delta; ++i)
        {
            int idx = path_list.count(); // 删除位置
            delete id_box_list[idx];
            id_box_list.removeAt(idx);
            delete name_box_list[idx];
            name_box_list.removeAt(idx);
            delete wallpaper_type_box_list[idx];
            wallpaper_type_box_list.removeAt(idx);
            delete image_box_list[idx];
            image_box_list.removeAt(idx);
            delete path_box_list[idx];
            path_box_list.removeAt(idx);
            delete scale_box_list[idx];
            scale_box_list.removeAt(idx);
            delete center_box_list[idx];
            center_box_list.removeAt(idx);
            delete mouse_effect_box_list[idx];
            mouse_effect_box_list.removeAt(idx);
            delete mouse_width_box_list[idx];
            mouse_width_box_list.removeAt(idx);
            delete mouse_height_box_list[idx];
            mouse_height_box_list.removeAt(idx);
            delete delta_x_box_list[idx];
            delta_x_box_list.removeAt(idx);
            delete delta_y_box_list[idx];
            delta_y_box_list.removeAt(idx);
            delete on_Antialiasing_box_list[idx];
            on_Antialiasing_box_list.removeAt(idx);
            delete mouse_control_type_box_list[idx];
            mouse_control_type_box_list.removeAt(idx);
            delete wallpaper_width_box_list[idx];
            wallpaper_width_box_list.removeAt(idx);
            delete wallpaper_height_box_list[idx];
            wallpaper_height_box_list.removeAt(idx);
        }
    }
    else if (basic_delta > 0)
    {
        for (int i = 0; i < basic_delta; ++i)
        {
            QSpinBox *B1 = new QSpinBox();
            B1->setRange(0, 2147483647);
            QLineEdit *B2 = new QLineEdit();
            B2->setPlaceholderText(tr("输入名称:"));
            QComboBox *B3 = new No_Style_ComboBox();
            B3->addItems({tr("本地图像"), tr("本地视频"), tr("插件"), tr("远程图像"), tr("远程视频")});
            B3->setCurrentIndex(0);
            QComboBox *B4 = new No_Style_ComboBox();
            B4->addItems({tr("图像"), tr("视频")});
            QLineEdit *B5 = new QLineEdit();
            B5->setPlaceholderText(tr("输入路径:"));
            QComboBox *B6 = new No_Style_ComboBox();
            B6->addItems({tr("不缩放"), tr("全缩放"), tr("宽基准"), tr("高基准"), tr("短基准"), tr("长基准"), tr("饱满"), tr("自定义宽高")});
            QComboBox *B7 = new No_Style_ComboBox();
            B7->addItems({tr("是"), tr("否")});
            QComboBox *B8 = new No_Style_ComboBox();
            B8->addItems({tr("是"), tr("否")});
            QDoubleSpinBox *B9 = new QDoubleSpinBox();
            B9->setDecimals(3);
            B9->setRange(-1024.0, 1024.0);
            QDoubleSpinBox *B10 = new QDoubleSpinBox();
            B10->setDecimals(3);
            B10->setRange(-1024.0, 1024.0);
            QSpinBox *B11 = new QSpinBox();
            B11->setRange(-2147483647, 2147483647);
            QSpinBox *B12 = new QSpinBox();
            B12->setRange(-2147483647, 2147483647);
            QComboBox *B13 = new No_Style_ComboBox();
            B13->addItems({tr("是"), tr("否")});
            QComboBox *B14 = new No_Style_ComboBox();
            B14->addItems({tr("跟随桌面"), tr("跟随壁纸")});
            QSpinBox *B15 = new QSpinBox();
            B15->setRange(-2147483647, 2147483647);
            QSpinBox *B16 = new QSpinBox();
            B16->setRange(-2147483647, 2147483647);

            id_box_list.append(B1);
            name_box_list.append(B2);
            wallpaper_type_box_list.append(B3);
            image_box_list.append(B4);
            path_box_list.append(B5);
            scale_box_list.append(B6);
            center_box_list.append(B7);
            mouse_effect_box_list.append(B8);
            mouse_width_box_list.append(B9);
            mouse_height_box_list.append(B10);
            delta_x_box_list.append(B11);
            delta_y_box_list.append(B12);
            on_Antialiasing_box_list.append(B13);
            mouse_control_type_box_list.append(B14);
            wallpaper_width_box_list.append(B15);
            wallpaper_height_box_list.append(B16);
        }
    }

    for (int i = 0; i < path_list.count(); ++i)
    {
        id_box_list[i]->setValue(static_cast<int>(path_list[i].id));
        name_box_list[i]->setText(path_list[i].name);
        wallpaper_type_box_list[i]->setCurrentIndex(path_list[i].wallpaper_type);
        image_box_list[i]->setCurrentIndex(!path_list[i].is_image);
        path_box_list[i]->setText(path_list[i].path);
        int index;
        switch (path_list[i].scale_type)
        {
            case Scale_Type::No:
            {
                index = 0;
                break;
            }
            case Scale_Type::Each:
            {
                index = 1;
                break;
            }
            case Scale_Type::Width:
            {
                index = 2;
                break;
            }
            case Scale_Type::Height:
            {
                index = 3;
                break;
            }
            case Scale_Type::Short:
            {
                index = 4;
                break;
            }
            case Scale_Type::Long:
            {
                index = 5;
                break;
            }
            case Scale_Type::Full:
            {
                index = 6;
                break;
            }
            case Scale_Type::User:
            {
                index = 7;
                break;
            }
        }
        scale_box_list[i]->setCurrentIndex(index);
        center_box_list[i]->setCurrentIndex(!path_list[i].center);
        mouse_effect_box_list[i]->setCurrentIndex(!path_list[i].mouse_effect);
        mouse_width_box_list[i]->setValue(path_list[i].k_mouse_move_width);
        mouse_height_box_list[i]->setValue(path_list[i].k_mouse_move_height);
        delta_x_box_list[i]->setValue(path_list[i].delta_x);
        delta_y_box_list[i]->setValue(path_list[i].delta_y);
        on_Antialiasing_box_list[i]->setCurrentIndex(!path_list[i].on_Antialiasing);
        int idx;
        switch (path_list[i].mouse_control_type)
        {
            case Mouse_Control_Type::Follow_Desktop:
            {
                idx = 0;
                break;
            }
            case Mouse_Control_Type::Follow_Wallpaper:
            {
                idx = 1;
                break;
            }
        }
        mouse_control_type_box_list[i]->setCurrentIndex(idx);
        wallpaper_width_box_list[i]->setValue(path_list[i].wallpaper_width);
        wallpaper_height_box_list[i]->setValue(path_list[i].wallpaper_height);
    }

    for (int i = 0; i < path_list.count(); ++i)
    {
        table_widget->setCellWidget(i, 0, id_box_list[i]);
        table_widget->setCellWidget(i, 1, name_box_list[i]);
        table_widget->setCellWidget(i, 2, wallpaper_type_box_list[i]);
        table_widget->setCellWidget(i, 3, image_box_list[i]);
        table_widget->setCellWidget(i, 4, path_box_list[i]);
        table_widget->setCellWidget(i, 5, scale_box_list[i]);
        table_widget->setCellWidget(i, 6, center_box_list[i]);
        table_widget->setCellWidget(i, 7, mouse_effect_box_list[i]);
        table_widget->setCellWidget(i, 8, mouse_width_box_list[i]);
        table_widget->setCellWidget(i, 9, mouse_height_box_list[i]);
        table_widget->setCellWidget(i, 10, delta_x_box_list[i]);
        table_widget->setCellWidget(i, 11, delta_y_box_list[i]);
        table_widget->setCellWidget(i, 12, on_Antialiasing_box_list[i]);
        table_widget->setCellWidget(i, 13, mouse_control_type_box_list[i]);
        table_widget->setCellWidget(i, 14, wallpaper_width_box_list[i]);
        table_widget->setCellWidget(i, 15, wallpaper_height_box_list[i]);
    }

    table_widget->setColumnWidth(0, 145);
    table_widget->setColumnWidth(1, 145);
    table_widget->setColumnWidth(2, 145);
    table_widget->setColumnWidth(3, 145);
    table_widget->setColumnWidth(4, 300);
    table_widget->setColumnWidth(5, 100);
    table_widget->setColumnWidth(6, 100);
    table_widget->setColumnWidth(7, 100);
    table_widget->setColumnWidth(8, 145);
    table_widget->setColumnWidth(9, 145);
    table_widget->setColumnWidth(10, 145);
    table_widget->setColumnWidth(11, 145);
    table_widget->setColumnWidth(12, 100);
    table_widget->setColumnWidth(13, 145);
    table_widget->setColumnWidth(14, 145);
    table_widget->setColumnWidth(15, 145);
    table_widget->show();
}
void Setting_Widget::Table_Update()
{
    path_list = background_path->path_list;
    path_list_index = background_path->Path_List_Index;
    Setting_Widget::private_update();
}
void Setting_Widget::List_Update()
{
    path_list.clear();
    for (int i = 0; i < id_box_list.count(); ++i)
    {
        path_list << Ext_Path_Info_V_0_0_1(
            static_cast<uint>(id_box_list[i]->value()),
            name_box_list[i]->text(),
            !image_box_list[i]->currentIndex(),
            wallpaper_type_box_list[i]->currentIndex(),
            path_box_list[i]->text(),
            static_cast<Scale_Type>(scale_box_list[i]->currentIndex()),
            !center_box_list[i]->currentIndex(),
            !mouse_effect_box_list[i]->currentIndex(),
            mouse_width_box_list[i]->value(),
            mouse_height_box_list[i]->value(),
            delta_x_box_list[i]->value(),
            delta_y_box_list[i]->value(),
            !on_Antialiasing_box_list[i]->currentIndex(),
            static_cast<Mouse_Control_Type>(mouse_control_type_box_list[i]->currentIndex()),
            wallpaper_width_box_list[i]->value(),
            wallpaper_height_box_list[i]->value()
        );
    }
    choose_id = choose_id_box->value();
    path_list_index = Get_id_to_Index(choose_id);
    if (path_list.count() == 0 || path_list_index < 0 || path_list_index >= path_list.count())
    {
        return;
    }
    background_path->sending_info = true;
    background_path->path_list = path_list;
    background_path->Path_List_Index = path_list_index;
    background_path->sending_info = false;
    background_path->Update_Widget();
}
void Setting_Widget::set_wallpaper(int wallpaper_id)
{
    choose_id_box->setValue(wallpaper_id);
    List_Update();
}
void Setting_Widget::remove_wallpaper(int wallpaper_id)
{
    path_list.clear();
    for (int i = 0; i < id_box_list.count(); ++i)
    {
        path_list << Ext_Path_Info_V_0_0_1(
            static_cast<uint>(id_box_list[i]->value()),
            name_box_list[i]->text(),
            !image_box_list[i]->currentIndex(),
            wallpaper_type_box_list[i]->currentIndex(),
            path_box_list[i]->text(),
            static_cast<Scale_Type>(scale_box_list[i]->currentIndex()),
            !center_box_list[i]->currentIndex(),
            !mouse_effect_box_list[i]->currentIndex(),
            mouse_width_box_list[i]->value(),
            mouse_height_box_list[i]->value(),
            delta_x_box_list[i]->value(),
            delta_y_box_list[i]->value(),
            !on_Antialiasing_box_list[i]->currentIndex(),
            static_cast<Mouse_Control_Type>(mouse_control_type_box_list[i]->currentIndex()),
            wallpaper_width_box_list[i]->value(),
            wallpaper_height_box_list[i]->value()
        );
    }
    uint delete_id = static_cast<uint>(wallpaper_id);
    for (int i = 0; i < path_list.count(); ++i)
    {
        if (path_list[i].id == delete_id)
        {
            path_list.removeAt(i);
            break;
        }
    }
    if (path_list.isEmpty())
    {
        path_list << Ext_Path_Info_V_0_0_1(
            0, "", true, 0, "",
            Scale_Type::Full, true, false,
            0, 0, 0, 0, true
        );
    }
    Setting_Widget::private_update();
}
void Setting_Widget::add_wallpaper(uint m_id, QString m_name, bool m_is_image, int m_wallpaper_type, QString m_path,
                                   Scale_Type m_scale_type, bool m_center, bool m_mouse_effect,
                                   qreal m_k_mouse_move_width, qreal m_k_mouse_move_height, int m_delta_x, int m_delta_y,
                                   bool m_on_Antialiasing, Mouse_Control_Type m_mouse_control_type,
                                   int m_wallpaper_width, int m_wallpaper_height)
{
    path_list.clear();
    for (int i = 0; i < id_box_list.count(); ++i)
    {
        path_list << Ext_Path_Info_V_0_0_1(
            static_cast<uint>(id_box_list[i]->value()),
            name_box_list[i]->text(),
            !image_box_list[i]->currentIndex(),
            wallpaper_type_box_list[i]->currentIndex(),
            path_box_list[i]->text(),
            static_cast<Scale_Type>(scale_box_list[i]->currentIndex()),
            !center_box_list[i]->currentIndex(),
            !mouse_effect_box_list[i]->currentIndex(),
            mouse_width_box_list[i]->value(),
            mouse_height_box_list[i]->value(),
            delta_x_box_list[i]->value(),
            delta_y_box_list[i]->value(),
            !on_Antialiasing_box_list[i]->currentIndex(),
            static_cast<Mouse_Control_Type>(mouse_control_type_box_list[i]->currentIndex()),
            wallpaper_width_box_list[i]->value(),
            wallpaper_height_box_list[i]->value()
        );
    }
    path_list << Ext_Path_Info_V_0_0_1(
        m_id, m_name, m_is_image, m_wallpaper_type, m_path,
        m_scale_type, m_center, m_mouse_effect,
        m_k_mouse_move_width, m_k_mouse_move_height, m_delta_x, m_delta_y,
        m_on_Antialiasing, m_mouse_control_type, m_wallpaper_width, m_wallpaper_height
    );
    background_path->path_list = path_list;
    Setting_Widget::private_update();
}
int Setting_Widget::Get_id_to_Index(int id)
{
    int result = 0;
    for (int i = 0; i < id_box_list.count(); ++i)
    {
        if (id_box_list[i]->value() == id)
        {
            result = i;
            break;
        }
    }
    if (result < 0 || result >= path_list.count())
    {
        result = 0;
    }
    return result;
}
bool Setting_Widget::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == table_widget->viewport())
    {
        if (event->type() == QEvent::MouseButtonDblClick)
        {
            if (id_box_list.empty())
            {
                return QObject::eventFilter(watched, event);
            }
            choose_id_box->setValue(id_box_list[table_widget->currentRow()]->value());
        }
    }
    return QObject::eventFilter(watched, event);
}
void Setting_Widget::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls())
    {
        QMimeDatabase mimeDb;
        QMimeType mimeType;
        for (QUrl url : event->mimeData()->urls())
        {
            QString filePath = url.toLocalFile();

            if (filePath.endsWith(".so", Qt::CaseInsensitive))
            {
                event->accept();
                return;
            }
            mimeType = mimeDb.mimeTypeForUrl(url);
            QString mimeName = mimeType.name();
            if (mimeName.startsWith("image/") || mimeName.startsWith("video/"))
            {
                event->accept();
                return;
            }
        }
    }
}
void Setting_Widget::dropEvent(QDropEvent *event)
{
    if (event->mimeData()->hasUrls())
    {
        path_list.clear();
        for (int i = 0; i < id_box_list.count(); ++i)
        {
            path_list << Ext_Path_Info_V_0_0_1(
                static_cast<uint>(id_box_list[i]->value()),
                name_box_list[i]->text(),
                !image_box_list[i]->currentIndex(),
                wallpaper_type_box_list[i]->currentIndex(),
                path_box_list[i]->text(),
                static_cast<Scale_Type>(scale_box_list[i]->currentIndex()),
                !center_box_list[i]->currentIndex(),
                !mouse_effect_box_list[i]->currentIndex(),
                mouse_width_box_list[i]->value(),
                mouse_height_box_list[i]->value(),
                delta_x_box_list[i]->value(),
                delta_y_box_list[i]->value(),
                !on_Antialiasing_box_list[i]->currentIndex(),
                static_cast<Mouse_Control_Type>(mouse_control_type_box_list[i]->currentIndex()),
                wallpaper_width_box_list[i]->value(),
                wallpaper_height_box_list[i]->value()
            );
        }

        uint max_id = 0;
        for (int i = 0; i < path_list.count(); ++i)
        {
            if (max_id <= path_list[i].id)
            {
                max_id = path_list[i].id + 1;
            }
        }

        QMimeDatabase mimeDb;
        QMimeType mimeType;
        for (QUrl url : event->mimeData()->urls())
        {
            QString filePath = url.toLocalFile();
            int type = 0;
            bool isImage = true;

            if (filePath.endsWith(".so", Qt::CaseInsensitive))
            {
                type = 2;
                isImage = true;
            }
            else
            {
                mimeType = mimeDb.mimeTypeForUrl(url);
                QString mimeName = mimeType.name();
                if (mimeName.startsWith("video/"))
                {
                    type = 1;
                    isImage = false;
                }
                else if (mimeName.startsWith("image/"))
                {
                    type = 0;
                    isImage = true;
                }
                else
                {
                    continue;
                }
            }

            path_list << Ext_Path_Info_V_0_0_1(
                max_id,
                QFileInfo(filePath).fileName(),
                isImage,
                type,
                filePath,
                Scale_Type::Full,
                true,
                false,
                0, 0, 0, 0,
                true
            );
            max_id++;
        }

        Setting_Widget::private_update();
    }
}
