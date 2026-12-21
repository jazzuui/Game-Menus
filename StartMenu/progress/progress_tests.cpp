// progress_tests <StartMenuProgress.asi>: Start Menu Progress with a
// stand-in VISE host and a made-up data folder (LARP_DATA_DIR), no game:
// its hooks (where, which bytes), the calls going on unchanged, what it
// writes to the current playthrough's progress.ini, how it names that
// playthrough's folder while the game plays (and when it does neither).

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "vise.h"

namespace {

int g_fail = 0;
void check(bool ok, const char* what)
{
    std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
    std::fflush(stdout);
    if (!ok)
        ++g_fail;
}

struct NativeCtx {
    uint64_t* args;
    uint64_t* result;
    int32_t arg_count;
    int32_t reserved;
};
using Handler = void (*)(NativeCtx*);

struct Registered {
    uint64_t rva;
    void* detour;
    std::vector<uint8_t> expected;
};
std::vector<Registered> g_hooks;
int g_original_calls = 0;
uint64_t g_original_args[2] = {};
std::vector<std::string> g_log;

void original(NativeCtx* ctx)
{
    ++g_original_calls;
    g_original_args[0] = ctx->args[0];
    g_original_args[1] = ctx->arg_count > 1 ? ctx->args[1] : 0;
}

void VISE_CALL host_log(void*, vise_log_level_t, vise_str_view_t line)
{
    g_log.emplace_back(line.data, line.len);
    std::printf("    vise.log: %.*s\n", int(line.len), line.data);
}
vise_status_t VISE_CALL host_query(void*, vise_str_view_t name, int32_t* present)
{
    *present = (name.len == 5 && std::memcmp(name.data, "hooks", 5) == 0) ? 1 : 0;
    return VISE_OK;
}
vise_status_t VISE_CALL host_register_hook(void*, const vise_hook_desc_v1* desc, vise_handle_t* out)
{
    if (!desc || desc->size != sizeof(vise_hook_desc_v1) || desc->flags || desc->reserved || !desc->detour)
        return VISE_ERR_INVALID_ARG;
    g_hooks.push_back({desc->target_rva, desc->detour, std::vector<uint8_t>(desc->expected, desc->expected + desc->expected_len)});
    if (desc->original)
        *desc->original = reinterpret_cast<void*>(&original);
    out->id = static_cast<decltype(out->id)>(g_hooks.size());
    return VISE_OK;
}

std::string read_all(const std::wstring& file)
{
    std::string out;
    HANDLE h = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                           OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE)
        return out;
    char buf[4096];
    DWORD got = 0;
    while (ReadFile(h, buf, sizeof buf, &got, nullptr) && got)
        out.append(buf, got);
    CloseHandle(h);
    return out;
}

void write_all(const std::wstring& file, const std::string& text)
{
    HANDLE h = CreateFileW(file.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    DWORD done = 0;
    if (h != INVALID_HANDLE_VALUE) {
        WriteFile(h, text.data(), DWORD(text.size()), &done, nullptr);
        CloseHandle(h);
    }
}

void remove_tree(const std::wstring& dir)
{
    WIN32_FIND_DATAW f{};
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &f);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (!std::wcscmp(f.cFileName, L".") || !std::wcscmp(f.cFileName, L".."))
                continue;
            const std::wstring p = dir + L"\\" + f.cFileName;
            if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                remove_tree(p);
            else
                DeleteFileW(p.c_str());
        } while (FindNextFileW(h, &f));
        FindClose(h);
    }
    RemoveDirectoryW(dir.c_str());
}

bool has(const std::string& text, const char* needle)
{
    return text.find(needle) != std::string::npos;
}

uint64_t cell(float v)
{
    uint32_t bits = 0;
    std::memcpy(&bits, &v, sizeof bits);
    return bits;
}

constexpr int32_t kStory = -1368482782;   // joaat("story"), as the game hands it

