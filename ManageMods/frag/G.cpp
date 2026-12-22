// ----------------------------------------------------- changing them ----
//
// Nothing is saved while the page is up: a changed setting changes the mod's
// settings file as the page keeps it (its draft), a switch the mod's
// want_on. Leaving the page with Ok (or Save & Restart) writes the files and
// moves the mods' files; Cancel drops it all.

void say(Page& page, std::string text, Tone tone)
{
    page.status = std::move(text);
    page.tone = tone;
}

int wrap_index(int i, int n)
{
    return n <= 0 ? 0 : (i % n + n) % n;
}

bool is_toggle(const Row& r)
{
    return r.kind == Row::kChoice && r.choices.size() == 2 && r.choices[0] == L"0" && r.choices[1] == L"1";
}

// How the page names a row's value: a key's cap, On or Off, the number, the text.
std::string shown(const Row& r, const std::vector<HKL>& layouts)
{
    switch (r.kind) {
    case Row::kKey:
        if (r.vk)
            return r.held ? combo_cap(r.vk, r.held, layouts) : r.declared ? key_name(r.text, r.vk) : key_cap(r.vk, layouts);
        return trim(r.text).empty() ? std::string("None") : utf8(trim(r.text));
    case Row::kChoice:
        if (is_toggle(r))
            return trim(r.text) == L"1" ? "On" : trim(r.text) == L"0" ? "Off" : utf8(trim(r.text));
        return utf8(trim(r.text));
    case Row::kNumber:
    case Row::kText:
        return trim(r.text).empty() ? std::string("None") : utf8(trim(r.text));
    case Row::kInfo:
        return utf8(trim(r.text));
    default:
        return {};
    }
}

// "A", "A and B", "A, B and C".
std::string and_list(const std::vector<std::string>& items)
{
    std::string out;
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (i > 0)
            out += i + 1 == items.size() ? " and " : ", ";
        out += items[i];
    }
    return out;
}

// When the mod takes its changed settings once they are saved.
std::string takes_text(const ModRow& m)
{
    const bool keys_only = !m.rows.empty() && std::all_of(m.rows.begin(), m.rows.end(), [](const Row& r) {
        return r.kind != Row::kChoice && r.kind != Row::kNumber && r.kind != Row::kText &&
               !(r.kind == Row::kKey && !r.declared);
    });
    const Takes takes = keys_only ? (m.live ? Takes::kAtOnce : Takes::kAtStart) : m.takes;
    switch (takes) {
    case Takes::kAtOnce: return m.name + " takes changes as soon as they are saved.";
    case Takes::kAtStart: return m.name + " takes changes when the game starts again.";
    case Takes::kOnResume: return m.name + " takes changes when you're back in the game.";
    default: return m.name + " may take changes only when the game starts again.";
    }
}

// Keeps a copy of a mod's settings file as it was before the page first
// changed it while the game runs (Undo changes).
void keep_backup(const Env& env, ModRow& m, const std::string& before)
{
    if (env.backups.empty() || m.file.empty() || !env.backed_up || listed(*env.backed_up, lower(m.file)))
        return;
    CreateDirectoryW(parent(env.backups).c_str(), nullptr);
    CreateDirectoryW(env.backups.c_str(), nullptr);
    std::string error;
    if (!env.write(backup_path(env, m.file), before, &error)) {
        env.log("couldn't keep a copy of '" + utf8(m.file) + "' for Undo changes: " + error);
        return;
    }
    env.backed_up->push_back(lower(m.file));
}

// Sends Street Scene's settings, as `file_text` (its storage file) has them,
// to its race script (it gets them once the game goes on).
void street_send(const Env& env, const std::string& file_text)
{
    if (env.emit)
        env.emit("street_race:settings", street_payload(file_text));
}

// What was changed, for the log: the setting's latest value only.
void note_edit(ModRow& m, const std::string& id, const std::string& value)
{
    const std::string head = id + "=";
    m.edits.erase(std::remove_if(m.edits.begin(), m.edits.end(),
                                 [&](const std::string& e) { return e.compare(0, head.size(), head) == 0; }),
                  m.edits.end());
    m.edits.push_back(head + value);
}

// New values for Street Scene's rows, in its storage file as the page keeps
// it (its other members as they were; a file that isn't JSON is replaced).
bool street_save(ModRow& m, const std::vector<std::pair<int, std::wstring>>& values, std::string& error)
{
    const auto before = settings_text(m);
    JsonMembers members;
    if (before) {
        if (auto parsed = json_members(*before))
            members = std::move(*parsed);
    }
    std::vector<std::string> raws;
    for (const auto& [index, value] : values) {
        const Row& r = m.rows[static_cast<std::size_t>(index)];
        std::string raw;
        if (is_toggle(r)) {
            raw = trim(value) == L"1" ? "true" : "false";
        } else {
            int at = 0;
            for (std::size_t i = 0; i < r.choices.size(); ++i) {
                if (same_word(r.choices[i], value))
                    at = static_cast<int>(i) + 1;
            }
            if (!at) {
                error = utf8(value) + " isn't one of " + r.label + "'s choices";
                return false;
            }
            raw = std::to_string(at);
        }
        const std::string name = utf8(r.id);
        auto it = std::find_if(members.begin(), members.end(), [&](const auto& mb) { return mb.first == name; });
        if (it != members.end())
            it->second = raw;
        else
            members.emplace_back(name, raw);
        raws.push_back(raw);
    }
    m.draft = json_object_text(members);
    for (std::size_t i = 0; i < values.size(); ++i) {
        Row& r = m.rows[static_cast<std::size_t>(values[i].first)];
        r.text = values[i].second;
        note_edit(m, utf8(r.id), raws[i]);
    }
    return true;
}

