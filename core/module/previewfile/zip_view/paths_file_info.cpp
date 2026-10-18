#include "paths_file_info.h"
#include <math.h>
#include <cmath>

Paths_File_Info::Paths_File_Info(QString m_name, QString m_date, QString m_time, QString m_length)
    :name(m_name)
    ,date(m_date)
    ,time(m_time)
    ,length(m_length)
{}
QString Paths_File_Info::formatSize(qint64 bytes)
{
    const char* units[] = {"B", "KiB", "MiB", "GiB"};
    double value = bytes;
    int unitIdx = 0;
    while (unitIdx < 3 && value > 2048.0)
    {
        value /= 1024.0;
        ++unitIdx;
    }
    return QString("%1 %2").arg(::round(value * 100) / 100).arg(units[unitIdx]);
}
