// A mod's settings file as the page has it now: as changed here, else as
// found; none: there is none (yet).
std::optional<std::string> settings_text(const ModRow& m)
{
    return m.draft ? m.draft : m.disk;
}

// Whether the page changed the mod's settings (not saved yet).
bool settings_changed(const ModRow& m)
{
    return m.draft && (!m.disk || *m.draft != *m.disk);
}

// Street Scene's rows: its rep, its settings and how to race, as its phone
// app had them, then Undo changes (once changed). Call for a Race is a tile
// on the phone's home (3.3.0), not a row here.
void street_rows(ModRow& m, const Env& env)
{
    m.rows.clear();
    JsonMembers members;
    if (const auto bytes = settings_text(m)) {
        if (auto parsed = json_members(*bytes))
            members = std::move(*parsed);
        else if (env.log && !m.draft)
            env.log("Street Scene: '" + utf8(m.file) + "' isn't the JSON it should be; the page shows its settings' "
                    "defaults");
    }
    const auto heading = [&](const char* label) {
        Row h;
        h.kind = Row::kHeading;
        h.label = label;
        m.rows.push_back(std::move(h));
    };
    const auto info = [&](const char* label, const std::string& text, const char* about) {
        Row r;
        r.kind = Row::kInfo;
        r.label = label;
        r.text = from_utf8(text);
        r.about = about;
        m.rows.push_back(std::move(r));
    };
    const auto rep = env.street_rep ? env.street_rep() : std::pair<std::string, std::string>{};
    heading("Street Rep");
    info("Rep", rep.first.empty() ? "-" : rep.first, "Win races to earn rep. Losing costs a little.");
    info("Next", rep.second.empty() ? "-" : rep.second,
         "Each tier brings quicker rivals. At the top, a boss racer shows up every few wins.");
    for (const StreetSetting& s : kStreet) {
        if (s.heading)
            heading(s.heading);
        Row r;
        r.kind = Row::kChoice;
        r.id = from_utf8(std::string("set_") + s.name);
        r.label = s.label;
        r.about = s.about;
        r.takes = Takes::kOnResume;
        r.choices = street_choices(s);
        const int v = street_value(members, s);
        r.text = s.choices ? r.choices[static_cast<std::size_t>(v - 1)] : std::wstring(v ? L"1" : L"0");
        m.rows.push_back(std::move(r));
    }
    heading("How To Race");
    info("Honk Races", "", "Pull up next to a car and hold the horn. With no waypoint, you pick who sets the finish.");
    info("Race Spots", "",
         "A pop-up and a map dot show where a race is starting. Drive there and pull up next to the rival.");
    info("Car Meets", "",
         "Now and then your phone pings about a car meet and it shows on the map. Stop next to a parked car in your "
         "own car to race it.");
    if (backed_up(env, m.file)) {
        Row u;
        u.kind = Row::kUndo;
        u.label = "Undo changes";
        m.rows.push_back(std::move(u));
    }
}

// The values of a settings file, by the settings' names and [section]s: what
// changed since it was saved, or since the game started (3.7.2).
class FileValues {
public:
    explicit FileValues(std::vector<Entry> entries) : entries_(std::move(entries)), taken_(entries_.size(), false) {}
    explicit FileValues(const std::optional<std::string>& bytes)
        : FileValues(bytes ? read_ini(*bytes).entries : std::vector<Entry>{})
    {
    }
    // The value of `key`, in any section: the last one, as build_rows takes a
    // key of modsettings.ini. Nothing: it isn't there.
    std::optional<std::wstring> last(const std::wstring& key) const
    {
        for (std::size_t i = entries_.size(); i-- > 0;) {
            if (same_word(entries_[i].key, key))
                return entries_[i].value;
        }
        return std::nullopt;
    }
    // The value of `key` of [section], each time the next one of that name.
    std::optional<std::wstring> next(const std::wstring& section, const std::wstring& key)
    {
        for (std::size_t i = 0; i < entries_.size(); ++i) {
            if (!taken_[i] && same_word(entries_[i].key, key) && same_word(entries_[i].section, section)) {
                taken_[i] = true;
                return entries_[i].value;
            }
        }
        return std::nullopt;
    }

private:
    std::vector<Entry> entries_;
    std::vector<bool> taken_;
};