// New values for rows of `m`, in its settings file as the page keeps it: a
// key of modsettings.ini by set_lines, any other setting in its own line.
// False: `error` says why not.
bool save_rows(ModRow& m, const std::vector<std::pair<int, std::wstring>>& values, std::string& error)
{
    if (m.street)
        return street_save(m, values, error);
    const auto before = settings_text(m);
    if (!before && std::any_of(values.begin(), values.end(), [&](const auto& v) {
            return !m.rows[static_cast<std::size_t>(v.first)].declared;
        })) {
        error = "it can't be read";
        return false;
    }
    std::string text = before ? *before : std::string{};
    std::vector<Change> declared;
    for (const auto& [index, value] : values) {
        const Row& r = m.rows[static_cast<std::size_t>(index)];
        if (r.declared) {
            declared.push_back({utf8(r.id), utf8(value)});
            continue;
        }
        const auto changed_text = set_entry(text, r.section, r.id, value);
        if (!changed_text) {
            error = utf8(r.id) + " isn't in it any more";
            return false;
        }
        text = *changed_text;
    }
    if (!declared.empty())
        text = set_lines(text, declared);
    m.draft = text;
    for (const auto& [index, value] : values) {
        Row& r = m.rows[static_cast<std::size_t>(index)];
        r.text = value;
        note_edit(m, utf8(r.id), utf8(value));
    }
    return true;
}

// The way `vk` (with `held`) is written for key row `r`; empty: it can't be,
// and `why` says why.
std::wstring key_for(const Row& r, uint32_t vk, uint32_t held, const Env& env, std::string& why)
{
    const std::string cap = key_cap(vk, env.layouts);
    if (const std::string v = vodka_key(vk, env.layouts); !v.empty()) {
        why = v;
        return {};
    }
    // 3.5.2: VISE's own keys as its settings say (Env::vise_keys): F4 opens its menu too.
    for (const auto& [key, what] : env.vise_keys) {
        if (key == vk) {
            why = cap + " " + what + ".";
            return {};
        }
    }
    const std::wstring ours = key_text(vk, env.layouts);
    if (ours.empty()) {
        const std::string game = controls_of(env.controls, vk);
        why = game.empty() ? cap + " can't be a mod's key." : cap + " is the game's " + game + " under VODKA.";
        return {};
    }
    if (r.declared)
        return ours;
    const KeyStyle& s = r.style;
    std::wstring name;
    // The name its notes give the key, as they write it.
    std::vector<std::wstring> names = {ours};
    if (vk == VK_PRIOR)
        names = {L"PageUp", L"PgUp", L"Prior"};
    else if (vk == VK_NEXT)
        names = {L"PageDown", L"PgDn", L"Next"};
    else if (vk == VK_DELETE)
        names = {L"Delete", L"Del"};
    else if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9)
        names = {L"NumPad" + std::to_wstring(vk - VK_NUMPAD0), L"Num" + std::to_wstring(vk - VK_NUMPAD0)};
    for (const std::wstring& n : names) {
        for (const std::wstring& w : s.words) {
            if (name.empty() && same_word(w, n) && (ours.size() > 1 || w == ours))
                name = w;
        }
    }
    if (name.empty()) {
        if (vk >= VK_F1 && vk <= VK_F24 && static_cast<int>(vk - VK_F1 + 1) <= s.f_max) {
            name = ours;
        } else if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9 && !s.numpad.empty()) {
            name = s.numpad + std::to_wstring(vk - VK_NUMPAD0);
        } else if (ours.size() == 1 && s.chars) {
            name = ours;
        } else if (s.hex) {
            wchar_t code[8];
            std::swprintf(code, 8, L"0x%02X", vk & 0xFFu);
            name = code;
        } else {
            name = ours;
        }
    }
    if (s.combos && held) {
        std::wstring prefix;
        if (held & VISE_KEY_MOD_CTRL)
            prefix += L"Ctrl+";
        if (held & VISE_KEY_MOD_SHIFT)
            prefix += L"Shift+";
        if (held & VISE_KEY_MOD_ALT)
            prefix += L"Alt+";
        name = prefix + name;
    }
    return name;
}

