#include "my_linux_libs.h"

#include <QProcess>
#include <QFileInfo>
#include "file/file_control.h"
#include <QMimeDatabase>
#include <QDir>
#include <QSettings>
#include <QRegularExpression>
#include <math.h>

#include <iostream>
#include <string>
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <cstring>
#include <cerrno>

#include "commandblacklist.h"

void My_Linux_Libs::make_command(const QString &running_path, const QString &process_string)
{
    if (process_string.isEmpty())
    {
        return;
    }

    // 黑名单检查 + 用户确认
    if (!CommandBlacklist::instance().confirmExecution(process_string, nullptr))
    {
        return;
    }

    QProcess process;
    process.setProgram("/bin/bash");
    if (pathExists(running_path) && isDirectory(running_path))
    {
        process.setWorkingDirectory(running_path);
    }
    process.setArguments(QStringList() << "-c" << process_string);
    process.setStandardOutputFile(null_device());
    process.setStandardErrorFile(null_device());
    process.startDetached();
}
QString My_Linux_Libs::get_command_by_file(const QString &file_path)
{
    QMimeDatabase mimeDb;
    QMimeType mimeType = mimeDb.mimeTypeForFile(file_path);
    QString mime_type = mimeType.name();


    if (mime_type == "application/x-desktop")
    {
        QSettings desktopSettings(file_path, QSettings::IniFormat);
        desktopSettings.setIniCodec("UTF-8");
        desktopSettings.beginGroup("Desktop Entry");
        QString exec = desktopSettings.value("Exec", "ls").toString();
        desktopSettings.endGroup();
        exec.replace("%f", "");
        exec.replace("%F", "");
        exec.replace("%u", "");
        exec.replace("%U", "");
        QRegularExpression placeholderRegex("%[a-zA-Z]");
        exec.replace(placeholderRegex, "");
        return exec;
    }

    QString desktopFileName = get_default_application(mime_type);
    if (desktopFileName.isEmpty())
    {
        return file_path;
    }

    QStringList searchPaths =
    {
        QDir::home().filePath(".local/share/applications"),
        "/usr/local/share/applications",
        "/usr/share/applications"
    };

    QString exec_command;
    for (const QString &path : searchPaths)
    {
        QString desktopFilePath = QDir(path).filePath(desktopFileName);
        if (QFile::exists(desktopFilePath))
        {
            QSettings desktopSettings(desktopFilePath, QSettings::IniFormat);
            desktopSettings.beginGroup("Desktop Entry");
            exec_command = desktopSettings.value("Exec", "ls").toString().trimmed();
            desktopSettings.endGroup();
            break;
        }
    }

    if (exec_command.isEmpty())
    {
        return file_path;
    }


    exec_command.replace("%f", File_Control::FilenameForBash(QDir::toNativeSeparators(file_path)));
    exec_command.replace("%F", File_Control::FilenameForBash(QDir::toNativeSeparators(file_path)));
    exec_command.replace("%u", File_Control::FilenameForBash(QDir::toNativeSeparators(file_path)));
    exec_command.replace("%U", File_Control::FilenameForBash(QDir::toNativeSeparators(file_path)));
    QRegularExpression placeholderRegex("%[a-zA-Z]");
    exec_command.replace(placeholderRegex, "");

    return exec_command;
}
QString My_Linux_Libs::get_default_application(const QString &mimeType)
{
    QStringList configPaths =
    {
        QDir::home().filePath(".config/mimeapps.list"),
        "/etc/xdg/mimeapps.list",
        "/usr/share/applications/mimeapps.list",
        "/usr/share/applications/defaults.list"
    };

    for (const QString &configPath : configPaths)
    {
        if (!QFile::exists(configPath))
        {
            continue;
        }
        QSettings settings(configPath, QSettings::IniFormat);
        settings.beginGroup("Default Applications");
        QString desktop = settings.value(mimeType).toString();
        settings.endGroup();

        if (!desktop.isEmpty())
        {
            if (!desktop.endsWith(".desktop"))
            {
                desktop += ".desktop";
            }
            return desktop;
        }
    }
    return QString();
}



