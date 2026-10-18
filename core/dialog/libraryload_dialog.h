#ifndef LIBRARYLOAD_DIALOG_H
#define LIBRARYLOAD_DIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QSpinBox>
#include <QLabel>
#include <QGridLayout>
#include <QGroupBox>
#include <QStringList>
#include <functional>
#include <stddef.h>

class LibraryLoad_Dialog : public QDialog
{
    Q_OBJECT

public:
    explicit LibraryLoad_Dialog(QWidget *parent = nullptr);

    static void showDialog(
        QWidget *parent,
        // 路径（22个）
        QString &path_Qt5Network,
        QString &path_Qt5Pdf,
        QString &path_Qt5Svg,
        QString &path_KF5WindowSystem,
        QString &path_libpulse,
        QString &path_libpulse_simple,
        QString &path_libasound,
        QString &path_libcairo,
        QString &path_libarchive,
        QString &path_librsvg,
        QString &path_libglib,
        QString &path_dbus1,
        QString &path_X11,
        QString &path_Xext,
        QString &path_Poppler,
        QString &path_libavformat,
        QString &path_libavcodec,
        QString &path_libavutil,
        QString &path_libswscale,
        QString &path_libswresample,
        QString &path_libavfilter,
        QString &path_wayland_client,
        // 大小（7个）
        size_t &size_QNetworkAccessManager,
        size_t &size_QNetworkRequest,
        size_t &size_QPdfDocument,
        size_t &size_QPdfPageNavigation,
        size_t &size_QSvgRenderer,
        size_t &size_poppler_image,
        size_t &size_poppler_page_renderer,
        std::function<void(
                QString, QString, QString, QString, QString,
                QString, QString, QString, QString, QString,
                QString, QString, QString, QString, QString,
                QString, QString, QString, QString, QString,
                QString, QString,
                size_t, size_t, size_t, size_t,
                size_t, size_t, size_t
                )> onAccepted = nullptr,
        std::function<void()> onRejected = nullptr,
        std::function<void(
                QString, QString, QString, QString, QString,
                QString, QString, QString, QString, QString,
                QString, QString, QString, QString, QString,
                QString, QString, QString, QString, QString,
                QString, QString,
                size_t, size_t, size_t, size_t,
                size_t, size_t, size_t
                )> *dialogUpdateFunc = nullptr
    );

private slots:
    void translateUI();

private:
    void initUI(const QStringList &paths, const QList<size_t> &sizes);

    QGroupBox *m_pathGroup = nullptr;
    QGroupBox *m_sizeGroup = nullptr;
    QGridLayout *m_pathLayout = nullptr;
    QGridLayout *m_sizeLayout = nullptr;

    QList<QPair<QLabel*, QLineEdit*>> m_pathEditors;
    QList<QPair<QLabel*, QSpinBox*>>  m_sizeEditors;
};

#endif // LIBRARYLOAD_DIALOG_H
