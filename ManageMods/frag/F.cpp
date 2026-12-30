// ------------------------------------------------- finding the mods ----
//
// Each time the page opens, every mod there is, turned on or off: VODKA's
// (the .dll and .asi files in the mods folder and in the mods folder beside
// vodka.exe; one file of a name), VISE's plugins (plugins\*.asi, not VISE's
// own nor this one) and VISE's scripts (scripts\*.luau; a script whose name
// starts with a mod's is that mod's, as phone_kit_runtime is Phone Kit's). A
// plugin that is a mod's helper (kParts: ViceLivingLink.asi is ViceLiving's)
// is that mod's too (3.5.3), and so is any file its modsettings.ini names as
// one of its parts= (3.8.0).
// Turned off: X.dll.disabled (or .off) beside them, or plugins\.disabled\X.asi
// and scripts\.disabled\X.luau. A mod's Phone Kit apps (scripts\phone_kit\
// apps: an app whose app.json names a file in the mod's folder, mods\<name>\
// or plugins\<name>\) are its files too. Whether the game has each loaded;
// why VISE didn't load one, from its
// log. A mod's settings file: the one its modsettings.ini names, else
// <name>.ini (or .toml) beside it, in a folder of its name there, in the mods
// folder, in VODKA's data folder (LARP_DATA_DIR, which the launcher sets:
// Achievements keeps achievements\config.ini there then), in the larp folder
// (%LOCALAPPDATA%\larp\achievements: its place without LARP_DATA_DIR), or
// in the folder above the mods folder.
// A folder with a modsettings.ini and no file of the mod is on the page too:
// a mod that runs on its own, beside the game, when it names a program= (3.8.0),
// else one whose plugin is missing.

struct Places {
    std::wstring user_mods;              // the mods folder: LARP_MODS_DIR, or %LOCALAPPDATA%\larp\mods
    std::wstring runner_mods;            // the mods folder beside vodka.exe
    std::wstring plugins;                // VISE's plugins folder
    std::wstring scripts;                // VISE's scripts folder
    std::wstring self;                   // this plugin's file name (left out)
    std::vector<std::wstring> vise_own;  // VISE's own plugins' file names, lower case (left out)
    std::string vise_log;                // VISE's log, as far as it was read
    // Folders where a mod keeps a folder of its name with its settings, apart
    // from the mods folders (settings_homes: VODKA's data folder, the larp
    // folder). 3.3.0: the mods folder the launcher hands over can be the one
    // beside vodka.exe, with no larp folder above it.
    std::vector<std::wstring> homes;
    // Files the page turned on or off while the game runs (lower case, where
    // they are with the mod on): the game has them as it started.
    std::vector<std::wstring> turned;
};

// The folder a turned-off file goes into (VISE's plugins and scripts), and
// what a turned-off file's name ends with (VODKA's mods).
constexpr wchar_t kParkFolder[] = L".disabled";
constexpr wchar_t kParkSuffix[] = L".disabled";

// What the page says of the mods it knows: their names, what they are, where
// else their settings are, their GitHub page, the mod they need.
struct Known {
    const wchar_t* key;   // match_name of its file's name
    const char* name;
    const char* about;
    const char* note;
    const char* link;
    const char* needs;
    // match_name of a file of the mod's own with which it doesn't need that
    // one (3.5.3).
    const wchar_t* needless = nullptr;
    // When it takes a change to its settings file, where its notes don't say
    // (3.7.2: read in its source).
    Takes takes = Takes::kUnknown;
};

const Known kKnown[] = {
    {L"achievements", "Achievements", "Achievements to unlock, with a toast for each and a list of them all.",
     "Its list has these settings too: open the list, then Settings.", "github.com/Sumo1433/SumoNoir-Achievements",
     nullptr, nullptr, Takes::kAtStart},   // 3.2.1 reads config.ini once, as it starts (src/runtime.rs)
    {L"framedvi", "FramedVI",
     "Your camera photos and your own pictures as the phone's wallpaper, and a lock screen with the game's time, "
     "the weather and the phone's reminders.",
     nullptr, "github.com/jazzuui/FramedVI", nullptr},
    {L"modmee", "ModMee", "Gives Lucia the look of another person, picked in its editor.", nullptr,
     "github.com/Modmee/modmee-character-editor", nullptr},
    {L"phonekit", "Phone Kit", "Lets mods add apps of their own to the phone.", nullptr,
     "github.com/dazacode/phone-kit", nullptr},
    {L"streetscene", "Street Scene", "Street races against rivals in free roam.", nullptr,
     "github.com/null-pointer-it/vise-street-scene", nullptr},
    {L"variableweather", "VarIable Weather Everywhere",
     "Spells of clouds, rain, thunder and storms between the game's own weather.", nullptr,
     "github.com/Adstar123/VarIable-Weather-Everywhere", nullptr},
    {L"vipresence", "VI-Presence", "Shows what you're doing in the game on your Discord profile.", nullptr,
     "github.com/IkBrian/VI-Presence", nullptr},
    {L"viradio", "vi_radio", "A radio station of its own, playing Spotify or your own music.", nullptr,
     "github.com/c4k3ss/GTA-VI-Spotify-Radio", nullptr},
    {L"viceliving", "ViceLiving", "Homes, businesses, cars and furniture to buy through its apps on the phone.",
     nullptr, "github.com/pictoe/vice-living", "Phone Kit", L"vicelivingphone"},   // 1.16 on: a phone of its own
    {L"viceunbound", "ViceUnbound", "No altitude limit and no map limit.", nullptr,
     "github.com/paulohenriquekavasouza/viceunbound", nullptr},
};

