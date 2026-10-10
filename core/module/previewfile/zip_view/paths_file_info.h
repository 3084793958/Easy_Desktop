#ifndef PATHS_FILE_INFO_H
#define PATHS_FILE_INFO_H

#include <QString>

struct Paths_File_Info
{
    QString name = "";
    QString date = "";
    QString time = "";
    QString length = "";
    Paths_File_Info(QString m_name = "", QString m_date = "", QString m_time = "", QString m_length = "");

    static QString formatSize(qint64 bytes);
};

#endif // PATHS_FILE_INFO_H
