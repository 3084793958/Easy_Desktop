#include "qpdf_loader.h"
#include "global_loader.h"

#include <QScrollBar>
#include <QWidget>
#include <QAbstractScrollArea>
#include <QCursor>
#include <QImage>
#include <QTransform>
#include <QFile>
#include <new>

std::atomic<QPdf_Loader *> QPdf_Loader::m_instance{nullptr};
std::mutex QPdf_Loader::m_mutex;

static int readRotateValueAt(const QByteArray &data, int idx, int limit)
{
    if (idx < 0 || idx + 7 > limit)
    {
        return -1;
    }
    int p = idx + 7;
    while (p < limit && (data[p] == ' ' || data[p] == '\t' ||
                         data[p] == '\n' || data[p] == '\r'))
    {
        ++p;
    }
    int e = p;
    while (e < limit && data[e] >= '0' && data[e] <= '9')
    {
        ++e;
    }
    if (e <= p)
    {
        return -1;
    }
    int v = data.mid(p, e - p).toInt();
    v = ((v % 360) + 360) % 360;
    if (v == 0 || v == 90 || v == 180 || v == 270)
    {
        return v;
    }
    return -1;
}
static QVector<int> parsePageRotations(const QByteArray &data, int &globalRotation)
{
    globalRotation = 0;

    {
        int idx = data.indexOf("/Rotate");
        while (idx >= 0)
        {
            int v = readRotateValueAt(data, idx, data.size());
            if (v >= 0)
            {
                globalRotation = v;
                break;
            }
            idx = data.indexOf("/Rotate", idx + 1);
        }
    }

    QVector<int> pageRotations;

    QVector<int> pageTypePositions;
    int searchFrom = 0;
    while (true)
    {
        int typeIdx = data.indexOf("/Type", searchFrom);
        if (typeIdx < 0)
        {
            break;
        }
        searchFrom = typeIdx + 5;

        int p = typeIdx + 5;
        while (p < data.size() &&
               (data[p] == ' ' || data[p] == '\t' || data[p] == '\n' || data[p] == '\r'))
        {
            ++p;
        }
        if (p >= data.size() || data[p] != '/')
        {
            continue;
        }
        int nameStart = p + 1;
        int nameEnd = nameStart;
        while (nameEnd < data.size() &&
               !QChar(data[nameEnd]).isSpace() &&
               data[nameEnd] != '/' && data[nameEnd] != '<' &&
               data[nameEnd] != '[' && data[nameEnd] != '(' &&
               data[nameEnd] != '>' && data[nameEnd] != ']')
        {
            ++nameEnd;
        }
        QByteArray name = data.mid(nameStart, nameEnd - nameStart);
        if (name == "Page")
        {
            pageTypePositions.append(typeIdx);
        }
    }

    if (pageTypePositions.isEmpty())
    {
        return pageRotations;
    }

    for (int i = 0; i < pageTypePositions.size(); ++i)
    {
        const int pos = pageTypePositions.at(i);

        int objStart = pos;
        while (objStart > 0)
        {
            if (objStart >= 3 && data.mid(objStart - 3, 3) == "obj")
            {
                if (objStart == 3 ||
                    QChar(data[objStart - 4]).isSpace() ||
                    QChar(data[objStart - 4]).isDigit())
                {
                    objStart -= 3;
                    break;
                }
            }
            --objStart;
        }

        int objEnd = data.indexOf("endobj", pos);
        if (objEnd < 0)
        {
            objEnd = qMin(pos + 8192, data.size());
        }
        if (objEnd <= objStart)
        {
            pageRotations.append(globalRotation);
            continue;
        }

        int rot = -1;
        int rotIdx = data.indexOf("/Rotate", objStart);
        while (rotIdx >= 0 && rotIdx < objEnd)
        {
            int v = readRotateValueAt(data, rotIdx, objEnd);
            if (v >= 0)
            {
                rot = v;
                break;
            }
            rotIdx = data.indexOf("/Rotate", rotIdx + 1);
        }

        pageRotations.append(rot >= 0 ? rot : globalRotation);
    }

    return pageRotations;
}

