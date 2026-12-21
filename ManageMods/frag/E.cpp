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
    m.takes = Takes::kOnResume;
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

// The rows of `m`: modsettings.ini's keys first, then the rest of its
// settings file (a heading for each [section]), then Restore default keys
// (modsettings.ini's) and Undo changes (once the page changed the file).
void build_rows(ModRow& m, const Env& env)
{
    if (m.street) {
        street_rows(m, env);
        return;
    }
    m.rows.clear();
    const std::optional<std::string> bytes = settings_text(m);
    const IniFile ini = bytes ? read_ini(*bytes, leaf(m.file)) : IniFile{};
    m.takes = bytes ? takes_of(ini.comments) : Takes::kUnknown;
    std::vector<std::wstring> keys;
    for (const Entry& e : ini.entries)
        keys.push_back(lower(trim(e.key)));
    std::vector<std::wstring> shown_keys;   // modsettings.ini's (lower case)
    for (const KeyInfo& ki : m.declared) {
        Row r;
        r.kind = Row::kKey;
        r.declared = true;
        r.id = from_utf8(ki.id);
        r.label = ki.name;
        r.about = ki.about;
        r.default_text = ki.default_text;
        r.default_vk = key_code(ki.default_text, env.layouts);
        r.text = ki.default_text;
        for (const Entry& e : ini.entries) {
            if (same_word(e.key, r.id))
                r.text = e.value;
        }
        r.vk = key_code(r.text, env.layouts);
        for (const auto& name : ki.refuse) {
            if (const uint32_t vk = key_code(name, env.layouts))
                r.refuse.push_back(vk);
        }
        r.alone = ki.alone;
        shown_keys.push_back(lower(r.id));
        m.rows.push_back(std::move(r));
    }
    std::wstring section = L"\x01";   // none shown yet
    bool heading = m.rows.empty();    // the settings below have a heading (or need none)
    for (const Entry& e : ini.entries) {
        if (listed(shown_keys, lower(trim(e.key))))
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
        m.rows.push_back(row_of(e, keys, env.layouts));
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
