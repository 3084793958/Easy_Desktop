#ifndef QSVG_LOADER_H
#define QSVG_LOADER_H

#include <QString>
#include <QSize>
#include <QRectF>
#include <QPainter>

#include <atomic>
#include <mutex>

#include "interfaces/loader/qsvg_loader_interface.h"

class QSvg_Loader : public QSvg_Loader_Interface
{
public:
    static QSvg_Loader *instance();
    static void cleanup();

    int loadLibrary(bool force = false) override;
    bool isLoaded() const override;
    P_Version loader_version() override;

    void *create(const QString &fileName) override;
    void destroy(void *renderer) override;

    QSize defaultSize(const void *renderer) override;
    void render(const void *renderer, QPainter *painter, const QRectF &bounds) override;

    bool isValid(const void *renderer) override;

private:
    explicit QSvg_Loader();
    ~QSvg_Loader() override;

    typedef void    (*ConstructFunc)(void *, const QString &, QObject *);
    typedef void    (*DestructFunc)(void *);
    typedef QSize   (*DefaultSizeFunc)(const void *);
    typedef void    (*RenderFunc)(const void *, QPainter *, const QRectF &);
    typedef bool    (*IsValidFunc)(const void *);

    ConstructFunc    m_construct   = nullptr;
    DestructFunc     m_destruct    = nullptr;
    DefaultSizeFunc  m_defaultSize = nullptr;
    RenderFunc       m_render      = nullptr;
    IsValidFunc      m_isValid     = nullptr;

    static std::atomic<QSvg_Loader *> m_instance;
    static std::mutex m_mutex;
};

#endif // QSVG_LOADER_H
