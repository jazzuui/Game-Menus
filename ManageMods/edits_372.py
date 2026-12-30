# Manage Mods 3.7.2: edits run by splice.py after edits_371.py, in R (the
# settings files' reader, 2.1.0's) and T (its tests).
# When the mod takes a change is told for each setting: from its own notes,
# else from what the file says of all its settings or of its section's.
R = edit(R, '''struct Entry {
    std::wstring section;              // its [section], as written ("" before any)
    std::wstring key;                  // as written
    std::wstring value;                // without quotes round it or a comment after it
    std::vector<std::wstring> notes;   // its own notes
    std::wstring block;                // all the notes it shares, as one paragraph
};

struct IniFile {
    std::vector<Entry> entries;
    std::wstring comments;             // all its notes, lower case
};
''', '''struct Entry {
    std::wstring section;              // its [section], as written ("" before any)
    std::wstring key;                  // as written
    std::wstring value;                // without quotes round it or a comment after it
    std::vector<std::wstring> notes;   // its own notes
    std::wstring block;                // all the notes it shares, as one paragraph
    Takes takes = Takes::kUnknown;     // when its mod takes a change of it, as the notes say (3.7.2)
};

struct IniFile {
    std::vector<Entry> entries;
};

// ------------------------------- when a change counts, as notes say (3.7.2) ----
//
// "Read again whenever it changes (no restart needed)", "a change counts as
// soon as the file is saved": at once. "Change a value, save, and restart the
// game", "read at game start": when the game starts again. What the page says
// of a restart comes from this, so words that only look the part don't count:
// a setting that restarts a race, a weapon that reloads, a car that explodes
// at once. Notes that say both, or neither: it isn't known.

struct Said {
    bool once = false;    // the mod takes a change at once
    bool start = false;   // it takes it when the game starts
};

// The words of `text` in lower case, "." between sentences and "," for the
// other marks between words.
std::vector<std::wstring> note_words(const std::wstring& text)
{
    std::vector<std::wstring> out;
    std::wstring word;
    const auto end_word = [&] {
        if (!word.empty())
            out.push_back(std::move(word));
        word.clear();
    };
    const std::wstring low = lower(text);
    for (std::size_t i = 0; i < low.size(); ++i) {
        const wchar_t c = low[i] == L'\\x2019' ? L'\\'' : low[i];
        const bool dot_inside = c == L'.' && !word.empty() && i + 1 < low.size() && iswalnum(low[i + 1]);   // 0.64, x.ini
        if (iswalnum(c) || c == L'\\'' || c == L'-' || c == L'_' || dot_inside) {
            word += c;
            continue;
        }
        end_word();
        if (c == L'.' || c == L'!' || c == L'?' || c == L';')
            out.push_back(L".");
        else if (c != L' ' && c != L'\\t' && c != L'\\r' && c != L'\\n')
            out.push_back(L",");
    }
    end_word();
    return out;
}

bool one_of(const std::wstring& word, std::initializer_list<const wchar_t*> list)
{
    return std::any_of(list.begin(), list.end(), [&](const wchar_t* w) { return word == w; });
}

// Whether the restart at `at` is one that isn't needed: "no restart", "without
// having to restart the game", "a restart is not required". Not "nothing
// changes until a restart": only words that belong to the need may stand
// between the two.
bool no_restart(const std::vector<std::wstring>& w, std::size_t at)
{
    bool need = false;
    for (std::size_t i = at; i-- > 0;) {
        if (one_of(w[i], {L"no", L"without", L"needn't"}))
            return true;
        if (one_of(w[i], {L"not", L"never", L"don't", L"doesn't", L"won't"}) && need)
            return true;   // (not "do not restart the game while it saves")
        const bool of_need = one_of(w[i], {L"need", L"needs", L"needed", L"needing", L"require", L"requires",
                                           L"requiring", L"have", L"having"});
        need = need || of_need;
        if (!of_need && !one_of(w[i], {L"a", L"an", L"any", L"the", L"game", L"full", L"to", L"for"}))
            break;
    }
    for (std::size_t i = at + 1; i < w.size(); ++i) {
        if (one_of(w[i], {L"not", L"isn't", L"unnecessary", L"never"}))
            return i + 1 >= w.size() || !one_of(w[i + 1], {L"enough", L"until"});
        if (!one_of(w[i], {L"of", L"the", L"game", L"is"}))
            break;
    }
    return false;
}

// What the notes `text` say of when the mod takes a change.
Said said_of(const std::wstring& text)
{
    Said said;
    const std::vector<std::wstring> all = note_words(text);
    for (std::size_t from = 0; from < all.size();) {
        std::size_t to = from;
        while (to < all.size() && all[to] != L".")
            ++to;
        const std::vector<std::wstring> w(all.begin() + static_cast<std::ptrdiff_t>(from),
                                          all.begin() + static_cast<std::ptrdiff_t>(to));
        from = to + 1;
        // The sentence's words with a blank round each, and the phrases in it.
        std::wstring line = L" ";
        for (const std::wstring& word : w)
            line += word + L" ";
        const auto any = [&line](std::initializer_list<const wchar_t*> phrases) {
            return std::any_of(phrases.begin(), phrases.end(),
                               [&](const wchar_t* p) { return has(line, std::wstring(L" ") + p + L" "); });
        };
        // It speaks of changing or saving the settings, not of what one does.
        const bool of_change =
            any({L"this file", L"the file", L"a change", L"any change", L"each change", L"every change", L"changes are",
                 L"changes take", L"changes apply", L"changes count", L"changes work", L"changes here", L"changing this",
                 L"changing it", L"change this", L"change it", L"edits", L"this setting", L"this value", L"the settings",
                 L"settings are", L"all settings", L"new value", L"takes effect", L"take effect", L"whenever it changes",
                 L"when it changes", L"when it is saved", L"once saved", L"when saved"});
        // ("Changes are not applied at once", "this file is never read again".)
        const bool denied = any({L"not", L"never", L"don't", L"doesn't", L"isn't", L"aren't", L"won't", L"can't",
                                 L"cannot"});
        bool once = false;
        for (std::size_t i = 0; i < w.size(); ++i) {
            if (one_of(w[i], {L"restart", L"restarts", L"restarted", L"restarting", L"relaunch", L"relaunched",
                              L"relaunching"})) {
                // The game's, not a race's ("restarts the race").
                if (i + 2 < w.size() && one_of(w[i + 1], {L"the", L"a", L"an", L"your", L"this", L"that", L"each"}) &&
                    !one_of(w[i + 2], {L"game", L"title", L"port", L"runner", L"launcher", L"app", L"program", L"client",
                                       L"gta", L"gtavi", L"larp", L"vodka", L"victory", L"darner", L"vise"}))
                    continue;
                (no_restart(w, i) ? said.once : said.start) = true;
            }
            // "Read again whenever it changes", "reads this file again".
            if (one_of(w[i], {L"read", L"reads"})) {
                for (std::size_t j = i + 1; j < w.size() && j <= i + 4 && w[j] != L","; ++j)
                    once = once || (w[j] == L"again" && (j == i + 1 || of_change));
            }
        }
        if (any({L"re-read", L"reread", L"re-reads", L"rereads", L"hot reload", L"hot-reload", L"hot reloaded",
                 L"hot-reloaded", L"live reload", L"live-reload"}))
            once = true;
        if (any({L"reload", L"reloads", L"reloaded"}) && (of_change || any({L"settings", L"config", L"ini", L"toml"})))
            once = true;
        if (of_change &&
            any({L"at once", L"immediately", L"instantly", L"right away", L"straight away", L"on the fly",
                 L"in real time", L"as soon as", L"while you play", L"while playing", L"while you're playing",
                 L"while the game runs", L"while the game is running", L"within seconds", L"within a few seconds",
                 L"within a second"}))
            once = true;
        said.once = said.once || (once && !denied);
        if (any({L"at game start", L"at the game's start", L"at the start of the game", L"at start", L"at startup",
                 L"at start-up", L"at launch", L"on start", L"on startup", L"on start-up", L"on launch",
                 L"on game start", L"when the game starts", L"when the game is started", L"when the game launches",
                 L"next start", L"next launch", L"next time the game", L"next time you start", L"game starts again",
                 L"read once", L"loaded once"}))
            said.start = true;
    }
    return said;
}

// When a mod takes a change, as these notes say.
Takes takes_of(const std::wstring& notes)
{
    const Said said = said_of(notes);
    return said.once == said.start ? Takes::kUnknown : said.once ? Takes::kAtOnce : Takes::kAtStart;
}
''')
R = edit(R, '''    std::vector<Block> blocks;
    std::vector<std::wstring> lines;    // notes since a blank line, a [section] or an entry
    std::wstring section;
''', '''    std::vector<Block> blocks;
    std::vector<std::wstring> lines;    // notes since a blank line, a [section] or an entry
    // The notes that are no setting's (3.7.2), by [section] (lower case; ""
    // before any): what they say of when a change counts goes for all the
    // settings there, and what the ones before any [section] say for the file.
    std::map<std::wstring, std::vector<std::wstring>> loose;
    const auto let_go = [&](const std::wstring& at) {
        if (lines.empty())
            return;
        auto& to = loose[lower(at)];
        for (std::wstring& note : lines)
            to.push_back(std::move(note));
        to.push_back(L".");   // two blocks are never one sentence
        lines.clear();
    };
    bool noted = false;                 // a setting was seen, or notes above one were let go
    bool top = false;                   // the first block is the file's first notes, right above its first setting
    std::wstring section;
''')
R = edit(R, '''        if (line.empty()) {
            lines.clear();
            after_entry = false;
            shared = -1;
            continue;
        }
''', '''        if (line.empty()) {
            noted = noted || !lines.empty();
            let_go(section);
            after_entry = false;
            shared = -1;
            continue;
        }
''')
R = edit(R, '''            ini.comments += lower(note) + L"\\n";
            if (is_aside(note))
                lines.clear();
            else if (!note.empty() && (own_name.empty() || !has(lower(note), own_name)))
                lines.push_back(note);
''', '''            if (is_aside(note))
                lines.clear();
            else if (!note.empty() && (own_name.empty() || !has(lower(note), own_name)))
                lines.push_back(note);
            else if (!note.empty())
                loose[lower(section)].push_back(note + L".");   // the file's title
''')
R = edit(R, '''        if (line[0] == L'[') {
            section = section_name(line);
            lines.clear();
            after_entry = false;
''', '''        if (line[0] == L'[') {
            section = section_name(line);
            // Right above the first [section], the file's first notes are about
            // the file; further down, notes there are the section's.
            const bool title = !noted;
            noted = noted || !lines.empty();
            let_go(title ? std::wstring() : section);
            after_entry = false;
''')
R = edit(R, '''        const std::size_t index = ini.entries.size();
        if (!lines.empty()) {
            blocks.push_back({lines, {index}});
''', '''        const std::size_t index = ini.entries.size();
        top = top || (!noted && !lines.empty());
        noted = true;
        if (!lines.empty()) {
            blocks.push_back({lines, {index}});
''')
R = edit(R, '''        after_entry = true;
        ini.entries.push_back(std::move(e));
    }
    for (const Block& b : blocks) {
''', '''        after_entry = true;
        ini.entries.push_back(std::move(e));
    }
    let_go(section);
    for (const Block& b : blocks) {
''')
R = edit(R, '''            e.notes = notes_of(b.lines, anchors, k);
            e.block = all;
        }
    }
    return ini;
}
''', '''            e.notes = notes_of(b.lines, anchors, k);
            e.block = all;
        }
        // Each setting with a part of its own: what comes before the first is no
        // setting's ("X: settings, read at game start." above "aspect: ...").
        std::vector<bool> own(keys.size(), false);
        for (const Anchor& a : anchors)
            own[a.key] = true;
        if (std::all_of(own.begin(), own.end(), [](bool o) { return o; })) {
            auto& to = loose[lower(ini.entries[b.entries[0]].section)];
            for (std::wstring& note : notes_of(b.lines, anchors, keys.size()))
                to.push_back(std::move(note));
            to.push_back(L".");
        }
    }
    // When a change of each counts (3.7.2): its own notes say, else the notes of
    // no setting in its [section], else the ones before any [section]. A file
    // whose first notes stand right above its first setting may mean all of it
    // by a restart they ask for.
    std::map<std::wstring, Said> said;
    for (const auto& [at, notes] : loose)
        said[at] = said_of(paragraph(notes));
    if (top && !said[L""].once && !said[L""].start) {
        const Said first = said_of(paragraph(ini.entries[blocks[0].entries[0]].notes));
        said[L""].start = first.start && !first.once;
    }
    for (Entry& e : ini.entries) {
        Said s = said_of(paragraph(e.notes));
        for (const std::wstring& at : {lower(e.section), std::wstring()}) {
            if (!s.once && !s.start)
                s = said[at];
        }
        e.takes = s.once == s.start ? Takes::kUnknown : s.once ? Takes::kAtOnce : Takes::kAtStart;
    }
    return ini;
}
''')
R = edit(R, '''// When a mod takes a change, as its notes say: "no restart needed", "read
// again", "reload" (at once); "restart the game", "read at game start" (when
// it starts again).
Takes takes_of(const std::wstring& comments)
{
    for (const wchar_t* at_once : {L"no restart", L"read again", L"reload", L"at once", L"without restart",
                                   L"while playing", L"while you play"}) {
        if (has(comments, at_once))
            return Takes::kAtOnce;
    }
    for (const wchar_t* at_start : {L"restart", L"at game start", L"at start", L"when the game starts", L"next start",
                                    L"game starts again"}) {
        if (has(comments, at_start))
            return Takes::kAtStart;
    }
    return Takes::kUnknown;
}

''', '')
R = edit(R, '''    r.text = e.value;
    r.label = label_of(e.key);
    r.notes = e.notes;
''', '''    r.text = e.value;
    r.label = label_of(e.key);
    r.notes = e.notes;
    r.takes = e.takes;
''')

