#***********************************************************************#
# Easy_Desktop.pro                                                      #
#                              GPL v3.0                                 #
#                  This file is part of: Easy_Desktop                   #
#          <https://github.com/3084793958/Easy_Desktop.git>             #
#***********************************************************************#
# Copyright (C) 2025-present github.com:3084793958                      #
#                                                                       #
# This program is free software: you can redistribute it and/or modify  #
# it under the terms of the GNU General Public License as published by  #
# the Free Software Foundation, either version 3 of the License, or     #
# (at your option) any later version.                                   #
#                                                                       #
# This program is distributed in the hope that it will be useful,       #
# but WITHOUT ANY WARRANTY; without even the implied warranty of        #
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         #
# GNU General Public License for more details.                          #
#                                                                       #
# You should have received a copy of the GNU General Public License     #
# along with this program.  If not, see <https://www.gnu.org/licenses/>.#


#DEFINES += USE_DTK #使用DTK #dde-dock插件V2.0.0需要DTK支持,该项需要开启

#32 位系统官方无 DTK 包, 如需在 32 位开启请自行编译 DTK

#QtPdf已经由动态加载类管理了
#QChart已被由QPaintEvent驱动的虚构类替代

QT += core gui widgets

contains(DEFINES, USE_DTK) {
    QT += dtkcore dtkgui dtkwidget
}

CONFIG += c++11

QT -= qml quick qml_debug

#/usr/lib/i386-linux-gnu/qt5/bin/qmake -spec linux-g++-32 ../Easy_Desktop.pro EASY_DESKTOP_32BIT=1
equals(EASY_DESKTOP_32BIT, 1) {
    message("Easy_Desktop: 32-bit target (QT_ARCH=$$QT_ARCH)")
    DEFINES += _FILE_OFFSET_BITS=64
    DEFINES += _LARGEFILE_SOURCE
    DEFINES += _LARGEFILE64_SOURCE
    exists(/usr/include/i386-linux-gnu) {
        INCLUDEPATH += /usr/include/i386-linux-gnu
    }
    exists(/usr/include/arm-linux-gnueabihf) {
        INCLUDEPATH += /usr/include/arm-linux-gnueabihf
    }

    # 按 QT_ARCH 选择 EASY_DESKTOP_QT_ARCH 的取值
    contains(QT_ARCH, arm) {
        DEFINES += EASY_DESKTOP_QT_ARCH=\\\"armhf\\\"
    } else {
        DEFINES += EASY_DESKTOP_QT_ARCH=\\\"i386\\\"
    }
} else {
    message("Easy_Desktop: 64-bit target")
    DEFINES += EASY_DESKTOP_QT_ARCH=\\\"$$QT_ARCH\\\"
}

TARGET = Easy_Desktop
TEMPLATE = app


# ============================================================
# 平台宏
#
#   Linux 默认: USE_PLATFORM=x11      —— 与现有产物一致
#   Linux 可选: USE_PLATFORM=wayland
#   Windows:    win32 分支自动启用（MinGW）
#
#   注意: 所有 loader（x11/wayland）均无条件编译进二进制,
#         运行时通过 isLoaded() 判定是否可用, 不可用则自动降级。
# ============================================================

win32 {
    QT += network
    contains(QMAKE_HOST.compiler, msvc) {
        error("Easy_Desktop on Windows requires MinGW (Itanium ABI). MSVC unsupported.")
    }
    DEFINES += USE_PLATFORM_WIN32

    # 启用 Windows Vista+ API (PdhAddEnglishCounterW, GetIfTable2,
    # CreateSymbolicLinkW 等都要求 _WIN32_WINNT >= 0x0600)
    # 0x0601 = Windows 7, 兼容性最好
    DEFINES += _WIN32_WINNT=0x0601
    DEFINES += WINVER=0x0601
    DEFINES += NTDDI_VERSION=0x06010000

    LIBS += -luser32 -lshell32 -lole32 -luuid -ladvapi32 -lpsapi -lmmdevapi -lpdh -liphlpapi -lwinmm -lksuser -luuid

    SOURCES += core/tools/my_win_libs.cpp \
               core/tools/pulse/wasapi_backend.cpp \
               core/tools/pulse/wasapi_player.cpp
    HEADERS += core/tools/my_win_libs.h \
               core/tools/pulse/wasapi_backend.h \
               core/tools/pulse/wasapi_player.h
}