void My_Linux_Libs::get_cpu_data(QVector<double> &each_cpu_data, QList<QPair<unsigned long long, unsigned long long>> &last_data, QList<QPair<unsigned long long, unsigned long long>> &new_data)
{
    each_cpu_data.clear();
    FILE *fp = fopen("/proc/stat", "r");
    if (!fp) return;
    char line[256];
    while (fgets(line, sizeof(line), fp))
    {
        if (strncmp(line, "cpu", 3) == 0)
        {
            unsigned long long user;
            unsigned long long nice;
            unsigned long long system;
            unsigned long long idle;
            unsigned long long iowait;
            unsigned long long irq;
            unsigned long long softirq;
            unsigned long long steal;
            unsigned long long guest;
            unsigned long long guest_nice;
            sscanf(line, "%*s %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu", &user, &nice, &system, &idle, &iowait, &irq, &softirq, &steal, &guest, &guest_nice);
            unsigned long long curr_idle = idle + iowait;
            unsigned long long curr_non_idle = user + nice + system + irq + softirq + steal;
            unsigned long long curr_total = curr_idle + curr_non_idle;
            new_data << qMakePair(curr_non_idle, curr_total);
        }
    }
    if (fp) fclose(fp);
    if (last_data.isEmpty())
    {
        last_data = new_data;
        new_data.clear();
        return;
    }
    for (int i = 0; i < new_data.count(); i++)
    {
        double res = 0.0;
        unsigned long long total_diff = new_data[i].second - last_data[i].second;
        unsigned long long non_idle_diff = new_data[i].first - last_data[i].first;
        if (total_diff == 0)
        {
            res = 0.0;
        }
        else
        {
            res = (static_cast<double>(non_idle_diff) / total_diff) * 100.0;
        }
        each_cpu_data.push_back(res);
    }
    last_data = new_data;
    new_data.clear();
}
void My_Linux_Libs::get_disk_data(unsigned long long &last_Tra, unsigned long long &last_Rec, unsigned long long &new_Tra, unsigned long long &new_Rec)
{
    FILE *fp = fopen("/proc/diskstats", "r");
    if (!fp) return;
    char line[512];
    last_Tra = new_Tra;
    last_Rec = new_Rec;
    new_Tra = 0;
    new_Rec = 0;
    while (fgets(line, sizeof(line), fp))
    {
        if (strstr(line, "loop") || strstr(line, "dm-") || strstr(line, "ram") || strstr(line, "sr"))
        {
            continue;
        }
        if (!(strstr(line, "sd") || strstr(line, "hd") || strstr(line, "nvme") || strstr(line, "vd")))
        {
            continue;
        }
        unsigned long long index = 1,Rec_data = 0, Tra_data = 0;
        sscanf(line, "%*d %llu %*s %*u %*u %llu %*u %*u %*u %llu %*u", &index, &Rec_data, &Tra_data);
        //if (index != 0) return;//都怪你,泄漏了
        if (index != 0) continue;
        new_Tra += Tra_data;//读取
        new_Rec += Rec_data;//写入
    }
    if (fp) fclose(fp);
}
void My_Linux_Libs::get_net_data(unsigned long long &last_Tra, unsigned long long &last_Rec, unsigned long long &new_Tra, unsigned long long &new_Rec)
{
    FILE *fp = fopen("/proc/net/dev", "r");
    if (!fp) return;
    char line[512];
    fgets(line, sizeof(line), fp);
    fgets(line, sizeof(line), fp);//跳行
    last_Tra = new_Tra;
    last_Rec = new_Rec;
    new_Tra = 0;
    new_Rec = 0;
    while (fgets(line, sizeof(line), fp))
    {
        if (strncmp(line, "lo:", 3) == 0)
        {
            continue;
        }
        unsigned long long Rec_data = 0, Tra_data = 0;
        sscanf(line, "%*s %llu %*u %*u %*u %*u %*u %*u %*u %llu %*u", &Rec_data, &Tra_data);
        new_Tra += Tra_data;
        new_Rec += Rec_data;
    }
    if (fp) fclose(fp);
}
void My_Linux_Libs::get_ram_data(double &ram_data, double &swap_data, QString &ram_data_str, QString &swap_data_str)
{
    FILE *fp = fopen("/proc/meminfo", "r");
    if (!fp) return;
    char line[256];
    long total_mem = 0, free_mem = 0;
    long total_swap = 0, free_swap = 0;
    while (fgets(line, sizeof(line), fp))
    {
        if (strstr(line, "MemTotal:"))
        {
            sscanf(line, "MemTotal: %ld kB", &total_mem);
        }
        else if (strstr(line, "MemFree:"))
        {
            sscanf(line, "MemFree: %ld kB", &free_mem);
        }
        else if (strstr(line, "SwapTotal:"))
        {
            sscanf(line, "SwapTotal: %ld kB", &total_swap);
        }
        else if (strstr(line, "SwapFree:"))
        {
            sscanf(line, "SwapFree: %ld kB", &free_swap);
        }
    }
    if (fp) fclose(fp);
    ram_data = static_cast<double>(total_mem - free_mem) / total_mem * 100;
    swap_data = static_cast<double>(total_swap - free_swap) / total_swap * 100;
    double ram_res = total_mem - free_mem;//kB
    double res1 = std::round(ram_res * 100) / 100;
    ram_data_str = QString("%1KiB").arg(res1);
    if (ram_res > 2048.0)
    {
        ram_res /= 1024;//mB
        double res = std::round(ram_res * 100) / 100;
        ram_data_str = QString("%1MiB").arg(res);
    }
    if (ram_res > 2048.0)
    {
        ram_res /= 1024;//gB
        double res = std::round(ram_res * 100) / 100;
        ram_data_str = QString("%1GiB").arg(res);

    }
    double swap_res = total_swap - free_swap;//kB
    double res2 = std::round(swap_res * 100) / 100;
    swap_data_str = QString("%1KiB").arg(res2);
    if (swap_res > 2048.0)
    {
        swap_res /= 1024;//mB
        double res = std::round(swap_res * 100) / 100;
        swap_data_str = QString("%1MiB").arg(res);
    }
    if (swap_res > 2048.0)
    {
        swap_res /= 1024;//gB
        double res = std::round(swap_res * 100) / 100;
        swap_data_str = QString("%1GiB").arg(res);
    }
}