// Other mods with the key `vk` (and `held`): " ModMee uses it too (Editor key)."
std::string others_with(const Page& page, const ModRow& m, uint32_t vk, uint32_t held)
{
    std::string out;
    for (const ModRow& o : page.mods) {
        if (&o == &m || o.key == m.key || !o.want_on)
            continue;
        for (const Row& r : o.rows) {
            if (r.kind == Row::kKey && same_key(r.vk, vk) && r.held == held) {
                out += " " + o.name + " uses it too (" + r.label + ").";
                break;
            }
        }
    }
    return out;
}

// Sets key row `index` of `m` to `vk` (with `held`). False: refused (the
// page says why and still waits for a key).
bool bind(Page& page, ModRow& m, int index, uint32_t vk, uint32_t held, Env& env)
{
    Row& k = m.rows[static_cast<std::size_t>(index)];
    if (!k.style.combos || k.declared)
        held = 0;
    const std::string cap = held ? combo_cap(vk, held, env.layouts) : key_cap(vk, env.layouts);
    std::string why;
    const std::wstring text = key_for(k, vk, held, env, why);
    if (text.empty()) {
        say(page, why + " Pick another key.", kWarn);
        return false;
    }
    if (std::any_of(k.refuse.begin(), k.refuse.end(), [&](uint32_t r) { return same_key(r, vk); })) {
        say(page, m.name + " can't use " + cap + " for " + k.label + ". Pick another key.", kWarn);
        return false;
    }
    if (same_key(k.vk, vk) && k.held == held) {
        say(page, k.label + " is " + cap + " already.", kPlain);
        return true;
    }
    // A key another of the mod's keys has: that one takes this one's key.
    int other = -1;
    for (std::size_t j = 0; j < m.rows.size(); ++j) {
        const Row& o = m.rows[j];
        if (static_cast<int>(j) != index && o.kind == Row::kKey && o.declared == k.declared && same_key(o.vk, vk) &&
            o.held == held) {
            other = static_cast<int>(j);
            break;
        }
    }
    const uint32_t old_vk = k.vk, old_held = k.held;
    std::wstring old_text = k.text;
    if (other >= 0 && old_vk) {
        std::string unused;
        const std::wstring again = key_for(m.rows[static_cast<std::size_t>(other)], old_vk, old_held, env, unused);
        if (!again.empty())
            old_text = again;
    }
    std::vector<std::pair<int, std::wstring>> values{{index, text}};
    if (other >= 0)
        values.emplace_back(other, old_vk ? old_text : std::wstring{});
    std::string error;
    if (!save_rows(m, values, error)) {
        say(page, "Couldn't change " + utf8(leaf(m.file)) + ": " + error + ".", kWarn);
        return true;
    }
    Row& now = m.rows[static_cast<std::size_t>(index)];
    now.vk = vk;
    now.held = held;
    std::string message = now.label + " is now " + cap + ".";
    if (other >= 0) {
        Row& o = m.rows[static_cast<std::size_t>(other)];
        o.vk = old_vk;
        o.held = old_held;
        message += old_vk ? " " + o.label + " took " + shown(o, env.layouts) + "." : " " + o.label + " has no key now.";
    }
    if (const std::string game = controls_of(env.controls, vk); !game.empty() && !held && !now.alone)
        message += " The game also uses " + key_cap(vk, env.layouts) + " for " + game + " under VODKA.";
    message += others_with(page, m, vk, held);
    say(page, message, kGood);
    return true;
}

void give_default(Page& page, ModRow& m, int index, Env& env)
{
    Row& k = m.rows[static_cast<std::size_t>(index)];
    if (k.declared && trim(k.default_text).empty()) {
        // modsettings.ini's default= is empty: the key is none by default, so
        // Default takes the row's key away, as Restore default keys does (3.1.2).
        if (!k.vk && trim(k.text).empty()) {
            say(page, k.label + " already has its default: no key.", kPlain);
            return;
        }
        const std::vector<std::pair<int, std::wstring>> values{{index, std::wstring{}}};
        std::string error;
        if (!save_rows(m, values, error)) {
            say(page, "Couldn't change " + utf8(leaf(m.file)) + ": " + error + ".", kWarn);
            return;
        }
        k.vk = 0;
        k.held = 0;
        say(page, k.label + " is back to its default: no key.", kGood);
        return;
    }
    if (!k.declared || !k.default_vk) {
        say(page, k.label + " has no default here.", kPlain);
        return;
    }
    if (k.vk == k.default_vk) {
        say(page, k.label + " has its default, " + key_name(k.default_text, k.default_vk) + ", already.", kPlain);
        return;
    }
    bind(page, m, index, k.default_vk, 0, env);
}

void restore_defaults(Page& page, ModRow& m)
{
    std::vector<std::pair<int, std::wstring>> values;
    for (std::size_t i = 0; i < m.rows.size(); ++i) {
        if (m.rows[i].declared)
            values.emplace_back(static_cast<int>(i), m.rows[i].default_text);
    }
    std::string error;
    if (!save_rows(m, values, error)) {
        say(page, "Couldn't change " + utf8(leaf(m.file)) + ": " + error + ".", kWarn);
        return;
    }
    for (Row& r : m.rows) {
        if (r.declared) {
            r.vk = r.default_vk;
            r.held = 0;
        }
    }
    say(page, "All " + std::to_string(values.size()) + " keys of " + m.name + " are back to their defaults.", kGood);
}