Handler g_category_detour = nullptr, g_overall_detour = nullptr;

void call_category(int32_t hash, float v)
{
    uint64_t args[2] = {uint64_t(uint32_t(hash)), cell(v)};
    NativeCtx ctx{args, nullptr, 2, 0};
    g_category_detour(&ctx);
}

void call_overall(float v)
{
    uint64_t args[1] = {cell(v)};
    NativeCtx ctx{args, nullptr, 1, 0};
    g_overall_detour(&ctx);
}

// Waits up to ms for the file to say what (or for it to stay without it).
bool file_says(const std::wstring& file, const char* what, int ms)
{
    for (int t = 0; t < ms; t += 50) {
        if (has(read_all(file), what))
            return true;
        Sleep(50);
    }
    return has(read_all(file), what);
}

// Waits up to ms for the folder to be there.
bool folder_comes(const std::wstring& dir, int ms)
{
    for (int t = 0; t < ms; t += 50) {
        if (GetFileAttributesW(dir.c_str()) != INVALID_FILE_ATTRIBUTES)
            return true;
        Sleep(50);
    }
    return GetFileAttributesW(dir.c_str()) != INVALID_FILE_ATTRIBUTES;
}

bool is_dir(const std::wstring& dir)
{
    const DWORD a = GetFileAttributesW(dir.c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}

void make_folders(const std::wstring& dir)
{
    for (size_t at = 0; (at = dir.find(L'\\', at + 1)) != std::wstring::npos;)
        CreateDirectoryW(dir.substr(0, at).c_str(), nullptr);
    CreateDirectoryW(dir.c_str(), nullptr);
}

// A container as VODKA writes one: <game>\<folder>\v<version>\manifest and
// its blobs, 0 (the data) and 1 (the header: the time at 0x10, the title in
// UTF-16 from 0x24, 296 bytes).
void fake_container(const std::wstring& game, const std::wstring& folder, int version, uint64_t when,
                    const std::wstring& title)
{
    const std::wstring v = game + L"\\" + folder + L"\\v" + std::to_wstring(version);
    make_folders(v);
    std::string manifest;
    auto add = [&](const std::string& text) {
        const uint32_t n = uint32_t(text.size());
        manifest.append(reinterpret_cast<const char*>(&n), 4);
        manifest += text;
    };
    add("SARC0015");
    add("SARC0015");
    add("Save Game Data");
    add("Save Game Header");
    write_all(v + L"\\manifest", manifest);
    write_all(v + L"\\0", "data");
    std::string header(296, '\0');
    std::memcpy(&header[0x10], &when, 8);
    for (size_t i = 0; i < title.size() && 0x24 + i * 2 + 1 < header.size(); ++i) {
        header[0x24 + i * 2] = char(title[i] & 0xFF);
        header[0x24 + i * 2 + 1] = char(title[i] >> 8);
    }
    write_all(v + L"\\1", header);
}

bool said(const char* what)
{
    for (const std::string& line : g_log)
        if (has(line, what))
            return true;
    return false;
}

uint64_t written_at(const std::wstring& file)
{
    WIN32_FILE_ATTRIBUTE_DATA a{};
    if (!GetFileAttributesExW(file.c_str(), GetFileExInfoStandard, &a))
        return 0;
    return (uint64_t(a.ftLastWriteTime.dwHighDateTime) << 32) | a.ftLastWriteTime.dwLowDateTime;
}

const wchar_t kAuto[] = L"SARC0015~f3ad35e1a05a7da0";

int run(const wchar_t* asi)
{
    wchar_t temp[MAX_PATH] = {};
    GetTempPathW(MAX_PATH, temp);
    const std::wstring root = std::wstring(temp) + L"start_menu_progress_test";
    remove_tree(root);
    const std::wstring data = root + L"\\data", saves = data + L"\\7952987A\\saves", home = saves + L"\\playthroughs";
    const std::wstring game = saves + L"\\0009000000000001\\00000000-0000-0000-0000-00007952987a";
    make_folders(home);
    make_folders(game);
    // Playthrough 2 current, played: its autosave of the Prologue in the
    // game's save folder; Playthrough 1 parked, its folder named for it;
    // Playthrough 2's "New story" (named when it was new).
    const uint64_t now = 1767000000;
    fake_container(game, kAuto, 7, now - 60, L"(Autosave) Prologue");
    fake_container(game, L"Player~333dc56ddffd8ea0", 3, now, L"");
    make_folders(home + L"\\1 - First Impressions 50%");
    write_all(home + L"\\1 - First Impressions 50%\\progress.ini", "[progress]\r\nstory=50.49\r\n");
    make_folders(home + L"\\2 - New story");
    const std::wstring index = home + L"\\playthroughs.ini";
    write_all(index, "[state]\r\ncurrent=2\r\npicked=2\r\nnext=3\r\nfolders=named\r\n\r\n[1]\r\nname=Playthrough 1\r\n\r\n"
                     "[2]\r\nname=Playthrough 2\r\n");
    SetEnvironmentVariableW(L"LARP_DATA_DIR", data.c_str());

    HMODULE plugin = LoadLibraryW(asi);
    check(plugin != nullptr, "StartMenuProgress.asi loads");
    if (!plugin)
        return 1;
    auto init = reinterpret_cast<vise_plugin_entry_fn>(GetProcAddress(plugin, "vise_plugin_init"));
    auto shutdown = reinterpret_cast<vise_plugin_shutdown_fn>(GetProcAddress(plugin, "vise_plugin_shutdown"));
    check(init && shutdown, "vise_plugin_init and vise_plugin_shutdown exported");
    if (!init || !shutdown)
        return 1;
    vise_host_api_v1 host{};
    host.size = sizeof host;
    host.abi_major = VISE_ABI_MAJOR;
    host.abi_minor = VISE_ABI_MINOR;
    host.ctx = &host;
    host.log = &host_log;
    host.query_capability = &host_query;
    host.register_hook = &host_register_hook;
    vise_plugin_info_v1 info{};
    check(init(&host, &info) == VISE_OK, "init: ok");
    check(std::string(info.name.data, info.name.len) == "Start Menu Progress" &&
              std::string(info.version.data, info.version.len) == "1.1.0",
          "it names itself Start Menu Progress 1.1.0");
    check(g_hooks.size() == 2, "two hooks");
    if (g_hooks.size() != 2)
        return 1;
    const uint8_t category_start[] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x28, 0x83, 0x79, 0x10, 0x00, 0x48, 0x89, 0xCE, 0x78, 0x2C};
    const uint8_t overall_start[] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x28, 0x83, 0x79, 0x10, 0x00, 0x48, 0x89, 0xCE, 0x78, 0x29};
    check(g_hooks[0].rva == 0x04464B90 && g_hooks[0].expected ==
              std::vector<uint8_t>(category_start, category_start + sizeof category_start),
          "the category % function: +0x04464B90, its first 15 bytes as the game has them");
    check(g_hooks[1].rva == 0x04464BE0 && g_hooks[1].expected ==
              std::vector<uint8_t>(overall_start, overall_start + sizeof overall_start),
          "the overall % function: +0x04464BE0, its first 15 bytes as the game has them");
    g_category_detour = reinterpret_cast<Handler>(g_hooks[0].detour);
    g_overall_detour = reinterpret_cast<Handler>(g_hooks[1].detour);

    // Another category first: nothing written for it.
    call_category(3, 17.25f);
    check(g_original_calls == 1 && uint32_t(g_original_args[0]) == 3 && g_original_args[1] == cell(17.25f),
          "another category: the game's function gets the same values");
    Sleep(1000);
    check(GetFileAttributesW((home + L"\\2 - New story\\progress.ini").c_str()) == INVALID_FILE_ATTRIBUTES &&
              is_dir(home + L"\\2 - New story"),
          "another category's % isn't written; nothing renamed");
    // The story and the overall, as the game sets them in a batch: written,
    // and the folder named for the playthrough as it is now.
    call_category(kStory, 50.49f);
    call_overall(46.6392f);
    check(g_original_calls == 3 && g_original_args[0] == cell(46.6392f), "the overall: the game's function gets it");
    const std::wstring a = home + L"\\2 - Prologue 50%";
    check(folder_comes(a, 3000) && !is_dir(home + L"\\2 - New story"),
          "playthrough 2's folder renamed \"2 - Prologue 50%\" (its newest save's mission, its story % rounded down)");
    check(file_says(a + L"\\progress.ini", "story=50.49\r\n", 3000), "its progress.ini in it: story=50.49");
    const std::string first = read_all(a + L"\\progress.ini");
    std::printf("    playthrough 2's progress.ini:\n%s", first.c_str());
    check(has(first, "[progress]\r\n") && has(first, "overall=46.64\r\n") && has(first, "time="),
          "with [progress], overall=46.64 and the time");
    check(is_dir(home + L"\\1 - First Impressions 50%"), "playthrough 1's folder left as it is");
    // The same values again: not written again, nothing renamed.
    const uint64_t before = written_at(a + L"\\progress.ini");
    Sleep(50);
    call_category(kStory, 50.49f);
    call_overall(46.6392f);
    Sleep(1200);
    check(written_at(a + L"\\progress.ini") == before && is_dir(a), "the same values again: not written again, the same name");
    // Out of range: ignored.
    call_category(kStory, 150.0f);
    call_category(kStory, -1.0f);
    Sleep(1200);
    check(has(read_all(a + L"\\progress.ini"), "story=50.49\r\n") && is_dir(a), "150% and -1%: ignored");
    // A new save with another mission (the game autosaved after a mission):
    // the same %, a new name; its progress.ini not written again.
    fake_container(game, kAuto, 8, now, L"(Autosave) The Next One: Part 2?");
    call_category(kStory, 50.49f);
    const std::wstring b = home + L"\\2 - The Next One Part 2 50%";
    check(folder_comes(b, 3000) && !is_dir(a) && written_at(b + L"\\progress.ini") == before,
          "a newer save of another mission: \"2 - The Next One Part 2 50%\" (no : or ? in a name)");
    // The story moves on.
    call_category(kStory, 51.0f);
    const std::wstring c = home + L"\\2 - The Next One Part 2 51%";
    check(folder_comes(c, 3000) && file_says(c + L"\\progress.ini", "story=51.00\r\n", 3000) && !is_dir(b),
          "the story moves on: story=51.00, \"2 - The Next One Part 2 51%\"");
    // A file of the folder open (Explorer or a program in it): it can't be
    // renamed then; its progress.ini is written all the same, the name
    // follows once it's closed.
    write_all(c + L"\\open.txt", "x");
    HANDLE open = CreateFileW((c + L"\\open.txt").c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    call_category(kStory, 52.0f);
    check(file_says(c + L"\\progress.ini", "story=52.00\r\n", 3000) && is_dir(c) && !is_dir(home + L"\\2 - The Next One Part 2 52%"),
          "a file of it open: story=52.00 written, the folder's name as it was");
    check(said("can't be renamed \"2 - The Next One Part 2 52%\" now"), "VISE's log says it can't be renamed now");
    CloseHandle(open);
    DeleteFileW((c + L"\\open.txt").c_str());
    call_category(kStory, 52.0f);
    const std::wstring d = home + L"\\2 - The Next One Part 2 52%";
    check(folder_comes(d, 3000) && !is_dir(c), "closed: the next time, \"2 - The Next One Part 2 52%\"");
    // Start Menu has the folders (moving saves at its start screen): this
    // waits its turn, then does nothing this time.
    {
        wchar_t name[64];
        swprintf_s(name, L"Local\\StartMenuPlaythroughs-%lu", GetCurrentProcessId());
        HANDLE turn = CreateMutexW(nullptr, TRUE, name);
        call_category(kStory, 53.0f);
        Sleep(2500);
        check(has(read_all(d + L"\\progress.ini"), "story=52.00\r\n") && is_dir(d),
              "while Start Menu has the folders: nothing written or renamed");
        ReleaseMutex(turn);
        CloseHandle(turn);
        call_category(kStory, 53.0f);
        const std::wstring e = home + L"\\2 - The Next One Part 2 53%";
        check(folder_comes(e, 3000) && file_says(e + L"\\progress.ini", "story=53.00\r\n", 3000),
              "then, the next time: story=53.00, \"2 - The Next One Part 2 53%\"");
    }
    // Another playthrough current (Start Menu switched to a new one: no
    // story saves in the game's save folder yet, no folder): "3 - New story".
    MoveFileExW((game + L"\\" + kAuto).c_str(), (home + L"\\2 - The Next One Part 2 53%\\" + kAuto).c_str(), 0);
    write_all(index, "[state]\r\ncurrent=3\r\npicked=3\r\nnext=4\r\nfolders=named\r\n\r\n[1]\r\nname=A\r\n\r\n[2]\r\nname=B\r\n"
                     "\r\n[3]\r\nname=C\r\n");
    call_category(kStory, 0.99f);
    call_overall(0.5f);
    const std::wstring p3 = home + L"\\3 - New story\\progress.ini";
    check(file_says(p3, "story=0.99\r\n", 3000) && has(read_all(p3), "overall=0.50\r\n"),
          "playthrough 3 current, no saves yet: its folder \"3 - New story\" made, story=0.99, overall=0.50");
    check(has(read_all(home + L"\\2 - The Next One Part 2 53%\\progress.ini"), "story=53.00\r\n"),
          "playthrough 2's folder and file left as they were");
    // A switch under way: nothing written.
    write_all(index, "[state]\r\ncurrent=3\r\npicked=2\r\nnext=4\r\nfolders=named\r\nswitching=3>2 out\r\n");
    call_category(kStory, 5.0f);
    Sleep(1500);
    check(has(read_all(p3), "story=0.99\r\n") && is_dir(home + L"\\3 - New story"), "a switch under way: nothing written");
    // A save whose header can't be read (being written, or broken) beside
    // one that can: tried again the next times, the folder not renamed
    // meanwhile; the third time that save is left out.
    write_all(index, "[state]\r\ncurrent=3\r\npicked=3\r\nnext=4\r\nfolders=named\r\n\r\n[3]\r\nname=C\r\n");
    const std::wstring good = L"SARC0000~f3a9b4e1a0576c96", bad = L"SARC0001~0123456789abcdef";
    fake_container(game, good, 2, now - 100, L"(Autosave) Prologue");
    make_folders(game + L"\\" + bad + L"\\v1");
    write_all(game + L"\\" + bad + L"\\v1\\manifest", "x");   // no header beside it
    call_category(kStory, 1.5f);
    check(file_says(p3, "story=1.50\r\n", 3000), "a save's header can't be read: progress.ini written all the same");
    Sleep(300);
    check(is_dir(home + L"\\3 - New story") && !is_dir(home + L"\\3 - Prologue 1%"),
          "the folder not renamed while it can't be (\"3 - New story\")");
    call_category(kStory, 1.5f);
    Sleep(1500);
    check(is_dir(home + L"\\3 - New story"), "the second time: still not renamed");
    call_category(kStory, 1.5f);
    check(folder_comes(home + L"\\3 - Prologue 1%", 3000) && !is_dir(home + L"\\3 - New story"),
          "the third time: that save left out, \"3 - Prologue 1%\" for the other");
    remove_tree(game + L"\\" + good);
    remove_tree(game + L"\\" + bad);
    // Start Menu 1.3.0's playthroughs.ini (no folders=named): the folder is
    // its number alone, never renamed.
    write_all(index, "[state]\r\ncurrent=4\r\npicked=4\r\nnext=5\r\n\r\n[4]\r\nname=D\r\n");
    fake_container(game, kAuto, 1, now, L"(Autosave) Prologue");
    call_category(kStory, 7.0f);
    check(file_says(home + L"\\4\\progress.ini", "story=7.00\r\n", 3000) && !is_dir(home + L"\\4 - Prologue 7%"),
          "1.3.0's playthroughs.ini: playthrough 4's progress.ini in the folder 4, as 1.0.0 did; no renaming");
    // Two folders with its number, neither named as it should be: which is
    // its can't be told: nothing written or renamed.
    make_folders(home + L"\\5 - Renamed by hand");
    make_folders(home + L"\\5 - Renamed by hand - Copy");
    write_all(index, "[state]\r\ncurrent=5\r\npicked=5\r\nnext=6\r\nfolders=named\r\n\r\n[5]\r\nname=E\r\n");
    call_category(kStory, 8.0f);
    Sleep(1500);
    check(GetFileAttributesW((home + L"\\5 - Renamed by hand\\progress.ini").c_str()) == INVALID_FILE_ATTRIBUTES &&
              GetFileAttributesW((home + L"\\5 - Renamed by hand - Copy\\progress.ini").c_str()) == INVALID_FILE_ATTRIBUTES &&
              !is_dir(home + L"\\5 - Prologue 8%") && said("2 folders have playthrough 5's number"),
          "two folders with its number that can't be told apart: nothing written or renamed; VISE's log says why");
    // ... one of them named as it should be: that one.
    MoveFileExW((home + L"\\5 - Renamed by hand").c_str(), (home + L"\\5 - Prologue 8%").c_str(), 0);
    call_category(kStory, 8.0f);
    check(file_says(home + L"\\5 - Prologue 8%\\progress.ini", "story=8.00\r\n", 3000) &&
              GetFileAttributesW((home + L"\\5 - Renamed by hand - Copy\\progress.ini").c_str()) == INVALID_FILE_ATTRIBUTES,
          "one of them named as it should be (\"5 - Prologue 8%\"): written there, the copy left alone");
    // No playthroughs (no playthroughs.ini): nothing written anywhere.
    DeleteFileW(index.c_str());
    call_category(kStory, 9.0f);
    Sleep(1500);
    check(has(read_all(home + L"\\5 - Prologue 8%\\progress.ini"), "story=8.00\r\n") && is_dir(home + L"\\5 - Prologue 8%"),
          "no playthroughs.ini: nothing written");
    WIN32_FIND_DATAW f{};
    bool half = false;
    for (const wchar_t* dir : {L"\\*.new", L"\\5 - Prologue 8%\\*.new", L"\\3 - New story\\*.new", L"\\4\\*.new"}) {
        HANDLE h = FindFirstFileW((home + dir).c_str(), &f);
        if (h != INVALID_HANDLE_VALUE) {
            half = true;
            FindClose(h);
        }
    }
    check(!half, "no half-written files left");
    const uint64_t t0 = GetTickCount64();
    shutdown(&host);
    check(GetTickCount64() - t0 < 1500, "shutdown: its thread ends at once");
    check(said("Start Menu Progress 1.1.0: listening for the story %"), "VISE's log says it listens");
    FreeLibrary(plugin);
    remove_tree(root);
    return 0;
}

}   // namespace

int wmain(int argc, wchar_t** argv)
{
    if (argc < 2) {
        std::printf("progress_tests <StartMenuProgress.asi>\n");
        return 2;
    }
    run(argv[1]);
    std::printf("%s\n", g_fail ? "FAILED" : "all passed");
    return g_fail ? 1 : 0;
}
