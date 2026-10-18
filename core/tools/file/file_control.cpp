#include "file_control.h"

#include "file_messagebox.h"
#include "createsymbollinks_messagebox.h"

#include "core/tools/my_linux_libs.h"

#include <QFileInfo>
#include <QDir>
#include <QProgressDialog>
#include <QApplication>
#include <QMessageBox>


static bool CopySingleFileWithProgress(const QString &srcPath, const QString &dstPath, QProgressDialog &progress, qint64 &copiedBytes)
{
    QFile srcFile(srcPath);
    if (!srcFile.open(QIODevice::ReadOnly))
    {
        QMessageBox::critical(nullptr, QObject::tr("错误"), QObject::tr("无法打开源文件 %1,权限不足或文件不存在").arg(srcPath));
        return false;
    }
    QFile dstFile(dstPath);
    if (!dstFile.open(QIODevice::WriteOnly))
    {
        QMessageBox::critical(nullptr, QObject::tr("错误"), QObject::tr("无法创建目标文件 %1,请检查权限").arg(dstPath));
        srcFile.close();
        return false;
    }

    const qint64 total = srcFile.size();
    const qint64 chunkSize = 64 * 1024 * 1024;//64MiB
    char *buffer = new char[chunkSize];
    qint64 readBytes = 0;

    while (readBytes < total)
    {
        if (progress.wasCanceled())
        {
            dstFile.close();
            srcFile.close();
            QFile::remove(dstPath);
            delete[] buffer;
            return false;
        }

        qint64 toRead = qMin(chunkSize, total - readBytes);
        qint64 r = srcFile.read(buffer, toRead);
        if (r < 0)
        {
            QMessageBox::critical(nullptr, QObject::tr("错误"), QObject::tr("读取源文件失败,错误码:%1").arg(srcFile.error()));
            dstFile.close();
            srcFile.close();
            QFile::remove(dstPath);
            delete[] buffer;
            return false;
        }
        if (r == 0) break;

        qint64 written = dstFile.write(buffer, r);
        if (written != r)
        {
            QMessageBox::critical(nullptr, QObject::tr("错误"), QObject::tr("写入目标文件失败,请检查磁盘空间或权限"));
            dstFile.close();
            srcFile.close();
            QFile::remove(dstPath);
            delete[] buffer;
            return false;
        }

        readBytes += r;
        copiedBytes += r;
        progress.setValue(static_cast<int>(copiedBytes));
        QApplication::processEvents();
    }
    delete[] buffer;
    srcFile.close();
    dstFile.close();
    return true;
}