int first_row(const ModRow& m)
{
    for (std::size_t i = 0; i < m.rows.size(); ++i) {
        if (selectable(m.rows[i]))
            return static_cast<int>(i);
    }
    return 0;
}

int last_row(const ModRow& m)
{
    for (std::size_t i = m.rows.size(); i-- > 0;) {
        if (selectable(m.rows[i]))
            return static_cast<int>(i);
    }
    return 0;
}

// The next row up (-1) or down (+1) that can be highlighted, round the ends.
int next_row(const ModRow& m, int from, int dir)
{
    const int n = static_cast<int>(m.rows.size());
    for (int step = 1; step <= n; ++step) {
        const int i = wrap_index(from + dir * step, n);
        if (selectable(m.rows[static_cast<std::size_t>(i)]))
            return i;
    }
    return from;
}

// The mod's settings file back as it was before the page first changed it
// while the game runs (saved with the rest).
void undo(Page& page, ModRow& m, Env& env)
{
    const auto copy = env.read(backup_path(env, m.file));
    if (!copy) {
        say(page, "The copy of " + utf8(leaf(m.file)) + " from before is gone.", kWarn);
        return;
    }
    m.draft = *copy;
    note_edit(m, "(all)", "as before the page changed it");
    build_rows(m, env);
    page.row = std::clamp(page.row, 0, std::max(0, static_cast<int>(m.rows.size()) - 1));
    if (!m.rows.empty() && !selectable(m.rows[static_cast<std::size_t>(page.row)]))
        page.row = next_row(m, page.row, 1);
    say(page, utf8(leaf(m.file)) + " is as it was before the page changed it.", kGood);
}

// A row that does something (kAction): Street Scene's Call for a Race. It is
// done at once, not saved.
void do_action(Page& page, ModRow& m, const Row& r, Env& env)
{
    if (!(m.street && r.id == L"call"))
        return;
    if (!m.on || !m.running) {
        say(page, m.name + " isn't running (" + m.state + ").", kWarn);
        return;
    }
    if (env.emit)
        env.emit("street_race:call", std::string());
    env.log(m.name + ": Call for a Race sent to its race script");
    say(page, "Racers pull up right behind you once you're back in the game. Hold the horn to start.", kGood);
}

// A step left (-1) or right (+1) on a row of a few values or a number.
void change(Page& page, ModRow& m, int index, int dir, Env& env)
{
    Row& r = m.rows[static_cast<std::size_t>(index)];
    std::wstring value;
    if (r.kind == Row::kChoice) {
        int at = -1;
        for (std::size_t i = 0; i < r.choices.size(); ++i) {
            if (same_word(r.choices[i], r.text))
                at = static_cast<int>(i);
        }
        value = r.choices[static_cast<std::size_t>(
            wrap_index(at < 0 ? 0 : at + dir, static_cast<int>(r.choices.size())))];
    } else if (r.kind == Row::kNumber) {
        const double step = r.step * (page.repeats >= 20 ? 10.0 : 1.0);
        double v = _wtof(trim(r.text).c_str()) + dir * step;
        // On the step's grid (0.64 + 0.01, not 0.6500000001).
        v = std::round(v / r.step) * r.step;
        if (r.has_min)
            v = std::max(v, r.min);
        if (r.has_max)
            v = std::min(v, r.max);
        value = number_text(v, r.decimals);
        if (_wtof(value.c_str()) == _wtof(trim(r.text).c_str())) {
            say(page, r.label + " is at its " + (dir < 0 ? "lowest" : "highest") + ", " + shown(r, env.layouts) + ".",
                kPlain);
            return;
        }
    } else {
        return;
    }
    std::string error;
    if (!save_rows(m, {{index, value}}, error)) {
        say(page, "Couldn't change " + utf8(leaf(m.file)) + ": " + error + ".", kWarn);
        return;
    }
    const Row& now = m.rows[static_cast<std::size_t>(index)];
    std::string message = now.label + " is now " + shown(now, env.layouts);
    if (now.kind == Row::kChoice && !is_toggle(now)) {
        if (const std::wstring meaning = meaning_of(now.notes, value); !meaning.empty())
            message += " (" + utf8(meaning) + ")";
    }
    say(page, message + ".", kGood);
}

// ------------------------------------------------------ on and off ----

// The mod the page has as `name`'s; nullptr: none.
const ModRow* mod_named(const Page& page, const std::string& name)
{
    const std::wstring key = match_name(from_utf8(name));
    for (const ModRow& m : page.mods) {
        if (match_name(from_utf8(m.name)) == key)
            return &m;
    }
    return nullptr;
}