const Known* known(const std::wstring& key)
{
    for (const Known& k : kKnown) {
        if (key == k.key)
            return &k;
    }
    return nullptr;
}

// Plugins that are part of another mod: a helper the mod puts beside its own
// plugin (3.5.3). Its files too: one row, one switch for them all.
struct KnownPart {
    const wchar_t* key;     // match_name of the helper's file's name
    const wchar_t* owner;   // the mod's key
};

const KnownPart kParts[] = {
    // Its side of VISE's events (1.13 on), and its phone's program (1.16 on).
    {L"vicelivinglink", L"viceliving"},
};

// The key of the mod the plugin `key` is a helper of; nullptr: a mod of its own.
const wchar_t* part_of(const std::wstring& key)
{
    for (const KnownPart& p : kParts) {
        if (key == p.key)
            return p.owner;
    }
    return nullptr;
}

// Releases of mods that say their version nowhere the page can read it: the
// size of the mod's file in a release, and the release's version.
struct KnownRelease {
    const wchar_t* key;
    uint64_t size;
    const char* version;
};

const KnownRelease kReleases[] = {
    {L"achievements", 2665472, "3.2.0"},   {L"streetscene", 170816, "1.3.0"},
    {L"variableweather", 360960, "0.1.1"}, {L"variableweather", 405504, "0.2.2"},
    {L"variableweather", 413696, "0.2.3"}, {L"viceliving", 1227776, "1.9.2"},
    {L"viceliving", 2373120, "1.13"},      {L"viceliving", 2729472, "1.17"},
    {L"viceunbound", 138240, "1.0.0"},     {L"viceunbound", 141824, "1.0.1"},
    {L"vipresence", 189952, "1.0.0"},      {L"vipresence", 188416, "1.1.0"},
    {L"vipresence", 189440, "1.2.0"},      {L"vipresence", 218112, "1.3.0"},
    {L"vipresence", 244224, "1.4.0"},      {L"viradio", 1083904, "0.3.2"},
    {L"viradio", 1144320, "0.3.3"},
};

// A file's name without its folder or its last extension.
std::wstring stem_of(const std::wstring& path)
{
    const std::wstring name = leaf(path);
    const auto dot = name.rfind(L'.');
    return dot == std::wstring::npos || dot == 0 ? name : name.substr(0, dot);
}

// A name for a mod the page doesn't know: its file's, my_mod as "My mod", napping as "Napping".
std::string name_of(const std::wstring& stem)
{
    if (stem == lower(stem)) {
        std::wstring out;
        for (wchar_t c : stem)
            out += c == L'_' || c == L'-' ? L' ' : c;
        return utf8(first_up(trim(out)));
    }
    return utf8(stem);
}

// VISE's own plugins (vise-bundle.json's bundled_plugins), file names in
// lower case, with the ones VISE 0.7.0 comes with.
std::vector<std::wstring> vise_own_plugins(const std::optional<std::string>& bundle)
{
    std::vector<std::wstring> out = {L"vise-luau.asi", L"vise-menu.asi", L"vise-mnk.asi", L"vise-vfs.asi",
                                     L"vise-console.asi", L"hello.asi"};
    if (!bundle)
        return out;
    const std::string& text = *bundle;
    const auto at = text.find("\"bundled_plugins\"");
    if (at == std::string::npos)
        return out;
    const auto open = text.find('[', at), close = text.find(']', at);
    if (open == std::string::npos || close == std::string::npos || close < open)
        return out;
    for (std::size_t q = text.find('"', open); q != std::string::npos && q < close; q = text.find('"', q + 1)) {
        const auto end = text.find('"', q + 1);
        if (end == std::string::npos || end > close)
            break;
        const std::wstring name = lower(leaf(from_utf8(text.substr(q + 1, end - q - 1))));
        if (!name.empty() && !listed(out, name))
            out.push_back(name);
        q = end;
    }
    return out;
}

// Why VISE didn't load the plugin `file`, as its log says (the last warning
// or error that names it); empty: the log doesn't say.
std::string plugin_reason(const std::string& log, const std::wstring& file)
{
    const std::string name = lower_ascii("plugin '" + utf8(file) + "'");
    std::string why;
    std::size_t start = 0;
    while (start < log.size()) {
        auto end = log.find('\n', start);
        if (end == std::string::npos)
            end = log.size();
        const std::string line = log.substr(start, end - start);
        start = end + 1;
        if (line.find("[ERROR]") == std::string::npos && line.find("[WARN]") == std::string::npos)
            continue;
        const auto at = lower_ascii(line).find(name);
        if (at == std::string::npos)
            continue;
        why = line.substr(at + name.size());
        while (!why.empty() && (why.back() == '\r' || why.back() == ' ' || why.back() == '.'))
            why.pop_back();
        while (!why.empty() && why.front() == ' ')
            why.erase(0, 1);
    }
    return why;
}