unix:!macx {
    isEmpty(USE_PLATFORM) {
        USE_PLATFORM = x11
    }
    equals(USE_PLATFORM, x11) {
        DEFINES += USE_PLATFORM_X11
    }
    equals(USE_PLATFORM, wayland) {
        DEFINES += USE_PLATFORM_WAYLAND
        QT += gui-private
        SOURCES += core/tools/my_wayland_libs.cpp
        HEADERS += core/tools/my_wayland_libs.h
    }
    !equals(USE_PLATFORM, x11):!equals(USE_PLATFORM, wayland) {
        error("Unknown USE_PLATFORM: $$USE_PLATFORM (valid: x11, wayland)")
    }
}


SOURCES += \
    all_control.cpp \
    core/basic_widget.cpp \
    core/dialog/audio_wave_color_dialog.cpp \
    core/dialog/audio_wave_style_dialog.cpp \
    core/dialog/basic_widget_appearance_dialog.cpp \
    core/dialog/desktop_control_dock_style_dialog.cpp \
    core/dialog/double_font_dialog.cpp \
    core/dialog/drop_files_geometry_dialog.cpp \
    core/dialog/file_tree_style_dialog.cpp \
    core/dialog/four_text_dialog.cpp \
    core/dialog/libraryload_dialog.cpp \
    core/dialog/load_text_dialog.cpp \
    core/dialog/loader_result_dialog.cpp \
    core/dialog/local_or_remote_image_dialog.cpp \
    core/dialog/move_item_dialog.cpp \
    core/dialog/multilinetextinputdialog.cpp \
    core/dialog/page_control_dock_style_dialog.cpp \
    core/dialog/preview_file_style_dialog.cpp \
    core/dialog/qtextcharformat_dialog.cpp \
    core/dialog/single_double_dialog.cpp \
    core/dialog/single_int_dialog.cpp \
    core/dialog/single_item_dialog.cpp \
    core/dialog/textedit_style_dialog.cpp \
    core/dialog/theme_style_dialog.cpp \
    core/dialog/three_color_dialog.cpp \
    core/dialog/three_color_widget_appearance_dialog.cpp \
    core/dialog/two_color_dialog.cpp \
    core/dialog/two_double_dialog.cpp \
    core/dialog/two_int_dialog.cpp \
    core/dialog/visual_chart_settings_dialog.cpp \
    core/file_tree.cpp \
    core/file_widget.cpp \
    core/globalmenu/raw_globalmenu_manager.cpp \
    core/libraryload/alsa_loader.cpp \
    core/libraryload/archive_loader.cpp \
    core/libraryload/cairo_loader.cpp \
    core/libraryload/compile_header/ffmpeg_abi.cpp \
    core/libraryload/compile_header/ffmpeg_video_item.cpp \
    core/libraryload/ffmpeg_loader.cpp \
    core/libraryload/glib_loader.cpp \
    core/libraryload/global_loader.cpp \
    core/libraryload/kf5_loader.cpp \
    core/libraryload/multimedia_loader.cpp \
    core/libraryload/poppler_loader.cpp \
    core/libraryload/pulse_loader.cpp \
    core/libraryload/qdbus_loader.cpp \
    core/libraryload/qnetwork_loader.cpp \
    core/libraryload/qpdf_loader.cpp \
    core/libraryload/qsvg_loader.cpp \
    core/libraryload/rsvg_loader.cpp \
    core/libraryload/x11_loader.cpp \
    core/libraryload/wayland_loader.cpp \
    core/module/annotation/annotation_manager.cpp \
    core/module/annotation/annotation_overlay.cpp \
    core/module/annotation/annotationtool_manager.cpp \
    core/module/out_line_label.cpp \
    core/module/plugincontroller.cpp \
    core/module/previewfile/audio_wave/audio_wave_preview.cpp \
    core/module/previewfile/graphics_viewer/graphicsviewer.cpp \
    core/module/previewfile/pdf_viewer/backend/ipdf_backend.cpp \
    core/module/previewfile/pdf_viewer/backend/poppler_backend.cpp \
    core/module/previewfile/pdf_viewer/backend/qpdf_backend.cpp \
    core/module/previewfile/pdf_viewer/qpdf_viewer.cpp \
    core/module/previewfile/preview_file_widget.cpp \
    core/module/previewfile/zip_view/paths_file_info.cpp \
    core/module/previewfile/zip_view/zip_treeview.cpp \
    core/module/previewfile/zip_view/zip_treeview_proxymodel.cpp \
    core/module/previewfile/zip_view/zip_view_model.cpp \
    core/module/textedit/markscrollbar.cpp \
    core/module/treeview/asyncfilesystemmodel.cpp \
    core/module/treeview/asynciconloader.cpp \
    core/module/treeview/basic_my_proxymodel.cpp \
    core/module/treeview/flatfilelistmodel.cpp \
    core/module/treeview/my_header_view.cpp \
    core/module/treeview/my_icon_provider.cpp \
    core/module/treeview/my_table_view.cpp \
    core/module/treeview/my_tree_view.cpp \
    core/module/treeview/my_treeview_delegate.cpp \
    core/module/treeview/view_wrapper.cpp \
    core/my_clock.cpp \
    core/my_label.cpp \
    core/my_lineedit.cpp \
    core/my_process_carrier.cpp \
    core/my_program_container.cpp \
    core/nostylecontrol/no_style_combobox.cpp \
    core/nostylecontrol/no_style_lineedit.cpp \
    core/nostylecontrol/no_style_scrollbar.cpp \
    core/nostylecontrol/toolbutton_style_combobox.cpp \
    core/plain_my_lineedit.cpp \
    core/plugin_widget.cpp \
    core/process_widget.cpp \
    core/style/menustyle.cpp \
    core/tools/file/createsymbollinks_messagebox.cpp \
    core/tools/file/file_control.cpp \
    core/tools/file/file_messagebox.cpp \
    core/tools/my_linux_libs.cpp \
    core/tools/my_x11_libs.cpp \
    core/tools/pulse/alsa_backend.cpp \
    core/tools/pulse/pulseaudio_backend.cpp \
    core/tools/rsvg/my_rsvg_support.cpp \
    core/tools/secure_settings/securefilesaver.cpp \
    core/tools/secure_settings/securesettings.cpp \
    core/tools/secure_settings/settingsserializer.cpp \
    core/tools/style/styleupdate_sender.cpp \
    core/tools/trans/trans_action.cpp \
    core/tools/trans/trans_sender.cpp \
    core/visual_chart/visual_basic_chart.cpp \
    core/visual_chart/visual_cpu_chart.cpp \
    core/visual_chart/visual_disk_chart.cpp \
    core/visual_chart/visual_module/visual_chart.cpp \
    core/visual_chart/visual_module/visual_chartview.cpp \
    core/visual_chart/visual_module/visual_qlineseries.cpp \
    core/visual_chart/visual_module/visual_valueaxis.cpp \
    core/visual_chart/visual_net_chart.cpp \
    core/visual_chart/visual_pulseaudio_chart.cpp \
    core/visual_chart/visual_ram_chart.cpp \
    desktop_background.cpp \
    desktop_main.cpp \
    experimental_settings.cpp \
    interfaces/dde-dock/v1.2.3/pluginsiteminterface.cpp \
    interfaces/easy_desktop_class.cpp \
    interfaces/file-preview/file_preview_plugin.cpp \
    interfaces/file-preview/preview_file_interface.cpp \
    interfaces/media-widget-action/media_widgetaction_interface.cpp \
    interfaces/wallpaper/wallpaper_info_def.cpp \
    interfaces/wallpaper/wallpaper_plugin.cpp \
    keyscan.cpp \
    main.cpp \
    media_widgetaction.cpp \
    setting_widget.cpp \
    core/module/previewfile/viewport_dock.cpp \
    core/module/previewfile/viewer_bottom_bar.cpp \
    core/module/annotation/annotation_selection_box.cpp \
    core/dialog/viewer_appearance_dialog.cpp \
    core/dialog/textedit_appearance_dialog.cpp \
    core/dialog/dock_bar_appearance_dialog.cpp \
    core/dialog/time_dialog.cpp \
    core/dialog/single_int64_dialog.cpp \
    core/module/file_icon_provider.cpp \
    core/select/select_sender.cpp \
    core/select/select_carrier_registry.cpp \
    core/self_carrier.cpp \
    core/storage_container.cpp \
    core/module/textedit/mark_rule_highlighter.cpp \
    core/dialog/region_editor.cpp \
    core/dialog/region_dialog.cpp \
    core/globalmenu/globalmenu_manager.cpp \
    core/globalmenu/gmenu_importer.cpp \
    interfaces/carrier-geometry/carrier_geometry_plugin_interface.cpp \
    interfaces/carrier-geometry/carrier_geometry_interface.cpp \
    core/carrier_geometry/carrier_transform_effect.cpp \
    core/carrier_geometry/carrier_geometry_host.cpp \
    core/carrier_geometry/carrier_geometry_plugin_root.cpp \
    core/tools/commandblacklist.cpp