// Turns the mod `index` on or off (its switch: saved on the way out). It
// moves to its group, and the highlight goes with it.
void set_on(Page& page, int index, bool on)
{
    if (index < 0 || index >= static_cast<int>(page.mods.size()))
        return;
    ModRow& m = page.mods[static_cast<std::size_t>(index)];
    if (m.want_on == on)
        return;
    if (m.files.empty()) {
        say(page, m.name + " has no file here to turn " + (on ? "on" : "off") + ": " + m.state + ".", kWarn);
        return;
    }
    m.want_on = on;
    std::string message;
    if (m.want_on == m.on)
        message = m.name + (on ? " stays on." : " stays off.");
    else if (m.kind == kViseScript)
        message = m.name + (on ? " starts" : " stops") + " once saved, when you're back in the game.";
    else
        message = m.name + (on ? " turns on" : " turns off") + " when the game restarts.";
    Tone tone = kGood;
    if (on && !m.needs.empty()) {
        const ModRow* need = mod_named(page, m.needs);
        if (!need || !need->want_on) {
            message += " It needs " + m.needs + (need ? ", which is off." : ", which isn't installed.");
            tone = kWarn;
        }
    }
    if (!on) {
        std::vector<std::string> users;
        for (const ModRow& o : page.mods) {
            if (&o != &m && o.want_on && !o.needs.empty() && match_name(from_utf8(o.needs)) == match_name(from_utf8(m.name)))
                users.push_back(o.name);
        }
        if (!users.empty()) {
            message += " " + and_list(users) + (users.size() == 1 ? " needs it." : " need it.");
            tone = kWarn;
        }
    }
    // It stays where it is (and the highlight with it): the list goes into
    // its groups again the next time the page opens.
    say(page, message, tone);
}

// Moves the mod's files where they go with it on or off. A file that can't
// move takes the ones moved before it back. False: `error` says what failed.
bool switch_files(ModRow& m, bool on, Env& env, std::string& error)
{
    std::vector<std::pair<std::wstring, std::wstring>> moved;
    for (const ModFile& f : m.files) {
        if (f.on == on)
            continue;
        const std::wstring& from = on ? f.off_path : f.on_path;
        const std::wstring& to = on ? f.on_path : f.off_path;
        std::string why;
        if (!env.move || !env.move(from, to, &why)) {
            for (auto it = moved.rbegin(); it != moved.rend(); ++it) {
                std::string unused;
                if (!env.move(it->second, it->first, &unused))
                    env.log(m.name + ": couldn't move '" + utf8(it->second) + "' back to '" + utf8(it->first) +
                            "': " + unused);
            }
            error = utf8(leaf(from)) + ": " + (env.move ? why : std::string("no way to move files"));
            return false;
        }
        moved.emplace_back(from, to);
    }
    for (const auto& [from, to] : moved)
        env.log(m.name + ": '" + utf8(from) + "' moved to '" + utf8(to) + "'");
    for (ModFile& f : m.files)
        f.on = on;
    return true;
}

// After the mod `m` was turned on or off: its files after its own, when it is
// off, are what keep_off looks after (3.5.3). Not its phone apps' folders.
void note_off(const ModRow& m, Env& env)
{
    if (!env.off || m.files.empty())
        return;
    const std::wstring own = lower(m.files[0].on_path);
    std::lock_guard<std::mutex> lock(env.off->mutex);
    auto& files = env.off->files;
    files.erase(std::remove_if(files.begin(), files.end(), [&](const OffFile& f) { return lower(f.own) == own; }),
                files.end());
    if (m.on)
        return;
    for (std::size_t i = 1; i < m.files.size(); ++i) {
        if (!m.files[i].folder)
            files.push_back({m.name, m.files[0].on_path, m.files[i].on_path, m.files[i].off_path});
    }
}

// Turns a file off again that is back though the page turned its mod off
// (3.5.3; the script tick calls it every 2 seconds). A mod turned off runs on
// until the game restarts, and ViceLiving, once the game has loaded, puts its
// phone's two files back when they aren't there: turned off in the start menu,
// it would be half on at the next start. Each file once: a mod that keeps
// putting one back has it. None when the mod's own file is back too: someone
// put the mod there.
void keep_off(OffFiles& off, const std::function<void(const std::string&)>& log)
{
    std::lock_guard<std::mutex> lock(off.mutex);
    for (auto f = off.files.begin(); f != off.files.end();) {
        if (!path_exists(f->on_path)) {
            ++f;
            continue;
        }
        if (!path_exists(f->own)) {
            std::string why;
            if (move_path(f->on_path, f->off_path, &why)) {
                log(f->mod + ": '" + utf8(f->on_path) + "' was back after the mod was turned off: turned off again");
            } else if (++f->tries < 5) {
                ++f;   // held for a moment, maybe (VISE reads a script as it comes)
                continue;
            } else {
                log(f->mod + ": '" + utf8(f->on_path) + "' is back after the mod was turned off, and can't be turned "
                             "off again: " + why);
            }
        }
        f = off.files.erase(f);
    }
}

// Whether the page has anything not saved.
bool any_changes(const Page& page)
{
    return std::any_of(page.mods.begin(), page.mods.end(), [](const ModRow& m) { return changed(m); });
}

// How many changes there are not saved: a mod turned on or off is one, a
// mod's settings changed another.
int change_count(const Page& page)
{
    int n = 0;
    for (const ModRow& m : page.mods)
        n += (toggle_changed(m) ? 1 : 0) + (settings_changed(m) ? 1 : 0);
    return n;
}

