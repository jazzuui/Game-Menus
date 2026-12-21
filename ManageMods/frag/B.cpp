
// The last `max_bytes` of a file (a mod's log, its latest lines); empty
// without one.
std::string read_tail(const std::wstring& path, DWORD max_bytes)
{
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                              nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return {};
    LARGE_INTEGER size{};
    std::string bytes;
    if (GetFileSizeEx(file, &size) && size.QuadPart > 0) {
        const LONGLONG take = std::min<LONGLONG>(size.QuadPart, max_bytes);
        LARGE_INTEGER at{};
        at.QuadPart = size.QuadPart - take;
        DWORD got = 0;
        bytes.resize(static_cast<std::size_t>(take));
        if (!SetFilePointerEx(file, at, nullptr, FILE_BEGIN) ||
            !ReadFile(file, bytes.data(), static_cast<DWORD>(take), &got, nullptr))
            got = 0;
        bytes.resize(got);
    }
    CloseHandle(file);
    return bytes;
}

bool path_exists(const std::wstring& path)
{
    return !path.empty() && GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES;
}

// A file's size; 0 without one.
uint64_t file_size(const std::wstring& path)
{
    WIN32_FILE_ATTRIBUTE_DATA data{};
    if (path.empty() || !GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &data) ||
        (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
        return 0;
    return (static_cast<uint64_t>(data.nFileSizeHigh) << 32) | data.nFileSizeLow;
}

// Moves a file or a folder, making the folder it goes to. On one drive it is
// a rename, so a mod the game has loaded moves too. Never over another one:
// false, and `error` says why.
bool move_path(const std::wstring& from, const std::wstring& to, std::string* error)
{
    if (path_exists(to)) {
        if (error)
            *error = "there is a " + utf8(leaf(to)) + " there already";
        return false;
    }
    if (!path_exists(from)) {
        if (error)
            *error = "it isn't there any more";
        return false;
    }
    CreateDirectoryW(parent(to).c_str(), nullptr);
    if (MoveFileExW(from.c_str(), to.c_str(), MOVEFILE_WRITE_THROUGH))
        return true;
    if (error)
        *error = "Windows refused to move it (error " + std::to_string(GetLastError()) + ")";
    return false;
}
