#include "libraryload_dialog.h"
#include "core/tools/trans/trans_sender.h"

#include <QDialogButtonBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QScrollArea>
#include <QApplication>
#include <QMessageBox>


static const QStringList kPathNames = {
    "Qt5Network",
    "Qt5Pdf",
    "Qt5Svg",
    "KF5WindowSystem",
    "libpulse",
    "libpulse-simple",
    "libasound",
    "libcairo",
    "libarchive",
    "librsvg",
    "libglib",
    "dbus-1",
    "X11",
    "Xext",
    "Poppler",
    "libavformat",
    "libavcodec",
    "libavutil",
    "libswscale",
    "libswresample",
    "libavfilter",
    "wayland-client"
};
static const QStringList kSizeNames = {
    "QNetworkAccessManager",
    "QNetworkRequest",
    "QPdfDocument",
    "QPdfPageNavigation",
    "QSvgRenderer",
    "poppler::image",
    "poppler::page_renderer"
};

static constexpr int kPathCount = 21;
static constexpr int kSizeCount = 7;

LibraryLoad_Dialog::LibraryLoad_Dialog(QWidget *parent)
    : QDialog(parent)
{
    connect(Trans_Sender::instance(), &Trans_Sender::Trans_sig, this, &LibraryLoad_Dialog::translateUI);
}