// Whether a settings file names its keys by their number codes (3.8.0):
// key_open=66 is B. A code of two digits or more says so, unless another key
// there has a name (F11): a file has one way for all of
// its keys. Without one, "7" is the key 7. 0: no key. (Its modsettings.ini can
// say it for certain: keys=codes, key_codes.)
bool keys_by_code(const IniFile& ini, const std::vector<KeyInfo>& declared)
{
    bool codes = false;
    for (const Entry& e : ini.entries) {
        const std::wstring v = trim(e.value);
        const bool key = key_setting(e.key) || std::any_of(declared.begin(), declared.end(), [&](const KeyInfo& k) {
            return same_word(from_utf8(k.id), e.key);
        });
        if (!key || v.empty() || v == L"0")
            continue;
        if (!key_by_code(v)) {
            if (is_number(v))
                continue;   // no key at all (key_repeat_ms=400)
            return false;
        }
        codes = codes || v.size() >= 2;
    }
    return codes;
}

// What modsettings.ini's keys= says of its settings file (3.8.0): "codes",
// and, where the mod takes keys held together, what Ctrl, Shift and Alt add to
// a key's number: "codes, Ctrl 256, Shift 512, Alt 1024". Each has to be a
// number above every key's with a bit of its own (256, 512, 1024 ...), or it
// is left out: else no number could be read back.
KeyCodes key_codes(const std::wstring& value)
{
    KeyCodes codes;
    const std::vector<std::wstring> words = words_of(value);   // (none twice)
    codes.on = codes.told = !words.empty() && same_word(words[0], L"codes");
    for (std::size_t i = 1; codes.on && i + 1 < words.size(); ++i) {
        const std::wstring& number = words[i + 1];
        const uint32_t adds = is_number(number) && number.size() <= 9 ? static_cast<uint32_t>(_wtoi(number.c_str())) : 0;
        if (adds < 256 || (adds & (adds - 1)) != 0)
            continue;
        if (same_word(words[i], L"ctrl"))
            codes.ctrl = adds;
        else if (same_word(words[i], L"shift"))
            codes.shift = adds;
        else if (same_word(words[i], L"alt"))
            codes.alt = adds;
    }
    return codes;
}

// The key a default= of modsettings.ini means for such a file: its number, of
// two digits or more, or its name (Shift and Tab too, which the page takes for
// no other key), with Ctrl+, Shift+ or Alt+ before it where `codes` has them:
// these go to `with`. 0: none.
uint32_t default_by_code(const std::wstring& text, const std::vector<HKL>& layouts, const KeyCodes& codes = {},
                         uint32_t* with = nullptr)
{
    const std::wstring t = lower(trim(text));
    uint32_t vk = 0, held = 0, unused = 0;
    uint32_t& also = with ? *with : unused;
    also = 0;
    if (t.size() >= 2 && read_code(t, codes, vk, held)) {
        also = held;
        return vk;
    }
    static const struct {
        const wchar_t* name;
        uint32_t vk;
    } named[] = {{L"shift", VK_SHIFT}, {L"ctrl", VK_CONTROL}, {L"alt", VK_MENU},
                 {L"capslock", VK_CAPITAL}, {L"caps lock", VK_CAPITAL}};
    for (const auto& k : named) {
        if (t == k.name)
            return k.vk;
    }
    if (!read_key(t, layouts, vk, held) || held_by_code(held, codes) != held)
        return 0;
    also = held;
    return vk;
}

// A line a mod keeps in its settings file for itself (3.8.0): its notes start
// with "Not a setting".
bool no_setting(const Entry& e)
{
    return starts_with(lower(paragraph(e.notes)), L"not a setting");
}