// "You turned off Street Scene and vi_radio, turned on ModMee, and changed
// the settings of Phone Wallpaper."
std::string changes_words(const Page& page)
{
    std::vector<std::string> off, on, edited;
    for (const ModRow& m : page.mods) {
        if (toggle_changed(m))
            (m.want_on ? on : off).push_back(m.name);
        if (settings_changed(m))
            edited.push_back(m.name);
    }
    std::vector<std::string> parts;
    if (!off.empty())
        parts.push_back("turned off " + and_list(off));
    if (!on.empty())
        parts.push_back("turned on " + and_list(on));
    if (!edited.empty())
        parts.push_back("changed the settings of " + and_list(edited));
    if (parts.empty())
        return "Nothing was changed.";
    std::string joined;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (i > 0)
            joined += i + 1 == parts.size() ? ", and " : ", ";
        joined += parts[i];
    }
    return "You " + joined + ".";
}

// Saves what the page changed: settings files written (a copy of each kept
// first, for Undo changes; Street Scene's race script told), mods' files
// moved. False: something couldn't be done; the page says what, and that is
// still to save.
bool commit(Page& page, Env& env)
{
    std::vector<std::string> failed;
    for (ModRow& m : page.mods) {
        if (settings_changed(m)) {
            std::string error;
            const auto now = env.read(m.file);
            if (now)
                keep_backup(env, m, *now);
            if (m.street)
                CreateDirectoryW(parent(m.file).c_str(), nullptr);
            if (env.write(m.file, *m.draft, &error)) {
                env.log(m.name + ": " + and_list(m.edits) + " saved in '" + utf8(m.file) + "'");
                if (m.street)
                    street_send(env, *m.draft);
                m.disk = m.draft;
                m.draft.reset();
                m.edits.clear();
                build_rows(m, env);
            } else {
                env.log(m.name + ": couldn't save '" + utf8(m.file) + "': " + error);
                failed.push_back(m.name + "'s " + utf8(leaf(m.file)) + " (" + error + ")");
            }
        }
        if (toggle_changed(m)) {
            std::string error;
            if (switch_files(m, m.want_on, env, error)) {
                m.on = m.want_on;
                if (env.turned && !m.files.empty() && !listed(*env.turned, lower(m.files[0].on_path)))
                    env.turned->push_back(lower(m.files[0].on_path));
                m.turned = true;
                note_off(m, env);
                env.log(m.name + (m.on ? ": turned on" : ": turned off") +
                        (m.kind == kViseScript ? " (VISE takes it when the game goes on)" : " (from the next start)"));
            } else {
                env.log(m.name + ": couldn't turn it " + (m.want_on ? "on: " : "off: ") + error);
                failed.push_back(m.name + " (" + error + ")");
            }
        }
    }
    if (!failed.empty()) {
        say(page, "Couldn't save " + and_list(failed) + ". The rest is saved.", kWarn);
        return false;
    }
    return true;
}

// Drops what the page changed.
void drop_changes(Page& page, Env& env)
{
    for (ModRow& m : page.mods) {
        m.want_on = m.on;
        if (m.draft) {
            m.draft.reset();
            m.edits.clear();
            build_rows(m, env);
        }
    }
}

// What the page changed and didn't save, kept when it closes on the Menu
// button (the game closes its pause menu), for the next time it opens.
struct Pending {
    std::wstring key;
    std::wstring first;                 // its own file, where it is with the mod on (lower case)
    bool on = true, want_on = true;
    std::optional<std::string> disk, draft;
    std::vector<std::string> edits;
};

std::vector<Pending> pending_of(const Page& page)
{
    std::vector<Pending> out;
    for (const ModRow& m : page.mods) {
        if (!changed(m))
            continue;
        Pending p;
        p.key = m.key;
        p.first = m.files.empty() ? std::wstring{} : lower(m.files[0].on_path);
        p.on = m.on;
        p.want_on = m.want_on;
        p.disk = m.disk;
        if (settings_changed(m)) {
            p.draft = m.draft;
            p.edits = m.edits;
        }
        out.push_back(std::move(p));
    }
    return out;
}

// Puts them back on the mods found again, where nothing changed since:
// how many.
int apply_pending(Page& page, const std::vector<Pending>& pending, const Env& env)
{
    int applied = 0;
    for (const Pending& p : pending) {
        for (ModRow& m : page.mods) {
            const std::wstring first = m.files.empty() ? std::wstring{} : lower(m.files[0].on_path);
            if (m.key != p.key || first != p.first || m.on != p.on || m.disk != p.disk)
                continue;
            m.want_on = p.want_on;
            if (p.draft) {
                m.draft = p.draft;
                m.edits = p.edits;
                build_rows(m, env);
            }
            ++applied;
            break;
        }
    }
    sort_mods(page.mods);
    return applied;
}

// ------------------------------------------------------- the buttons ----

