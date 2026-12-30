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
        if (r.style.all)
            return r.vk ? any_key_cap(r.vk, layouts) : says_no_key(r.text) ? std::string("None") : utf8(trim(r.text));
        if (r.vk) {
            return r.held                           ? combo_cap(r.vk, r.held, layouts)
                   : r.declared && !r.style.codes ? key_name(r.text, r.vk)
                                                  : key_cap(r.vk, layouts);
        }
        return trim(r.text).empty() || (r.style.codes && trim(r.text) == L"0") ? std::string("None") : utf8(trim(r.text));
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

// `text` (`m`'s settings file) with an empty line for each of `changes` it has
// none for, after its last line with a key of modsettings.ini: where the file
// ends with another [section] than theirs. (set_lines puts such a line at the
// end, where a mod may look for its keys in vain; 3.8.0.)
std::string beside_the_others(const std::string& text, const ModRow& m, const std::vector<Change>& changes)
{
    std::vector<std::wstring> there;       // the settings it has, lower case
    std::wstring section, of_keys;
    std::size_t after = std::string::npos;  // behind the last of these keys' lines
    for (std::size_t start = starts_with_bom(text) ? 3 : 0; start < text.size();) {
        auto end = text.find('\n', start);
        end = end == std::string::npos ? text.size() : end + 1;
        const std::wstring line = trim(line_text(text.substr(start, end - start)));
        start = end;
        if (line.empty() || line[0] == L';' || line[0] == L'#')
            continue;
        if (line[0] == L'[') {
            section = lower(section_name(line));
            continue;
        }
        const auto eq = line.find(L'=');
        if (eq == std::wstring::npos || eq == 0)
            continue;
        there.push_back(lower(trim(line.substr(0, eq))));
        if (std::any_of(m.declared.begin(), m.declared.end(),
                        [&](const KeyInfo& k) { return same_word(from_utf8(k.id), there.back()); })) {
            after = end;
            of_keys = section;
        }
    }
    if (after == std::string::npos || of_keys == section)
        return text;
    std::string added;
    for (const Change& c : changes) {
        if (!listed(there, lower(trim(from_utf8(c.id)))))
            added += c.id + "=" + (text.find("\r\n") != std::string::npos ? "\r\n" : "\n");
    }
    return text.substr(0, after) + added + text.substr(after);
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
        text = set_lines(beside_the_others(text, m, declared), declared);
    m.draft = text;
    for (const auto& [index, value] : values) {
        Row& r = m.rows[static_cast<std::size_t>(index)];
        r.text = value;
        note_edit(m, utf8(r.id), utf8(value));
    }
    return true;
}

// What of `held` (VISE_KEY_MOD_*) can be held with key row `r`'s key.
uint32_t held_for(const Row& r, uint32_t held)
{
    if (r.style.codes)
        return held_by_code(held, r.style.codes);
    return r.style.combos && !r.declared ? held : 0u;
}

// Those by name: "Ctrl, Shift or Alt"; empty: none.
std::string held_words(const Row& r)
{
    std::vector<std::string> names;
    for (const auto& [mod, name] : {std::pair<uint32_t, const char*>{VISE_KEY_MOD_CTRL, "Ctrl"},
                                    std::pair<uint32_t, const char*>{VISE_KEY_MOD_SHIFT, "Shift"},
                                    std::pair<uint32_t, const char*>{VISE_KEY_MOD_ALT, "Alt"}}) {
        if (held_for(r, mod))
            names.push_back(name);
    }
    std::string out;
    for (std::size_t i = 0; i < names.size(); ++i)
        out += (i == 0 ? "" : i + 1 == names.size() ? " or " : ", ") + names[i];
    return out;
}

// Whether `a` and `b` are one key for key row `r` (kept as numbers, a digit and
// its number pad key are two; 3.8.0).
bool one_key(const Row& r, uint32_t a, uint32_t b)
{
    return r.style.all ? same_any_key(a, b) : r.style.codes ? a != 0 && a == b : same_key(a, b);
}

// How a key of key row `r` is named, with what is held with it.
std::string cap_for(const Row& r, uint32_t vk, uint32_t held, const std::vector<HKL>& layouts)
{
    return r.style.all ? any_key_cap(vk, layouts) : combo_cap(vk, held, layouts);
}

// Whether key row `r` can't take `vk` (with `held`), as its mod says.
bool refuses(const Row& r, uint32_t vk, uint32_t held)
{
    return std::any_of(r.refuse.begin(), r.refuse.end(),
                       [&](const auto& k) { return one_key(r, k.first, vk) && k.second == held; });
}

