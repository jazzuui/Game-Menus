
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

// Whether two files hold the same bytes; false for a folder or an empty file.
bool same_file(const std::wstring& a, const std::wstring& b)
{
    const uint64_t size = file_size(a);
    if (size == 0 || size != file_size(b))
        return false;
    const auto open = [](const std::wstring& path) {
        return CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    };
    const HANDLE x = open(a), y = open(b);
    bool same = x != INVALID_HANDLE_VALUE && y != INVALID_HANDLE_VALUE;
    std::string p(65536, '\0'), q(65536, '\0');
    for (uint64_t left = size; same && left > 0;) {
        const DWORD want = static_cast<DWORD>(std::min<uint64_t>(left, p.size()));
        DWORD got_x = 0, got_y = 0;
        same = ReadFile(x, p.data(), want, &got_x, nullptr) && ReadFile(y, q.data(), want, &got_y, nullptr) &&
               got_x == want && got_y == want && std::memcmp(p.data(), q.data(), want) == 0;
        left -= want;
    }
    for (const HANDLE file : {x, y}) {
        if (file != INVALID_HANDLE_VALUE)
            CloseHandle(file);
    }
    return same;
}

// Moves a file or a folder, making the folder it goes to. On one drive it is
// a rename, so a mod the game has loaded moves too. Never over another one:
// false, and `error` says why. The same file there already, byte for byte, is
// not another one (3.5.3: a mod can put a file of its back, as ViceLiving
// does): one of the two goes.
bool move_path(const std::wstring& from, const std::wstring& to, std::string* error)
{
    if (path_exists(to)) {
        // This one takes the other's place. When the game has the other one
        // loaded it can't be replaced: this one goes then.
        if (same_file(from, to) &&
            (MoveFileExW(from.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) ||
             DeleteFileW(from.c_str())))
            return true;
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
