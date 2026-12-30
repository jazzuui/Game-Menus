namespace {

// ------------------- Quit without saving: this run's autosaves (3.7.0) ----
//
// Quit without saving ignores the autosaves the game made since it was
// started: the next start goes on from the save there was before them, or
// from one saved by hand in this run. (At Start game the game reads every
// story save's header, then loads the newest, the autosave or one
// saved by hand.)
//  - The game has one autosave, and each new one takes the last one's place,
//    about every minute. So the one from before the run is copied as the run
//    starts, at the first script tick: the game has read its save by then
//    (and Start Menu has switched the playthrough, before that), and the
//    run's first autosave comes about a minute later. The copy goes to a
//    folder of ours beside the saves folder (the launcher's backups take all
//    of the saves folder along):
//    <data>\<title>\ManageMods\autosave at start.
//  - VODKA keeps a save in a folder of its own (a container) as a whole
//    version, v<N>. It writes the next one beside it and renames it to
//    v<N+1>; the highest whole one is the save, and the ones below it are
//    deleted when it is read next. It reads the folders anew at every call
//    and dates a save by its files: a copied file keeps its date (larp-hle
//    xgamesave.rs).
//  - Quit without saving puts the copy back that way too: checked, then
//    renamed to v<N+1>, one step. There is a whole autosave at every moment,
//    files of it may be open, and nothing of the game's is moved or deleted.
//    Where there was no autosave before the run, its container is renamed to
//    <container>.gone, as VODKA deletes one. Then the game closes.
//  - A copy of the run's last one is kept in ...\ManageMods\ignored
//    autosaves\<when it was saved, its mission>, the last 5 of them.
//  - What was done is noted (...\ManageMods\quit.ini) and looked at once
//    when the game starts next, before it reads its saves: what couldn't be
//    done is tried again, and an autosave the game still wrote while it
//    closed is ignored too. When that fails as well, the one from before the
//    run goes to ...\ManageMods\not put back, where nothing deletes it.
//  - Start Menu's % of the playthrough goes back with the save.
//  - Quit anyway, where the game can't save, keeps the last autosave; the
//    popup has Quit without saving beside it when there is one to ignore.

constexpr wchar_t kOurFolder[] = L"ManageMods";          // <data>\<title>\ManageMods; in it:
constexpr wchar_t kAtStart[] = L"autosave at start";     // the autosave from before the run
constexpr wchar_t kIgnored[] = L"ignored autosaves";     // copies of the ones ignored
constexpr wchar_t kNotPutBack[] = L"not put back";       // ones from before a run that couldn't be put back
constexpr wchar_t kQuitNote[] = L"quit.ini";             // what the last Quit without saving did
constexpr wchar_t kComing[] = L"coming";                 // a copy not whole yet (the one coming back: in the container)
constexpr wchar_t kAutosave[] = L"SARC0015~f3ad35e1a05a7da0";   // the autosave's container (its name, the name's hash)
constexpr std::size_t kIgnoredKept = 5;                  // so many ignored ones are kept
constexpr int kQuitTries = 10, kStartTries = 40;         // a rename, 50 ms apart: something may have a file in it open

// ---- times

unsigned long long unix_seconds(const FILETIME& t)
{
    const unsigned long long v = (static_cast<unsigned long long>(t.dwHighDateTime) << 32) | t.dwLowDateTime;
    return v < 116444736000000000ull ? 0 : (v - 116444736000000000ull) / 10000000ull;
}

unsigned long long unix_now()
{
    FILETIME t{};
    GetSystemTimeAsFileTime(&t);
    return unix_seconds(t);
}

// When the game was started (its process), Unix seconds; 0: not known.
unsigned long long process_started()
{
    FILETIME made{}, gone{}, kernel{}, user{};
    return GetProcessTimes(GetCurrentProcess(), &made, &gone, &kernel, &user) ? unix_seconds(made) : 0;
}

SYSTEMTIME local_time(unsigned long long when)
{
    const unsigned long long v = when * 10000000ull + 116444736000000000ull;
    const FILETIME f{static_cast<DWORD>(v & 0xFFFFFFFFull), static_cast<DWORD>(v >> 32)};
    SYSTEMTIME utc{}, local{};
    FileTimeToSystemTime(&f, &utc);
    return SystemTimeToTzSpecificLocalTime(nullptr, &utc, &local) ? local : utc;
}

// When a save was made, in Start Menu's words: "today, 14:05", "yesterday,
// 22:30", "5 Nov, 18:40", "30 Nov 2025".
std::string when_words(unsigned long long when, unsigned long long now)
{
    static const char* const months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                         "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    const SYSTEMTIME at = local_time(when), today = local_time(now);
    const auto day = [](SYSTEMTIME t) {   // the calendar's days, counted (a day may have 23 or 25 hours)
        t.wHour = 12;
        FILETIME f{};
        SystemTimeToFileTime(&t, &f);
        return ((static_cast<unsigned long long>(f.dwHighDateTime) << 32) | f.dwLowDateTime) / 864000000000ull;
    };
    const char* const month = months[(at.wMonth + 11) % 12];
    char text[48];
    if (day(at) == day(today))
        std::snprintf(text, sizeof text, "today, %02u:%02u", at.wHour, at.wMinute);
    else if (day(at) + 1 == day(today))
        std::snprintf(text, sizeof text, "yesterday, %02u:%02u", at.wHour, at.wMinute);
    else if (at.wYear == today.wYear)
        std::snprintf(text, sizeof text, "%u %s, %02u:%02u", at.wDay, month, at.wHour, at.wMinute);
    else
        std::snprintf(text, sizeof text, "%u %s %u", at.wDay, month, at.wYear);
    return text;
}

// ---- folders (VODKA's containers, and ours)

// Whether a folder can be listed (subfolders() gives none for one that can't).
bool can_list(const std::wstring& folder)
{
    WIN32_FIND_DATAW f{};
    const HANDLE h = folder.empty() ? INVALID_HANDLE_VALUE
                                    : FindFirstFileExW((folder + L"\\*").c_str(), FindExInfoBasic, &f,
                                                       FindExSearchNameMatch, nullptr, 0);
    if (h == INVALID_HANDLE_VALUE)
        return false;
    FindClose(h);
    return true;
}

bool make_folders(const std::wstring& folder)
{
    const DWORD a = GetFileAttributesW(folder.c_str());
    if (a != INVALID_FILE_ATTRIBUTES)
        return (a & FILE_ATTRIBUTE_DIRECTORY) != 0;
    const std::wstring up = parent(folder);
    return !up.empty() && up != folder && make_folders(up) &&
           (CreateDirectoryW(folder.c_str(), nullptr) || GetLastError() == ERROR_ALREADY_EXISTS);
}

// Deletes one of our own folders with what is in it: nothing outside a
// ManageMods folder but a save VODKA has deleted (<container>.gone: it drops
// those on sight), and nothing through a link.
void remove_tree(const std::wstring& folder)
{
    const std::wstring at = lower(folder);
    if (at.find(L"\\managemods\\") == std::wstring::npos && (at + L"\\").find(L".gone\\") == std::wstring::npos)
        return;
    WIN32_FIND_DATAW f{};
    const HANDLE h =
        FindFirstFileExW((folder + L"\\*").c_str(), FindExInfoBasic, &f, FindExSearchNameMatch, nullptr, 0);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            const std::wstring name = f.cFileName, path = folder + L"\\" + name;
            if (name == L"." || name == L"..")
                continue;
            if (!(f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
                DeleteFileW(path.c_str());
            else if (f.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)
                RemoveDirectoryW(path.c_str());   // the link itself
            else
                remove_tree(path);
        } while (FindNextFileW(h, &f));
        FindClose(h);
    }
    RemoveDirectoryW(folder.c_str());
}

// Copies a file with its date. `flush`: it is on the disk itself when this
// returns, as VODKA writes a save. 0, or Windows' error.
DWORD copy_file(const std::wstring& from, const std::wstring& to, bool flush)
{
    const HANDLE in = CreateFileW(from.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                  nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (in == INVALID_HANDLE_VALUE)
        return GetLastError();
    const HANDLE out = CreateFileW(to.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (out == INVALID_HANDLE_VALUE) {
        const DWORD error = GetLastError();
        CloseHandle(in);
        return error;
    }
    std::string part(1u << 20, '\0');
    FILETIME date{};
    DWORD got = 0, put = 0;
    bool ok = GetFileTime(in, nullptr, nullptr, &date) != FALSE;
    while (ok) {
        ok = ReadFile(in, part.data(), static_cast<DWORD>(part.size()), &got, nullptr) != FALSE;
        if (!ok || !got)
            break;
        ok = WriteFile(out, part.data(), got, &put, nullptr) && put == got;
    }
    ok = ok && SetFileTime(out, nullptr, nullptr, &date) && (!flush || FlushFileBuffers(out));
    const DWORD error = ok ? 0 : GetLastError();
    CloseHandle(in);
    CloseHandle(out);
    return ok ? 0 : error ? error : ERROR_WRITE_FAULT;
}

// Copies a version's files to a new folder (there are no folders in one).
bool copy_files(const std::wstring& from, const std::wstring& to, bool flush, std::string& error)
{
    const auto files = list_folder(from);
    if (files.empty()) {
        error = "it isn't there, or can't be read";
        return false;
    }
    if (!make_folders(to)) {
        error = "a folder for it couldn't be made (Windows error " + std::to_string(GetLastError()) + ")";
        return false;
    }
    for (const auto& file : files) {
        const DWORD e = file.second ? 0 : copy_file(from + L"\\" + file.first, to + L"\\" + file.first, flush);
        if (e) {
            error = "a file of it couldn't be copied (Windows error " + std::to_string(e) + ")";
            return false;
        }
    }
    return true;
}

// Renames a folder in one step, tried again a while: something may have a
// file in it open. `to`: where to, asked anew each time. False, and why: it
// is where it was.
bool rename_folder(const std::wstring& from, const std::function<std::wstring()>& to, int tries, std::string& error)
{
    for (int i = 0; i < tries; ++i) {
        if (i > 0)
            Sleep(50);
        if (MoveFileExW(from.c_str(), to().c_str(), MOVEFILE_WRITE_THROUGH))
            return true;
        error = "Windows refused it (error " + std::to_string(GetLastError()) + ")";
    }
    return false;
}

// What is in a folder's files, their names and bytes, as one number (FNV-1a):
// the same for the same save. 0: it can't be read.
unsigned long long files_mark(const std::wstring& folder)
{
    unsigned long long mark = 0xCBF29CE484222325ull;
    const auto add = [&mark](const char* bytes, std::size_t size) {
        for (std::size_t i = 0; i < size; ++i)
            mark = (mark ^ static_cast<uint8_t>(bytes[i])) * 0x100000001B3ull;
    };
    std::vector<std::wstring> names;
    for (const auto& file : list_folder(folder)) {
        if (!file.second)
            names.push_back(lower(file.first));
    }
    std::sort(names.begin(), names.end());
    std::string part(1u << 20, '\0');
    for (const std::wstring& name : names) {
        const HANDLE in = CreateFileW((folder + L"\\" + name).c_str(), GENERIC_READ,
                                      FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                                      FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
        if (in == INVALID_HANDLE_VALUE)
            return 0;
        const std::string called = utf8(name);
        add(called.c_str(), called.size() + 1);
        unsigned long long size = 0;
        DWORD got = 0;
        bool ok = true;
        while ((ok = ReadFile(in, part.data(), static_cast<DWORD>(part.size()), &got, nullptr) != FALSE) && got) {
            add(part.data(), got);
            size += got;
        }
        CloseHandle(in);
        if (!ok)
            return 0;
        add(reinterpret_cast<const char*>(&size), sizeof size);
    }
    return names.empty() ? 0 : mark ? mark : 1;
}

// ---- the game's story saves

// A story save: its container's newest whole version.
struct StorySave {
    std::wstring path;                  // the container, SARC0015~f3ad35e1a05a7da0
    unsigned long version = 0;          // its highest whole vN (0: none)
    unsigned long long when = 0;        // when it was saved, Unix seconds (0: can't be read)
    std::string title;                  // "(Autosave) A Quiet Beginning"
};

// Whether a version is whole, as VODKA tells (xgamesave/layout.rs): its
// `manifest` reads to its end, a list of strings, each after its length
// (u32): the container's name, its shown name, then its blobs' names;
// `blobs`, when it is there, has their number; and each blob's file is there,
// named for its place among them. `header`: the one with the save's time and
// title.
bool whole_version(const std::wstring& top, int& header)
{
    const std::string list = read_head(top + L"\\manifest", 65536);
    std::size_t at = 0;
    int place = -2;
    header = 1;
    for (; at + 4 <= list.size(); ++place) {
        uint32_t size = 0;
        std::memcpy(&size, list.data() + at, 4);
        at += 4;
        if (size > list.size() - at)
            return false;
        if (place >= 0) {
            const DWORD a = GetFileAttributesW((top + L"\\" + std::to_wstring(place)).c_str());
            if (a == INVALID_FILE_ATTRIBUTES || (a & FILE_ATTRIBUTE_DIRECTORY))
                return false;
            if (list.compare(at, size, "Save Game Header") == 0)
                header = place;
        }
        at += size;
    }
    if (place < 0 || at != list.size())
        return false;
    const std::string count = read_head(top + L"\\blobs", 8);
    const uint32_t blobs = static_cast<uint32_t>(place);
    return !path_exists(top + L"\\blobs") || (count.size() == 4 && std::memcmp(count.data(), &blobs, 4) == 0);
}

// Reads a container's save: its "Save Game Header" has the time at 0x10 and
// the title from 0x24 (UTF-16).
StorySave read_story_save(const std::wstring& container)
{
    StorySave s;
    s.path = container;
    std::vector<unsigned long> versions;
    for (const std::wstring& v : subfolders(container)) {
        if (const unsigned long n = version_of(v))
            versions.push_back(n);
    }
    std::sort(versions.rbegin(), versions.rend());
    int header = 1;
    for (std::size_t i = 0; i < versions.size() && !s.version; ++i) {
        if (whole_version(container + L"\\v" + std::to_wstring(versions[i]), header))
            s.version = versions[i];
    }
    if (!s.version)
        return s;
    const std::string h =
        read_head(container + L"\\v" + std::to_wstring(s.version) + L"\\" + std::to_wstring(header), 4096);
    if (h.size() < 0x18)
        return s;
    std::memcpy(&s.when, h.data() + 0x10, 8);
    if (s.when < 946684800ull || s.when > 4102444800ull)   // 2000 to 2100: a time
        s.when = 0;
    std::wstring title;
    for (std::size_t i = 0x24; i + 1 < h.size() && title.size() < 120; i += 2) {
        const wchar_t c = static_cast<wchar_t>(static_cast<uint8_t>(h[i]) | (static_cast<uint8_t>(h[i + 1]) << 8));
        if (!c)
            break;
        title.push_back(c);
    }
    s.title = utf8(title);
    return s;
}

// The folder the game's own saves are in, <saves>\<user>\<configuration>, in
// one of VODKA's saves folders (one per title; VODKA has one user, and the
// configuration is the game's own); empty: none yet. Start Menu keeps the
// other playthroughs' saves in saves\playthroughs.
std::wstring game_saves_folder(const std::vector<std::wstring>& folders)
{
    for (const std::wstring& saves : folders) {
        const std::wstring user = saves + L"\\0009000000000001";
        for (const std::wstring& f : subfolders(user)) {
            if (lower(f) == L"00000000-0000-0000-0000-00007952987a")
                return user + L"\\" + f;
        }
    }
    return {};
}

// Whether a folder is one of VODKA's containers: its name ends in ~ and 16
// digits of the hash (not one it has deleted, <container>.gone).
bool container_name(const std::wstring& name)
{
    const std::size_t mark = name.rfind(L'~');
    return mark != std::wstring::npos && name.size() == mark + 17 &&
           std::all_of(name.begin() + static_cast<std::ptrdiff_t>(mark) + 1, name.end(),
                       [](wchar_t c) { return c < 128 && std::iswxdigit(c); });
}

std::vector<StorySave> story_saves(const std::wstring& game)
{
    std::vector<StorySave> out;
    for (const std::wstring& name : subfolders(game)) {
        if (upper(name.substr(0, 4)) == L"SARC" && container_name(name))
            out.push_back(read_story_save(game + L"\\" + name));
    }
    return out;
}

// The autosave among them (its path empty: there is none).
StorySave autosave_of(const std::vector<StorySave>& saves)
{
    for (const StorySave& s : saves) {
        if (autosave_name(leaf(s.path)))
            return s;
    }
    return {};
}

// "SARC0015~f3ad35e1a05a7da0 v1239 (yesterday, 20:15)".
std::string save_words(const StorySave& s, unsigned long long now)
{
    if (s.path.empty())
        return "none";
    return utf8(leaf(s.path)) + " v" + std::to_string(s.version) + " (" +
           (s.when ? when_words(s.when, now) : std::string("its time can't be read")) + ")";
}

// ---- Start Menu's playthroughs (saves\playthroughs)

// The current one's number; 0: there are none.
int current_playthrough(const std::wstring& saves)
{
    const std::string n = ini_value(read_head(saves + L"\\playthroughs\\playthroughs.ini", 65536), "current");
    return n.empty() || n.size() > 6 ? 0 : std::atoi(n.c_str());
}

// The file with its story %: in the one folder with its number, "1 - A Quiet
// Beginning 12%"; empty: none, or it can't be told.
std::wstring playthrough_progress(const std::wstring& saves, int number)
{
    const std::wstring home = saves + L"\\playthroughs", n = std::to_wstring(number);
    std::wstring found;
    for (const std::wstring& name : subfolders(home)) {
        if (name != n && name.compare(0, n.size() + 3, n + L" - ") != 0)
            continue;
        if (!found.empty())
            return {};
        found = home + L"\\" + name + L"\\progress.ini";
    }
    return number > 0 && path_exists(found) ? found : std::wstring{};
}

// ---- the run's start

// The autosave there was when the game started, for Quit without saving.
struct RunStart {
    // Why this run's autosaves can't be ignored; empty: they can.
    std::string why = "the saves weren't looked at as the game started";
    std::wstring game;                  // the game's saves: <saves>\<user>\<configuration>
    std::wstring home;                  // our folder: <data>\<title>\ManageMods
    StorySave autosave;                 // the autosave then (version 0: none, a new story)
    std::wstring copy;                  // ... its copy in home, a container with that version
    unsigned long long mark = 0;        // ... and what is in it (files_mark)
    int playthrough = 0;                // Start Menu's current playthrough then
    std::string progress;               // ... and its progress.ini
};

// Our folder, beside the saves folder the game's saves are in.
std::wstring our_folder(const std::wstring& game)
{
    return parent(parent(parent(game))) + L"\\" + kOurFolder;
}

// The note Quit without saving left for the next start: not wanted any more.
void drop_quit_note(const RunStart& start)
{
    if (!start.home.empty())
        DeleteFileW((start.home + L"\\" + kQuitNote).c_str());
}

// Looks at the saves and copies the autosave to our folder. One made since
// the game was started (`started`) is this run's own already: it can't be the
// one to go back to.
RunStart look_at_start(const std::vector<std::wstring>& folders, unsigned long long started)
{
    RunStart r;
    r.game = game_saves_folder(folders);
    if (!can_list(r.game)) {
        r.why = "the game's saves folder wasn't found";
        r.game.clear();
        return r;
    }
    r.home = our_folder(r.game);
    const std::wstring saves = parent(parent(r.game)), at_start = r.home + L"\\" + kAtStart;
    if (path_exists(r.home + L"\\" + kQuitNote)) {
        // finish_quit() could neither put it back nor keep it elsewhere: it stays where it is.
        r.why = "the autosave from before an earlier run is still waiting in " + utf8(at_start);
        r.home.clear();   // (its note stays too: drop_quit_note)
        r.game.clear();   // (which save comes next can't be told: 3.6.0's words)
        return r;
    }
    remove_tree(at_start);   // the last run's
    r.playthrough = current_playthrough(saves);
    r.progress = read_head(playthrough_progress(saves, r.playthrough), 8192);
    if (!r.progress.empty() && make_folders(at_start))
        write_file(at_start + L"\\progress.ini", r.progress);   // for finish_quit()
    const StorySave now = autosave_of(story_saves(r.game));
    if (now.path.empty()) {
        r.why.clear();   // a story that starts anew
        return r;
    }
    if (!now.version || !now.when) {
        r.why = "the autosave there was as the game started can't be read";
        return r;
    }
    if (now.when >= started) {
        r.why = "the game had made an autosave before it could be looked at";
        return r;
    }
    r.copy = at_start + L"\\" + leaf(now.path);
    const std::wstring version = L"\\v" + std::to_wstring(now.version);
    std::string error;
    if (!copy_files(now.path + version, r.copy + version, false, error)) {
        r.why = "the autosave from before it couldn't be copied: " + error;
        return r;
    }
    r.mark = files_mark(now.path + version);
    if (!r.mark || files_mark(r.copy + version) != r.mark) {
        r.why = "the copy of the autosave from before it isn't like it";
        return r;
    }
    r.autosave = now;
    r.why.clear();
    return r;
}

// ---- as the row is picked, and as Quit without saving is pressed

// What there is to go back to.
struct RunNow {
    std::string why;                    // why this run's autosaves can't be ignored; empty: they can
    bool known = false;                 // every story save could be read
    bool made = false;                  // the game made an autosave in this run
    StorySave last;                     // the autosave now
    StorySave back;                     // the newest save without them (with them: `why`); version 0: none
    bool by_hand = false;               // `back` was saved by hand in this run
};

RunNow look_now(const RunStart& start, unsigned long long started)
{
    RunNow n;
    n.why = start.why;
    if (!can_list(start.game))
        return n;
    if (n.why.empty() && current_playthrough(parent(parent(start.game))) != start.playthrough)
        n.why = "the playthrough has changed since the game started";
    const std::vector<StorySave> saves = story_saves(start.game);
    n.last = autosave_of(saves);
    n.made = n.last.when != start.autosave.when;   // (put back, the one from before has a higher number)
    n.known = true;
    const auto take = [&n](const StorySave& s) {
        if (s.version && (!n.back.version || s.when > n.back.when))
            n.back = s;
    };
    for (const StorySave& s : saves) {
        n.known = n.known && s.version && s.when;
        if (!n.why.empty() || !autosave_name(leaf(s.path)))
            take(s);
    }
    if (n.why.empty())
        take(n.made ? start.autosave : n.last);
    n.by_hand = n.back.version && !autosave_name(leaf(n.back.path)) && n.back.when >= started;
    return n;
}

// The popup's words on it: what Quit without saving and Quit anyway do with
// the saves, and where the next start goes on.
void say_saves(QuitPopup& q, const RunNow& n, unsigned long long now)
{
    q.ignore = n.made && n.why.empty();
    q.unsaved_does = QuitPopup{}.unsaved_does;
    q.anyway_does.clear();
    const std::string does = q.ignore ? "Ignores this run's autosaves" : "Closes the game now";
    if (n.known) {
        const std::string at = when_words(n.back.when, now);
        std::string next = "back to your save from " + at + ".";
        if (!n.back.version)
            next = "no older save, so the story starts over.";
        else if (n.by_hand)
            next = "back to the save you made " + at + ".";
        else if (!n.why.empty() && autosave_name(leaf(n.back.path)))
            next = "back to the last autosave (" + at + ").";
        q.unsaved_does = does + ": " + next;
    } else if (q.ignore) {
        q.unsaved_does = does + ".";
    }
    if (q.ignore)
        q.anyway_does = "Closes the game now and keeps the last autosave" +
                        (n.last.when ? " (" + when_words(n.last.when, now) + ")." : std::string("."));
}

// The same for the log.
std::string saves_said(const RunNow& n, unsigned long long now)
{
    if (!n.why.empty())
        return "this run's autosaves can't be ignored: " + n.why;
    return (n.made ? "this run's last autosave " + save_words(n.last, now)
                   : std::string("no autosave in this run yet")) +
           "; without this run's the newest save is " + save_words(n.back, now) +
           (n.by_hand ? ", saved by hand in this run" : "");
}

// ---- ignoring them

// A kept save's folder: when it was saved and its mission, "2026-11-05
// 18.40.00 A Quiet Beginning" (what Windows allows in a name).
std::wstring dated_name(const StorySave& s)
{
    const SYSTEMTIME t = local_time(s.when ? s.when : unix_now());
    wchar_t text[32];
    swprintf_s(text, L"%04u-%02u-%02u %02u.%02u.%02u", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    std::wstring mission = from_utf8(s.title), out;
    const std::size_t close = mission.find(L") ");
    if (!mission.empty() && mission[0] == L'(' && close != std::wstring::npos)
        mission.erase(0, close + 2);   // "(Autosave) "
    for (const wchar_t c : mission) {
        if (c >= 0x20 && c != 0x7F && !std::wcschr(L"\\/:*?\"<>|", c) && out.size() < 60)
            out.push_back(c);
    }
    while (!out.empty() &&
           (out.back() == L' ' || out.back() == L'.' || (out.back() >= 0xD800 && out.back() <= 0xDBFF)))
        out.pop_back();
    return std::wstring(text) + (out.empty() ? L"" : L" ") + out;
}

// A folder of a save's own in one of ours, not there yet.
std::wstring dated_folder(const std::wstring& store, const StorySave& s)
{
    const std::wstring base = store + L"\\" + dated_name(s);
    std::wstring to = base;
    for (int i = 2; path_exists(to); ++i)
        to = base + L" (" + std::to_wstring(i) + L")";
    return to;
}

// Copies a save to a folder of its own in one of ours, named once it is
// whole: where it is. Empty, and why: it couldn't be copied.
std::wstring keep_save(const std::wstring& store, const StorySave& s, std::string& error)
{
    const std::wstring coming = store + L"\\" + kComing, version = L"\\v" + std::to_wstring(s.version);
    const std::wstring to = dated_folder(store, s);
    remove_tree(coming);   // (one cut short)
    if (copy_files(s.path + version, coming + L"\\" + leaf(s.path) + version, true, error) &&
        rename_folder(coming, [&to] { return to; }, kQuitTries, error))
        return to;
    remove_tree(coming);
    return {};
}

// The oldest ignored ones go, so that kIgnoredKept stay. Only folders named
// as ours are.
void drop_old_ignored(const std::wstring& store)
{
    const std::wstring like = L"0000-00-00 00.00.00";
    std::vector<std::wstring> ours;
    for (const std::wstring& name : subfolders(store)) {
        bool dated = name.size() >= like.size();
        for (std::size_t i = 0; dated && i < like.size(); ++i)
            dated = like[i] == L'0' ? name[i] >= L'0' && name[i] <= L'9' : name[i] == like[i];
        if (dated)
            ours.push_back(name);
    }
    std::sort(ours.begin(), ours.end());
    for (std::size_t i = 0; i + kIgnoredKept < ours.size(); ++i)
        remove_tree(store + L"\\" + ours[i]);
}

// The autosave from before the run becomes the save again, as VODKA makes one
// of a new version: written beside the others, on the disk and like the one
// copied as the run started, then renamed to the next number. False, and why:
// the container is as it was.
bool put_back(const RunStart& start, const std::wstring& container, int tries, std::string& error)
{
    const bool there = path_exists(container);
    const std::wstring ours = container + L"\\" + kOurFolder, coming = ours + L"\\" + kComing;
    remove_tree(coming);   // (one cut short)
    bool ok = copy_files(start.copy + L"\\v" + std::to_wstring(start.autosave.version), coming, true, error);
    if (ok && files_mark(coming) != start.mark) {
        ok = false;
        error = "it isn't as it was when the game started";
    }
    const auto next = [&container] {   // counted anew each time: the game may have saved in between
        unsigned long highest = 0;
        for (const auto& entry : list_folder(container))
            highest = std::max(highest, version_of(entry.first));
        return container + L"\\v" + std::to_wstring(highest + 1);
    };
    ok = ok && rename_folder(coming, next, tries, error);
    remove_tree(coming);
    RemoveDirectoryW(ours.c_str());
    if (!ok && !there)
        RemoveDirectoryW(container.c_str());
    return ok;
}

// There was no autosave before the run: its container goes, as VODKA deletes
// one: renamed to .gone, one step; VODKA drops that folder when it sees it.
bool drop_container(const std::wstring& container, int tries, std::string& error)
{
    const auto gone = [&container] {
        remove_tree(container + L".gone");   // an earlier one's
        return container + L".gone";
    };
    return !path_exists(container) || rename_folder(container, gone, tries, error);
}

// The run's autosave is ignored: a copy of it is kept, and the one from
// before the run is the save again (or none is: there was none). False: it is
// as it was. `quitting`: at the quit, else at the next start. `log`: what was
// done, or why not.
bool ignore_autosave(const RunStart& start, const StorySave& last, bool quitting, std::string& log)
{
    const unsigned long long now = unix_now();
    const int tries = quitting ? kQuitTries : kStartTries;
    const std::wstring store = start.home + L"\\" + kIgnored;
    std::string no_copy, error;
    const std::wstring kept = last.version ? keep_save(store, last, no_copy) : std::wstring{};
    if (!(start.autosave.version ? put_back(start, last.path, tries, error)
                                 : drop_container(last.path, tries, error))) {
        if (!kept.empty())
            remove_tree(kept);   // (it is still the save)
        log = error;
        return false;
    }
    drop_old_ignored(store);
    log = (!last.version ? std::string("there was no autosave any more")
                         : std::string(quitting ? "this" : "that") + " run's autosaves are ignored: the last one, " +
                               save_words(last, now) +
                               (kept.empty() ? ", couldn't be copied: " + no_copy : ", is in " + utf8(kept))) +
          "; " +
          (start.autosave.version ? "the one from before it is back: " + save_words(read_story_save(last.path), now)
                                  : std::string("there was none before it"));
    return true;
}

// Start Menu's % as it was when the run started, unless the next start goes
// on from a save made by hand in the run.
bool progress_back(const RunStart& start, bool by_hand)
{
    const std::wstring file = playthrough_progress(parent(parent(start.game)), start.playthrough);
    return !by_hand && !start.progress.empty() && !file.empty() && read_head(file, 8192) != start.progress &&
           write_file(file, start.progress);
}

// The note for the next start. `last`: the autosave at the press. `done`:
// this run's are ignored already. False: it couldn't be written.
bool write_quit_note(const RunStart& start, const StorySave& last, bool by_hand, bool done)
{
    const auto line = [](const char* key, unsigned long long value) {
        return std::string(key) + "=" + std::to_string(value) + "\r\n";
    };
    const std::wstring file = start.home + L"\\" + kQuitNote;
    make_folders(start.home);
    if (!write_file(file, "; Manage Mods: Quit without saving ignores the autosaves of a run of the game.\r\n"
                          "; Looked at once when the game starts next, then deleted.\r\n[quit]\r\ncontainer=" +
                              utf8(leaf(last.path)) + "\r\n" + line("at", unix_now()) + line("done", done) +
                              line("by_hand", by_hand) +
                              line("playthrough", static_cast<unsigned long long>(start.playthrough)) +
                              line("last_time", last.when) + line("start_version", start.autosave.version) +
                              line("start_time", start.autosave.when) + line("start_mark", start.mark)))
        return false;
    const HANDLE written =
        CreateFileW(file.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (written != INVALID_HANDLE_VALUE) {
        FlushFileBuffers(written);   // on the disk before the saves change
        CloseHandle(written);
    }
    return true;
}

// The copy of the autosave from before the run, which the next run's start
// would drop, gets a folder of its own: where it is; empty: it couldn't be
// moved or copied there.
std::wstring keep_start_copy(const RunStart& start)
{
    const StorySave s = read_story_save(start.copy);
    const std::wstring store = start.home + L"\\" + kNotPutBack, to = dated_folder(store, s);
    if (make_folders(to) && MoveFileExW(start.copy.c_str(), (to + L"\\" + leaf(start.copy)).c_str(),
                                        MOVEFILE_WRITE_THROUGH))
        return to;
    RemoveDirectoryW(to.c_str());   // (empty)
    std::string error;
    return s.version ? keep_save(store, s, error) : std::wstring{};
}

// What becomes of this run's autosaves.
enum Ignored { kNotIgnored, kIgnoredNextStart, kIgnoredNow };

// Quit without saving, before the game is told to close: this run's
// autosaves are ignored (or there are none), or that is tried again at the
// next start, or not. `log`: what was done, or why not.
Ignored ignore_this_run(const RunStart& start, unsigned long long started, std::string& log)
{
    const RunNow n = look_now(start, started);
    if (!n.why.empty()) {
        log = "this run's autosaves stay: " + n.why;
        return kNotIgnored;
    }
    StorySave last = n.last;
    if (last.path.empty())
        last.path = start.game + L"\\" + (start.autosave.path.empty() ? kAutosave : leaf(start.autosave.path));
    if (!n.made) {
        write_quit_note(start, last, n.by_hand, true);   // one the game may still make as it closes
        log = "the game made no autosave in this run";
        return kIgnoredNow;
    }
    const bool noted = write_quit_note(start, last, n.by_hand, false);
    if (!ignore_autosave(start, last, true, log)) {
        if (noted) {
            log = "this run's autosaves couldn't be ignored now, tried again when the game starts next: " + log;
            return kIgnoredNextStart;
        }
        // The next start won't know, and would drop the copy.
        const std::wstring kept = start.copy.empty() ? std::wstring{} : keep_start_copy(start);
        log = "this run's autosaves couldn't be ignored: " + log + "; no note for the next start could be written" +
              (kept.empty() ? "" : "; the autosave from before this run is kept in " + utf8(kept));
        return kNotIgnored;
    }
    write_quit_note(start, last, n.by_hand, true);
    if (progress_back(start, n.by_hand))
        log += "; Start Menu's % is as it was too";
    return kIgnoredNow;
}

// As the game starts, before it reads its saves: whether the last Quit
// without saving left something to do. What was done, for the log (empty:
// nothing). `failed`: it couldn't be done.
std::string finish_quit(const std::vector<std::wstring>& folders, bool& failed)
{
    failed = false;
    RunStart start;
    start.game = game_saves_folder(folders);
    if (start.game.empty())
        return {};
    start.home = our_folder(start.game);
    const std::wstring file = start.home + L"\\" + kQuitNote, at_start = start.home + L"\\" + kAtStart;
    if (!path_exists(file))
        return {};
    const std::string note = read_head(file, 8192);
    const auto number = [&note](const char* key) {
        return std::strtoull(ini_value(note, key).c_str(), nullptr, 10);
    };
    const std::wstring name = from_utf8(ini_value(note, "container"));
    const unsigned long long last = number("last_time"), at = number("at");
    const bool done = number("done") != 0, by_hand = number("by_hand") != 0;
    start.playthrough = static_cast<int>(number("playthrough"));
    start.progress = read_head(at_start + L"\\progress.ini", 8192);
    start.autosave.version = static_cast<unsigned long>(number("start_version"));
    start.autosave.when = number("start_time");
    start.mark = number("start_mark");
    const std::vector<std::wstring> copies = subfolders(at_start);   // (there is one at most)
    if (!copies.empty())
        start.copy = at_start + L"\\" + copies[0];

    std::string log = "Quit without saving, last time: ", how;
    bool ok = done, told = false;
    if (autosave_name(name) && container_name(name) && can_list(start.game) &&
        current_playthrough(parent(parent(start.game))) == start.playthrough) {
        const StorySave is = read_story_save(start.game + L"\\" + name);
        // As it should be; one the game made as it closed (the press's time,
        // a save on its way then included); the last one before the press.
        const bool right = start.autosave.version ? is.when == start.autosave.when : !is.version;
        const bool late = is.when > last && is.when + 10 >= at && is.when <= at + 30;
        const bool same = is.when == last;
        if (right) {
            ok = true;
            if (!done && progress_back(start, by_hand)) {   // cut short right after the save
                log += "Start Menu's % is as it was too now";
                told = true;
            }
        } else if (late || (!done && (same || !is.version))) {
            ok = ignore_autosave(start, is, false, how);
            told = true;
            if (ok && progress_back(start, by_hand))
                how += "; Start Menu's % is as it was too";
            log += !ok    ? "that run's autosaves couldn't be ignored: " + how
                   : late ? "the game made one more autosave while it closed; " + how
                          : "finished now; " + how;
        } else if (!done) {
            how = "the game has autosaved since";
        }
    } else if (!done) {
        how = "it can't be told which save it belongs to";
    }
    if (!ok && !start.copy.empty()) {
        // It won't be put back, and it may be the only one of that save.
        const std::wstring kept = keep_start_copy(start);
        log += (told ? std::string("; the autosave from before that run")
                     : "the autosave from before that run wasn't put back: " + how + "; it") +
               " is kept in " + utf8(kept.empty() ? at_start : kept);
        failed = told = true;
        if (kept.empty())
            return log;   // the note stays, and with it the copy (look_at_start)
    }
    failed = failed || !ok;
    DeleteFileW(file.c_str());
    return told ? log : std::string{};
}

} // namespace