static bool CopyDirectoryWithProgress(const QString &src, const QString &dst, QProgressDialog &progress, qint64 totalBytes, qint64 &copiedBytes)
{
    QDir srcDir(src);
    if (!srcDir.exists())
    {
        QMessageBox::critical(nullptr, QObject::tr("错误"), QObject::tr("源目录不存在：%1").arg(src));
        return false;
    }

    QDir dstDir(dst);
    if (!dstDir.exists() && !dstDir.mkpath("."))
    {
        QMessageBox::critical(nullptr, QObject::tr("错误"), QObject::tr("无法创建目标目录：%1，请检查权限").arg(dst));
        return false;
    }

    QFileInfoList list = srcDir.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot | QDir::Hidden);
    for (const QFileInfo &fi : list)
    {
        if (progress.wasCanceled())
        {
            return false;
        }

        QString newSrc = src + QDir::separator() + fi.fileName();
        QString newDst = dst + QDir::separator() + fi.fileName();
        if (fi.isDir())
        {
            if (!CopyDirectoryWithProgress(newSrc, newDst, progress, totalBytes, copiedBytes))
            {
                return false;
            }
        }
        else
        {
            if (!CopySingleFileWithProgress(newSrc, newDst, progress, copiedBytes))
            {
                return false;
            }
        }
    }
    return true;
}
static qint64 CalculateDirectorySize(const QString &path)
{
    qint64 size = 0;
    QDir dir(path);
    QFileInfoList list = dir.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot | QDir::Hidden);
    for (const QFileInfo &fi : list)
    {
        if (fi.isDir())
        {
            size += CalculateDirectorySize(fi.absoluteFilePath());
        }
        else
        {
            size += fi.size();
        }
    }
    return size;
}
bool File_Control::CopyWithCopyFileRange(const QString &srcPath, const QString &dstPath)
{
    QFile srcFile(srcPath);
    QFile dstFile(dstPath);
    if (!srcFile.open(QIODevice::ReadOnly))
    {
        return false;
    }
    if (!dstFile.open(QIODevice::WriteOnly))
    {
        return false;
    }
    int srcFd = srcFile.handle();
    int dstFd = dstFile.handle();
    qint64 total = srcFile.size();
    qint64 copied = My_Linux_Libs::copyFileRange(srcFd, dstFd, total);
    if (copied < 0)
    {
        return false;
    }
    dstFile.resize(total);
    return true;
}
bool File_Control::CopyRecursively(const QString &src, const QString &dst)
{
    QFileInfo srcInfo(src);
    if (srcInfo.isDir())
    {
        QDir dstDir(dst);
        if (!dstDir.exists() && !dstDir.mkpath("."))
        {
            return false;
        }
        QDir srcDir(src);
        QStringList entries = srcDir.entryList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot | QDir::Hidden);
        for (const QString& entry : entries)
        {
            QString newSrc = src + QDir::separator() + entry;
            QString newDst = dst + QDir::separator() + entry;
            if (!File_Control::CopyRecursively(newSrc, newDst))
            {
                return false;
            }
        }
        return true;
    }
    else
    {
        return QFile::copy(src, dst);
    }
}
void File_Control::Copy_File(const QString &srcPath, QString dstPath, const bool &cut, int *autoConflictStrategy)
{
    QFileInfo srcInfo(srcPath);
    if (srcInfo.isDir())
    {
        QString absSrc = srcInfo.absoluteFilePath();
        QString absDst = QFileInfo(dstPath).absoluteFilePath();
        absSrc = QDir::cleanPath(absSrc);
        absDst = QDir::cleanPath(absDst);
        if (absDst.startsWith(absSrc + QDir::separator()))
        {
            return;
        }
    }
    QFileInfo dstInfo;
    dstInfo.setFile(dstPath);
    if (dstInfo.exists())
    {
        int starategy = -1;
        if (*autoConflictStrategy != -1)
        {
            starategy = *autoConflictStrategy;
        }
        else
        {
            File_MessageBox *msgBox = new File_MessageBox(nullptr, dstPath, &starategy, autoConflictStrategy);
            msgBox->Setup();
            msgBox->deleteLater();
        }
        if (starategy == 2 || (starategy == 0 && srcPath == dstPath))
        {
            return;
        }
        else if (starategy == 1)
        {
            if (dstInfo.exists())
            {
                dstPath += ".copy";
                dstInfo.setFile(dstPath);
            }
            unsigned int copy_add_num = 0;
            QString sec_dst_path = dstPath;
            while (dstInfo.exists())
            {
                copy_add_num++;
                dstPath = sec_dst_path + QString::number(copy_add_num);
                dstInfo.setFile(dstPath);
                if (copy_add_num == 0)
                {
                    return;
                }
            }
        }
    }

    bool success = false;
    qint64 totalBytes = 0;
    qint64 copiedBytes = 0;
    QProgressDialog progress;
    progress.setMinimumDuration(1000);//超过1秒才显示

    if (srcInfo.isDir())
    {
        totalBytes = CalculateDirectorySize(srcPath);
        progress.setRange(0, static_cast<int>(totalBytes));
        progress.setLabelText(QObject::tr("正在复制目录..."));
        progress.setValue(0);
        success = CopyDirectoryWithProgress(srcPath, dstPath, progress, totalBytes, copiedBytes);
    }
    else
    {
        totalBytes = srcInfo.size();
        progress.setRange(0, static_cast<int>(totalBytes));
        progress.setLabelText(QObject::tr("正在复制文件..."));
        progress.setValue(0);
        success = CopySingleFileWithProgress(srcPath, dstPath, progress, copiedBytes);
    }

    if (!success)
    {
        return;
    }

    if (cut)
    {
        if (srcInfo.isDir())
        {
            QDir(srcPath).removeRecursively();
        }
        else
        {
            QFile::remove(srcPath);
        }
    }
}
QString File_Control::FilenameForBash(QString filename)
{
#ifdef USE_PLATFORM_WIN32
    if (!filename.contains('"'))
    {
        return QString("\"%1\"").arg(filename);
    }
    QString escaped = filename;
    escaped.replace("\"", "\\\"");
    return QString("\"%1\"").arg(escaped);
#else
    if (!filename.contains('\''))
    {
        return QString("'%1'").arg(filename);
    }
    QString escaped = filename;
    escaped.replace("'", "'\\''");
    return QString("'%1'").arg(escaped);
#endif
}
bool File_Control::CreateSymbolicLink(const QString &targetPath, const QString &linkPath, int *autoConflictStrategy)
{
    QString finalLinkPath = linkPath;

    if (QFileInfo::exists(finalLinkPath))
    {
        int strategy = -1;
        if (autoConflictStrategy && *autoConflictStrategy != -1)
        {
            strategy = *autoConflictStrategy;
        }
        else
        {
            bool isLink = QFileInfo(finalLinkPath).isSymLink();
            CreateSymbolLinks_MessageBox *msgBox = new CreateSymbolLinks_MessageBox(nullptr, finalLinkPath, isLink, &strategy, autoConflictStrategy);
            msgBox->Setup();
            msgBox->deleteLater();
        }

        if (strategy == 2 || (strategy == 0 && targetPath == linkPath))
        {
            return false;
        }

        if (strategy == 0)
        {
            QFileInfo info(finalLinkPath);
            bool removed = false;
            if (info.isDir())
            {
                removed = QDir(finalLinkPath).removeRecursively();
            }
            else
            {
                removed = QFile::remove(finalLinkPath);
            }

            if (!removed)
            {
                QMessageBox::critical(nullptr, QObject::tr("错误"), QObject::tr("无法删除已有对象 \"%1\",请检查权限").arg(finalLinkPath));
                return false;
            }
        }
        else if (strategy == 1)
        {
            QString basePath = finalLinkPath + ".copy";
            if (QFileInfo::exists(basePath))
            {
                unsigned int copy_add_num = 1;
                while (QFileInfo::exists(basePath + QString::number(copy_add_num)))
                    copy_add_num++;
                finalLinkPath = basePath + QString::number(copy_add_num);
            }
            else
            {
                finalLinkPath = basePath;
            }
        }
    }

    int symlink_err = 0;
    if (!My_Linux_Libs::createSymbolicLink(targetPath, finalLinkPath, &symlink_err))
    {
        QString errMsg;
        My_Linux_Libs::SysErrorKind kind = My_Linux_Libs::classifyError(symlink_err);
        if (kind == My_Linux_Libs::SysErrorKind::PermissionDenied)
        {
            errMsg = QObject::tr("权限不足,无法创建链接");
        }
        else
        {
            errMsg = QObject::tr("创建链接失败:%1").arg(My_Linux_Libs::errnoString(symlink_err));
        }
        QMessageBox::critical(nullptr, QObject::tr("错误"), errMsg);
        return false;
    }
    return true;
}
