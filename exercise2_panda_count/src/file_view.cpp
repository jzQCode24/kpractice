#include "file_view.h"

#include <cstddef>
#include <fstream>
#include <stdexcept>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

namespace panda_count {

#ifdef _WIN32
namespace {

void* invalid_file_handle() {
    return reinterpret_cast<void*>(static_cast<std::ptrdiff_t>(-1));
}

}  // namespace
#endif

FileView::FileView(const std::string& path)
    : data_(0),
      size_(0)
#ifdef _WIN32
      ,
      file_handle_(invalid_file_handle()),
      mapping_handle_(0)
#endif
{
    try {
#ifdef _WIN32
        open_windows(path);
#else
        open_portable(path);
#endif
    } catch (...) {
#ifdef _WIN32
        close_windows();
#endif
        throw;
    }
}

FileView::~FileView() {
#ifdef _WIN32
    close_windows();
#endif
}

const char* FileView::data() const {
    return data_;
}

std::uint64_t FileView::size() const {
    return size_;
}

#ifdef _WIN32
void FileView::open_windows(const std::string& path) {
    HANDLE file_handle = CreateFileA(path.c_str(), GENERIC_READ, FILE_SHARE_READ, 0,
                                     OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
    if (file_handle == INVALID_HANDLE_VALUE) {
        throw std::runtime_error("CreateFileA failed.");
    }
    file_handle_ = file_handle;

    LARGE_INTEGER file_size;
    if (!GetFileSizeEx(static_cast<HANDLE>(file_handle_), &file_size)) {
        throw std::runtime_error("GetFileSizeEx failed.");
    }
    size_ = static_cast<std::uint64_t>(file_size.QuadPart);

    HANDLE mapping_handle = CreateFileMappingA(static_cast<HANDLE>(file_handle_), 0,
                                               PAGE_READONLY, 0, 0, 0);
    if (mapping_handle == 0) {
        throw std::runtime_error("CreateFileMappingA failed.");
    }
    mapping_handle_ = mapping_handle;

    data_ = static_cast<const char*>(
        MapViewOfFile(static_cast<HANDLE>(mapping_handle_), FILE_MAP_READ, 0, 0, 0));
    if (data_ == 0) {
        throw std::runtime_error("MapViewOfFile failed.");
    }
}

void FileView::close_windows() {
    if (data_ != 0) {
        UnmapViewOfFile(data_);
        data_ = 0;
    }

    if (mapping_handle_ != 0) {
        CloseHandle(static_cast<HANDLE>(mapping_handle_));
        mapping_handle_ = 0;
    }

    if (file_handle_ != invalid_file_handle()) {
        CloseHandle(static_cast<HANDLE>(file_handle_));
        file_handle_ = invalid_file_handle();
    }
}
#else
void FileView::open_portable(const std::string& path) {
    std::ifstream input(path.c_str(), std::ios::binary);
    if (!input) {
        throw std::runtime_error("Failed to open input file.");
    }

    input.seekg(0, std::ios::end);
    size_ = static_cast<std::uint64_t>(input.tellg());
    input.seekg(0, std::ios::beg);

    if (size_ == 0) {
        data_ = 0;
        return;
    }

    storage_.resize(static_cast<std::size_t>(size_));
    input.read(&storage_[0], static_cast<std::streamsize>(size_));
    if (!input) {
        throw std::runtime_error("Failed to read input file.");
    }

    data_ = &storage_[0];
}
#endif

}  // namespace panda_count