// The way `vk` (with `held`) is written for key row `r`; empty: it can't be,
// and `why` says why.
std::wstring key_for(const Row& r, uint32_t vk, uint32_t held, const Env& env, std::string& why)
{
    if (r.style.all) {
        // Any key (3.9.0), VODKA's and VISE's own too: the page says so once it is taken (does_too).
        const std::wstring word = any_key_word(vk);
        if (word.empty())
            why = any_key_cap(vk, env.layouts) + " can't be a key here.";
        return word;
    }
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
    const bool by_code = r.style.codes.on;   // (3.8.0)
    if (ours.empty() && !(by_code && r.declared && vk == r.default_vk && held == r.default_held)) {
        const std::string game = controls_of(env.controls, vk);
        why = game.empty() ? cap + " can't be a mod's key." : cap + " is the game's " + game + " under VODKA.";
        return {};
    }
    if (by_code)
        return code_text(vk, held, r.style.codes);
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

// What a settings file has for a key row without a key.
std::wstring no_key(const Row& r)
{
    return r.style.all ? kNoKeyWord : r.style.codes ? L"0" : L"";
}

// Whether key row `r` has none.
bool keyless(const Row& r)
{
    return !r.vk && (r.style.all ? says_no_key(r.text) : trim(r.text) == no_key(r));
}

// What else a key does whatever mod has the game's keys (3.9.0): VODKA's
// first-person view, performance panel and settings, and VISE's own keys.
std::string does_too(uint32_t vk, const Env& env)
{
    if (vk == VK_F7 || vk == VK_F9 || vk == VK_F10)
        return " VODKA uses it too.";
    for (const auto& [key, what] : env.vise_keys) {
        if (key == vk)
            return " It " + what + " too.";
    }
    return vk == VK_INSERT ? " It opens VISE's menu too." : "";
}

// Other mods with the key `vk` (and `held`): " ModMee uses it too (Editor key)."
// (Not one that runs on its own: it isn't in this game.)
std::string others_with(const Page& page, const ModRow& m, uint32_t vk, uint32_t held)
{
    std::string out;
    if (m.kind == kOwnProgram)
        return out;
    for (const ModRow& o : page.mods) {
        if (&o == &m || o.key == m.key || !o.want_on || o.kind == kOwnProgram)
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

// The mod's own settings (by their labels) with that key as well, where one key
// may do several things (3.8.0): "Paint uses it too."
std::string use_it_too(const std::vector<std::string>& labels)
{
    if (labels.size() < 2)
        return labels.empty() ? std::string() : " " + labels[0] + " uses it too.";
    return " " + labels[0] + (labels.size() == 2 ? " and " : ", ") + labels[1] +
           (labels.size() == 2 ? std::string() : " and " + std::to_string(labels.size() - 2) + " more") + " use it too.";
}

// The heading row `index` of `m` stands under; -1: none.
int heading_of(const ModRow& m, int index)
{
    while (index >= 0 && m.rows[static_cast<std::size_t>(index)].kind != Row::kHeading)
        --index;
    return index;
}

// Sets key row `index` of `m` to `vk` (with `held`). False: refused (the
// page says why and still waits for a key).
bool bind(Page& page, ModRow& m, int index, uint32_t vk, uint32_t held, Env& env)
{
    Row& k = m.rows[static_cast<std::size_t>(index)];
    held = held_for(k, held);
    const std::string cap = cap_for(k, vk, held, env.layouts);
    std::string why;
    const std::wstring text = key_for(k, vk, held, env, why);
    if (text.empty()) {
        say(page, why + " Pick another key.", kWarn);
        return false;
    }
    if (k.style.codes && held == (VISE_KEY_MOD_CTRL | VISE_KEY_MOD_SHIFT | VISE_KEY_MOD_ALT)) {
        say(page, "Three keys together at most. Pick another key.", kWarn);
        return false;
    }
    if (refuses(k, vk, held)) {
        say(page, m.name + " can't use " + cap + " for " + k.label + ". Pick another key.", kWarn);
        return false;
    }
    // (Left Shift isn't Shift: the setting can be widened to both, 3.9.0.)
    if ((k.style.all ? k.vk == vk : one_key(k, k.vk, vk)) && k.held == held) {
        say(page, k.label + " is " + cap + " already.", kPlain);
        return true;
    }
    // A key another of the mod's keys has: that one takes this one's key. Where
    // one key may do several things (keys_shared=), both have it.
    int other = -1;
    std::vector<std::string> also, elsewhere;   // (those under its own heading first: they are what it is mixed up with)
    for (std::size_t j = 0; j < m.rows.size(); ++j) {
        const Row& o = m.rows[j];
        // (By their number codes modsettings.ini's keys and the file's others
        // are written alike, 3.8.0; where one key may do several things the
        // other's isn't written at all.)
        if (static_cast<int>(j) != index && o.kind == Row::kKey &&
            (m.keys_shared || o.declared == k.declared || k.style.codes) &&
            one_key(k, o.vk, vk) && o.held == held) {
            if (m.keys_shared) {
                (heading_of(m, static_cast<int>(j)) == heading_of(m, index) ? also : elsewhere).push_back(o.label);
                continue;
            }
            other = static_cast<int>(j);
            break;
        }
    }
    also.insert(also.end(), elsewhere.begin(), elsewhere.end());
    const uint32_t old_vk = k.vk, old_held = k.held;
    if (other >= 0) {
        const Row& o = m.rows[static_cast<std::size_t>(other)];
        const std::string why_not = !old_vk ? (o.needed ? " can't be without a key." : "")
                                    : refuses(o, old_vk, old_held)
                                        ? " can't use " + cap_for(o, old_vk, old_held, env.layouts) + " in its place."
                                        : "";
        if (!why_not.empty()) {
            say(page, cap + " is taken: " + o.label + why_not + " Pick another key.", kWarn);
            return false;
        }
    }
    std::wstring old_text = k.text;
    if (other >= 0 && old_vk) {
        std::string unused;
        const std::wstring again = key_for(m.rows[static_cast<std::size_t>(other)], old_vk, old_held, env, unused);
        if (!again.empty())
            old_text = again;
    }
    std::vector<std::pair<int, std::wstring>> values{{index, text}};
    if (other >= 0)
        values.emplace_back(other, old_vk ? old_text : no_key(m.rows[static_cast<std::size_t>(other)]));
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
    message += use_it_too(also);
    if (now.style.all)
        message += does_too(vk, env);   // (VODKA makes nothing of the keys once such a mod runs)
    else if (const std::string game = controls_of(env.controls, vk);
             !game.empty() && !held && !now.alone && m.kind != kOwnProgram)
        message += " The game also uses " + key_cap(vk, env.layouts) + " for " + game + " under VODKA.";
    message += others_with(page, m, vk, held);
    say(page, message, kGood);
    return true;
}

void give_default(Page& page, ModRow& m, int index, Env& env)
{
    Row& k = m.rows[static_cast<std::size_t>(index)];
    if (k.declared && !k.default_known) {
        say(page, k.label + " has no default here.", kPlain);
        return;
    }
    if (k.declared && trim(k.default_text) == no_key(k)) {
        // modsettings.ini's default= is empty: the key is none by default, so
        // Default takes the row's key away, as Restore default keys does (3.1.2).
        if (keyless(k)) {
            say(page, k.label + " already has its default: no key.", kPlain);
            return;
        }
        const std::vector<std::pair<int, std::wstring>> values{{index, no_key(k)}};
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
    if (k.vk == k.default_vk && k.held == k.default_held) {
        say(page, k.label + " has its default, " + k.default_cap + ", already.", kPlain);
        return;
    }
    bind(page, m, index, k.default_vk, k.default_held, env);
}

// Whether key row `r`'s file has a way to say that there is no key, as its mod's
// notes tell (3.9.0): not where the page only takes the file's numbers for codes.
bool says_none(const Row& r)
{
    return r.kind == Row::kKey && (r.style.all || (r.style.codes && r.style.codes.told));
}

// Whether key row `r` can go without a key at a press of Delete (3.9.0): its
// file has a way to say so, and its mod can do without.
bool can_clear(const Row& r)
{
    return says_none(r) && !r.needed;
}

// Takes key row `index`'s key away.
void clear_key(Page& page, ModRow& m, int index)
{
    Row& k = m.rows[static_cast<std::size_t>(index)];
    if (!says_none(k))
        return;
    if (k.needed || keyless(k)) {
        say(page, k.label + (k.needed ? " can't be without a key." : " has no key already."), kPlain);
        return;
    }
    std::string error;
    if (!save_rows(m, {{index, no_key(k)}}, error)) {
        say(page, "Couldn't change " + utf8(leaf(m.file)) + ": " + error + ".", kWarn);
        return;
    }
    Row& now = m.rows[static_cast<std::size_t>(index)];
    now.vk = 0;
    now.held = 0;
    say(page, now.label + " has no key now.", kGood);
}

// Every key modsettings.ini has a default for gets it. Another key setting
// that has one of these keys now takes the one that key's setting had, and if
// that is a default too, the one before that: no two end up with the same key.
// A setting that can't be without a key keeps it, if there is none to take.
// Where one key may do several things (keys_shared=) the others stay as they are.
void restore_defaults(Page& page, ModRow& m)
{
    const std::size_t n = m.rows.size();
    std::vector<std::pair<uint32_t, uint32_t>> was(n);   // each key with what is held with it
    std::vector<bool> back(n, false);                    // gets its default
    for (std::size_t i = 0; i < n; ++i) {
        const Row& r = m.rows[i];
        if (r.kind != Row::kKey)
            continue;
        was[i] = {r.vk, r.held};
        back[i] = r.declared && r.default_known;
    }
    auto keys = was;
    for (std::size_t i = 0; i < n; ++i) {
        if (back[i])
            keys[i] = {m.rows[i].default_vk, m.rows[i].default_held};
    }
    std::string all_but;
    for (std::size_t j = 0; j < n && !m.keys_shared; ++j) {
        const Row& o = m.rows[j];
        // (A key only the settings file has is written the way its notes say:
        // left alone, but among numbers, which are all written alike.)
        if (o.kind != Row::kKey || back[j] || !(o.declared || o.style.codes))
            continue;
        for (std::size_t step = 0; step < n && keys[j].first; ++step) {
            std::size_t i = 0;
            while (i < n && !(back[i] && one_key(o, keys[i].first, keys[j].first) && keys[i].second == keys[j].second))
                ++i;
            if (i == n)
                break;
            if (!was[i].first && o.needed) {
                all_but = ", all but " + m.rows[i].label + ": " + o.label + " can't be without " +
                          cap_for(o, keys[j].first, keys[j].second, page.layouts);
                back[i] = false;
                keys[i] = was[i];
                break;
            }
            keys[j] = was[i];
        }
    }
    std::vector<std::pair<int, std::wstring>> values;
    for (std::size_t i = 0; i < n; ++i) {
        if (back[i])
            values.emplace_back(static_cast<int>(i), m.rows[i].default_text);
    }
    const std::size_t count = values.size();
    for (std::size_t j = 0; j < n; ++j) {
        const Row& o = m.rows[j];
        if (o.kind == Row::kKey && !back[j] && keys[j] != was[j])
            values.emplace_back(static_cast<int>(j), !keys[j].first  ? no_key(o)
                                                     : o.style.all   ? any_key_word(keys[j].first)
                                                     : o.style.codes ? code_text(keys[j].first, keys[j].second, o.style.codes)
                                                                     : key_text(keys[j].first, page.layouts));
    }
    std::string error;
    if (!save_rows(m, values, error)) {
        say(page, "Couldn't change " + utf8(leaf(m.file)) + ": " + error + ".", kWarn);
        return;
    }
    for (const auto& [index, value] : values) {
        Row& r = m.rows[static_cast<std::size_t>(index)];
        r.vk = keys[static_cast<std::size_t>(index)].first;
        r.held = keys[static_cast<std::size_t>(index)].second;
    }
    say(page,
        !all_but.empty() ? "The keys of " + m.name + " are back to their defaults" + all_but + "."
        : count == 1     ? "The key of " + m.name + " is back to its default."
                         : "All " + std::to_string(count) + " keys of " + m.name + " are back to their defaults.",
        kGood);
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

// ------------------------------------------- a mod's own page (3.10.0) ----

// The settings the page's list shows: from row `from` on, before row `to`. All
// of the mod's; on a mod's own page those of one tab, the highlight's.
struct Span {
    int from = 0, to = 0;
};

bool in_span(const Span& s, int row)
{
    return row >= s.from && row < s.to;
}

Span shown_span(const Page& page, const ModRow& m)
{
    Span s{0, static_cast<int>(m.rows.size())};
    for (int i = 0; page.alone && i < s.to; ++i) {
        if (m.rows[static_cast<std::size_t>(i)].kind != Row::kHeading)
            continue;
        if (i > page.row)
            s.to = i;
        else
            s.from = i + 1;
    }
    return s;
}

// The next one of these up (-1) or down (+1) that can be highlighted, round
// their ends.
int next_shown(const ModRow& m, const Span& s, int from, int dir)
{
    const int n = s.to - s.from;
    for (int step = 1; step <= n; ++step) {
        const int i = s.from + wrap_index(from - s.from + dir * step, n);
        if (selectable(m.rows[static_cast<std::size_t>(i)]))
            return i;
    }
    return from;
}

// A tab of a mod's own page: a heading with settings under it, and the first of
// these. Settings before the first heading have a tab as well.
struct Part {
    std::string name;
    int row = 0;
};

std::vector<Part> parts_of(const ModRow& m)
{
    std::vector<Part> parts;
    std::string name = "General";
    bool taken = false;
    for (std::size_t i = 0; i < m.rows.size(); ++i) {
        const Row& r = m.rows[i];
        if (r.kind == Row::kHeading) {
            name = r.label;
            taken = false;
        } else if (!taken && selectable(r)) {
            parts.push_back({name, static_cast<int>(i)});
            taken = true;
        }
    }
    return parts;
}

// The tab that has row `row`: the last one that begins at it or before.
int part_at(const std::vector<Part>& parts, int row)
{
    int at = 0;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (parts[i].row <= row)
            at = static_cast<int>(i);
    }
    return at;
}

void show_part(Page& page, const Part& part)
{
    page.row = part.row;
    page.row_top = 0;   // (its first one once it is drawn)
    page.row_fit = -1;
    page.sure_row = -1;
    page.status.clear();
}

// On a page that saves by itself a setting that changes many others asks for a
// second press: there is no Cancel. `what`: what that press does.
bool sure(Page& page, const std::string& what, double now)
{
    if (!page.alone)
        return true;
    const double since = now - page.sure_at;
    const bool asked = page.sure_row == page.row && since >= 0.0 && since < 6.0;
    if (asked && since >= 0.4) {   // (a double click is one press)
        page.sure_row = -1;
        return true;
    }
    if (!asked) {
        page.sure_row = page.row;
        page.sure_at = now;
    }
    say(page, "Press it once more: " + what, kWarn);
    return false;
}

// The highlight on a setting there is: the rows were made anew.
void row_in_range(Page& page, const ModRow& m)
{
    page.row = std::clamp(page.row, 0, std::max(0, static_cast<int>(m.rows.size()) - 1));
    if (!m.rows.empty() && !selectable(m.rows[static_cast<std::size_t>(page.row)]))
        page.row = next_row(m, page.row, 1);
}

// Whether two rows are the same setting (or the same thing to do). A key of
// modsettings.ini can stand under another heading once the file has a line for it.
bool same_row(const Row& a, const Row& b)
{
    return a.kind == b.kind && a.declared == b.declared && same_word(a.id, b.id) &&
           (a.declared || same_word(a.section, b.section)) && (!a.id.empty() || a.label == b.label);
}

// The highlight on the setting it was on, `was`, after the rows were made anew.
void row_again(Page& page, const ModRow& m, const Row& was)
{
    if (page.row < 0 || page.row >= static_cast<int>(m.rows.size()) ||
        !same_row(m.rows[static_cast<std::size_t>(page.row)], was)) {
        const auto at = std::find_if(m.rows.begin(), m.rows.end(), [&](const Row& r) { return same_row(r, was); });
        if (at != m.rows.end())
            page.row = static_cast<int>(at - m.rows.begin());
    }
    row_in_range(page, m);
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
    row_in_range(page, m);
    say(page, page.alone ? "Everything here is as it was before the first change."
                         : utf8(leaf(m.file)) + " is as it was before the page changed it.", kGood);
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

// When what needs no restart takes effect, once saved: the game stands still
// while the pause menu is up, and hasn't loaded yet under the start menu.
const char* when_it_goes_on(bool start)
{
    return start ? "when the game has loaded" : "when you're back in the game";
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
    if (m.kind == kOwnProgram) {
        say(page, m.name + " runs on its own: there is nothing to turn on or off here.", kPlain);
        return;
    }
    if (m.files.empty()) {
        say(page, m.name + " has no file here to turn " + (on ? "on" : "off") + ": " + m.state + ".", kWarn);
        return;
    }
    m.want_on = on;
    // Turned and back: what of it isn't on or off as the mod is goes along (3.8.0).
    m.mend = on == m.on && !odd_file(m).empty();
    std::string message;
    if (m.mend)
        message = m.name + (on ? " turns on" : " turns off") + ", all of it, " +
                  (m.watched ? when_it_goes_on(page.start) : "when the game restarts") + ".";
    else if (m.want_on == m.on)
        message = m.name + (on ? " stays on." : " stays off.");
    else if (m.watched)
        message = m.name + (on ? " starts" : " stops") + " once saved, " + when_it_goes_on(page.start) + ".";
    else if (m.running == on)
        message = m.name + (on ? " is on again: the game still runs it." : " is off: the game isn't running it now.");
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

// What a change waits for, once saved, to take effect (3.7.2).
struct Waits {
    bool restart = false;   // for the game to start again
    bool maybe = false;     // that, perhaps: its mod's notes don't say
    bool game = false;      // only for the game to go on
    bool mod = false;       // for its mod to run: settings of a mod that is off, or isn't there
    bool own = false;       // for its mod to start again: one that runs on its own, beside the game (3.8.0)
};

// Whether two values of a setting are the same one.
bool same_value(const Row& r, const std::wstring& a, const std::wstring& b)
{
    if (same_word(trim(a), trim(b)))
        return true;
    return r.kind == Row::kNumber && is_number(trim(a)) && is_number(trim(b)) &&
           _wtof(trim(a).c_str()) == _wtof(trim(b).c_str());
}

// What the changes of `m` not saved yet wait for.
Waits waits_of(const ModRow& m)
{
    Waits w;
    // VISE starts and stops a script as its file comes and goes. Anything else
    // is loaded as the game starts: only turned back to what the game runs (or
    // doesn't) it needs no restart.
    if (toggle_changed(m))
        (m.watched || (m.running == m.want_on && !m.mend) ? w.game : w.restart) = true;
    if (!settings_changed(m))
        return w;
    if (m.kind == kOwnProgram) {
        w.own = true;       // whatever its notes say: it reads them as it starts
    } else if (m.files.empty() || !m.want_on) {
        w.mod = true;
    } else if (m.watched && !m.on) {
        w.game = true;      // a script turned on reads them as it starts
    } else if (!m.running) {
        w.restart = true;   // the mod reads them as it starts
    } else {
        bool any = false;
        for (const Row& r : m.rows) {
            const bool setting =
                r.kind == Row::kKey || r.kind == Row::kChoice || r.kind == Row::kNumber || r.kind == Row::kText;
            if (!setting || r.takes == Takes::kOnResume || same_value(r, r.text, r.saved))
                continue;
            any = true;
            // (Read as the game starts, and back to what it started with: the
            // game has it.)
            if (r.takes == Takes::kAtOnce || same_value(r, r.text, r.started))
                w.game = true;
            else
                (r.takes == Takes::kAtStart ? w.restart : w.maybe) = true;
        }
        w.game = w.game || !any;
    }
    return w;
}

// What all the changes not saved yet wait for.
Waits waits_of(const Page& page)
{
    Waits all;
    for (const ModRow& m : page.mods) {
        const Waits w = waits_of(m);
        all.restart = all.restart || w.restart;
        all.maybe = all.maybe || w.maybe;
        all.game = all.game || w.game;
        all.mod = all.mod || w.mod;
        all.own = all.own || w.own;
    }
    return all;
}

// Whether the changes not saved yet need the game restarted, as the page says
// it under the list and in the question on the way out: only when some do, and
// which mods' when others don't.
std::string restart_words(const Page& page)
{
    std::vector<std::string> need, own;
    bool maybe = false, others = false, only_mod = true, only_own = true;
    for (const ModRow& m : page.mods) {
        if (!changed(m))
            continue;
        const Waits w = waits_of(m);
        if (w.restart)
            need.push_back(m.name);
        else if (w.maybe)
            maybe = true;
        else
            others = true;
        only_mod = only_mod && w.mod && !w.game && !w.restart && !w.maybe;
        only_own = only_own && w.own;
        if (w.own)
            own.push_back(m.name);
    }
    const bool one = change_count(page) == 1;
    const std::string change = one ? "the change" : "the changes";
    if (need.empty() && !maybe) {
        if (only_own && own.size() == 1)
            return std::string(one ? "The change takes effect" : "The changes take effect") + " the next time " + own[0] +
                   " starts.";
        if (only_mod)
            return one ? "The change takes effect once the mod runs." : "The changes take effect once the mods run.";
        return "No game restart is needed for " + change + ".";
    }
    if (need.empty())
        return "A game restart may be required for " + (others ? "some of the changes" : change) + " to take effect.";
    if (!maybe && !others)
        return "A game restart is required for " + change + " to take effect.";
    const std::string names = and_list(need);
    if (maybe || names.size() > 40)   // (longer, it wouldn't fit)
        return "A game restart is required for some of the changes to take effect.";
    return "A game restart is required for the changes to " + names + ". The rest don't need one.";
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

// A settings file found changed since the page read it, once it stands still:
// somebody may be writing it right now.
std::optional<std::string> settled(const Env& env, const std::wstring& path, std::optional<std::string> text)
{
    for (int i = 0; i < 8; ++i) {
        Sleep(15);
        auto again = env.read(path);
        if (again == text)
            break;
        text = std::move(again);
    }
    return text;
}

// The mod's settings file as it is now (`now`) with what the page changed: it
// was written by somebody else since the page read it (3.8.0: a mod that runs
// on its own can do so at any time). What that one wrote stays.
std::string with_changes(const ModRow& m, const std::string& now)
{
    std::string text = now;
    std::vector<Change> declared;
    for (const Row& r : m.rows) {
        const bool setting =
            r.kind == Row::kKey || r.kind == Row::kChoice || r.kind == Row::kNumber || r.kind == Row::kText;
        if (!setting || r.text == r.saved)
            continue;
        if (r.declared)
            declared.push_back({utf8(r.id), utf8(r.text)});
        else if (auto changed_text = set_entry(text, r.section, r.id, r.text))
            text = std::move(*changed_text);
    }
    return declared.empty() ? text : set_lines(beside_the_others(text, m, declared), declared);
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
            auto now = env.read(m.file);
            if (!m.street && m.disk && now != m.disk)
                now = settled(env, m.file, std::move(now));
            if (now)
                keep_backup(env, m, *now);
            if (m.street)
                CreateDirectoryW(parent(m.file).c_str(), nullptr);
            const bool newer = !m.street && now && m.disk && *now != *m.disk;
            const std::string text = newer ? with_changes(m, *now) : *m.draft;
            if (env.write(m.file, text, &error)) {
                env.log(m.name + ": " + and_list(m.edits) + " saved in '" + utf8(m.file) + "'" +
                        (newer ? " (written meanwhile by somebody else: the rest is as that one left it)" : ""));
                if (m.street)
                    street_send(env, text);
                m.disk = text;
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
                const bool mended = std::exchange(m.mend, false);
                if (env.turned && !m.files.empty() && !listed(*env.turned, lower(m.files[0].on_path)))
                    env.turned->push_back(lower(m.files[0].on_path));
                m.turned = true;
                note_off(m, env);
                if (m.watched)
                    m.running = m.on;
                env.log(m.name + (m.on ? ": turned on" : ": turned off") +
                        (m.watched              ? " (VISE takes it when the game goes on)"
                         : mended            ? ", all of it (from the next start)"
                         : m.running == m.on ? " (as the game has it)"
                                             : " (from the next start)"));
            } else {
                env.log(m.name + ": couldn't turn it " + (m.want_on ? "on: " : "off: ") + error);
                failed.push_back(m.name + " (" + error + ")");
            }
        }
    }
    if (!failed.empty()) {
        say(page, "Couldn't save " + and_list(failed) + (page.alone ? ". It is tried again." : ". The rest is saved."),
            kWarn);
        return false;
    }
    return true;
}

// A mod's own page saves what was changed by itself (3.10.0): once the last
// change is a moment old (a number goes on changing while a key is held), or
// `at_once` (the page closes). A save that failed is tried again every few
// seconds. True: it saved.
constexpr double kSavesAfter = 0.4, kSavesAgain = 3.0;

bool save_itself(Page& page, Env& env, double now, bool at_once)
{
    if (!page.alone || page.mods.empty() || !settings_changed(page.mods[0])) {
        page.edited.reset();
        return false;
    }
    if (page.edited != page.mods[0].draft) {
        page.edited = page.mods[0].draft;
        page.edited_at = now;
    }
    if (!at_once && (page.capture || now - page.edited_at < kSavesAfter || now < page.save_next))
        return false;   // (not while it waits for a key either: the rows are made anew)
    const bool again = std::exchange(page.save_next, 0.0) > 0.0;
    const std::vector<Row>& rows = page.mods[0].rows;
    const Row was = page.row >= 0 && page.row < static_cast<int>(rows.size()) ? rows[static_cast<std::size_t>(page.row)] : Row{};
    if (!commit(page, env)) {
        page.save_next = now + kSavesAgain;
        return false;
    }
    page.edited.reset();
    row_again(page, page.mods[0], was);   // (by the file as it is now: somebody else may have written it meanwhile)
    if (again)
        say(page, "Saved.", kGood);
    return true;
}

// Drops what the page changed.
void drop_changes(Page& page, Env& env)
{
    for (ModRow& m : page.mods) {
        m.want_on = m.on;
        m.mend = false;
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
    bool on = true, want_on = true, mend = false;
    bool own = false;                   // what a mod's own page couldn't save as it closed: for that page too (3.10.0)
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
        p.mend = m.mend;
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
            m.mend = p.mend;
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

// The page has saved this mod's settings file by itself (a mod's own page,
// 3.10.0); it was `before`. What was kept of that mod goes on top of it now, but
// for the settings that page saved: there the newer change counts.
void follow_save(Pending& p, const ModRow& m, const std::optional<std::string>& before, const Env& env)
{
    if (p.key != m.key || !m.disk || !before || p.disk != before)
        return;
    if (p.draft) {
        ModRow was = m;
        was.disk = p.disk;
        was.draft = p.draft;
        was.edits = p.edits;
        build_rows(was, env);
        for (Row& r : was.rows) {
            const auto now = std::find_if(m.rows.begin(), m.rows.end(), [&](const Row& n) { return same_row(n, r); });
            if (r.text == r.saved || now == m.rows.end() || now->text == r.saved)
                continue;
            r.text = r.saved;
            const std::string head = utf8(r.id) + "=";
            p.edits.erase(std::remove_if(p.edits.begin(), p.edits.end(),
                                         [&](const std::string& e) { return e.compare(0, head.size(), head) == 0; }),
                          p.edits.end());
        }
        p.draft = with_changes(was, *m.disk);
        if (p.draft == m.disk)
            p.draft.reset();   // nothing of it is left
    }
    p.disk = m.disk;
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
        say(page, m.name + "'s settings are changed. They're saved when you leave the Mods page.", kGood);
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
    env.log(std::string("left with ") + (button == kLeaveRestart ? "Save & Restart: " : "Ok: ") + changes_words(page) +
            " " + restart_words(page));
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

// Whether the page waits for a key for a setting that takes any (3.9.0).
bool waits_for_any(const Page& page)
{
    if (!page.capture || page.mode != kWindow || page.mod < 0 || page.mod >= static_cast<int>(page.mods.size()))
        return false;
    const ModRow& m = page.mods[static_cast<std::size_t>(page.mod)];
    return page.row >= 0 && page.row < static_cast<int>(m.rows.size()) &&
           m.rows[static_cast<std::size_t>(page.row)].style.all;
}

// PgUp and PgDn among a mod's settings (3.9.0): to the first one under the
// heading before or after (up: first to the top of its own), and the list shows
// that heading first. Without headings: eight settings on. On a mod's own page:
// the tab before or after, round the ends.
void part_row(Page& page, const ModRow& m, int dir)
{
    if (const auto parts = page.alone ? parts_of(m) : std::vector<Part>{}; parts.size() > 1) {
        show_part(page, parts[static_cast<std::size_t>(
                            wrap_index(part_at(parts, page.row) + dir, static_cast<int>(parts.size())))]);
        return;
    }
    int at = -1;
    bool any = false;
    for (int i = 0; i < static_cast<int>(m.rows.size()); ++i) {
        if (m.rows[static_cast<std::size_t>(i)].kind != Row::kHeading)
            continue;
        any = true;
        if (dir > 0 ? at < 0 && i > page.row : next_row(m, i, 1) < page.row)
            at = i;
    }
    if (at >= 0) {
        page.row = next_row(m, at, 1);
        page.row_top = at;
        page.row_fit = page.row;
        return;
    }
    for (int i = 0; i < (any ? static_cast<int>(m.rows.size()) : 8); ++i) {
        if (page.row == (dir > 0 ? last_row(m) : first_row(m)))
            break;
        page.row = next_row(m, page.row, dir);
    }
}

// The key that ends the wait for a new one, as the page names it: Back, or Esc
// where the game gets no keys meanwhile (Back's can be the new key there; 3.9.0).
const std::string& stays_key(const Page& page)
{
    static const std::string esc = "Esc";
    return page.keeps_keys ? esc : page.back_key;
}

void window_act(Page& page, Act act, Env& env, double now)
{
    ModRow& m = page.mods[static_cast<std::size_t>(page.mod)];
    if (page.capture) {
        const Row& k = m.rows[static_cast<std::size_t>(page.row)];
        if (act == kBack) {
            page.capture = false;
            say(page, k.label + " stays " + shown(k, env.layouts) + ".", kPlain);
        } else {
            say(page, "Press a key on the keyboard for " + k.label + ". " + stays_key(page) +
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
        case kPartUp:
            page.on_buttons = false;
            part_row(page, m, -1);
            break;
        default: break;
        }
        return;
    }
    page.status.clear();
    page.row = std::clamp(page.row, 0, static_cast<int>(m.rows.size()) - 1);
    if (!selectable(m.rows[static_cast<std::size_t>(page.row)]))
        page.row = next_row(m, page.row, 1);
    const Row& r = m.rows[static_cast<std::size_t>(page.row)];
    if (act != kAccept)
        page.sure_row = -1;
    if (page.alone && (act == kUp || act == kDown)) {
        page.row = next_shown(m, shown_span(page, m), page.row, act == kUp ? -1 : 1);
        return;
    }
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
        if (page.alone) {
            page.close = true;
        } else if (window_changed(page)) {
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
            page.esc_at = -1.0;
            page.held_alone = 0;
            page.wait_front = false;
            if (r.style.all) {
                // (In the pause menu Esc closes everything, unless the mod with the game's keys keeps it from the game.)
                say(page, "Press a key or a mouse button for " + r.label + ", or turn the wheel. " +
                              stays_key(page) + (page.keeps_keys ? " cancels; hold it to pick Esc." : " cancels."), kPlain);
            } else {
                const std::string with = held_words(r);
                say(page, "Press a key for " + r.label + (with.empty() ? "" : ", alone or with " + with) + ". " +
                              stays_key(page) + " cancels.", kPlain);
            }
            break;
        case Row::kChoice: change(page, m, page.row, 1, env); break;
        case Row::kNumber: say(page, "Left and right change " + r.label + ".", kPlain); break;
        case Row::kText:
            say(page, "The page can't type text: " + r.label + " can be changed in " + utf8(leaf(m.file)) + ".",
                kPlain);
            break;
        case Row::kDefaults:
            if (sure(page, "all keys, in every tab, go back to their defaults.", now))
                restore_defaults(page, m);
            break;
        case Row::kUndo:
            if (sure(page, "everything here goes back to how it was before the first change.", now))
                undo(page, m, env);
            break;
        case Row::kAction: do_action(page, m, r, env); break;
        default: break;
        }
        break;
    case kExtra:
        if (r.kind == Row::kKey)
            give_default(page, m, page.row, env);
        break;
    case kClear: clear_key(page, m, page.row); break;
    case kPartUp:
    case kPartDown: part_row(page, m, act == kPartDown ? 1 : -1); break;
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

// The page has only just opened: a second click, or Enter, right after the one
// that opened it (a double click) isn't for what lies there now (3.10.0).
constexpr double kDoubleClick = 0.5;
bool just_opened(const Page& page, double now)
{
    return now - page.opened_at < kDoubleClick;
}

// A button or a key's action on the page (not a key pressed for a key setting).
void page_act(Page& page, Act act, Env& env, double now)
{
    if (page.alone && act == kAccept && just_opened(page, now))
        return;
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
    if (act == kUp || act == kDown || act == kPartUp || act == kPartDown)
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

// Ctrl, Shift and Alt held with a key (VISE_KEY_MOD_*) but for the key itself:
// Windows counts Ctrl as held from its own press on, and a mod can have it for a
// button of the menus (3.9.0).
uint32_t held_with(uint32_t vk, uint32_t held)
{
    switch (plain_vk(vk)) {
    case VK_SHIFT: return held & ~static_cast<uint32_t>(VISE_KEY_MOD_SHIFT);
    case VK_CONTROL: return held & ~static_cast<uint32_t>(VISE_KEY_MOD_CTRL);
    case VK_MENU: return held & ~static_cast<uint32_t>(VISE_KEY_MOD_ALT);
    default: return held;
    }
}

// A key pressed on the keyboard while the page waits for one; `held`: Ctrl,
// Shift and Alt held with it (VISE_KEY_MOD_*).
void page_key(Page& page, uint32_t vk, uint32_t held, Env& env)
{
    if (!page.capture || page.mode != kWindow || page.mods.empty())
        return;
    page.held_alone = 0;
    ModRow& m = page.mods[static_cast<std::size_t>(page.mod)];
    if (page.row < 0 || page.row >= static_cast<int>(m.rows.size()) ||
        m.rows[static_cast<std::size_t>(page.row)].kind != Row::kKey) {
        page.capture = false;
        return;
    }
    const Row& k = m.rows[static_cast<std::size_t>(page.row)];
    if (k.style.all) {
        // Any key (3.9.0), Shift, Ctrl and Alt by themselves (either side: one key).
        if (bind(page, m, page.row, plain_vk(vk), 0, env))
            page.capture = false;
        return;
    }
    if (vk == VK_ESCAPE || vk == VK_BACK) {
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

// Whether a press of one of the page's own keys ends the wait for a new one:
// Menu and Back do; but a Back key that a mod can have is the new key itself
// (R, which VODKA has for B beside Backspace), and Ctrl, Shift and Alt may be
// held for the key still to come (3.8.0). So is a Menu key (P) where the game
// gets no keys meanwhile (keeps_keys; 3.9.0). Where any key will do only
// Backspace ends it, and with keeps_keys nothing here: Esc, wait_key says how.
bool stops_wait(const Page& page, uint32_t vk, Act act)
{
    if (act != kBack && (act != kClose || !page.keeps_keys))
        return act == kClose;
    if (waits_for_any(page))
        return !page.keeps_keys && (vk == VK_BACK || vk == VK_ESCAPE);
    return !is_modifier(vk) && key_text(vk, page.layouts).empty();
}

// How long Esc has to be held to be the new key itself (3.9.0).
constexpr double kEscHeld = 0.6;

// The keyboard while the page waits for a key: `vk` went down (`repeat`: again,
// held) or up, with `held` held with it; `act`: what it does on the page
// otherwise (less than 0: nothing). Where any key will do and the game gets
// none, Esc let go at once cancels, and held it is the new key (3.9.0). Shift,
// Ctrl and Alt are it once they are let go, with no other key between: Alt may be
// the beginning of Alt+Tab.
void wait_key(Page& page, uint32_t vk, uint32_t held, bool down, bool repeat, int act, Env& env, double now)
{
    const bool any = waits_for_any(page);
    if (any && page.keeps_keys && vk == VK_ESCAPE) {
        if (down && !repeat)
            page.esc_at = now;
        if (page.esc_at < 0.0 || (down && now - page.esc_at < kEscHeld))
            return;
        const bool pick = now - page.esc_at >= kEscHeld;
        page.esc_at = -1.0;
        if (pick)
            page_key(page, vk, 0, env);
        else
            page_act(page, kBack, env, now);
        return;
    }
    const uint32_t alone = plain_vk(vk);
    if (any && !down && is_modifier(vk) && page.held_alone == alone) {
        page_key(page, alone, 0, env);
        return;
    }
    if (!down || repeat)
        return;
    if (any && alone == VK_CONTROL && env.alt_gr && env.alt_gr())
        return;   // AltGr: its Alt comes next
    if (act >= 0 && stops_wait(page, alone, static_cast<Act>(act)))
        page_act(page, page.keeps_keys ? kBack : static_cast<Act>(act), env, now);
    else if (any && is_modifier(vk))
        page.held_alone = alone;
    else
        page_key(page, vk, held, env);
}

// The player goes to another window (Alt+Tab, a click beside the game) while the
// page waits for a key that can be any: the wait is over, or the click that comes
// back would be the new key. `front`: the game's window is in front now (3.9.0).
void wait_in_front(Page& page, bool front, Env& env, double now)
{
    if (!waits_for_any(page))
        return;
    if (front) {
        page.wait_front = true;
    } else if (page.wait_front) {
        page.wait_front = false;
        page_act(page, kBack, env, now);
    }
}

// The mouse while the page waits for a key that can be any (3.9.0): a button
// (its key code) or a notch of the wheel is the new key. Not the second click
// of a double click on the setting, nor a wheel that still turns.
void wait_mouse(Page& page, uint32_t vk, Env& env, double now)
{
    if (!waits_for_any(page))
        return;
    if (vk == kWheelUp || vk == kWheelDown) {
        const bool still = now - page.wheel_at < 0.3;
        page.wheel_at = now;
        if (still)
            return;
    } else if ((vk == VK_LBUTTON || vk == VK_RBUTTON) && now - page.click_at < 0.5) {
        return;
    }
    page_key(page, vk, 0, env);
    page.wheel_spent = (vk == kWheelUp || vk == kWheelDown) && !page.capture;
}

// The wheel turned while the page doesn't wait for a key: false while that is
// still the turn that was picked as one (it moves nothing; 3.9.0).
bool wheel_moves(Page& page, double now)
{
    page.wheel_spent = page.wheel_spent && now - page.wheel_at < 0.3;
    page.wheel_at = now;
    return !page.wheel_spent;
}
