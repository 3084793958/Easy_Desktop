#include "poppler_loader.h"
#include "global_loader.h"

#include <new>
#include <cstring>

namespace poppler
{
    enum ImageFormat
    {
        ImageFormatInvalid = -1,
        ImageFormatArgb32  = 0,
        ImageFormatRgb24   = 1
    };
}

std::atomic<Poppler_Loader *> Poppler_Loader::m_instance{nullptr};
std::mutex Poppler_Loader::m_mutex;

Poppler_Loader *Poppler_Loader::instance()
{
    auto *tmp = m_instance.load(std::memory_order_acquire);
    if (!tmp)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.load(std::memory_order_relaxed);
        if (!tmp)
        {
            tmp = new Poppler_Loader();
            m_instance.store(tmp, std::memory_order_release);
        }
    }
    return tmp;
}
void Poppler_Loader::cleanup()
{
    Poppler_Loader *tmp = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.exchange(nullptr, std::memory_order_acq_rel);
    }
    if (tmp)
    {
        delete tmp;
    }
}
Poppler_Loader::Poppler_Loader(QObject *parent)
    : QObject(parent)
{
    loadLibrary();
}
Poppler_Loader::~Poppler_Loader()
{}
int Poppler_Loader::loadLibrary(bool force)
{
    auto loader = Global_Loader::instance();

    QStringList libNames = {
        Global_Loader::defaultPath_Poppler,
        "libpoppler-cpp.so.0",
        "libpoppler-cpp.so",
        "poppler-cpp",
#ifdef USE_PLATFORM_WIN32
        "poppler-cpp.dll",
#endif
        
    };

    int ret = loader->loadLibrary(
        libNames,
        {
            {reinterpret_cast<void **>(&m_docLoadFromFile),       {"_ZN7poppler8document14load_from_fileERKNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEES8_S8_"}},
            {reinterpret_cast<void **>(&m_docDtor),               {"_ZN7poppler8documentD1Ev", "_ZN7poppler8documentD2Ev"}},
            {reinterpret_cast<void **>(&m_docPages),              {"_ZNK7poppler8document5pagesEv"}},
            {reinterpret_cast<void **>(&m_docCreatePage),         {"_ZNK7poppler8document11create_pageEi"}},
            {reinterpret_cast<void **>(&m_pageDtor),              {"_ZN7poppler4pageD1Ev", "_ZN7poppler4pageD2Ev"}},
            {reinterpret_cast<void **>(&m_pageRect),              {"_ZNK7poppler4page9page_rectENS_13page_box_enumE"}},
            {reinterpret_cast<void **>(&m_rendererCtor),          {"_ZN7poppler13page_rendererC1Ev", "_ZN7poppler13page_rendererC2Ev"}},
            {reinterpret_cast<void **>(&m_rendererDtor),          {"_ZN7poppler13page_rendererD1Ev", "_ZN7poppler13page_rendererD2Ev"}},
            {reinterpret_cast<void **>(&m_rendererSetPaperColor), {"_ZN7poppler13page_renderer15set_paper_colorEj"}},
            {reinterpret_cast<void **>(&m_rendererSetImageFormat),{"_ZN7poppler13page_renderer16set_image_formatENS_5image11format_enumE"}},
            {reinterpret_cast<void **>(&m_rendererSetRenderHints),{"_ZN7poppler13page_renderer16set_render_hintsEj"}},
            {reinterpret_cast<void **>(&m_rendererRenderPage),    {"_ZNK7poppler13page_renderer11render_pageEPKNS_4pageEddiiiiNS_13rotation_enumE"}},
            {reinterpret_cast<void **>(&m_imageConstData),        {"_ZNK7poppler5image10const_dataEv"}},
            {reinterpret_cast<void **>(&m_imageBytesPerRow),      {"_ZNK7poppler5image13bytes_per_rowEv"}},
            {reinterpret_cast<void **>(&m_imageWidth),            {"_ZNK7poppler5image5widthEv"}},
            {reinterpret_cast<void **>(&m_imageHeight),           {"_ZNK7poppler5image6heightEv"}},
            {reinterpret_cast<void **>(&m_imageIsValid),          {"_ZNK7poppler5image8is_validEv"}},
            {reinterpret_cast<void **>(&m_imageFormat),           {"_ZNK7poppler5image6formatEv"}},
            {reinterpret_cast<void **>(&m_imageDtor),             {"_ZN7poppler5imageD1Ev", "_ZN7poppler5imageD2Ev"}}
        },
        "PopplerCpp",
        force
    );

    bool criticalOk = true;
    criticalOk &= (m_docLoadFromFile != nullptr);
    criticalOk &= (m_docDtor != nullptr);
    criticalOk &= (m_docPages != nullptr);
    criticalOk &= (m_docCreatePage != nullptr);
    criticalOk &= (m_pageDtor != nullptr);
    criticalOk &= (m_pageRect != nullptr);
    criticalOk &= (m_rendererCtor != nullptr);
    criticalOk &= (m_rendererDtor != nullptr);
    criticalOk &= (m_rendererSetPaperColor != nullptr);
    criticalOk &= (m_rendererSetImageFormat != nullptr);
    criticalOk &= (m_rendererSetRenderHints != nullptr);
    criticalOk &= (m_rendererRenderPage != nullptr);
    criticalOk &= (m_imageConstData != nullptr);
    criticalOk &= (m_imageBytesPerRow != nullptr);
    criticalOk &= (m_imageWidth != nullptr);
    criticalOk &= (m_imageHeight != nullptr);
    criticalOk &= (m_imageIsValid != nullptr);
    criticalOk &= (m_imageFormat != nullptr);
    criticalOk &= (m_imageDtor != nullptr);

    if (!criticalOk)
    {
        return -1;
    }

    return ret;
}
bool Poppler_Loader::isLoaded() const
{
    return m_docLoadFromFile && m_docDtor && m_docPages && m_docCreatePage &&
           m_pageDtor && m_pageRect && m_rendererCtor && m_rendererDtor &&
           m_rendererSetPaperColor && m_rendererSetImageFormat &&
           m_rendererSetRenderHints && m_rendererRenderPage &&
           m_imageConstData && m_imageBytesPerRow &&
           m_imageWidth && m_imageHeight && m_imageIsValid && m_imageFormat && m_imageDtor;
}
P_Version Poppler_Loader::loader_version()
{
    return P_Version{0, 0, 1};
}
void *Poppler_Loader::createDocument(const QString &filePath)
{
    if (!isLoaded())
    {
        return nullptr;
    }
    std::string file = filePath.toStdString();
    std::string empty;
    return m_docLoadFromFile(file, empty, empty);
}
void Poppler_Loader::destroyDocument(void *doc)
{
    if (!doc || !m_docDtor)
    {
        return;
    }
    m_docDtor(doc);
    ::operator delete(doc);
}
int Poppler_Loader::documentPages(const void *doc)
{
    if (!doc || !m_docPages)
    {
        return 0;
    }
    return m_docPages(doc);
}
void *Poppler_Loader::documentCreatePage(const void *doc, int index)
{
    if (!doc || !m_docCreatePage)
    {
        return nullptr;
    }
    return m_docCreatePage(doc, index);
}
void Poppler_Loader::destroyPage(void *page)
{
    if (!page || !m_pageDtor)
    {
        return;
    }
    m_pageDtor(page);
    ::operator delete(page);
}
QSizeF Poppler_Loader::pageSize(const void *page)
{
    if (!page || !m_pageRect)
    {
        return QSizeF();
    }
    double rect[4];
    m_pageRect(rect, page, 0);
    return QSizeF(rect[2] - rect[0], rect[3] - rect[1]);
}
QImage Poppler_Loader::renderRaw(const void *page, double dpiX, double dpiY,
                                 int cropX, int cropY, int cropW, int cropH,
                                 int rotation, unsigned int paperColor)
{
    if (!page || !m_rendererCtor || !m_rendererDtor ||
        !m_rendererSetPaperColor || !m_rendererSetImageFormat ||
        !m_rendererRenderPage ||
        !m_imageIsValid || !m_imageWidth || !m_imageHeight ||
        !m_imageConstData || !m_imageBytesPerRow ||
        !m_imageFormat || !m_imageDtor)
    {
        return QImage();
    }

    void *rendererRaw = ::operator new(Global_Loader::size_poppler_page_renderer);
    m_rendererCtor(rendererRaw);

    if (m_rendererSetRenderHints)
    {
        m_rendererSetRenderHints(rendererRaw, 0x0000000Fu);
    }

    m_rendererSetPaperColor(rendererRaw, paperColor);
    m_rendererSetImageFormat(rendererRaw, 3);

    void *imageRaw = ::operator new(Global_Loader::size_poppler_image);

    m_rendererRenderPage(imageRaw, rendererRaw, page,
                         dpiX, dpiY,
                         cropX, cropY, cropW, cropH,
                         rotation);

    m_rendererDtor(rendererRaw);
    ::operator delete(rendererRaw);

    if (!m_imageIsValid(imageRaw))
    {
        m_imageDtor(imageRaw);
        ::operator delete(imageRaw);
        return QImage();
    }

    const int width         = m_imageWidth(imageRaw);
    const int height        = m_imageHeight(imageRaw);
    const int bytes_per_row = m_imageBytesPerRow(imageRaw);
    const char *data        = m_imageConstData(imageRaw);
    const int format        = m_imageFormat(imageRaw);

    QImage::Format qFormat = QImage::Format_ARGB32;
    switch (format)
    {
    case poppler::ImageFormatArgb32:
    {
        qFormat = QImage::Format_ARGB32;
        break;
    }
    case poppler::ImageFormatRgb24:
    {
        qFormat = QImage::Format_RGB32;
        break;
    }
    default:
    {
        qFormat = QImage::Format_ARGB32;
        break;
    }
    }

    QImage qimg(reinterpret_cast<const uchar *>(data), width, height, bytes_per_row, qFormat);
    QImage result = qimg.copy();

    m_imageDtor(imageRaw);
    ::operator delete(imageRaw);

    return result;
}
QImage Poppler_Loader::pageRenderToImageEx(const void *page, double dpiX, double dpiY,
                                           int cropX, int cropY, int cropW, int cropH,
                                           int rotation, bool decodeAlpha)
{
    if (!decodeAlpha)
    {
        QImage img = renderRaw(page, dpiX, dpiY, cropX, cropY, cropW, cropH,
                               rotation, 0xFFFFFFu);
        if (img.isNull())
        {
            return img;
        }
        if (img.format() != QImage::Format_RGB32)
        {
            img = img.convertToFormat(QImage::Format_RGB32);
        }
        return img;
    }

    QImage imgBlack = renderRaw(page, dpiX, dpiY, cropX, cropY, cropW, cropH, rotation, 0x000000u);
    if (imgBlack.isNull())
    {
        return QImage();
    }

    QImage imgWhite = renderRaw(page, dpiX, dpiY, cropX, cropY, cropW, cropH, rotation, 0xFFFFFFu);
    if (imgWhite.isNull())
    {
        return imgBlack;
    }

    if (imgBlack.size() != imgWhite.size())
    {
        return imgBlack;
    }

    if (imgBlack.format() != QImage::Format_ARGB32)
    {
        imgBlack = imgBlack.convertToFormat(QImage::Format_ARGB32);
    }
    if (imgWhite.format() != QImage::Format_ARGB32)
    {
        imgWhite = imgWhite.convertToFormat(QImage::Format_ARGB32);
    }

    const int width  = imgBlack.width();
    const int height = imgBlack.height();

    QImage out(width, height, QImage::Format_ARGB32_Premultiplied);

    for (int y = 0; y < height; ++y)
    {
        const QRgb *lineB = reinterpret_cast<const QRgb *>(imgBlack.constScanLine(y));
        const QRgb *lineW = reinterpret_cast<const QRgb *>(imgWhite.constScanLine(y));
        QRgb *outLine = reinterpret_cast<QRgb *>(out.scanLine(y));

        for (int x = 0; x < width; ++x)
        {
            const int rb = qRed(lineB[x]);
            const int gb = qGreen(lineB[x]);
            const int bb = qBlue(lineB[x]);

            const int rw = qRed(lineW[x]);
            const int gw = qGreen(lineW[x]);
            const int bw = qBlue(lineW[x]);

            int invA = ((rw - rb) + (gw - gb) + (bw - bb)) / 3;
            invA = qBound(0, invA, 255);

            outLine[x] = qRgba(rb, gb, bb, 255 - invA);
        }
    }

    return out;
}
