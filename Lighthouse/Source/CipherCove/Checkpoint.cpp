#include "Checkpoint.h"
#include "Cove.h"
#include <array>
#include <cerrno>
#include <cstring>
#include <cstdlib>
#include <cstdio>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace cove {
namespace {
using Path = std::filesystem::path;
using Buffer = std::array<char,saveLength+2>; // allow legacy CRLF
#ifdef _WIN32
LoadResult readSlot(const Path& path, Buffer& buffer, size_t& count) {
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                              OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return GetLastError()==ERROR_FILE_NOT_FOUND ? LoadResult::Missing : LoadResult::Unavailable;
    BY_HANDLE_FILE_INFORMATION info{};
    DWORD got = 0;
    bool ok = GetFileType(file)==FILE_TYPE_DISK && GetFileInformationByHandle(file,&info)
        && !(info.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY))
        && info.nNumberOfLinks==1 && info.nFileSizeHigh==0 && info.nFileSizeLow<=buffer.size()
        && ReadFile(file,buffer.data(),info.nFileSizeLow,&got,nullptr) && got==info.nFileSizeLow;
    CloseHandle(file);
    count = got;
    return ok ? LoadResult::Loaded : LoadResult::Unavailable;
}
bool replaceSlot(const Path& path, const std::string& bytes) {
    Buffer buffer{};
    size_t count = 0;
    if (readSlot(path,buffer,count)==LoadResult::Unavailable) return false;
    Path tmp = path;
    tmp += L"." + std::to_wstring(GetCurrentProcessId()) + L"." + std::to_wstring(GetTickCount64()) + L".tmp";
    HANDLE file = CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if (file==INVALID_HANDLE_VALUE) return false;
    DWORD wrote = 0;
    bool ok = WriteFile(file,bytes.data(),static_cast<DWORD>(bytes.size()),&wrote,nullptr)
        && wrote==bytes.size() && FlushFileBuffers(file);
    if (!CloseHandle(file)) ok=false;
    if (ok && MoveFileExW(tmp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)) return true;
    DeleteFileW(tmp.c_str());
    return false;
}
#else
bool regular(const struct stat& info) {
    return S_ISREG(info.st_mode) && info.st_uid==geteuid() && info.st_nlink==1;
}
LoadResult readSlot(const Path& path, Buffer& buffer, size_t& count) {
    int fd = open(path.c_str(),O_RDONLY|O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC);
    if (fd<0) return errno==ENOENT ? LoadResult::Missing : LoadResult::Unavailable;
    struct stat info{};
    bool ok = fstat(fd,&info)==0 && regular(info) && info.st_size>=0
        && static_cast<uint64_t>(info.st_size)<=buffer.size();
    if (ok) {
        ssize_t got = read(fd,buffer.data(),buffer.size());
        ok = got>=0 && got==info.st_size;
        if (ok) count=static_cast<size_t>(got);
    }
    close(fd);
    return ok ? LoadResult::Loaded : LoadResult::Unavailable;
}
bool replaceSlot(const Path& path, const std::string& bytes) {
    struct stat info{};
    if (lstat(path.c_str(),&info)==0 ? !regular(info) : errno!=ENOENT) return false;
    std::string tmp = path.string()+".XXXXXX";
    int fd = mkstemp(tmp.data()); // exclusive creation, private permissions, same filesystem
    if (fd<0) return false;
    bool ok = write(fd,bytes.data(),bytes.size())==static_cast<ssize_t>(bytes.size()) && fsync(fd)==0;
    if (close(fd)!=0) ok=false;
    if (ok && rename(tmp.c_str(),path.c_str())==0) return true;
    unlink(tmp.c_str());
    return false;
}
#endif
}

bool validSound(const unsigned char* data, size_t size) {
    if (!data || size<=44 || size>1024*1024 || size%2!=0) return false;
    // 24 kHz little-endian, mono 16-bit PCM. No metadata or extra chunks.
    constexpr unsigned char fmt[] = {
        'W','A','V','E','f','m','t',' ',16,0,0,0,1,0,1,0,
        0xc0,0x5d,0,0,0x80,0xbb,0,0,2,0,16,0,'d','a','t','a'
    };
    auto word=[data](size_t i) {
        return uint32_t(data[i]) | (uint32_t(data[i+1])<<8) |
            (uint32_t(data[i+2])<<16) | (uint32_t(data[i+3])<<24);
    };
    return std::memcmp(data,"RIFF",4)==0 && word(4)==size-8 &&
        std::memcmp(data+8,fmt,sizeof(fmt))==0 && word(40)==size-44;
}

bool restrictLibrarySearch() {
#ifdef _WIN32
    // Graphics and audio libraries are loaded dynamically after startup.
    return SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32) && SetDllDirectoryW(L"");
#else
    return true;
#endif
}

LoadResult loadCheckpoint(const Path& path, Game& game) {
    if (!path.is_absolute()) return LoadResult::Unavailable;
    Buffer buffer{};
    size_t count = 0;
    auto result = readSlot(path,buffer,count);
    if (result!=LoadResult::Loaded) return result;
    if (count && buffer[count-1]=='\n') {
        --count;
        if (count && buffer[count-1]=='\r') --count;
    }
    return game.restore(std::string(buffer.data(),count)) ? LoadResult::Loaded : LoadResult::Unavailable;
}

bool storeCheckpoint(const Path& path, const Game& game) {
    if (!path.is_absolute()) return false;
    const auto snapshot=game.checkpoint();
    return snapshot.size()==saveLength && replaceSlot(path,snapshot+"\n");
}
}