QPdf_Loader *QPdf_Loader::instance()
{
    auto *tmp = m_instance.load(std::memory_order_acquire);
    if (!tmp)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.load(std::memory_order_relaxed);
        if (!tmp)
        {
            tmp = new QPdf_Loader();
            m_instance.store(tmp, std::memory_order_release);
        }
    }
    return tmp;
}
void QPdf_Loader::cleanup()
{
    QPdf_Loader *tmp = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.exchange(nullptr, std::memory_order_acq_rel);
    }
    if (tmp)
    {
        delete tmp;
    }
}
QPdf_Loader::QPdf_Loader(QObject *parent)
    : QObject(parent)
{
    loadLibrary();
}
QPdf_Loader::~QPdf_Loader()
{}
int QPdf_Loader::loadLibrary(bool force)
{
    auto loader = Global_Loader::instance();

    int ret = loader->loadLibrary(
        {Global_Loader::defaultPath_Qt5Pdf, "libQt5Pdf.so.5", "libQt5Pdf.so", "Qt5Pdf",
#ifdef USE_PLATFORM_WIN32
        "Qt5Pdf.dll",
#endif
        },
        {
            {reinterpret_cast<void **>(&m_docCtor),              {"_ZN12QPdfDocumentC1EP7QObject", "_ZN12QPdfDocumentC2EP7QObject"}},
            {reinterpret_cast<void **>(&m_docDtor),              {"_ZN12QPdfDocumentD1Ev", "_ZN12QPdfDocumentD2Ev"}},
            {reinterpret_cast<void **>(&m_docLoad),              {"_ZN12QPdfDocument4loadERK7QString"}},
            {reinterpret_cast<void **>(&m_docPageCount),         {"_ZNK12QPdfDocument9pageCountEv"}},
            {reinterpret_cast<void **>(&m_docPageSize),          {"_ZNK12QPdfDocument8pageSizeEi"}},
            {reinterpret_cast<void **>(&m_docClose),             {"_ZN12QPdfDocument5closeEv"}},
            {reinterpret_cast<void **>(&m_docRender),            {"_ZN12QPdfDocument6renderEi5QSize25QPdfDocumentRenderOptions"}},
            {reinterpret_cast<void **>(&m_navCtor),              {"_ZN18QPdfPageNavigationC1EP7QObject", "_ZN18QPdfPageNavigationC2EP7QObject"}},
            {reinterpret_cast<void **>(&m_navDtor),              {"_ZN18QPdfPageNavigationD1Ev", "_ZN18QPdfPageNavigationD2Ev"}},
            {reinterpret_cast<void **>(&m_navSetDocument),       {"_ZN18QPdfPageNavigation11setDocumentEP12QPdfDocument"}},
            {reinterpret_cast<void **>(&m_navCurrentPage),       {"_ZNK18QPdfPageNavigation11currentPageEv"}},
            {reinterpret_cast<void **>(&m_navSetCurrentPage),    {"_ZN18QPdfPageNavigation14setCurrentPageEi"}},
            {reinterpret_cast<void **>(&m_navGoToPreviousPage),  {"_ZN18QPdfPageNavigation16goToPreviousPageEv"}},
            {reinterpret_cast<void **>(&m_navGoToNextPage),      {"_ZN18QPdfPageNavigation12goToNextPageEv"}}
        },
        "Qt5Pdf",
        force
    );

    bool criticalOk = true;
    criticalOk &= (m_docCtor != nullptr);
    criticalOk &= (m_docDtor != nullptr);
    criticalOk &= (m_docLoad != nullptr);
    criticalOk &= (m_docPageCount != nullptr);
    criticalOk &= (m_docPageSize != nullptr);
    criticalOk &= (m_docRender != nullptr);
    criticalOk &= (m_navCtor != nullptr);
    criticalOk &= (m_navDtor != nullptr);
    criticalOk &= (m_navSetDocument != nullptr);
    criticalOk &= (m_navCurrentPage != nullptr);
    criticalOk &= (m_navSetCurrentPage != nullptr);

    if (!criticalOk)
    {
        return -1;
    }

    return ret;
}
bool QPdf_Loader::isLoaded() const
{
    return Global_Loader::instance()->isLoaded("Qt5Pdf");
}
P_Version QPdf_Loader::loader_version()
{
    return P_Version{0, 0, 1};
}
void *QPdf_Loader::createDocument(QObject *parent)
{
    if (!isLoaded() || !m_docCtor)
    {
        return nullptr;
    }
    void *raw = ::operator new(Global_Loader::size_QPdfDocument);
    m_docCtor(raw, parent);
    return raw;
}
void QPdf_Loader::destroyDocument(void *doc)
{
    if (!doc || !m_docDtor)
    {
        return;
    }
    m_docDtor(doc);
    ::operator delete(doc);
}
bool QPdf_Loader::documentLoad(void *doc, const QString &fileName)
{
    if (!doc || !m_docLoad)
    {
        return false;
    }
    const bool ok = m_docLoad(doc, fileName) == 0;
    if (ok)
    {
        QFile file(fileName);
        if (file.open(QIODevice::ReadOnly))
        {
            QByteArray data = file.readAll();
            file.close();
            m_pageRotations = parsePageRotations(data, m_globalRotation);
        }
        else
        {
            m_pageRotations.clear();
            m_globalRotation = 0;
        }
    }
    else
    {
        m_pageRotations.clear();
        m_globalRotation = 0;
    }
    return ok;
}
int QPdf_Loader::documentPageCount(const void *doc)
{
    if (!doc || !m_docPageCount)
    {
        return 0;
    }
    return m_docPageCount(doc);
}
QSizeF QPdf_Loader::documentPageSize(const void *doc, int page)
{
    if (!doc || !m_docPageSize)
    {
        return QSizeF();
    }
    return m_docPageSize(doc, page);
}
int QPdf_Loader::documentPageRotation(const void *doc, int page)
{
    (void) doc;
    if (page >= 0 && page < m_pageRotations.size())
    {
        return m_pageRotations.at(page);
    }
    return m_globalRotation;
}
void QPdf_Loader::documentClose(void *doc)
{
    if (doc && m_docClose)
    {
        m_docClose(doc);
    }
    m_pageRotations.clear();
    m_globalRotation = 0;
}
QImage QPdf_Loader::documentRender(const void *doc, int page, const QSize &size)
{
    if (!doc || !m_docRender)
    {
        return QImage();
    }

    const int rot = documentPageRotation(doc, page);

    QSize rawSize = size;
    if (rot == 90 || rot == 270)
    {
        rawSize.transpose();
    }

    QPdfDocumentRenderOptionsABI opts;

    QImage raw;
    m_docRender(&raw, doc, page, rawSize, opts);

    if (raw.isNull())
    {
        return QImage();
    }

    if (rot == 0)
    {
        return raw;
    }

    QTransform t;
    t.rotate(rot);
    return raw.transformed(t, Qt::FastTransformation);
}
QImage QPdf_Loader::documentRenderClipped(const void *doc, int page, const QSize &fullSize, const QRect &scaledClipRect)
{
    if (!doc || !m_docRender)
    {
        return QImage();
    }

    const int rot = documentPageRotation(doc, page);

    QSize rawSize = fullSize;
    QRect rawClip = scaledClipRect;
    if (rot == 90 || rot == 270)
    {
        rawSize.transpose();
        rawClip = QRect();
    }

    QPdfDocumentRenderOptionsABI opts;
    opts.clipRect = rawClip;

    QImage raw;
    m_docRender(&raw, doc, page, rawSize, opts);

    if (raw.isNull())
    {
        return QImage();
    }

    if (rot == 0)
    {
        return raw;
    }

    QTransform t;
    t.rotate(rot);
    return raw.transformed(t, Qt::FastTransformation);
}
void *QPdf_Loader::createPageNavigation(QObject *parent)
{
    if (!isLoaded() || !m_navCtor)
    {
        return nullptr;
    }
    void *raw = ::operator new(Global_Loader::size_QPdfPageNavigation);
    m_navCtor(raw, parent);
    return raw;
}
void QPdf_Loader::destroyPageNavigation(void *nav)
{
    if (!nav || !m_navDtor)
    {
        return;
    }
    m_navDtor(nav);
    ::operator delete(nav);
}
void QPdf_Loader::navigationSetDocument(void *nav, void *doc)
{
    if (nav && m_navSetDocument)
    {
        m_navSetDocument(nav, doc);
    }
}
int QPdf_Loader::navigationCurrentPage(void *nav)
{
    if (nav && m_navCurrentPage)
    {
        return m_navCurrentPage(nav);
    }
    return 0;
}
void QPdf_Loader::navigationSetCurrentPage(void *nav, int page)
{
    if (nav && m_navSetCurrentPage)
    {
        m_navSetCurrentPage(nav, page);
    }
}
void QPdf_Loader::navigationGoToPreviousPage(void *nav)
{
    if (nav && m_navGoToPreviousPage)
    {
        m_navGoToPreviousPage(nav);
    }
}
void QPdf_Loader::navigationGoToNextPage(void *nav)
{
    if (nav && m_navGoToNextPage)
    {
        m_navGoToNextPage(nav);
    }
}
void QPdf_Loader::setCurrentPageChangedCallback(void *nav, std::function<void()> callback)
{
    if (!nav)
    {
        return;
    }
    m_pageChangeCallbacks.insert(nav, callback);
    QObject *navigation = static_cast<QObject*>(nav);
    connect(navigation, SIGNAL(currentPageChanged(int)), this, SLOT(onCurrentPageChanged(int)));
}
void QPdf_Loader::removeCurrentPageChangedCallback(void *nav)
{
    if (!nav)
    {
        return;
    }
    QObject *navigation = static_cast<QObject*>(nav);
    disconnect(navigation, SIGNAL(currentPageChanged(int)), this, SLOT(onCurrentPageChanged(int)));
    m_pageChangeCallbacks.remove(nav);
}
void QPdf_Loader::onCurrentPageChanged(int)
{
    QObject *navObj = sender();
    if (!navObj)
    {
        return;
    }
    void *nav = static_cast<void *>(navObj);
    auto it = m_pageChangeCallbacks.find(nav);
    if (it != m_pageChangeCallbacks.end() && it.value())
    {
        it.value()();
    }
}
