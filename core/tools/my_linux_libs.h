#ifndef MY_LINUX_LIBS_H
#define MY_LINUX_LIBS_H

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
private:
    static bool pathExists(const QString &path);
    static bool isDirectory(const QString &path);
    static bool isFile(const QString &path);
};

#endif // MY_LINUX_LIBS_H
