#pragma once

#include <cstdint>
#include <string>
#ifndef _WIN32
#include <vector>
#endif

namespace panda_count {

class FileView {
public:
    explicit FileView(const std::string& path);
    ~FileView();

    const char* data() const;
    std::uint64_t size() const;

private:
    FileView(const FileView&);
    FileView& operator=(const FileView&);

#ifdef _WIN32
    void open_windows(const std::string& path);
    void close_windows();

    void* file_handle_;
    void* mapping_handle_;
#else
    void open_portable(const std::string& path);

    std::vector<char> storage_;
#endif

    const char* data_;
    std::uint64_t size_;
};

}  // namespace panda_count
