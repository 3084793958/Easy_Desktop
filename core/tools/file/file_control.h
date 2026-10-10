#ifndef FILE_CONTROL_H
#define FILE_CONTROL_H

class QString;
struct File_Control
{
    static bool CopyWithCopyFileRange(const QString &srcPath, const QString &dstPath);
    static bool CopyRecursively(const QString &src, const QString &dst);
    static void Copy_File(const QString &srcPath, QString dstPath, const bool &cut, int *autoConflictStrategy);
    static QString FilenameForBash(QString filename);

    static bool CreateSymbolicLink(const QString &targetPath, const QString &linkPath, int *autoConflictStrategy);
};
#endif // FILE_CONTROL_H
