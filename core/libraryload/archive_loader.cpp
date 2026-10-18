#include "archive_loader.h"
#include "global_loader.h"

std::atomic<Archive_Loader *> Archive_Loader::m_instance{nullptr};
std::mutex Archive_Loader::m_mutex;

Archive_Loader *Archive_Loader::instance()
{
    auto *tmp = m_instance.load(std::memory_order_acquire);
    if (!tmp)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.load(std::memory_order_relaxed);
        if (!tmp)
        {
            tmp = new Archive_Loader();
            m_instance.store(tmp, std::memory_order_release);
        }
    }
    return tmp;
}
void Archive_Loader::cleanup()
{
    Archive_Loader *tmp = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.exchange(nullptr, std::memory_order_acq_rel);
    }
    if (tmp)
    {
        delete tmp;
    }
}
Archive_Loader::Archive_Loader()
{
    loadLibrary();
}
Archive_Loader::~Archive_Loader()
{}

int Archive_Loader::loadLibrary(bool force)
{
    return Global_Loader::instance()->loadLibrary(
                    {Global_Loader::defaultPath_libarchive, "libarchive.so.13.1.0", "libarchive.so.13", "libarchive",
#ifdef USE_PLATFORM_WIN32
                    "archive-13.dll", "archive.dll",
#endif
                    },
                    {
                        {reinterpret_cast<void**>(&m_read_new),                  {"archive_read_new"}},
                        {reinterpret_cast<void**>(&m_read_support_filter_all),   {"archive_read_support_filter_all"}},
                        {reinterpret_cast<void**>(&m_read_support_format_all),   {"archive_read_support_format_all"}},
                        {reinterpret_cast<void**>(&m_read_open_filename),        {"archive_read_open_filename"}},
                        {reinterpret_cast<void**>(&m_read_next_header),          {"archive_read_next_header"}},
                        {reinterpret_cast<void**>(&m_entry_pathname),            {"archive_entry_pathname"}},
                        {reinterpret_cast<void**>(&m_entry_size),                {"archive_entry_size"}},
                        {reinterpret_cast<void**>(&m_entry_mtime),               {"archive_entry_mtime"}},
                        {reinterpret_cast<void**>(&m_read_data_skip),            {"archive_read_data_skip"}},
                        {reinterpret_cast<void**>(&m_read_close),                {"archive_read_close"}},
                        {reinterpret_cast<void**>(&m_read_free),                 {"archive_read_free"}}
                    },
                    "libarchive",
                    force);
}
bool Archive_Loader::isLoaded() const
{
    return Global_Loader::instance()->isLoaded("libarchive");
}
P_Version Archive_Loader::loader_version()
{
    return P_Version{0, 0, 1};
}
struct archive* Archive_Loader::archive_read_new()
{
    return m_read_new ? m_read_new() : nullptr;
}
void Archive_Loader::archive_read_support_filter_all(struct archive *a)
{
    if (m_read_support_filter_all) m_read_support_filter_all(a);
}
void Archive_Loader::archive_read_support_format_all(struct archive *a)
{
    if (m_read_support_format_all) m_read_support_format_all(a);
}
int Archive_Loader::archive_read_open_filename(struct archive *a, const char *filename, size_t block_size)
{
    return m_read_open_filename ? m_read_open_filename(a, filename, block_size) : -1;
}
int Archive_Loader::archive_read_next_header(struct archive *a, struct archive_entry **entry)
{
    return m_read_next_header ? m_read_next_header(a, entry) : -1;
}
const char* Archive_Loader::archive_entry_pathname(struct archive_entry *entry)
{
    return m_entry_pathname ? m_entry_pathname(entry) : nullptr;
}
int64_t Archive_Loader::archive_entry_size(struct archive_entry *entry)
{
    return m_entry_size ? m_entry_size(entry) : 0;
}
time_t Archive_Loader::archive_entry_mtime(struct archive_entry *entry)
{
    return m_entry_mtime ? m_entry_mtime(entry) : 0;
}
void Archive_Loader::archive_read_data_skip(struct archive *a)
{
    if (m_read_data_skip) m_read_data_skip(a);
}
int Archive_Loader::archive_read_close(struct archive *a)
{
    return m_read_close ? m_read_close(a) : -1;
}
void Archive_Loader::archive_read_free(struct archive *a)
{
    if (m_read_free) m_read_free(a);
}
