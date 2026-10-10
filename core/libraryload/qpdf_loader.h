#ifndef QPDF_LOADER_H
#define QPDF_LOADER_H

#include <QObject>
#include <QImage>
#include <QSizeF>
#include <QVector>
#include <QRect>
#include <QSize>
#include <QMargins>
#include <QString>
#include <QHash>
#include <functional>
#include <atomic>
#include <mutex>

#include "interfaces/loader/qpdf_loader_interface.h"

class QScrollBar;
class QWidget;

struct QPdfDocumentRenderOptionsABI
{
    QRect   clipRect;
    QSize   scaledSize;
    quint32 renderFlagsRotationReserved;
    quint32 reserved2;

    QPdfDocumentRenderOptionsABI()
        : clipRect(0, 0, -1, -1)
        , scaledSize(-1, -1)
        , renderFlagsRotationReserved(0)
        , reserved2(0)
    {}
};

class QPdf_Loader : public QObject, public QPdf_Loader_Interface
{
    Q_OBJECT

public:
    enum PageMode
    {
        SinglePage = 0,
        MultiPage = 1
    };

    enum ZoomMode
    {
        CustomZoom = 0,
        FitToWidth = 1,
        FitInView = 2
    };

    static QPdf_Loader *instance();
    static void cleanup();
    QPdf_Loader(const QPdf_Loader &) = delete;
    QPdf_Loader &operator=(const QPdf_Loader &) = delete;

    int loadLibrary(bool force = false) override;
    bool isLoaded() const override;
    P_Version loader_version() override;

    // 文档操作
    void *createDocument(QObject *parent = nullptr) override;
    void destroyDocument(void *doc) override;
    bool documentLoad(void *doc, const QString &fileName) override;
    int documentPageCount(const void *doc) override;
    QSizeF documentPageSize(const void *doc, int page) override;
    int documentPageRotation(const void *doc, int page) override;
    void documentClose(void *doc) override;
    QImage documentRender(const void *doc, int page, const QSize &size) override;
    QImage documentRenderClipped(const void *doc, int page, const QSize &fullSize, const QRect &scaledClipRect) override;

    // 页面导航操作
    void *createPageNavigation(QObject *parent = nullptr) override;
    void destroyPageNavigation(void *nav) override;
    void navigationSetDocument(void *nav, void *doc) override;
    int navigationCurrentPage(void *nav) override;
    void navigationSetCurrentPage(void *nav, int page) override;
    void navigationGoToPreviousPage(void *nav) override;
    void navigationGoToNextPage(void *nav) override;

    // 回调管理
    void setCurrentPageChangedCallback(void *nav, std::function<void()> callback) override;
    void removeCurrentPageChangedCallback(void *nav) override;
private slots:
    void onCurrentPageChanged(int page);

private:
    explicit QPdf_Loader(QObject *parent = nullptr);
    ~QPdf_Loader() override;

    // 函数指针类型定义
    typedef void (*PdfDocumentConstructor)(void *instance, QObject *parent);
    typedef void (*PdfDocumentDestructor)(void *instance);
    typedef int (*PdfDocumentLoad)(void *instance, const QString &fileName);
    typedef int (*PdfDocumentPageCount)(const void *instance);
    typedef QSizeF (*PdfDocumentPageSize)(const void *instance, int page);
    typedef void (*PdfDocumentClose)(void *instance);

    typedef void (*PdfDocumentRender)(QImage *ret, const void *instance, int page, QSize size, QPdfDocumentRenderOptionsABI options);

    typedef void (*PageNavigationConstructor)(void *instance, QObject *parent);
    typedef void (*PageNavigationDestructor)(void *instance);
    typedef void (*PageNavigationSetDocument)(void *instance, void *doc);
    typedef int (*PageNavigationCurrentPage)(const void *instance);
    typedef void (*PageNavigationSetCurrentPage)(void *instance, int page);
    typedef void (*PageNavigationGoToPreviousPage)(void *instance);
    typedef void (*PageNavigationGoToNextPage)(void *instance);

    // 函数指针变量
    PdfDocumentConstructor m_docCtor = nullptr;
    PdfDocumentDestructor m_docDtor = nullptr;
    PdfDocumentLoad m_docLoad = nullptr;
    PdfDocumentPageCount m_docPageCount = nullptr;
    PdfDocumentPageSize m_docPageSize = nullptr;
    PdfDocumentClose m_docClose = nullptr;
    PdfDocumentRender m_docRender = nullptr;

    PageNavigationConstructor m_navCtor = nullptr;
    PageNavigationDestructor m_navDtor = nullptr;
    PageNavigationSetDocument m_navSetDocument = nullptr;
    PageNavigationCurrentPage m_navCurrentPage = nullptr;
    PageNavigationSetCurrentPage m_navSetCurrentPage = nullptr;
    PageNavigationGoToPreviousPage m_navGoToPreviousPage = nullptr;
    PageNavigationGoToNextPage m_navGoToNextPage = nullptr;

    QHash<void *, std::function<void()>> m_pageChangeCallbacks;

    QVector<int> m_pageRotations;
    int m_globalRotation = 0;

    static std::atomic<QPdf_Loader *> m_instance;
    static std::mutex m_mutex;
};

#endif // QPDF_LOADER_H
