#ifndef MY_LINUX_LIBS_H
#define MY_LINUX_LIBS_H

#include <cstddef>

class QString;

#include <QVector>

struct My_Linux_Libs
{
public:
    static void make_command(const QString &running_path, const QString &process_string);
    static QString get_command_by_file(const QString &file_path);
    static QString get_default_application(const QString &mimeType);
    static void get_cpu_data(QVector<double> &each_cpu_data, QList<QPair<unsigned long long, unsigned long long> > &last_data, QList<QPair<unsigned long long, unsigned long long> > &new_data);
    static void get_disk_data(unsigned long long &last_Tra, unsigned long long &last_Rec, unsigned long long &new_Tra, unsigned long long &new_Rec);
    static void get_net_data(unsigned long long &last_Tra, unsigned long long &last_Rec, unsigned long long &new_Tra, unsigned long long &new_Rec);
    static void get_ram_data(double &ram_data, double &swap_data, QString &ram_data_str, QString &swap_data_str);
    static bool is_root();
    static void save_BackUp(std::function<void(QString)> func);
    static QString null_device();
    static bool atomicReplace(const QString &tempPath, const QString &targetPath);
    static bool setPermissions600(const QString &filePath);
    static void expandPath(QString &expandedPath);

    static bool   isReadableMapped(const void *addr, size_t len);
    static qint64 copyFileRange(int srcFd, int dstFd, qint64 total);
    static bool   createSymbolicLink(const QString &targetPath,
                                     const QString &linkPath,
                                     int *errorOut = nullptr);
    static QString errnoString(int err);

    // 用枚举屏蔽各平台 errno 差异,便于上层判断
    enum class SysErrorKind
    {
        None = 0,
        PermissionDenied,
        AlreadyExists,
        NotFound,
        NotSupported,
        Unknown
    };
    static SysErrorKind classifyError(int err);

    // 安装 SIGSEGV / SIGABRT 处理器,打印调用栈。
    static void installCrashHandler();

private:
    static bool pathExists(const QString &path);
    static bool isDirectory(const QString &path);
    static bool isFile(const QString &path);
};

#endif // MY_LINUX_LIBS_H