HEADERS += \
    all_control.h \
    core/basic_widget.h \
    core/dialog/audio_wave_color_dialog.h \
    core/dialog/audio_wave_style_dialog.h \
    core/dialog/basic_widget_appearance_dialog.h \
    core/dialog/desktop_control_dock_style_dialog.h \
    core/dialog/double_font_dialog.h \
    core/dialog/drop_files_geometry_dialog.h \
    core/dialog/file_tree_style_dialog.h \
    core/dialog/four_text_dialog.h \
    core/dialog/libraryload_dialog.h \
    core/dialog/load_text_dialog.h \
    core/dialog/loader_result_dialog.h \
    core/dialog/local_or_remote_image_dialog.h \
    core/dialog/move_item_dialog.h \
    core/dialog/multilinetextinputdialog.h \
    core/dialog/page_control_dock_style_dialog.h \
    core/dialog/preview_file_style_dialog.h \
    core/dialog/qtextcharformat_dialog.h \
    core/dialog/single_double_dialog.h \
    core/dialog/single_int_dialog.h \
    core/dialog/single_item_dialog.h \
    core/dialog/textedit_style_dialog.h \
    core/dialog/theme_style_dialog.h \
    core/dialog/three_color_dialog.h \
    core/dialog/three_color_widget_appearance_dialog.h \
    core/dialog/two_color_dialog.h \
    core/dialog/two_double_dialog.h \
    core/dialog/two_int_dialog.h \
    core/dialog/visual_chart_settings_dialog.h \
    core/file_tree.h \
    core/file_widget.h \
    core/globalmenu/raw_globalmenu_manager.h \
    core/libraryload/alsa_loader.h \
    core/libraryload/archive_loader.h \
    core/libraryload/cairo_loader.h \
    core/libraryload/compile_header/ffmpeg_abi.h \
    core/libraryload/compile_header/ffmpeg_audio_decoder.h \
    core/libraryload/compile_header/ffmpeg_internal_types.h \
    core/libraryload/compile_header/ffmpeg_player.h \
    core/libraryload/compile_header/ffmpeg_video_item.h \
    core/libraryload/compile_header/x11_internal_types.h \
    core/libraryload/ffmpeg_loader.h \
    core/libraryload/glib_loader.h \
    core/libraryload/global_loader.h \
    core/libraryload/kf5_loader.h \
    core/libraryload/loader_include.hpp \
    core/libraryload/multimedia_loader.h \
    core/libraryload/poppler_loader.h \
    core/libraryload/pulse_loader.h \
    core/libraryload/qdbus_loader.h \
    core/libraryload/qnetwork_loader.h \
    core/libraryload/qpdf_loader.h \
    core/libraryload/qsvg_loader.h \
    core/libraryload/rsvg_loader.h \
    core/libraryload/x11_loader.h \
    core/libraryload/wayland_loader.h \
    interfaces/loader/wayland_loader_interface.h \
    core/libraryload/compile_header/wayland_internal_types.h \
    core/libraryload/compile_header/wlr_layer_shell_abi.h \
    core/module/annotation/annotation_manager.h \
    core/module/annotation/annotation_overlay.h \
    core/module/annotation/annotationtool_manager.h \
    core/module/out_line_label.h \
    core/module/plugincontroller.h \
    core/module/previewfile/audio_wave/audio_wave_preview.h \
    core/module/previewfile/graphics_viewer/graphicsviewer.h \
    core/module/previewfile/pdf_viewer/backend/ipdf_backend.h \
    core/module/previewfile/pdf_viewer/backend/poppler_backend.h \
    core/module/previewfile/pdf_viewer/backend/qpdf_backend.h \
    core/module/previewfile/pdf_viewer/qpdf_viewer.h \
    core/module/previewfile/preview_file_widget.h \
    core/module/previewfile/zip_view/paths_file_info.h \
    core/module/previewfile/zip_view/zip_treeview.h \
    core/module/previewfile/zip_view/zip_treeview_proxymodel.h \
    core/module/previewfile/zip_view/zip_view_model.h \
    core/module/textedit/markscrollbar.h \
    core/module/treeview/asyncfilesystemmodel.h \
    core/module/treeview/asynciconloader.h \
    core/module/treeview/basic_my_proxymodel.h \
    core/module/treeview/flatfilelistmodel.h \
    core/module/treeview/my_header_view.h \
    core/module/treeview/my_icon_provider.h \
    core/module/treeview/my_table_view.h \
    core/module/treeview/my_tree_view.h \
    core/module/treeview/my_treeview_delegate.h \
    core/module/treeview/view_wrapper.h \
    core/my_clock.h \
    core/my_label.h \
    core/my_lineedit.h \
    core/my_process_carrier.h \
    core/my_program_container.h \
    core/nostylecontrol/no_style_combobox.h \
    core/nostylecontrol/no_style_lineedit.h \
    core/nostylecontrol/no_style_scrollbar.h \
    core/nostylecontrol/toolbutton_style_combobox.h \
    core/plain_my_lineedit.h \
    core/plugin_widget.h \
    core/process_widget.h \
    core/style/menustyle.h \
    core/tools/file/createsymbollinks_messagebox.h \
    core/tools/file/file_control.h \
    core/tools/file/file_messagebox.h \
    core/tools/my_linux_libs.h \
    core/tools/my_x11_libs.h \
    core/tools/pulse/alsa_backend.h \
    core/tools/pulse/pulse_audio_backend.h \
    core/tools/pulse/pulseaudio_backend.h \
    core/tools/rsvg/my_rsvg_support.h \
    core/tools/secure_settings/securefilesaver.h \
    core/tools/secure_settings/securesettings.h \
    core/tools/secure_settings/settingsserializer.h \
    core/tools/widget_control.hpp \
    core/tools/style/styleupdate_sender.h \
    core/tools/trans/trans_action.h \
    core/tools/trans/trans_sender.h \
    core/visual_chart/visual_basic_chart.h \
    core/visual_chart/visual_cpu_chart.h \
    core/visual_chart/visual_disk_chart.h \
    core/visual_chart/visual_module/visual_chart.h \
    core/visual_chart/visual_module/visual_chartview.h \
    core/visual_chart/visual_module/visual_qlineseries.h \
    core/visual_chart/visual_module/visual_valueaxis.h \
    core/visual_chart/visual_net_chart.h \
    core/visual_chart/visual_pulseaudio_chart.h \
    core/visual_chart/visual_ram_chart.h \
    desktop_background.h \
    desktop_main.h \
    experimental_settings.h \
    interfaces/dde-dock/v1.2.3/constants.h \
    interfaces/dde-dock/v1.2.3/pluginproxyinterface.h \
    interfaces/dde-dock/v1.2.3/pluginsiteminterface.h \
    interfaces/easy_desktop_class.h \
    interfaces/file-preview/file_preview_plugin.h \
    interfaces/file-preview/preview_file_interface.h \
    interfaces/media-widget-action/media_widgetaction_interface.h \
    interfaces/wallpaper/wallpaper_info_def.h \
    interfaces/wallpaper/wallpaper_plugin.h \
    keyscan.h \
    media_widgetaction.h \
    setting_widget.h \
    interfaces/loader/alsa_loader_interface.h \
    interfaces/loader/loader_interface_include.hpp \
    interfaces/loader/archive_loader_interface.h \
    interfaces/loader/cairo_loader_interface.h \
    interfaces/loader/ffmpeg_loader_interface.h \
    interfaces/loader/glib_loader_interface.h \
    interfaces/loader/global_loader_interface.h \
    interfaces/loader/kf5_loader_interface.h \
    interfaces/loader/multimedia_loader_interface.h \
    interfaces/loader/poppler_loader_interface.h \
    interfaces/loader/pulse_loader_interface.h \
    interfaces/loader/qdbus_loader_interface.h \
    interfaces/loader/qnetwork_loader_interface.h \
    interfaces/loader/qpdf_loader_interface.h \
    interfaces/loader/qsvg_loader_interface.h \
    interfaces/loader/rsvg_loader_interface.h \
    interfaces/loader/x11_loader_interface.h \
    core/module/previewfile/viewport_dock.h \
    core/module/previewfile/viewer_bottom_bar.h \
    core/module/annotation/annotation_selection_box.h \
    core/dialog/viewer_appearance_dialog.h \
    core/dialog/textedit_appearance_dialog.h \
    core/dialog/dock_bar_appearance_dialog.h \
    core/dialog/time_dialog.h \
    core/dialog/single_int64_dialog.h \
    core/module/file_icon_provider.h \
    core/select/select_signal.h \
    core/select/select_container.h \
    core/select/select_sender.h \
    core/select/select_carrier_registry.h \
    core/self_carrier.h \
    core/storage_container.h \
    core/module/textedit/mark_rule_highlighter.h \
    core/dialog/region_editor.h \
    core/dialog/region_dialog.h \
    core/globalmenu/globalmenu_manager.h \
    core/globalmenu/gmenu_importer.h \
    interfaces/carrier-geometry/carrier_geometry_types.h \
    interfaces/carrier-geometry/carrier_geometry_plugin_interface.h \
    interfaces/carrier-geometry/carrier_geometry_interface.h \
    core/carrier_geometry/carrier_transform_effect.h \
    core/carrier_geometry/carrier_geometry_host.h \
    core/carrier_geometry/carrier_geometry_plugin_root.h \
    core/tools/commandblacklist.h