void LibraryLoad_Dialog::initUI(const QStringList &paths, const QList<size_t> &sizes)
{
    setWindowTitle(tr("动态库加载设置"));

    // 路径组
    m_pathGroup = new QGroupBox(tr("库路径(以@开头意味着加载到该库即停止,不尝试后面的Easy_Desktop提供的默认配置)"), this);
    m_pathLayout = new QGridLayout(m_pathGroup);

    for (int i = 0; i < kPathNames.size(); ++i)
    {
        QLabel *label = new QLabel(kPathNames[i], this);
        QLineEdit *edit = new QLineEdit(paths.value(i, QString()), this);
        edit->setFixedWidth(400);
        m_pathLayout->addWidget(label, i, 0);
        m_pathLayout->addWidget(edit, i, 1);
        m_pathEditors.append({label, edit});
    }

    // 大小组
    m_sizeGroup = new QGroupBox(tr("类大小"), this);
    m_sizeLayout = new QGridLayout(m_sizeGroup);

    for (int i = 0; i < kSizeNames.size(); ++i)
    {
        QLabel *label = new QLabel(kSizeNames[i], this);
        QSpinBox *spin = new QSpinBox(this);
        spin->setRange(0, 9999);
        spin->setValue(static_cast<int>(sizes.value(i, 0)));
        spin->setFixedSize(150, 40);
        m_sizeLayout->addWidget(label, i, 0);
        m_sizeLayout->addWidget(spin, i, 1);
        m_sizeEditors.append({label, spin});
    }

    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttonBox->button(QDialogButtonBox::Ok)->setText(tr("确定"));
    buttonBox->button(QDialogButtonBox::Cancel)->setText(tr("取消"));
    connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);

    QHBoxLayout *groupLayout = new QHBoxLayout;
    groupLayout->addWidget(m_pathGroup);
    groupLayout->addWidget(m_sizeGroup);

    QWidget *scrollWidget = new QWidget(this);
    scrollWidget->setLayout(groupLayout);

    QScrollArea *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setWidget(scrollWidget);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->addWidget(scrollArea);
    mainLayout->addWidget(buttonBox);
    setLayout(mainLayout);

    resize(800, 600);
    translateUI();
}
void LibraryLoad_Dialog::translateUI()
{
    setWindowTitle(tr("动态库加载设置"));
    if (m_pathGroup)
    {
        m_pathGroup->setTitle(tr("库路径(以@开头意味着加载到该库即停止,不尝试后面的Easy_Desktop提供的默认配置)"));
    }
    if (m_sizeGroup)
    {
        m_sizeGroup->setTitle(tr("类大小"));
    }

    QDialogButtonBox *buttonBox = findChild<QDialogButtonBox*>();
    if (buttonBox)
    {
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Ok))
        {
            btn->setText(tr("确定"));
        }
        if (QPushButton *btn = buttonBox->button(QDialogButtonBox::Cancel))
        {
            btn->setText(tr("取消"));
        }
    }
}
void LibraryLoad_Dialog::showDialog(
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
                )> onAccepted,
        std::function<void()> onRejected,
        std::function<void(
                QString, QString, QString, QString, QString,
                QString, QString, QString, QString, QString,
                QString, QString, QString, QString, QString,
                QString, QString, QString, QString, QString,
                QString, QString,
                size_t, size_t, size_t, size_t,
                size_t, size_t, size_t
                )> *dialogUpdateFunc)
{
    // 收集初始值（顺序必须与 kPathNames / kSizeNames 一致）
    QStringList paths = {
        path_Qt5Network,
        path_Qt5Pdf,
        path_Qt5Svg,
        path_KF5WindowSystem,
        path_libpulse,
        path_libpulse_simple,
        path_libasound,
        path_libcairo,
        path_libarchive,
        path_librsvg,
        path_libglib,
        path_dbus1,
        path_X11,
        path_Xext,
        path_Poppler,
        path_libavformat,
        path_libavcodec,
        path_libavutil,
        path_libswscale,
        path_libswresample,
        path_libavfilter,
        path_wayland_client
    };

    QList<size_t> sizes = {
        size_QNetworkAccessManager,
        size_QNetworkRequest,
        size_QPdfDocument,
        size_QPdfPageNavigation,
        size_QSvgRenderer,
        size_poppler_image,
        size_poppler_page_renderer
    };

    LibraryLoad_Dialog *dialog = new LibraryLoad_Dialog(parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setModal(false);
    dialog->initUI(paths, sizes);

    if (dialogUpdateFunc)
    {
        *dialogUpdateFunc = [dialog](
                QString p1,  QString p2,  QString p3,  QString p4,  QString p5,
                QString p6,  QString p7,  QString p8,  QString p9,  QString p10,
                QString p11, QString p12, QString p13, QString p14, QString p15,
                QString p16, QString p17, QString p18, QString p19, QString p20,
                QString p21, QString p22,
                size_t s1, size_t s2, size_t s3, size_t s4,
                size_t s5, size_t s6, size_t s7)
        {
            QMessageBox::StandardButton ans = QMessageBox::question(
                        nullptr,
                        tr("确认信息"),
                        tr("动态加载参数已更新,是否接收并设置到编辑框"));
            if (ans != QMessageBox::Yes)
            {
                return;
            }

            QStringList update_paths = {
                p1,  p2,  p3,  p4,  p5,
                p6,  p7,  p8,  p9,  p10,
                p11, p12, p13, p14, p15,
                p16, p17, p18, p19, p20,
                p21, p22
            };

            QList<size_t> update_sizes = {
                s1, s2, s3, s4,
                s5, s6, s7
            };

            for (int i = 0; i < dialog->m_pathEditors.count() && i < update_paths.size(); ++i)
            {
                dialog->m_pathEditors[i].second->setText(update_paths[i]);
            }

            for (int i = 0; i < dialog->m_sizeEditors.count() && i < update_sizes.size(); ++i)
            {
                dialog->m_sizeEditors[i].second->setValue(static_cast<int>(update_sizes[i]));
            }
        };
    }

    QObject::connect(dialog, &QDialog::accepted, [dialog, onAccepted]()
    {
        // 从控件读取新值
        QStringList newPaths;
        for (auto &pair : dialog->m_pathEditors)
        {
            newPaths.append(pair.second->text());
        }

        QList<size_t> newSizes;
        for (auto &pair : dialog->m_sizeEditors)
        {
            newSizes.append(static_cast<size_t>(pair.second->value()));
        }

        if (onAccepted)
        {
            onAccepted(
                newPaths[0],  newPaths[1],  newPaths[2],  newPaths[3],  newPaths[4],
                newPaths[5],  newPaths[6],  newPaths[7],  newPaths[8],  newPaths[9],
                newPaths[10], newPaths[11], newPaths[12], newPaths[13], newPaths[14],
                newPaths[15], newPaths[16], newPaths[17], newPaths[18], newPaths[19],
                newPaths[20], newPaths[21],
                newSizes[0], newSizes[1], newSizes[2], newSizes[3],
                newSizes[4], newSizes[5], newSizes[6]
            );
        }
    });

    if (onRejected)
    {
        QObject::connect(dialog, &QDialog::rejected, [onRejected]()
        {
            onRejected();
        });
    }

    dialog->show();
}