// Opens the highlighted mod's GitHub page in the browser.
void open_page(Page& page, const ModRow& m, Env& env)
{
    if (m.link.empty()) {
        say(page, "The page knows no GitHub page of " + m.name + ".", kPlain);
        return;
    }
    if (!env.open_link || !env.open_link("https://" + m.link)) {
        say(page, "Couldn't open " + m.link + ".", kWarn);
        return;
    }
    env.log(m.name + ": opened https://" + m.link);
    say(page, m.link + " opens in your browser.", kGood);
}

// A mod's settings, shown in the info panel (its Settings tab; "the window"
// in the code): its mod as it is now, kept for Cancel.
void open_window(Page& page)
{
    ModRow& m = page.mods[static_cast<std::size_t>(page.mod)];
    if (!has_rows(m)) {
        say(page, m.problem, kPlain);
        return;
    }
    page.before = m;
    page.mode = kWindow;
    page.row = first_row(m);
    page.row_top = 0;
    page.row_fit = -1;
    page.drag = kNoBar;
    page.on_buttons = false;
    page.button = 0;
    page.capture = false;
    page.status.clear();
}

// Whether the window changed its mod's settings.
bool window_changed(const Page& page)
{
    const ModRow& m = page.mods[static_cast<std::size_t>(page.mod)];
    return settings_text(m) != settings_text(page.before);
}

void close_window(Page& page, bool keep)
{
    ModRow& m = page.mods[static_cast<std::size_t>(page.mod)];
    const bool edited = window_changed(page);
    if (!keep)
        m = page.before;
    page.before = ModRow{};
    page.mode = kList;
    page.capture = false;
    page.on_buttons = false;
    if (!edited)
        page.status.clear();
    else if (keep)
        say(page, m.name + "'s settings are changed. They're saved when you leave Manage Mods.", kGood);
    else
        say(page, "The changes to " + m.name + "'s settings are dropped.", kPlain);
}

// B, or the list's Back: out of the page, asking first when something
// changed.
void leave(Page& page)
{
    if (!any_changes(page)) {
        page.close = true;
        return;
    }
    page.mode = kLeave;
    page.button = kLeaveOk;
    page.status.clear();
}

// A button of the question on the way out.
void press_leave(Page& page, int button, Env& env)
{
    if (button == kLeaveCancel) {
        env.log("left with Cancel: " + changes_words(page) + " Dropped.");
        drop_changes(page, env);
        page.close = true;
        return;
    }
    env.log(std::string("left with ") + (button == kLeaveRestart ? "Save & Restart: " : "Ok: ") + changes_words(page));
    if (!commit(page, env)) {
        page.mode = kList;
        return;
    }
    if (button == kLeaveRestart) {
        std::string error;
        if (!env.restart || !env.restart(&error)) {
            page.mode = kList;
            say(page, "Saved. The game couldn't restart (" + (error.empty() ? std::string("no way to") : error) +
                          "): restart it yourself.",
                kWarn);
            return;
        }
        page.restart = true;
    }
    page.close = true;
}

void list_act(Page& page, Act act, Env& env)
{
    if (page.mods.empty()) {
        if (act == kBack)
            page.close = true;
        return;
    }
    page.mod = wrap_index(page.mod, static_cast<int>(page.mods.size()));
    ModRow& m = page.mods[static_cast<std::size_t>(page.mod)];
    page.status.clear();
    switch (act) {
    case kUp:
    case kDown: page.mod = wrap_index(page.mod + (act == kUp ? -1 : 1), static_cast<int>(page.mods.size())); break;
    case kLeft: set_on(page, page.mod, false); break;
    case kRight: set_on(page, page.mod, true); break;
    case kExtra: set_on(page, page.mod, !m.want_on); break;
    case kAccept: open_window(page); break;
    case kAlt: open_page(page, m, env); break;
    case kBack: leave(page); break;
    default: break;
    }
}