// Where mods keep a folder of their name with their settings, apart from the
// mods folders: VODKA's data folder while LARP_DATA_DIR is set (the launcher
// sets it; Achievements keeps its config.ini in <data>\achievements then),
// then the larp folder (%LOCALAPPDATA%\larp: Achievements' place without
// LARP_DATA_DIR).
std::vector<std::wstring> settings_homes()
{
    std::vector<std::wstring> homes;
    std::wstring data = env_var(L"LARP_DATA_DIR");
    while (!data.empty() && (data.back() == L'\\' || data.back() == L'/'))
        data.pop_back();
    if (!data.empty())
        homes.push_back(data);
    const auto local = env_var(L"LOCALAPPDATA");
    if (!local.empty())
        homes.push_back(local + L"\\larp");
    return homes;
}

// The settings file of the mod `path` (where its file is with it turned on);
// empty: none found.
std::wstring settings_file(const std::wstring& path, const Places& at, const Env& env)
{
    const std::wstring dir = parent(path), stem = stem_of(path);
    std::vector<std::wstring> tries = {dir + L"\\" + stem + L".ini", dir + L"\\" + stem + L".toml"};
    const auto folder = [&](const std::wstring& base) {
        if (base.empty())
            return;
        for (const std::wstring& name : {stem + L".ini", std::wstring(L"config.ini"), std::wstring(L"settings.ini")})
            tries.push_back(base + L"\\" + stem + L"\\" + name);
    };
    folder(dir);
    if (!at.user_mods.empty() && lower(at.user_mods) != lower(dir))
        folder(at.user_mods);
    for (const std::wstring& home : at.homes)
        folder(home);
    if (!at.user_mods.empty())
        folder(parent(at.user_mods));
    for (const std::wstring& t : tries) {
        if (!env.read(t))
            continue;
        // Its name as its folder has it (config.ini, not Config.ini).
        if (env.list) {
            for (const auto& [name, is_folder] : env.list(parent(t))) {
                if (!is_folder && lower(name) == lower(leaf(t)))
                    return parent(t) + L"\\" + name;
            }
        }
        return t;
    }
    return {};
}

bool runtime_file(const std::wstring& low)
{
    for (const wchar_t* name : {L"xinput1_4.dll", L"vise_core.dll", L"vicehook.dll", L"mfgunlocker.dll"}) {
        if (low == name)
            return true;
    }
    for (const wchar_t* start : {L"nvngx_", L"libxess", L"sl.", L"amd_fidelityfx_"}) {
        if (starts_with(low, start))
            return true;
    }
    return false;
}

// ------------------------------------------------------- its version ----

bool digit(char c)
{
    return c >= '0' && c <= '9';
}