# The tests of it, and the scan's print: when each setting counts.
T = edit(T, '''        check(takes_of(weather.comments) == Takes::kAtStart && takes_of(read_ini(kToasts).comments) == Takes::kUnknown,
              "when a mod takes a change: restart, or not said");
''', '''        check(std::all_of(weather.entries.begin(), weather.entries.end(),
                          [](const Entry& e) { return e.takes == Takes::kAtStart; }) &&
                  std::all_of(toasts.entries.begin(), toasts.entries.end(),
                              [](const Entry& e) { return e.takes == Takes::kUnknown; }),
              "when a mod takes a change: the file's first notes ask for a restart, or nothing says");
''')
T = edit(T, '''        check(takes_of(editor.comments) == Takes::kAtOnce, "read again: at once");
''', '''        check(std::all_of(editor.entries.begin(), editor.entries.end(),
                          [](const Entry& e) { return e.takes == Takes::kAtOnce; }),
              "the file's title says it is read again: at once, each setting");
''')
T = edit(T, '''        std::printf("\\n== %s %s | %s | %s | %s | %s | file %s | takes %d | why %s\\n", m.name.c_str(),
''', '''        std::printf("\\n== %s %s | %s | %s | %s | %s | file %s | why %s\\n", m.name.c_str(),
''')
T = edit(T, '''                    static_cast<int>(m.takes), m.why.c_str());
''', '''                    m.why.c_str());
''')
T = edit(T, '''            std::printf("   %-8s %-24s = %-18s %s\\n            %s\\n", kind_name(r.kind), r.label.c_str(),
                        shown(r, env.layouts).c_str(), extra.c_str(), r.about.c_str());
''', '''            const char* counts = r.kind != Row::kKey && r.kind != Row::kChoice && r.kind != Row::kNumber ? ""
                                 : r.takes == Takes::kAtOnce   ? " (counts at once)"
                                 : r.takes == Takes::kAtStart  ? " (counts at the next start)"
                                 : r.takes == Takes::kOnResume ? " (counts when the game goes on)"
                                                               : " (not known when it counts)";
            std::printf("   %-8s %-24s = %-18s %s%s\\n            %s\\n", kind_name(r.kind), r.label.c_str(),
                        shown(r, env.layouts).c_str(), extra.c_str(), counts, r.about.c_str());
''')