void window_act(Page& page, Act act, Env& env, double now)
{
    (void)now;
    ModRow& m = page.mods[static_cast<std::size_t>(page.mod)];
    if (page.capture) {
        const Row& k = m.rows[static_cast<std::size_t>(page.row)];
        if (act == kBack) {
            page.capture = false;
            say(page, k.label + " stays " + shown(k, env.layouts) + ".", kPlain);
        } else {
            say(page, "Press a key on the keyboard for " + k.label + ". " + (page.pad ? std::string("B") : page.back_key) +
                          " cancels.", kPlain);
        }
        return;
    }
    if (page.on_buttons) {
        switch (act) {
        case kLeft:
        case kRight: page.button = 1 - page.button; break;
        case kUp:
            page.on_buttons = false;
            page.row = last_row(m);
            break;
        case kDown:
            page.on_buttons = false;
            page.row = first_row(m);
            page.row_top = 0;
            break;
        case kAccept: close_window(page, page.button == 0); break;
        case kBack: close_window(page, false); break;
        default: break;
        }
        return;
    }
    page.status.clear();
    page.row = std::clamp(page.row, 0, static_cast<int>(m.rows.size()) - 1);
    if (!selectable(m.rows[static_cast<std::size_t>(page.row)]))
        page.row = next_row(m, page.row, 1);
    const Row& r = m.rows[static_cast<std::size_t>(page.row)];
    switch (act) {
    case kUp:
        if (page.row == first_row(m)) {
            page.on_buttons = true;
            page.button = 0;
        } else {
            page.row = next_row(m, page.row, -1);
        }
        break;
    case kDown:
        if (page.row == last_row(m)) {
            page.on_buttons = true;
            page.button = 0;
        } else {
            page.row = next_row(m, page.row, 1);
        }
        break;
    case kBack:
        if (window_changed(page)) {
            page.on_buttons = true;
            page.button = 0;
            say(page, "Keep the changes? Ok keeps them, Cancel drops them.", kPlain);
        } else {
            close_window(page, false);
        }
        break;
    case kLeft:
    case kRight:
        if (r.kind == Row::kChoice || r.kind == Row::kNumber)
            change(page, m, page.row, act == kRight ? 1 : -1, env);
        break;
    case kAccept:
        switch (r.kind) {
        case Row::kKey:
            page.capture = true;
            say(page, "Press a key for " + r.label + ". " + (page.pad ? std::string("B") : page.back_key) + " cancels.",
                kPlain);
            break;
        case Row::kChoice: change(page, m, page.row, 1, env); break;
        case Row::kNumber: say(page, "Left and right change " + r.label + ".", kPlain); break;
        case Row::kText:
            say(page, "The page can't type text: " + r.label + " can be changed in " + utf8(leaf(m.file)) + ".",
                kPlain);
            break;
        case Row::kDefaults: restore_defaults(page, m); break;
        case Row::kUndo: undo(page, m, env); break;
        case Row::kAction: do_action(page, m, r, env); break;
        default: break;
        }
        break;
    case kExtra:
        if (r.kind == Row::kKey)
            give_default(page, m, page.row, env);
        break;
    default: break;
    }
}

void leave_act(Page& page, Act act, Env& env)
{
    switch (act) {
    case kLeft:
    case kUp: page.button = (page.button + 2) % 3; break;
    case kRight:
    case kDown: page.button = (page.button + 1) % 3; break;
    case kAccept: press_leave(page, page.button, env); break;
    case kBack:
        page.mode = kList;
        page.status.clear();
        break;
    default: break;
    }
}

// A button or a key's action on the page (not a key pressed for a key setting).
void page_act(Page& page, Act act, Env& env, double now)
{
    if (act == kClose) {
        page.capture = false;
        page.close = true;
        return;
    }
    if (page.mods.empty()) {
        if (act == kBack)
            page.close = true;
        return;
    }
    page.mod = wrap_index(page.mod, static_cast<int>(page.mods.size()));
    if (page.mode == kLeave)
        leave_act(page, act, env);
    else if (page.mode == kWindow)
        window_act(page, act, env, now);
    else
        list_act(page, act, env);
}

// Whether holding `act` repeats it: up and down in the list and the window,
// left and right on a number.
bool repeats(const Page& page, Act act)
{
    if (page.mode == kLeave || page.capture)
        return false;
    if (act == kUp || act == kDown)
        return true;
    if ((act != kLeft && act != kRight) || page.mode != kWindow || page.on_buttons || page.mods.empty())
        return false;
    const ModRow& m = page.mods[static_cast<std::size_t>(wrap_index(page.mod, static_cast<int>(page.mods.size())))];
    return page.row >= 0 && page.row < static_cast<int>(m.rows.size()) &&
           m.rows[static_cast<std::size_t>(page.row)].kind == Row::kNumber;
}

bool is_modifier(uint32_t vk)
{
    switch (vk) {
    case VK_SHIFT: case VK_LSHIFT: case VK_RSHIFT:
    case VK_CONTROL: case VK_LCONTROL: case VK_RCONTROL:
    case VK_MENU: case VK_LMENU: case VK_RMENU:
        return true;
    default:
        return false;
    }
}

// A key pressed on the keyboard while the page waits for one; `held`: Ctrl,
// Shift and Alt held with it (VISE_KEY_MOD_*).
void page_key(Page& page, uint32_t vk, uint32_t held, Env& env)
{
    if (!page.capture || page.mode != kWindow || page.mods.empty())
        return;
    ModRow& m = page.mods[static_cast<std::size_t>(page.mod)];
    if (page.row < 0 || page.row >= static_cast<int>(m.rows.size()) ||
        m.rows[static_cast<std::size_t>(page.row)].kind != Row::kKey) {
        page.capture = false;
        return;
    }
    const Row& k = m.rows[static_cast<std::size_t>(page.row)];
    if (vk == VK_ESCAPE) {
        page.capture = false;
        say(page, k.label + " stays " + shown(k, env.layouts) + ".", kPlain);
        return;
    }
    // Ctrl, Shift or Alt alone: the key held with them is still to come.
    if (is_modifier(vk))
        return;
    if (bind(page, m, page.row, vk, held & (VISE_KEY_MOD_CTRL | VISE_KEY_MOD_SHIFT | VISE_KEY_MOD_ALT), env))
        page.capture = false;
}