bool alnum(char c)
{
    return digit(c) || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

// A version written at `at` ("1.2.3", "v0.37.1" without its v), with at least
// `dots` dots; empty: none.
std::string version_at(const std::string& text, std::size_t at, int dots)
{
    std::size_t i = at;
    if (i < text.size() && (text[i] == 'v' || text[i] == 'V'))
        ++i;
    const std::size_t start = i;
    int seen = 0;
    while (i < text.size()) {
        if (digit(text[i])) {
            ++i;
        } else if (text[i] == '.' && i > start && digit(text[i - 1]) && i + 1 < text.size() && digit(text[i + 1])) {
            ++seen;
            ++i;
        } else {
            break;
        }
    }
    if (seen < dots || i == start || (i < text.size() && alnum(text[i])) || (start > 0 && digit(text[start - 1])))
        return {};
    return text.substr(start, i - start);
}

// The version written after one of `names` in `text` (any case): the name,
// then up to `gap` characters (none a letter or digit, unless `words`: words
// between, "modmee core 0.37.1"), then the version. The first one found, or
// the last (a log: the latest).
std::string version_after(const std::string& text, const std::vector<std::string>& names, std::size_t gap,
                          bool words, bool last, int dots)
{
    const std::string low = lower_ascii(text);
    std::string found;
    for (const std::string& raw : names) {
        const std::string name = lower_ascii(raw);
        if (name.size() < 3)
            continue;
        for (std::size_t at = low.find(name); at != std::string::npos; at = low.find(name, at + 1)) {
            const std::size_t after = at + name.size();
            for (std::size_t g = 0; g <= gap && after + g < low.size(); ++g) {
                const char c = low[after + g];
                if (digit(c) || ((c == 'v') && after + g + 1 < low.size() && digit(low[after + g + 1]))) {
                    const bool spaced = g == 0 || !alnum(low[after + g - 1]);
                    const std::string v = spaced ? version_at(text, after + g, dots) : std::string{};
                    if (!v.empty()) {
                        if (!last)
                            return v;
                        found = v;
                    }
                    break;
                }
                if (c == '\n' || c == '\r' || (!words && alnum(c)) || (words && !alnum(c) && c != ' '))
                    break;
            }
        }
    }
    return found;
}

// A script's VERSION = "0.3.0"; empty: none.
std::string script_version(const std::string& text)
{
    const std::string low = lower_ascii(text);
    for (std::size_t at = low.find("version"); at != std::string::npos; at = low.find("version", at + 1)) {
        if (at > 0 && (alnum(low[at - 1]) || low[at - 1] == '_' || low[at - 1] == '.' || low[at - 1] == '"'))
            continue;
        std::size_t i = at + 7;
        while (i < low.size() && low[i] == ' ')
            ++i;
        if (i >= low.size() || low[i] != '=')
            continue;
        ++i;
        while (i < low.size() && low[i] == ' ')
            ++i;
        if (i >= low.size() || (low[i] != '"' && low[i] != '\''))
            continue;
        const std::string v = version_at(text, i + 1, 1);
        if (!v.empty() && i + 1 + v.size() < text.size() && text[i + 1 + v.size()] == text[i])
            return v;
    }
    return {};
}

// A log's lines about an update check: "up to date (0.3.2; ...", or a newer
// release put in the mod's place: "update: v0.3.3 downloaded" (the file is
// that release from then on; the game loads it at its next start). The last
// of them counts. Empty: none.
std::string update_check_version(const std::string& log)
{
    const std::string low = lower_ascii(log);
    const std::string current = "up to date (", fetched = "update: v", done = " downloaded";
    const auto at_current = low.rfind(current);
    std::size_t at_fetched = std::string::npos;
    std::string v_fetched;
    for (std::size_t from = low.size(); from > 0;) {
        const auto at = low.rfind(fetched, from - 1);
        if (at == std::string::npos)
            break;
        const std::size_t v_at = at + fetched.size() - 1;   // at the v
        const std::string v = version_at(log, v_at, 1);
        if (!v.empty() && low.compare(v_at + 1 + v.size(), done.size(), done) == 0) {
            at_fetched = at;
            v_fetched = v;
            break;
        }
        from = at;
    }
    if (!v_fetched.empty() && (at_current == std::string::npos || at_fetched > at_current))
        return v_fetched;
    return at_current == std::string::npos ? std::string{} : version_at(log, at_current + current.size(), 1);
}

// The mod's version, as far as the page can tell: its own file's version
// resource, a release of it the page knows by its file's size, its scripts'
// VERSION, a version after its name in its file, a version in its log.
// Empty: none of these say. (modsettings.ini's version comes over this one.)
// A known release comes before what the mod says elsewhere, which can be
// older: VarIable Weather 0.2.2 logs 0.1.1, and the script of ViceLiving
// 1.17's phone says 1.16 (3.5.3).
std::string find_version(const ModRow& m, const Env& env)
{
    if (m.kind == kOwnProgram)
        return env.version && m.running ? env.version(m.program) : std::string();
    if (m.files.empty())
        return {};
    const ModFile& own = m.files[0];
    const std::wstring path = own.on ? own.on_path : own.off_path;
    if (m.kind != kViseScript && env.version) {
        if (std::string v = env.version(path); !v.empty())
            return v;
    }
    if (env.size) {
        const uint64_t size = env.size(path);
        for (const KnownRelease& r : kReleases) {
            if (m.key == r.key && size == r.size)
                return r.version;
        }
    }
    for (const ModFile& f : m.files) {
        if (f.folder || lower(f.on_path).find(L".luau") == std::wstring::npos || !env.head)
            continue;
        if (std::string v = script_version(env.head(f.on ? f.on_path : f.off_path, 64 * 1024)); !v.empty())
            return v;
    }
    const std::string stem = utf8(stem_of(own.on_path));
    std::vector<std::string> names = {stem};
    if (!m.name.empty() && lower_ascii(m.name) != lower_ascii(stem))
        names.push_back(m.name);
    if (m.kind != kViseScript && env.head) {
        if (std::string v = version_after(env.head(path, 8u << 20), names, 12, false, false, 2); !v.empty())
            return v;
    }
    if (env.tail) {
        // Its log, beside it with the mod on: the last version it wrote.
        const std::wstring log_path = parent(own.on_path) + L"\\" + stem_of(own.on_path) + L".log";
        if (const std::string log = env.tail(log_path, 512u << 10); !log.empty()) {
            if (std::string v = version_after(log, names, 20, true, true, 1); !v.empty())
                return v;
            if (std::string v = update_check_version(log); !v.empty())
                return v;
        }
    }
    return {};
}

// "github.com/owner/repo" from what a modsettings.ini or the table says:
// with or without https://, a trailing / or .git. Empty: not a GitHub page.
std::string github_page(const std::string& text)
{
    std::string t = utf8(trim(from_utf8(text)));
    for (const char* start : {"https://", "http://"}) {
        if (lower_ascii(t).compare(0, std::strlen(start), start) == 0)
            t = t.substr(std::strlen(start));
    }
    if (lower_ascii(t).compare(0, 4, "www.") == 0)
        t = t.substr(4);
    while (!t.empty() && t.back() == '/')
        t.pop_back();
    if (t.size() > 4 && lower_ascii(t.substr(t.size() - 4)) == ".git")
        t.resize(t.size() - 4);
    if (lower_ascii(t).compare(0, 11, "github.com/") != 0)
        return {};
    const std::string rest = t.substr(11);
    const auto slash = rest.find('/');
    if (slash == std::string::npos || slash == 0 || slash + 1 >= rest.size())
        return {};
    for (char c : rest) {
        if (!(alnum(c) || c == '-' || c == '_' || c == '.' || c == '/'))
            return {};
    }
    return "github.com/" + rest;
}

// Who made the mod: the owner of its GitHub page. Empty: no page.
std::string maker_of(const std::string& link)
{
    if (link.size() <= 11)
        return {};
    const std::string rest = link.substr(11);
    return rest.substr(0, rest.find('/'));
}

// ------------------------------------------------------ the mods there ----

// A file of a mod, found where it is with the mod on (`name` in `folder`).
ModFile file_on(const std::wstring& folder, const std::wstring& name, int kind)
{
    ModFile f;
    f.on = true;
    f.on_path = folder + L"\\" + name;
    f.off_path = kind == kVodkaMod ? f.on_path + kParkSuffix : folder + L"\\" + kParkFolder + L"\\" + name;
    return f;
}

// The name a turned-off file has with its mod on ("X.dll" for "X.dll.off");
// empty: it isn't one.
std::wstring unparked_name(const std::wstring& name)
{
    for (const wchar_t* end : {L".disabled", L".off"}) {
        const std::wstring e = end;
        if (name.size() > e.size() + 1 && ends_with(lower(name), e))
            return name.substr(0, name.size() - e.size());
    }
    return {};
}

// The Phone Kit apps of the mod whose file is `path` (as it is with the mod
// on): apps in scripts\phone_kit\apps (or apps\.disabled) whose app.json
// names a file in the folder of the mod's name: mods\<name>\, or
// plugins\<name>\, where VISE 0.9.1's installer moves the runner's .asi
// mods with their folders (3.2.1). The name must be whole: /mods/Living/
// isn't /mods/LivingRoom/.
std::vector<ModFile> phone_apps(const std::wstring& path, const Places& at, const Env& env)
{
    std::vector<ModFile> out;
    if (at.scripts.empty() || !env.list || !env.read)
        return out;
    const std::string stem = lower_ascii(utf8(stem_of(path)));
    if (stem.size() < 3)
        return out;
    // As app.json writes them: with slashes, or with backslashes (\\ in JSON).
    std::vector<std::string> marks;
    for (const char* folder : {"mods", "plugins"}) {
        marks.push_back(std::string("/") + folder + "/" + stem + "/");
        marks.push_back(std::string("\\\\") + folder + "\\\\" + stem + "\\\\");
    }
    const std::wstring apps = at.scripts + L"\\phone_kit\\apps", parked = apps + L"\\" + kParkFolder;
    for (const bool on : {true, false}) {
        const std::wstring folder = on ? apps : parked;
        for (const auto& [name, is_folder] : env.list(folder)) {
            if (!is_folder || name.empty() || name[0] == L'.')
                continue;
            const auto manifest = env.read(folder + L"\\" + name + L"\\app.json");
            if (!manifest)
                continue;
            const std::string text = lower_ascii(*manifest);
            if (std::none_of(marks.begin(), marks.end(),
                             [&](const std::string& mark) { return text.find(mark) != std::string::npos; }))
                continue;
            ModFile f;
            f.folder = true;
            f.on = on;
            f.on_path = apps + L"\\" + name;
            f.off_path = parked + L"\\" + name;
            if (std::none_of(out.begin(), out.end(), [&](const ModFile& o) { return lower(o.on_path) == lower(f.on_path); }))
                out.push_back(f);
        }
    }
    return out;
}

// The first file of the mod that isn't on or off as the mod is (3.8.0): turned
// on or off by itself, before it was the mod's part, say. Empty: all are.
std::string odd_file(const ModRow& m)
{
    for (const ModFile& f : m.files) {
        if (f.on != m.on)
            return utf8(leaf(f.on_path));
    }
    return {};
}

// Whether `m` has unsaved changes: turned on or off, or its settings.
bool toggle_changed(const ModRow& m)
{
    return m.want_on != m.on || m.mend;
}

bool changed(const ModRow& m)
{
    return toggle_changed(m) || settings_changed(m);
}

// A mod's group in the list (as its switch is now): turned on, or turned
// off. (3.3.0 had mods with settings apart for a while; the Settings tab under
// a mod's name says it now.)
int group_of(const ModRow& m)
{
    return m.want_on ? 0 : 1;
}

// The page's order, when it opens: the groups in turn, each by name (letters
// and digits only, any case: VI-Presence after ViceUnbound). The groups are
// kept on the mods: while the page is up a mod turned on or off stays where
// it is, and goes to its group the next time the page opens.
void sort_mods(std::vector<ModRow>& mods)
{
    for (ModRow& m : mods)
        m.group = group_of(m);
    std::stable_sort(mods.begin(), mods.end(), [](const ModRow& a, const ModRow& b) {
        if (a.group != b.group)
            return a.group < b.group;
        const std::wstring x = match_name(from_utf8(a.name)), y = match_name(from_utf8(b.name));
        if (x != y)
            return x < y;
        return lower(from_utf8(a.name)) < lower(from_utf8(b.name));
    });
}

// Whether a modsettings.ini says when its keys count (live=, in its [mod]).
bool says_live(const std::string& info)
{
    const IniFile ini = read_ini(info);
    return std::any_of(ini.entries.begin(), ini.entries.end(), [](const Entry& e) {
        return same_word(e.section, L"mod") && same_word(e.key, L"live") && !e.value.empty();
    });
}

// The mods there are, in their groups, by name.
std::vector<ModRow> find_mods(const Places& at, const Env& env)
{
    struct Found {
        ModFile file;
        int kind;
        std::wstring name;   // its file's name with the mod on
    };
    std::vector<Found> found;
    const auto wanted = [](const std::wstring& low, int kind) {
        return kind == kViseScript   ? ends_with(low, L".luau")
               : kind == kVisePlugin ? ends_with(low, L".asi")
                                     : ends_with(low, L".dll") || ends_with(low, L".asi");
    };
    const auto left_out = [&](const std::wstring& low) {
        return low == lower(at.self) || low == L"modsettings.asi" || low == L"managemods.asi" ||
               listed(at.vise_own, low) || runtime_file(low);
    };
    // A folder's mods: in place, then turned off beside them (X.dll.disabled)
    // and in its .disabled folder (VISE's plugins and scripts).
    const auto scan = [&](const std::wstring& folder, int kind) {
        std::vector<Found> out;
        if (folder.empty() || !env.list)
            return out;
        auto entries = env.list(folder);
        std::sort(entries.begin(), entries.end(),
                  [](const auto& a, const auto& b) { return lower(a.first) < lower(b.first); });
        for (const auto& [name, is_folder] : entries) {
            if (is_folder)
                continue;
            const std::wstring low = lower(name);
            if (wanted(low, kind)) {
                if (!left_out(low))
                    out.push_back({file_on(folder, name, kind), kind, name});
                continue;
            }
            const std::wstring base = unparked_name(name);
            if (base.empty() || !wanted(lower(base), kind) || left_out(lower(base)))
                continue;
            ModFile f = file_on(folder, base, kind);
            f.on = false;
            f.off_path = folder + L"\\" + name;
            out.push_back({f, kind, base});
        }
        if (kind != kVodkaMod) {
            auto parked = env.list(folder + L"\\" + kParkFolder);
            std::sort(parked.begin(), parked.end(),
                      [](const auto& a, const auto& b) { return lower(a.first) < lower(b.first); });
            for (const auto& [name, is_folder] : parked) {
                const std::wstring low = lower(name);
                if (is_folder || !wanted(low, kind) || left_out(low))
                    continue;
                ModFile f = file_on(folder, name, kind);
                f.on = false;
                out.push_back({f, kind, name});
            }
        }
        return out;
    };
    // One file of a name: the one in place, else the first turned off (VODKA
    // loads one file of a name, the mods folder's first).
    const auto pick = [&](const std::vector<Found>& all) {
        std::vector<std::wstring> names;
        for (const bool on : {true, false}) {
            for (const Found& f : all) {
                if (f.file.on != on || listed(names, lower(f.name)))
                    continue;
                names.push_back(lower(f.name));
                found.push_back(f);
            }
        }
    };
    {
        std::vector<Found> vodka = scan(at.user_mods, kVodkaMod);
        if (lower(at.runner_mods) != lower(at.user_mods)) {
            const auto more = scan(at.runner_mods, kVodkaMod);
            vodka.insert(vodka.end(), more.begin(), more.end());
        }
        pick(vodka);
        pick(scan(at.plugins, kVisePlugin));
        pick(scan(at.scripts, kViseScript));
    }

    std::vector<ModRow> mods;
    const bool scripts_run = env.loaded && env.loaded(at.plugins + L"\\vise-luau.asi");
    const auto make = [&](const Found& f) {
        ModRow m;
        const std::wstring stem = stem_of(f.name);
        m.key = match_name(stem);
        m.kind = f.kind;
        m.files.push_back(f.file);
        const Known* k = known(m.key);
        m.name = k ? k->name : name_of(stem);
        m.about = k && k->about ? k->about : "";
        m.note = k && k->note ? k->note : "";
        m.link = k && k->link ? k->link : "";
        m.needs = k && k->needs ? k->needs : "";
        m.takes = k ? k->takes : Takes::kUnknown;
        m.watched = f.kind == kViseScript && scripts_run;
        m.on = m.want_on = f.file.on;
        m.turned = listed(at.turned, lower(f.file.on_path));
        const bool loaded = f.kind != kViseScript && env.loaded && env.loaded(f.file.on_path);
        if (!m.on) {
            m.running = loaded;
            m.state = loaded ? "Off: it runs until the game restarts" : "Off";
        } else if (f.kind == kViseScript) {
            m.running = scripts_run;
            m.state = scripts_run ? "Running" : "Not running: VISE's scripts plugin isn't loaded";
        } else if (loaded) {
            m.state = "Running";
        } else {
            m.running = false;
            m.state = m.turned                 ? "On: it starts when the game restarts"
                      : f.kind == kVisePlugin ? "Not running: VISE didn't load it"
                                               : "Not running: VODKA didn't load it";
            if (f.kind == kVisePlugin && !m.turned)
                m.why = plugin_reason(at.vise_log, f.name);
        }
        m.file = settings_file(f.file.on_path, at, env);
        return m;
    };
    // What the folders of the mods folder with a modsettings.ini say of their mods.
    struct Told {
        std::wstring folder;   // the folder
        std::wstring key;      // its name to match by
        std::string bytes;     // its modsettings.ini
        ModInfo info;
        Pairs lines;           // its lines, for what this page alone reads: parts=, needs=, program= (3.8.0)
    };
    std::vector<Told> told;
    if (!at.user_mods.empty() && env.list) {
        for (const auto& [name, is_folder] : env.list(at.user_mods)) {
            if (!is_folder)
                continue;
            const std::wstring folder = at.user_mods + L"\\" + name;
            if (const auto bytes = env.read(folder + L"\\modsettings.ini"))
                told.push_back({folder, match_name(name), *bytes, read_mod_info(*bytes), read_pairs(*bytes)});
        }
    }
    // What parts= says: whether the mod `t` tells of names the file `f` there.
    const auto names_it = [](const Told& t, const Found& f) {
        const auto parts = split_list(lookup(t.lines, L"parts"));
        return std::any_of(parts.begin(), parts.end(),
                           [&](const std::wstring& part) { return lower(leaf(part)) == lower(f.name); });
    };
    // That mod's own file: the first with its name that isn't one of its parts
    // (X.dll with parts=X.asi), else the first with its name.
    const auto own_file = [&](const Told& t) {
        const std::wstring other = match_name(from_utf8(t.info.name));
        const Found* own = nullptr;
        for (const Found& f : found) {
            const std::wstring key = match_name(stem_of(f.name));
            if (key != t.key && key != other)
                continue;
            if (!names_it(t, f))
                return &f;
            if (!own)
                own = &f;
        }
        return own;
    };
    // The key of the mod `f` (one of `found`) is a part of: a helper the page
    // knows, or named by the parts= of one mod there. A file two mods name stays
    // a mod of its own: turned off with the one, the other would be without it.
    const auto owners = [&](const Found& f) {
        std::vector<std::wstring> keys;
        if (const wchar_t* owner = f.kind == kVisePlugin ? part_of(match_name(stem_of(f.name))) : nullptr) {
            keys.push_back(owner);
            return keys;
        }
        std::vector<const Found*> mods_of;
        for (const Told& t : told) {
            const Found* own = names_it(t, f) ? own_file(t) : nullptr;
            if (own && own != &f && std::find(mods_of.begin(), mods_of.end(), own) == mods_of.end())
                mods_of.push_back(own);
        }
        if (mods_of.size() == 1)
            keys.push_back(match_name(stem_of(mods_of[0]->name)));
        return keys;
    };
    struct Part {
        Found file;
        std::vector<std::wstring> keys;   // the key of the mod it is a part of
    };
    std::vector<Part> parts, late;
    std::vector<std::wstring> joined;     // the names to match by of the files that are a mod's parts
    for (const Found& f : found) {
        if (f.kind == kViseScript)
            continue;
        if (auto keys = owners(f); !keys.empty())
            parts.push_back({f, std::move(keys)});
        else
            mods.push_back(make(f));
    }
    // The mod another file is part of. One turned on before one turned off: a
    // mod can be in two folders, turned off in one (ViceLiving's installer
    // leaves it so).
    const auto owner_of = [&](const std::function<bool(const ModRow&)>& its) {
        const auto on = std::find_if(mods.begin(), mods.end(), [&](const ModRow& m) { return m.on && its(m); });
        return on != mods.end() ? on : std::find_if(mods.begin(), mods.end(), its);
    };
    // Puts a part with its mod. False: that mod isn't there (yet).
    const auto join = [&](const Part& part) {
        const Found& f = part.file;
        const auto owner = owner_of([&](const ModRow& m) { return listed(part.keys, m.key); });
        if (owner == mods.end())
            return false;
        owner->files.push_back(f.file);
        joined.push_back(match_name(stem_of(f.name)));
        if (f.kind != kViseScript)
            owner->watched = false;   // a script with a plugin: the game starts again for it
        // VISE didn't load the helper of a mod that runs: the mod says why.
        if (f.kind == kVisePlugin && owner->running && owner->on && f.file.on && owner->why.empty() && env.loaded &&
            !env.loaded(f.file.on_path)) {
            if (const std::string why = plugin_reason(at.vise_log, f.name); !why.empty())
                owner->why = utf8(f.name) + ": " + why;
        }
        return true;
    };
    // A helper plugin is its mod's; without that mod it is one of its own. (A
    // script's helper waits until the scripts have their rows.)
    for (const Part& part : parts) {
        if (join(part))
            continue;
        const bool a_script = std::any_of(found.begin(), found.end(), [&](const Found& f) {
            return f.kind == kViseScript && listed(part.keys, match_name(stem_of(f.name)));
        });
        if (a_script)
            late.push_back(part);
        else
            mods.push_back(make(part.file));
    }
    // Scripts, shortest names first: street_scene_settings joins street_scene.
    std::vector<Found> scripts;
    for (const Found& f : found) {
        if (f.kind != kViseScript)
            continue;
        if (auto keys = owners(f); !keys.empty())
            late.push_back({f, std::move(keys)});
        else
            scripts.push_back(f);
    }
    std::stable_sort(scripts.begin(), scripts.end(),
                     [](const Found& a, const Found& b) { return stem_of(a.name).size() < stem_of(b.name).size(); });
    const auto add_script = [&](const Found& f) {
        const std::wstring key = match_name(stem_of(f.name));
        const auto owner = owner_of([&](const ModRow& m) { return m.key.size() >= 4 && starts_with(key, m.key); });
        if (owner != mods.end())
            owner->files.push_back(f.file);
        else
            mods.push_back(make(f));
    };
    for (const Found& f : scripts)
        add_script(f);
    // What a mod names as its parts and had no row to join until now (3.8.0).
    for (const Part& part : late) {
        if (join(part))
            continue;
        if (part.file.kind == kViseScript)
            add_script(part.file);
        else
            mods.push_back(make(part.file));
    }
    // A mod that has with it what it needed another one for (3.5.3).
    for (ModRow& m : mods) {
        const Known* k = known(m.key);
        if (k && k->needless && std::any_of(m.files.begin(), m.files.end(), [&](const ModFile& f) {
                return match_name(stem_of(f.on_path)) == k->needless;
            }))
            m.needs.clear();
    }
    // A mod's Phone Kit apps.
    for (ModRow& m : mods) {
        if (m.kind == kViseScript)
            continue;
        for (ModFile& app : phone_apps(m.files[0].on_path, at, env))
            m.files.push_back(std::move(app));
    }
    // Street Scene: its settings here, in its script storage, unless its phone
    // app's script is still there to show them.
    for (ModRow& m : mods) {
        if (m.key != L"streetscene" || at.scripts.empty())
            continue;
        const bool app = std::any_of(found.begin(), found.end(), [](const Found& f) {
            return f.kind == kViseScript && f.file.on && lower(f.name) == from_utf8(kStreetApp);
        });
        if (app) {
            m.note = kStreetAppNote;
        } else {
            m.street = true;
            m.file = street_file(at.scripts);
        }
    }
    // A folder of the mods folder with a modsettings.ini: that mod's keys.
    for (const Told& t : told) {
        const ModInfo& info = t.info;
        const std::wstring info_key = match_name(from_utf8(info.name));
        auto it = std::find_if(mods.begin(), mods.end(), [&](const ModRow& m) {
            return m.key == t.key || (!info_key.empty() && m.key == info_key);
        });
        if (it == mods.end()) {
            if (listed(joined, t.key) || (!info_key.empty() && listed(joined, info_key)))
                continue;   // a mod's part with a folder of its own: it is on its mod's row
            ModRow m;
            m.key = t.key;
            m.name = utf8(leaf(t.folder));
            m.running = false;
            m.state = "Its plugin wasn't found";
            if (const Known* k = known(t.key)) {
                m.name = k->name;
                m.link = k->link ? k->link : "";
            }
            if (const std::wstring program = lookup(t.lines, L"program"); !program.empty()) {
                // It runs on its own, beside the game (3.8.0): no file of it is
                // here, so there is nothing to turn on or off.
                m.kind = kOwnProgram;
                m.program = is_full_path(program) ? program : t.folder + L"\\" + program;
                m.running = env.size && env.size(m.program) > 0;
                m.state = m.running ? "Runs on its own, not in this game" : "Its program wasn't found";
            }
            mods.push_back(std::move(m));
            it = mods.end() - 1;
        }
        ModRow& m = *it;
        m.folder = t.folder;
        if (!info.name.empty())
            m.name = info.name;
        if (!info.version.empty())
            m.version = info.version;
        if (!info.about.empty())
            m.about = info.about;
        if (const std::string page = github_page(info.link); !page.empty())
            m.link = page;
        if (const std::string needs = utf8(lookup(t.lines, L"needs")); !needs.empty())
            m.needs = needs;
        m.codes = key_codes(lookup(t.lines, L"keys"));
        m.keys_all = any_keys(lookup(t.lines, L"keys"));
        m.keys_refused = split_list(lookup(t.lines, L"keys_refused"));
        m.keys_needed = split_list(lookup(t.lines, L"keys_needed"));
        const std::wstring shared = lookup(t.lines, L"keys_shared");
        m.keys_shared = !shared.empty() && !is_off_value(shared);
        m.keys_take = !says_live(t.bytes) ? Takes::kUnknown : info.live ? Takes::kAtOnce : Takes::kAtStart;
        if (!info.file.empty()) {
            m.file = is_full_path(info.file) ? info.file : t.folder + L"\\" + info.file;
            m.declared = info.keys;
        } else if (!info.keys.empty()) {
            m.problem = "Its modsettings.ini names no settings file, so its keys can't be set here.";
        }
    }
    for (ModRow& m : mods) {
        if (const std::string odd = odd_file(m); !odd.empty()) {
            if (m.on && m.running)
                m.state = "Running, without " + odd;
            else if (!m.on && !m.running)
                m.state = "Off, but not " + odd;
        }
        if (m.version.empty())
            m.version = find_version(m, env);
        if (m.problem.empty())
            load_settings(m, env);
        // A program's own file is for it to make: how it names its keys isn't
        // known before.
        if (m.kind == kOwnProgram && !m.disk)
            m.rows.clear();
        if (has_rows(m) || !m.problem.empty())
            continue;
        const std::string file = utf8(leaf(m.file));
        if (!m.note.empty())
            m.problem = m.note;
        else if (m.file.empty())
            m.problem = "It has no settings file the page can find.";
        else if (!m.disk && m.kind == kOwnProgram && m.running)
            m.problem = "Its settings file, " + file + ", isn't there yet: " + m.name + " makes it.";
        else if (!m.disk)
            m.problem = "Its settings file, " + file + ", wasn't found.";
        else
            m.problem = "Its settings file, " + file + ", has no settings in it.";
    }
    sort_mods(mods);
    return mods;
}