contains(DEFINES, USE_DTK) {
    SOURCES += \
        core/module/plugincontroller_v_2_0_0.cpp \
        interfaces/dde-dock/v2.0.0/pluginsiteminterface_v2.0.0.cpp
}

contains(DEFINES, USE_DTK) {
    HEADERS += \
        core/module/plugincontroller_v_2_0_0.h \
        interfaces/dde-dock/v2.0.0/pluginproxyinterface_v2.0.0.h \
        interfaces/dde-dock/v2.0.0/pluginsiteminterface_v2.0.0.h
}


RESOURCES += \
    base.qrc

TRANSLATIONS += translations/Original.ts
TRANSLATIONS += translations/Literary_Chinese.ts
TRANSLATIONS += translations/Qute_Language.ts


# ============================================================
# Release 优化
# ============================================================
CONFIG(release, debug|release) {
    QMAKE_CXXFLAGS_RELEASE -= -O2
    QMAKE_CXXFLAGS_RELEASE += -Os
    QMAKE_LFLAGS_RELEASE += -s

    !equals(EASY_DESKTOP_32BIT, 1) {
        # LTO 在 MinGW GCC 5.5 + 静态 Qt 下不稳定 (undefined reference .lto_priv)
        # Linux / 新工具链保留，Windows 交叉编译跳过
        !win32 {
            CONFIG += ltcg lto
        }
        CONFIG += gc-binaries
    }
}