bool My_Linux_Libs::is_root()
{
    return geteuid() == 0;
}
void My_Linux_Libs::save_BackUp(std::function<void (QString)> func)
{
    func("/tmp/Easy_Desktop/backup_config.ini");
}
QString My_Linux_Libs::null_device()
{
    return "/dev/null";
}
bool My_Linux_Libs::atomicReplace(const QString &tempPath, const QString &targetPath)
{
    QByteArray tempUtf8 = tempPath.toUtf8();
    QByteArray targetUtf8 = targetPath.toUtf8();
    if (::rename(tempUtf8.constData(), targetUtf8.constData()) == 0)
    {
        return true;
    }
    return false;
}
bool My_Linux_Libs::setPermissions600(const QString &filePath)
{
    QByteArray pathUtf8 = filePath.toUtf8();
    if (::chmod(pathUtf8.constData(), S_IRUSR | S_IWUSR) == 0)
    {
        return true;
    }
    return false;
}
void My_Linux_Libs::expandPath(QString &expandedPath)
{
    if (expandedPath.startsWith('~'))
    {
        if (expandedPath.size() == 1 || expandedPath.at(1) == '/')
        {
            expandedPath.replace(0, 1, QDir::homePath());
        }
    }
}


bool My_Linux_Libs::pathExists(const QString &path)
{
    QFileInfo info(path);
    return info.exists();
}
bool My_Linux_Libs::isDirectory(const QString &path)
{
    QFileInfo info(path);
    return info.isDir();
}
bool My_Linux_Libs::isFile(const QString &path)
{
    QFileInfo info(path);
    return info.isFile();
}