// The rows of `m`: modsettings.ini's keys first (those the settings file has
// under a [section] stand there, 3.8.0), then the rest of its settings file (a
// heading for each [section]), then Restore default keys (modsettings.ini's)
// and Undo changes (once the page changed the file).
void build_rows(ModRow& m, const Env& env)
{
    if (m.street) {
        street_rows(m, env);
        return;
    }
    m.rows.clear();
    const std::optional<std::string> bytes = settings_text(m);
    const IniFile ini = bytes ? read_ini(*bytes, leaf(m.file)) : IniFile{};
    // The file as saved, and as the game started with it: the copy kept for
    // Undo changes, once the page saved a change this run.
    FileValues saved = m.draft ? FileValues(m.disk) : FileValues(ini.entries);
    const bool kept = backed_up(env, m.file);
    FileValues started(kept ? env.read(backup_path(env, m.file)) : std::nullopt);
    std::vector<std::wstring> keys;
    for (const Entry& e : ini.entries)
        keys.push_back(lower(trim(e.key)));
    KeyCodes codes = m.codes;
    codes.on = !m.keys_all && (codes.on || keys_by_code(ini, m.declared));
    // Keys a row can't take, as modsettings.ini names them (or by their numbers,
    // among numbers), each for itself: Ctrl+Z isn't Z (3.8.0).
    const auto refuse = [&](Row& r, const std::vector<std::wstring>& names) {
        for (const std::wstring& name : names) {
            uint32_t vk = 0, held = 0;
            if (m.keys_all)
                vk = any_key(name);
            else if (codes)
                vk = default_by_code(name, env.layouts, codes, &held);
            else
                read_key(name, env.layouts, vk, held);
            if (vk)
                r.refuse.emplace_back(vk, held);
        }
    };
    // What modsettings.ini says of all its keys at once.
    const auto as_all = [&](Row& r) {
        refuse(r, m.keys_refused);
        r.needed = std::any_of(m.keys_needed.begin(), m.keys_needed.end(),
                               [&](const std::wstring& id) { return same_word(id, r.id); });
    };
    std::vector<std::wstring> shown_keys;   // modsettings.ini's (lower case)
    std::map<std::size_t, Row> placed;      // those under a [section] of the file, by their line there
    std::vector<Row> missing;               // those the file has no line for (yet), where others stand under a [section]
    const auto line_of = [&](const std::wstring& id) {   // the last one with that name; none: past the end
        std::size_t line = ini.entries.size();
        for (std::size_t i = 0; i < ini.entries.size(); ++i) {
            if (same_word(ini.entries[i].key, id))
                line = i;
        }
        return line;
    };
    const bool in_sections = std::any_of(m.declared.begin(), m.declared.end(), [&](const KeyInfo& ki) {
        const std::size_t line = line_of(from_utf8(ki.id));
        return line < ini.entries.size() && !ini.entries[line].section.empty();
    });
    for (const KeyInfo& ki : m.declared) {
        Row r;
        r.kind = Row::kKey;
        r.declared = true;
        r.id = from_utf8(ki.id);
        r.label = ki.name;
        r.about = ki.about;
        r.style.codes = codes;
        r.style.all = m.keys_all;
        r.default_text = codes && trim(ki.default_text) == L"0" ? std::wstring() : ki.default_text;   // (no key there)
        r.default_vk = m.keys_all ? any_key(r.default_text)
                       : codes    ? default_by_code(r.default_text, env.layouts, codes, &r.default_held)
                                  : key_code(r.default_text, env.layouts);
        if (m.keys_all) {
            r.default_known = r.default_vk || says_no_key(r.default_text);
            r.default_text = r.default_vk ? any_key_word(r.default_vk) : kNoKeyWord;
        }
        if (codes) {
            r.default_known = r.default_vk || trim(r.default_text).empty();
            r.default_text = code_text(r.default_vk, r.default_held, codes);
        }
        if (r.default_vk)
            r.default_cap = m.keys_all ? any_key_cap(r.default_vk, env.layouts)
                            : codes    ? combo_cap(r.default_vk, r.default_held, env.layouts)
                                       : key_name(r.default_text, r.default_vk);
        const std::size_t line = line_of(r.id);
        r.text = line < ini.entries.size() ? ini.entries[line].value : r.default_text;
        if (m.keys_all)
            r.vk = any_key(r.text);
        else if (codes)
            read_code(r.text, codes, r.vk, r.held);
        else
            r.vk = key_code(r.text, env.layouts);
        refuse(r, ki.refuse);
        as_all(r);
        if (r.needed && !r.default_vk)
            r.default_known = false;   // none by default, but it can't be without: no default here
        r.alone = ki.alone;
        r.takes = m.keys_take != Takes::kUnknown ? m.keys_take : m.takes;
        r.saved = saved.last(r.id).value_or(r.default_text);
        r.started = kept ? started.last(r.id).value_or(r.default_text) : r.saved;
        shown_keys.push_back(lower(r.id));
        if (line < ini.entries.size() && !ini.entries[line].section.empty())
            placed.emplace(line, std::move(r));
        else if (line == ini.entries.size() && in_sections)
            missing.push_back(std::move(r));
        else
            m.rows.push_back(std::move(r));
    }
    std::wstring section = L"\x01";   // none shown yet
    bool heading = m.rows.empty();    // the settings below have a heading (or need none)
    for (std::size_t i = 0; i < ini.entries.size(); ++i) {
        const Entry& e = ini.entries[i];
        const auto own = placed.find(i);
        if (own == placed.end() && (listed(shown_keys, lower(trim(e.key))) || no_setting(e)))
            continue;
        if (lower(e.section) != lower(section)) {
            section = e.section;
            if (!e.section.empty()) {
                Row h;
                h.kind = Row::kHeading;
                h.label = label_of(e.section);
                m.rows.push_back(std::move(h));
                heading = true;
            }
        }
        if (!heading) {
            // After modsettings.ini's keys: the rest of the file under a heading.
            Row h;
            h.kind = Row::kHeading;
            h.label = "More settings";
            m.rows.push_back(std::move(h));
            heading = true;
        }
        if (own != placed.end()) {
            m.rows.push_back(std::move(own->second));
            if (std::next(own) == placed.end())
                std::move(missing.begin(), missing.end(), std::back_inserter(m.rows));   // after the last of them
            continue;
        }
        Row r = row_of(e, keys, env.layouts, codes, m.keys_all);
        if (r.kind == Row::kKey)
            as_all(r);
        if (r.takes == Takes::kUnknown)
            r.takes = m.takes;
        r.saved = saved.next(e.section, e.key).value_or(std::wstring{});
        r.started = kept ? started.next(e.section, e.key).value_or(r.saved) : r.saved;
        m.rows.push_back(std::move(r));
    }
    // A heading with no setting under it goes.
    for (std::size_t i = m.rows.size(); i-- > 0;) {
        if (m.rows[i].kind == Row::kHeading && (i + 1 == m.rows.size() || m.rows[i + 1].kind == Row::kHeading))
            m.rows.erase(m.rows.begin() + static_cast<std::ptrdiff_t>(i));
    }
    if (!m.declared.empty()) {
        Row d;
        d.kind = Row::kDefaults;
        d.label = "Restore default keys";
        m.rows.push_back(std::move(d));
    }
    if (backed_up(env, m.file)) {
        Row u;
        u.kind = Row::kUndo;
        u.label = "Undo changes";
        m.rows.push_back(std::move(u));
    }
}

// Reads the mod's settings file as it is now, and its rows from it (what was
// changed here is dropped).
void load_settings(ModRow& m, const Env& env)
{
    m.disk = m.file.empty() || !env.read ? std::nullopt : env.read(m.file);
    m.draft.reset();
    m.edits.clear();
    build_rows(m, env);
}
