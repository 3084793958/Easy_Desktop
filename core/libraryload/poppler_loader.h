#ifndef POPPLER_LOADER_H
#define POPPLER_LOADER_H

#include <QObject>
#include <QImage>
#include <QSizeF>
#include <QString>
#include <functional>
#include <atomic>
#include <mutex>
#include <string>

#include "interfaces/loader/poppler_loader_interface.h"

class Poppler_Loader : public QObject, public Poppler_Loader_Interface
{
    Q_OBJECT
public:
    static Poppler_Loader *instance();
    static void cleanup();
    Poppler_Loader(const Poppler_Loader &) = delete;
    Poppler_Loader &operator=(const Poppler_Loader &) = delete;

    int loadLibrary(bool force = false) override;
    bool isLoaded() const override;
    P_Version loader_version() override;

    void *createDocument(const QString &filePath) override;
    void destroyDocument(void *doc) override;
    int documentPages(const void *doc) override;
    void *documentCreatePage(const void *doc, int index) override;

    void destroyPage(void *page) override;
    QSizeF pageSize(const void *page) override;

    QImage pageRenderToImageEx(const void *page, double dpiX, double dpiY, int cropX, int cropY, int cropW, int cropH, int rotation, bool decodeAlpha) override;

private:
    explicit Poppler_Loader(QObject *parent = nullptr);
    ~Poppler_Loader() override;

    QImage renderRaw(const void *page, double dpiX, double dpiY, int cropX, int cropY, int cropW, int cropH, int rotation, unsigned int paperColor);

    typedef void *(*DocumentLoadFromFile)(const std::string &, const std::string &, const std::string &);
    typedef void (*DocumentDestructor)(void *);
    typedef int (*DocumentPages)(const void *);
    typedef void *(*DocumentCreatePage)(const void *, int);
    typedef void (*PageDestructor)(void *);
    typedef void (*PageRect)(void *, const void *, int);
    typedef void (*PageRendererConstructor)(void *);
    typedef void (*PageRendererDestructor)(void *);
    typedef void (*PageRendererSetPaperColor)(void *, unsigned int);
    typedef void (*PageRendererSetImageFormat)(void *, int);
    typedef void (*PageRendererSetRenderHints)(void *, unsigned int);
    typedef void (*PageRendererRenderPage)(void *, const void *, const void *, double, double, int, int, int, int, int);
    typedef const char *(*ImageConstData)(const void *);
    typedef int (*ImageBytesPerRow)(const void *);
    typedef int (*ImageWidth)(const void *);
    typedef int (*ImageHeight)(const void *);
    typedef bool (*ImageIsValid)(const void *);
    typedef int (*ImageFormat)(const void *);
    typedef void (*ImageDestructor)(void *);

    DocumentLoadFromFile m_docLoadFromFile = nullptr;
    DocumentDestructor m_docDtor = nullptr;
    DocumentPages m_docPages = nullptr;
    DocumentCreatePage m_docCreatePage = nullptr;
    PageDestructor m_pageDtor = nullptr;
    PageRect m_pageRect = nullptr;
    PageRendererConstructor m_rendererCtor = nullptr;
    PageRendererDestructor m_rendererDtor = nullptr;
    PageRendererSetPaperColor m_rendererSetPaperColor = nullptr;
    PageRendererSetImageFormat m_rendererSetImageFormat = nullptr;
    PageRendererSetRenderHints m_rendererSetRenderHints = nullptr;
    PageRendererRenderPage m_rendererRenderPage = nullptr;
    ImageConstData m_imageConstData = nullptr;
    ImageBytesPerRow m_imageBytesPerRow = nullptr;
    ImageWidth m_imageWidth = nullptr;
    ImageHeight m_imageHeight = nullptr;
    ImageIsValid m_imageIsValid = nullptr;
    ImageFormat m_imageFormat = nullptr;
    ImageDestructor m_imageDtor = nullptr;

    static std::atomic<Poppler_Loader *> m_instance;
    static std::mutex m_mutex;
};

#endif // POPPLER_LOADER_H
