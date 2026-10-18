#ifndef ARCHIVE_LOADER_H
#define ARCHIVE_LOADER_H

#include <atomic>
#include <mutex>
#include <stddef.h>
#include "interfaces/loader/archive_loader_interface.h"

class Archive_Loader : public Archive_Loader_Interface
{
public:
    static Archive_Loader *instance();
    static void cleanup();
    Archive_Loader(const Archive_Loader &) = delete;
    Archive_Loader &operator=(const Archive_Loader &) = delete;

    int loadLibrary(bool force = false) override;
    bool isLoaded() const override;

    P_Version loader_version() override;

    //封装的libarchive函数调用
    struct archive* archive_read_new() override;
    void archive_read_support_filter_all(struct archive *a) override;
    void archive_read_support_format_all(struct archive *a) override;
    int archive_read_open_filename(struct archive *a, const char *filename, size_t block_size) override;
    int archive_read_next_header(struct archive *a, struct archive_entry **entry) override;
    const char* archive_entry_pathname(struct archive_entry *entry) override;
    int64_t archive_entry_size(struct archive_entry *entry) override;
    time_t archive_entry_mtime(struct archive_entry *entry) override;
    void archive_read_data_skip(struct archive *a) override;
    int archive_read_close(struct archive *a) override;
    void archive_read_free(struct archive *a) override;

private:
    explicit Archive_Loader();
    ~Archive_Loader() override;

    typedef struct archive* (*ArchiveReadNewFunc)();
    typedef void (*ArchiveReadSupportFilterAllFunc)(struct archive*);
    typedef void (*ArchiveReadSupportFormatAllFunc)(struct archive*);
    typedef int (*ArchiveReadOpenFilenameFunc)(struct archive*, const char*, size_t);
    typedef int (*ArchiveReadNextHeaderFunc)(struct archive*, struct archive_entry**);
    typedef const char* (*ArchiveEntryPathnameFunc)(struct archive_entry*);
    typedef int64_t (*ArchiveEntrySizeFunc)(struct archive_entry*);
    typedef time_t (*ArchiveEntryMtimeFunc)(struct archive_entry*);
    typedef void (*ArchiveReadDataSkipFunc)(struct archive*);
    typedef int (*ArchiveReadCloseFunc)(struct archive*);
    typedef void (*ArchiveReadFreeFunc)(struct archive*);

    ArchiveReadNewFunc               m_read_new = nullptr;
    ArchiveReadSupportFilterAllFunc  m_read_support_filter_all = nullptr;
    ArchiveReadSupportFormatAllFunc  m_read_support_format_all = nullptr;
    ArchiveReadOpenFilenameFunc      m_read_open_filename = nullptr;
    ArchiveReadNextHeaderFunc        m_read_next_header = nullptr;
    ArchiveEntryPathnameFunc         m_entry_pathname = nullptr;
    ArchiveEntrySizeFunc             m_entry_size = nullptr;
    ArchiveEntryMtimeFunc            m_entry_mtime = nullptr;
    ArchiveReadDataSkipFunc          m_read_data_skip = nullptr;
    ArchiveReadCloseFunc             m_read_close = nullptr;
    ArchiveReadFreeFunc              m_read_free = nullptr;

    static std::atomic<Archive_Loader *> m_instance;
    static std::mutex m_mutex;
};

#endif // ARCHIVE_LOADER_H
