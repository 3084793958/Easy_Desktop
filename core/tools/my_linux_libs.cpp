#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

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
#include <cstdint>

#ifdef Q_OS_LINUX
#include <sys/mman.h>
#include <csignal>
#include <execinfo.h>
#endif

#include "commandblacklist.h"

#ifdef USE_PLATFORM_WIN32
#  include "my_win_libs.h"
#endif

#ifndef USE_PLATFORM_WIN32

void My_Linux_Libs::make_command(const QString &running_path, const QString &process_string)
{
    if (process_string.isEmpty())
    {
        return;
    }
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
    if (!fp)
    {
        return;
    }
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
            sscanf(line, "%*s %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu",
                   &user, &nice, &system, &idle, &iowait, &irq, &softirq, &steal, &guest, &guest_nice);
            unsigned long long curr_idle = idle + iowait;
            unsigned long long curr_non_idle = user + nice + system + irq + softirq + steal;
            unsigned long long curr_total = curr_idle + curr_non_idle;
            new_data << qMakePair(curr_non_idle, curr_total);
        }
    }
    if (fp)
    {
        fclose(fp);
    }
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
    if (!fp)
    {
        return;
    }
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
        unsigned long long index = 1, Rec_data = 0, Tra_data = 0;
        sscanf(line, "%*d %llu %*s %*u %*u %llu %*u %*u %*u %llu %*u", &index, &Rec_data, &Tra_data);
        if (index != 0)
        {
            continue;
        }
        new_Tra += Tra_data;
        new_Rec += Rec_data;
    }
    if (fp)
    {
        fclose(fp);
    }
}
void My_Linux_Libs::get_net_data(unsigned long long &last_Tra, unsigned long long &last_Rec, unsigned long long &new_Tra, unsigned long long &new_Rec)
{
    FILE *fp = fopen("/proc/net/dev", "r");
    if (!fp)
    {
        return;
    }
    char line[512];
    fgets(line, sizeof(line), fp);
    fgets(line, sizeof(line), fp);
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
    if (fp)
    {
        fclose(fp);
    }
}
void My_Linux_Libs::get_ram_data(double &ram_data, double &swap_data, QString &ram_data_str, QString &swap_data_str)
{
    FILE *fp = fopen("/proc/meminfo", "r");
    if (!fp)
    {
        return;
    }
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
    if (fp)
    {
        fclose(fp);
    }
    ram_data = static_cast<double>(total_mem - free_mem) / total_mem * 100;
    swap_data = static_cast<double>(total_swap - free_swap) / total_swap * 100;
    double ram_res = total_mem - free_mem;
    double res1 = ::round(ram_res * 100) / 100;
    ram_data_str = QString("%1KiB").arg(res1);
    if (ram_res > 2048.0)
    {
        ram_res /= 1024;
        double res = ::round(ram_res * 100) / 100;
        ram_data_str = QString("%1MiB").arg(res);
    }
    if (ram_res > 2048.0)
    {
        ram_res /= 1024;
        double res = ::round(ram_res * 100) / 100;
        ram_data_str = QString("%1GiB").arg(res);
    }
    double swap_res = total_swap - free_swap;
    double res2 = ::round(swap_res * 100) / 100;
    swap_data_str = QString("%1KiB").arg(res2);
    if (swap_res > 2048.0)
    {
        swap_res /= 1024;
        double res = ::round(swap_res * 100) / 100;
        swap_data_str = QString("%1MiB").arg(res);
    }
    if (swap_res > 2048.0)
    {
        swap_res /= 1024;
        double res = ::round(swap_res * 100) / 100;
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
bool My_Linux_Libs::isReadableMapped(const void *addr, size_t len)
{
    if (!addr || len == 0)
    {
        return false;
    }
    const uintptr_t p = reinterpret_cast<uintptr_t>(addr);
    const uintptr_t userMax = (sizeof(void *) == 4)
        ? static_cast<uintptr_t>(0xBFFFFFFFUL)
        : static_cast<uintptr_t>(0x00007fffffffffffULL);
    if (p < 0x10000 || p > userMax)
    {
        return false;
    }
    if (p + len < p)
    {
        return false;
    }
    const long pageSize = sysconf(_SC_PAGESIZE);
    if (pageSize <= 0)
    {
        return false;
    }
    const uintptr_t ps = static_cast<uintptr_t>(pageSize);
    const uintptr_t startPage = p & ~(ps - 1);
    const uintptr_t endPage = (p + len + ps - 1) & ~(ps - 1);
    for (uintptr_t cur = startPage; cur < endPage; cur += ps)
    {
        unsigned char vec = 0;
        if (mincore(reinterpret_cast<void *>(cur), static_cast<size_t>(ps), &vec) != 0)
        {
            return false;
        }
    }
    return true;
}
qint64 My_Linux_Libs::copyFileRange(int srcFd, int dstFd, qint64 total)
{
    qint64 copied = 0;
    while (copied < total)
    {
        size_t chunkSize = static_cast<size_t>(qMin<qint64>(64 * 1024 * 1024, total - copied));
        ssize_t ret = ::copy_file_range(srcFd, nullptr, dstFd, nullptr, chunkSize, 0);
        if (ret < 0)
        {
            return -1;
        }
        if (ret == 0)
        {
            break;
        }
        copied += ret;
    }
    return copied;
}
bool My_Linux_Libs::createSymbolicLink(const QString &targetPath, const QString &linkPath, int *errorOut)
{
    if (::symlink(targetPath.toUtf8().constData(), linkPath.toUtf8().constData()) != 0)
    {
        if (errorOut)
        {
            *errorOut = errno;
        }
        return false;
    }
    return true;
}
QString My_Linux_Libs::errnoString(int err)
{
    return QString::fromLocal8Bit(strerror(err));
}
My_Linux_Libs::SysErrorKind My_Linux_Libs::classifyError(int err)
{
    switch (err)
    {
    case 0:
    {
        return SysErrorKind::None;
    }
    case EACCES:
    case EPERM:
    {
        return SysErrorKind::PermissionDenied;
    }
    case EEXIST:
    {
        return SysErrorKind::AlreadyExists;
    }
    case ENOENT:
    {
        return SysErrorKind::NotFound;
    }
    case ENOSYS:
    case ENOTSUP:
    {
        return SysErrorKind::NotSupported;
    }
    default:
    {
        return SysErrorKind::Unknown;
    }
    }
}
namespace
{
void easy_desktop_crash_handler(int sig)
{
    void *bt[64];
    int n = backtrace(bt, 64);
    backtrace_symbols_fd(bt, n, 2);
    signal(sig, SIG_DFL);
    raise(sig);
}
}
void My_Linux_Libs::installCrashHandler()
{
    signal(SIGSEGV, easy_desktop_crash_handler);
    signal(SIGABRT, easy_desktop_crash_handler);
}

#else  // USE_PLATFORM_WIN32

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef _WIN32_WINNT
#  define _WIN32_WINNT 0x0600
#endif

#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QProcess>
#include <cmath>

#define NTDDI_VERSION 0x06010000  // 或 NTDDI_WIN7

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <psapi.h>
#include <pdh.h>
#include <pdhmsg.h>
#include <iphlpapi.h>
#include <netioapi.h>

void My_Linux_Libs::make_command(const QString &running_path, const QString &process_string)
{
    if (process_string.isEmpty())
    {
        return;
    }
    if (!CommandBlacklist::instance().confirmExecution(process_string, nullptr))
    {
        return;
    }
    QProcess process;
    process.setProgram("cmd.exe");
    if (pathExists(running_path) && isDirectory(running_path))
    {
        process.setWorkingDirectory(running_path);
    }
    process.setArguments(QStringList() << "/c" << process_string);
    process.setStandardOutputFile(null_device());
    process.setStandardErrorFile(null_device());
    process.startDetached();
}
QString My_Linux_Libs::get_command_by_file(const QString &file_path)
{
    return file_path;
}
QString My_Linux_Libs::get_default_application(const QString &)
{
    return QString();
}
void My_Linux_Libs::get_cpu_data(QVector<double> &each_cpu_data,
                                  QList<QPair<unsigned long long, unsigned long long>> &last_data,
                                  QList<QPair<unsigned long long, unsigned long long>> &new_data)
{
    FILETIME idle;
    FILETIME kernel;
    FILETIME user;
    if (!GetSystemTimes(&idle, &kernel, &user))
    {
        return;
    }
    auto to_u64 = [](const FILETIME &ft) -> unsigned long long
    {
        return (static_cast<unsigned long long>(ft.dwHighDateTime) << 32) | ft.dwLowDateTime;
    };
    unsigned long long i = to_u64(idle);
    unsigned long long k = to_u64(kernel);
    unsigned long long u = to_u64(user);
    unsigned long long non_idle = k + u;
    unsigned long long total = i + k + u;
    new_data.clear();
    new_data << qMakePair(non_idle, total);
    if (last_data.isEmpty())
    {
        last_data = new_data;
        new_data.clear();
        return;
    }
    unsigned long long td = total - last_data[0].second;
    unsigned long long nd = non_idle - last_data[0].first;
    each_cpu_data.clear();
    each_cpu_data.push_back(td ? (static_cast<double>(nd) / td) * 100.0 : 0.0);
    last_data = new_data;
    new_data.clear();
}
namespace
{
    PDH_HQUERY g_disk_query = nullptr;
    PDH_HCOUNTER g_disk_read = nullptr;
    PDH_HCOUNTER g_disk_write = nullptr;
}
void My_Linux_Libs::get_disk_data(unsigned long long &last_Tra, unsigned long long &last_Rec,
                                   unsigned long long &new_Tra, unsigned long long &new_Rec)
{
    last_Tra = new_Tra;
    last_Rec = new_Rec;
    new_Tra = 0;
    new_Rec = 0;
    if (!g_disk_query)
    {
        if (PdhOpenQueryW(nullptr, 0, &g_disk_query) != ERROR_SUCCESS)
        {
            g_disk_query = nullptr;
            return;
        }
        PdhAddEnglishCounterW(g_disk_query,
                              L"\\PhysicalDisk(_Total)\\Disk Read Bytes/sec",
                              0, &g_disk_read);
        PdhAddEnglishCounterW(g_disk_query,
                              L"\\PhysicalDisk(_Total)\\Disk Write Bytes/sec",
                              0, &g_disk_write);
    }
    if (PdhCollectQueryData(g_disk_query) != ERROR_SUCCESS)
    {
        return;
    }
    PDH_RAW_COUNTER raw;
    if (g_disk_read)
    {
        if (PdhGetRawCounterValue(g_disk_read, nullptr, &raw) == ERROR_SUCCESS)
        {
            if (raw.CStatus == PDH_CSTATUS_VALID_DATA || raw.CStatus == PDH_CSTATUS_NEW_DATA)
            {
                new_Tra = static_cast<unsigned long long>(raw.FirstValue);
            }
        }
    }
    if (g_disk_write)
    {
        if (PdhGetRawCounterValue(g_disk_write, nullptr, &raw) == ERROR_SUCCESS)
        {
            if (raw.CStatus == PDH_CSTATUS_VALID_DATA || raw.CStatus == PDH_CSTATUS_NEW_DATA)
            {
                new_Rec = static_cast<unsigned long long>(raw.FirstValue);
            }
        }
    }
}
void My_Linux_Libs::get_net_data(unsigned long long &last_Tra, unsigned long long &last_Rec,
                                  unsigned long long &new_Tra, unsigned long long &new_Rec)
{
    last_Tra = new_Tra;
    last_Rec = new_Rec;
    new_Tra = 0;
    new_Rec = 0;
    PMIB_IF_TABLE2 table = nullptr;
    if (GetIfTable2(&table) != NO_ERROR)
    {
        return;
    }
    for (ULONG i = 0; i < table->NumEntries; ++i)
    {
        const MIB_IF_ROW2 &row = table->Table[i];
        if (row.Type == IF_TYPE_SOFTWARE_LOOPBACK)
        {
            continue;
        }
        new_Tra += static_cast<unsigned long long>(row.OutOctets);
        new_Rec += static_cast<unsigned long long>(row.InOctets);
    }
    FreeMibTable(table);
}
void My_Linux_Libs::get_ram_data(double &ram_data, double &swap_data,
                                  QString &ram_data_str, QString &swap_data_str)
{
    MEMORYSTATUSEX st;
    st.dwLength = sizeof(st);
    if (!GlobalMemoryStatusEx(&st))
    {
        return;
    }
    ram_data = static_cast<double>(st.dwMemoryLoad);
    if (st.ullTotalPageFile > 0)
    {
        swap_data = 100.0 *
            static_cast<double>(st.ullTotalPageFile - st.ullAvailPageFile) /
            static_cast<double>(st.ullTotalPageFile);
    }
    else
    {
        swap_data = 0.0;
    }
    unsigned long long used_phys = (st.ullTotalPhys - st.ullAvailPhys) / 1024ULL;
    ram_data_str = QString("%1 MiB").arg(used_phys / 1024ULL);
    unsigned long long used_page = (st.ullTotalPageFile - st.ullAvailPageFile) / 1024ULL;
    swap_data_str = QString("%1 MiB").arg(used_page / 1024ULL);
}
bool My_Linux_Libs::is_root()
{
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token))
    {
        return false;
    }
    TOKEN_ELEVATION elev = {0};
    DWORD sz = sizeof(elev);
    bool elevated = false;
    if (GetTokenInformation(token, TokenElevation, &elev, sz, &sz))
    {
        elevated = (elev.TokenIsElevated != 0);
    }
    CloseHandle(token);
    return elevated;
}
void My_Linux_Libs::save_BackUp(std::function<void(QString)> func)
{
    func(QDir::tempPath() + "/Easy_Desktop/backup_config.ini");
}
QString My_Linux_Libs::null_device()
{
    return QStringLiteral("NUL");
}
bool My_Linux_Libs::atomicReplace(const QString &tempPath, const QString &targetPath)
{
    return MoveFileExW(reinterpret_cast<const wchar_t *>(tempPath.utf16()),
                       reinterpret_cast<const wchar_t *>(targetPath.utf16()),
                       MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
}
bool My_Linux_Libs::setPermissions600(const QString &)
{
    return true;
}
void My_Linux_Libs::expandPath(QString &p)
{
    if (p.startsWith('~') && (p.size() == 1 || p.at(1) == '/'))
    {
        p.replace(0, 1, QDir::homePath());
    }
}
bool My_Linux_Libs::isReadableMapped(const void *addr, size_t len)
{
    if (!addr || len == 0)
    {
        return false;
    }
    MEMORY_BASIC_INFORMATION mbi;
    if (VirtualQuery(addr, &mbi, sizeof(mbi)) == 0)
    {
        return false;
    }
    if (mbi.State != MEM_COMMIT)
    {
        return false;
    }
    if (mbi.Protect & PAGE_GUARD)
    {
        return false;
    }
    if (mbi.Protect & PAGE_NOACCESS)
    {
        return false;
    }
    DWORD readable = PAGE_READONLY | PAGE_READWRITE
                   | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE;
    return (mbi.Protect & readable) != 0;
}
qint64 My_Linux_Libs::copyFileRange(int, int, qint64)
{
    return -1;
}
bool My_Linux_Libs::createSymbolicLink(const QString &targetPath, const QString &linkPath, int *errorOut)
{
    if (!CreateSymbolicLinkW(reinterpret_cast<const wchar_t *>(linkPath.utf16()),
                             reinterpret_cast<const wchar_t *>(targetPath.utf16()), 0))
    {
        if (errorOut)
        {
            *errorOut = static_cast<int>(GetLastError());
        }
        return false;
    }
    return true;
}
QString My_Linux_Libs::errnoString(int err)
{
    wchar_t buf[512] = {0};
    FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                   nullptr, err, 0, buf, 512, nullptr);
    return QString::fromWCharArray(buf).trimmed();
}
My_Linux_Libs::SysErrorKind My_Linux_Libs::classifyError(int err)
{
    switch (err)
    {
    case 0:
    {
        return SysErrorKind::None;
    }
    case ERROR_ACCESS_DENIED:
    case ERROR_PRIVILEGE_NOT_HELD:
    {
        return SysErrorKind::PermissionDenied;
    }
    case ERROR_ALREADY_EXISTS:
    case ERROR_FILE_EXISTS:
    {
        return SysErrorKind::AlreadyExists;
    }
    case ERROR_FILE_NOT_FOUND:
    case ERROR_PATH_NOT_FOUND:
    {
        return SysErrorKind::NotFound;
    }
    case ERROR_NOT_SUPPORTED:
    {
        return SysErrorKind::NotSupported;
    }
    default:
    {
        return SysErrorKind::Unknown;
    }
    }
}
static LONG WINAPI easy_desktop_win_crash_handler(EXCEPTION_POINTERS *)
{
    return EXCEPTION_EXECUTE_HANDLER;
}
void My_Linux_Libs::installCrashHandler()
{
    SetUnhandledExceptionFilter(easy_desktop_win_crash_handler);
}
bool My_Linux_Libs::pathExists(const QString &p)
{
    return QFileInfo(p).exists();
}
bool My_Linux_Libs::isDirectory(const QString &p)
{
    return QFileInfo(p).isDir();
}
bool My_Linux_Libs::isFile(const QString &p)
{
    return QFileInfo(p).isFile();
}

#endif // USE_PLATFORM_WIN32
