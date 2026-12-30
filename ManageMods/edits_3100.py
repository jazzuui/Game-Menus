# Manage Mods 3.10.0: edits run by splice.py after edits_390.py, in J (the
# plugin): a mod's own line in the pause menu, above Manage Mods, and its page.

J = edit(J, '''    vise_handle_t entry{};
    vise_handle_t key_handle{};
''', '''    vise_handle_t entry{};
    vise_handle_t line_entry{};         // a mod's own line above it (3.10.0) ...
    OwnLine line;                       // ... whose it is and what it says; set before the line is there
    vise_handle_t page_entry{};         // the one of the two the page was opened by
    vise_handle_t key_handle{};
''')
J = edit(J, '''    std::atomic<bool> row_pending{false};   // the row waits for the first script tick
''', '''    std::atomic<bool> have_line{false};     // a mod has its own line
    std::string row_label = kRowLabel, quit_label = kQuitLabel;   // the two rows' names in the pause menu
    std::atomic<bool> row_pending{false};   // the row waits for the first script tick
    int icon_tries = 0;                 // script ticks left to step in for the rows without icons (3.10.0)
''')

# Whether the mod of a folder of the mods folder runs: for its keys, and for its own line.
J = edit(J, '''// The keys that work the game: VODKA's, or those of a mod in its place while it
// runs (`files`: loaded_files) (3.9.0).
''', '''// Whether the mod of the mods folder's folder `folder` (its name) runs: a file of
// that name is loaded from there or from the plugins folder (`files`: loaded_files).
bool folder_runs(const std::vector<std::wstring>& files, const std::wstring& root, const std::wstring& folder)
{
    const std::wstring mods = leaf(path_key(root));   // (the folder's name: is_loaded has why)
    const std::wstring key = match_name(folder);
    return std::any_of(files.begin(), files.end(), [&](const std::wstring& f) {
        const std::wstring where = leaf(parent(f));
        return (where == mods || where == L"mods" || where == L"plugins") && match_name(stem_of(leaf(f))) == key;
    });
}

// The keys that work the game: VODKA's, or those of a mod in its place while it
// runs (`files`: loaded_files) (3.9.0).
''')
J = edit(J, '''    const std::wstring mods = leaf(path_key(root));   // (the folder's name: is_loaded has why)
    ModControls own = mod_controls(root, env, [&](const std::wstring& folder) {
        const std::wstring key = match_name(folder);
        return std::any_of(files.begin(), files.end(), [&](const std::wstring& f) {
            const std::wstring where = leaf(parent(f));
            return (where == mods || where == L"mods" || where == L"plugins") && match_name(stem_of(leaf(f))) == key;
        });
    });
''', '''    ModControls own =
        mod_controls(root, env, [&](const std::wstring& folder) { return folder_runs(files, root, folder); });
''')

# ---- closing ----
J = edit(J, '''void start_close(Plugin& p)
{
    p.open = false;
    p.closing = true;
    p.let_go_at = 0.0;
    p.events.clear();
    p.pending = pending_of(p.page);
''', '''// A mod's own page saves by itself (3.10.0). True: it did.
bool save_own(Plugin& p, double now, bool at_once)
{
    const std::optional<std::string> before =
        p.pending.empty() || p.page.mods.empty() ? std::nullopt : p.page.mods[0].disk;
    if (!save_itself(p.page, p.env, now, at_once))
        return false;
    for (Pending& kept : p.pending)
        follow_save(kept, p.page.mods[0], before, p.env);
    p.pending.erase(std::remove_if(p.pending.begin(), p.pending.end(),
                                   [](const Pending& k) { return !k.draft && k.on == k.want_on && !k.mend; }),
                    p.pending.end());
    return true;
}

// What the page changed and didn't save, for the next time it opens. A mod's own
// page leaves what the list's kept (3.10.0).
void keep_pending(Plugin& p)
{
    std::vector<Pending> left = pending_of(p.page);
    for (Pending& n : left)
        n.own = p.page.alone;
    if (p.page.alone) {
        for (Pending& before : p.pending) {
            if (std::none_of(left.begin(), left.end(), [&](const Pending& n) { return n.key == before.key; }))
                left.push_back(std::move(before));
        }
    }
    p.pending = std::move(left);
}

void start_close(Plugin& p)
{
    p.open = false;
    p.closing = true;
    p.let_go_at = 0.0;
    p.events.clear();
    keep_pending(p);
''')
J = edit(J, '''    const vise_status_t status = p.host->return_to_pause_entry(p.host->ctx, p.entry);
    p.consuming = false;
''', '''    const vise_status_t status = p.host->return_to_pause_entry(p.host->ctx, p.page_entry);
    p.consuming = false;
''')
J = edit(J, '''    const bool was_open = p.open;
    if (was_open)
        p.pending = pending_of(p.page);
''', '''    const bool was_open = p.open;
    if (was_open) {
        (void)save_own(p, seconds(), true);   // (what isn't yet)
        keep_pending(p);
    }
''')
J = edit(J, '''    const vise_status_t status = p.host->set_pause_page_active(p.host->ctx, p.entry, 0);
    p.consuming = false;
''', '''    const vise_status_t status = p.host->set_pause_page_active(p.host->ctx, p.page_entry, 0);
    p.consuming = false;
''')

# ---- Quit names Back as the pause menu's own hint does, where a mod has the game's keys; it names no other key ----
J = edit(J, '''        q.back_key = back_key_name(p->keys, p->quit_layouts);
        q.accept_key = act_key_name(p->keys, kAccept, VK_RETURN, p->quit_layouts, "Left Mouse");
''', '''        q.back_key = quit_back_name(p->keys, p->quit_layouts, !keys.keys_by.empty());
''')

# ---- a mod's own page saves by itself, and its keys can be the page's ----
J = edit(J, '''// The keyboard's keys, in the order they came.
void take_keys(Plugin& p, double now)
''', '''// The keys that work the page, as they are now: a mod's own page can have changed
// them (3.10.0). A key that does something else now counts once it was let go.
void fresh_keys(Plugin& p)
{
    take_controls(p.env, p.runner, p.root, loaded_files());
    p.page.keeps_keys = !p.env.keys_by.empty();
    const auto before = std::exchange(p.keys, menu_keys(menus_controls(p.env)));
    name_keys(p.page, p.keys);
    for (const auto& k : p.keys) {
        if (std::find(before.begin(), before.end(), k) == before.end() && key_down(k.first) &&
            std::find(p.wait_up.begin(), p.wait_up.end(), k.first) == p.wait_up.end())
            p.wait_up.push_back(k.first);
    }
}

// The keyboard's keys, in the order they came.
void take_keys(Plugin& p, double now)
''')
J = edit(J, '''    // A mod's settings shown (its Settings tab) and closed go to the log too.
    if (p->page.mode != p->mode_said || (p->page.mode == kWindow && p->page.mod != p->mod_said)) {
''', '''    if (save_own(*p, now, p->page.close) && !p->page.close)
        fresh_keys(*p);   // (closing it waits for the keys that closed it, as they were)
    // A mod's settings shown (its Settings tab) and closed go to the log too.
    if (!p->page.alone &&
        (p->page.mode != p->mode_said || (p->page.mode == kWindow && p->page.mod != p->mod_said))) {
''')

# ---- opening ----
J = edit(J, '''// A/Enter on the row: the page opens, and the pause menu's commands go to it.
int32_t VISE_CALL on_select(void* user, vise_handle_t entry)
{
    auto* p = static_cast<Plugin*>(user);
    if (!p)
        return 0;
''', '''// A/Enter on the row, or on a mod's own line above it (`line`, 3.10.0): the page
// opens, and the pause menu's commands go to it.
int32_t open_from(Plugin* p, vise_handle_t entry, bool line)
{
    if (!p)
        return 0;
''')
J = edit(J, '''    const double started = seconds();
    std::vector<ModRow> mods = find_mods(at, env);
''', '''    const double started = seconds();
    std::vector<ModRow> mods = find_mods(at, env);
    // A mod's own line: its settings by themselves. Without any (its file is
    // gone, say) the list as ever, with that mod highlighted: it says why.
    int own = -1;
    for (std::size_t i = 0; line && i < mods.size(); ++i) {
        if (same_word(leaf(mods[i].folder), p->line.folder))
            own = static_cast<int>(i);
    }
    const bool alone = own >= 0 && has_rows(mods[static_cast<std::size_t>(own)]);
    if (alone) {
        std::vector<ModRow> only;
        only.push_back(std::move(mods[static_cast<std::size_t>(own)]));
        mods = std::move(only);
        own = 0;
    }
''')
J = edit(J, '''        // What was changed and not saved when it closed on the Menu button.
        if (!p->pending.empty()) {
''', '''        if (own >= 0)
            p->page.mod = own;
        p->page.opened_at = seconds();
        if (alone) {
            p->page.alone = true;
            p->page.title = utf8(upper(from_utf8(p->line.label)));
            // What it couldn't save as it closed is there again, and tried again in a moment.
            const auto its = std::stable_partition(p->pending.begin(), p->pending.end(),
                                                   [](const Pending& k) { return !k.own; });
            (void)apply_pending(p->page, std::vector<Pending>(its, p->pending.end()), p->env);
            p->pending.erase(its, p->pending.end());
            open_window(p->page);
        }
        // What was changed and not saved when it closed on the Menu button.
        if (!p->pending.empty() && !alone) {
''')
J = edit(J, '''        p->open = true;
        p->closing = false;
    }
    p->consuming = true;
''', '''        p->open = true;
        p->closing = false;
        p->page_entry = entry;
    }
    p->consuming = true;
''')
J = edit(J, '''    write_log(VISE_LOG_INFO, "page opened: " + std::to_string(count) + " mod(s) found in " + took +
                                 (names.empty() ? std::string{} : " (" + names + ")") +
''', '''    write_log(VISE_LOG_INFO, (alone ? "page opened from \\"" + p->line.label + "\\", " + p->line.mod + "'s own: found in "
                                    : "page opened: " + std::to_string(count) + " mod(s) found in ") + took +
                                 (names.empty() ? std::string{} : " (" + names + ")") +
''')
J = edit(J, '''// This run's start, on the script tick's first run: the autosave there is
''', '''int32_t VISE_CALL on_select(void* user, vise_handle_t entry)
{
    return open_from(static_cast<Plugin*>(user), entry, false);
}

int32_t VISE_CALL on_line_select(void* user, vise_handle_t entry)
{
    return open_from(static_cast<Plugin*>(user), entry, true);
}

// This run's start, on the script tick's first run: the autosave there is
''')

# ---- the rows ----
J = edit(J, '''vise_status_t add_row(Plugin& p);

void VISE_CALL on_tick(void* user, double dt)
''', '''void add_rows(Plugin& p);
''' + frag('M') + '''
void VISE_CALL on_tick(void* user, double dt)
''')
J = edit(J, '''    // The row, once the game has loaded (the top of this file says why).
    if (p->row_pending.exchange(false)) {
        const vise_status_t status = add_row(*p);
        if (status == VISE_OK)
            write_log(VISE_LOG_INFO, std::string("\\"") + kRowLabel + "\\" is in the pause menu now");
        else
            write_log(VISE_LOG_WARN, std::string("VISE refused the pause menu row (") + status_name(status) +
                                         "); Manage Mods is not in the pause menu");
        // Quit, right below it (3.2.0).
        const vise_status_t quit = add_quit_row(*p);
        if (quit == VISE_OK)
            write_log(VISE_LOG_INFO, std::string("\\"") + kQuitLabel + "\\" is in the pause menu now, below \\"" +
                                         kRowLabel + "\\"");
        else
            write_log(VISE_LOG_WARN, std::string("VISE refused the Quit row (") + status_name(quit) +
                                         "); Quit is not in the pause menu");
        run_started(*p);
    }
''', '''    // The rows, once the game has loaded (the top of this file says why).
    if (p->row_pending.exchange(false)) {
        add_rows(*p);
        p->icon_tries = 20;
        run_started(*p);
    } else if (p->icon_tries > 0) {
        // Without icons, as the start menu's: a frame later, not all of it in one (VISE may not get the game's threads
        // out of the way at once, either).
        if (rows_without_icons(*p))
            p->icon_tries = 0;
        else if (--p->icon_tries == 0)
            write_log(VISE_LOG_INFO, "the pause menu's rows keep their icons: VISE couldn't put its hook in");
    }
''')
J = edit(J, '''    const vise_status_t status = give_row(p, desc, entry);
    if (status == VISE_OK) {
        p.entry = entry;
        p.have_entry = true;
    }
    return status;
}
''', '''    vise_status_t status = give_row(p, desc, entry);
    // Another plugin has a row of that name already: the name from before 3.10.0.
    p.row_label = kRowLabel;
    if (status == VISE_ERR_ALREADY_REGISTERED) {
        p.row_label = kRowLabelBefore;
        desc.label = {kRowLabelBefore, sizeof kRowLabelBefore - 1};
        status = give_row(p, desc, entry);
    }
    if (status == VISE_OK) {
        p.entry = entry;
        p.have_entry = true;
    }
    return status;
}

// A mod's own line (3.10.0), when one that runs asks for it (own_line).
void add_line(Plugin& p)
{
    Env env;
    env.list = [](const std::wstring& folder) { return list_folder(folder); };
    env.read = [](const std::wstring& path) { return read_file(path); };
    const std::vector<OwnLine> asked = lines_asked(p.root, env);
    if (asked.empty())
        return;
    const std::vector<std::wstring> files = loaded_files();
    p.line = own_line(asked, [&](const std::wstring& folder) { return folder_runs(files, p.root, folder); },
                      [](const std::string& text) { write_log(VISE_LOG_WARN, text); });
    if (p.line.folder.empty())
        return;
    vise_pause_entry_desc_v1 desc{};
    desc.size = sizeof desc;
    desc.label = {p.line.label.c_str(), p.line.label.size()};
    desc.on_select = &on_line_select;
    desc.on_command = &on_command;
    desc.user = &p;
    vise_handle_t entry{};
    const vise_status_t status = give_row(p, desc, entry);
    if (status == VISE_OK) {
        p.line_entry = entry;
        p.have_line = true;
        write_log(VISE_LOG_INFO, "\\"" + p.line.label + "\\" is in the pause menu now, above \\"" + kRowLabel +
                                     "\\": it opens the settings of " + p.line.mod);
    } else {
        write_log(VISE_LOG_WARN, "VISE refused the pause menu row \\"" + p.line.label + "\\" of " + p.line.mod + " (" +
                                     status_name(status) + "): its settings are on Manage Mods' page");
    }
}

// This plugin's rows as they stand in the pause menu, top to bottom: a mod's own
// line, Manage Mods, Quit (3.2.0). VISE has room for four rows of all plugins:
// where the last two don't both get one for that, the mod's line goes again.
void add_rows(Plugin& p)
{
    add_line(p);
    vise_status_t status = add_row(p), quit = add_quit_row(p);
    if (p.have_line && (status == VISE_ERR_OUT_OF_MEMORY || quit == VISE_ERR_OUT_OF_MEMORY)) {
        (void)p.host->unregister_pause_entry(p.host->ctx, p.line_entry);
        p.have_line = false;
        write_log(VISE_LOG_WARN, "no room for all rows in the pause menu: \\"" + p.line.label +
                                     "\\" is out again, the settings of " + p.line.mod + " are on Manage Mods' page");
        if (status != VISE_OK) {
            if (quit == VISE_OK) {   // (it stands below Manage Mods: after it)
                (void)p.host->unregister_pause_entry(p.host->ctx, p.quit_entry);
                p.have_quit_entry = false;
            }
            status = add_row(p);
        }
        quit = add_quit_row(p);
    }
    const auto taken = [](const std::string& label, const char* own) {
        return label == own ? std::string{} : std::string(" (another plugin has a row \\"") + own + "\\")";
    };
    if (status == VISE_OK)
        write_log(VISE_LOG_INFO, "\\"" + p.row_label + "\\" is in the pause menu now" + taken(p.row_label, kRowLabel));
    else
        write_log(VISE_LOG_WARN, std::string("VISE refused the pause menu row (") + status_name(status) +
                                     "); Manage Mods is not in the pause menu");
    if (quit == VISE_OK)
        write_log(VISE_LOG_INFO, "\\"" + p.quit_label + "\\" is in the pause menu now, below \\"" + p.row_label + "\\"" +
                                     taken(p.quit_label, kQuitLabel));
    else
        write_log(VISE_LOG_WARN, std::string("VISE refused the Quit row (") + status_name(quit) +
                                     "); Quit is not in the pause menu");
}
''')
J = edit(J, '''    if (p->have_entry)
        (void)host->unregister_pause_entry(host->ctx, p->entry);
''', '''    if (p->have_line)
        (void)host->unregister_pause_entry(host->ctx, p->line_entry);
    if (p->have_entry)
        (void)host->unregister_pause_entry(host->ctx, p->entry);
''')
J = edit(J, '''    if (!p->have_key && !p->have_hud && !p->have_entry && !p->have_quit_entry && !p->have_tick && !p->have_hello &&
        !p->have_rep)
''', '''    if (!p->have_key && !p->have_hud && !p->have_entry && !p->have_line && !p->have_quit_entry && !p->have_tick &&
        !p->have_hello && !p->have_rep)
''')

# ---- the test program's --real: that page with the mods of this computer, painted ----
T = edit(T, '''    // 3.4.0: the same pages as the start menu shows them, over its sunset.
''', '''    // 3.10.0: the page of the mod that asks for a line of its own, tab by tab, a
    // key being picked and one that was, and the mouse on a tab.
    {
        const auto runs = [&mods](const std::wstring& folder) {
            return std::any_of(mods.begin(), mods.end(),
                               [&](const ModRow& m) { return m.running && same_word(leaf(m.folder), folder); });
        };
        const OwnLine line = own_line(lines_asked(at.user_mods, env), runs, [](const std::string& s) { std::printf("%s\\n", s.c_str()); });
        std::printf("a line of its own: %s\\n",
                    line.folder.empty() ? "none" : (line.mod + ", '" + line.label + "'").c_str());
        Page own;
        for (const ModRow& m : mods) {
            if (!line.folder.empty() && same_word(leaf(m.folder), line.folder))
                own.mods = {m};
        }
        if (!own.mods.empty() && has_rows(own.mods[0])) {
            const ModControls theirs = mod_controls(at.user_mods, env, runs);
            own.layouts = env.layouts;
            own.root = at.user_mods;
            own.keeps_keys = !theirs.mod.empty();
            own.alone = true;
            own.title = utf8(upper(from_utf8(line.label)));
            name_keys(own, menu_keys(theirs.mod.empty() ? env.controls : theirs.controls));
            open_window(own);
            const auto parts = parts_of(own.mods[0]);
            for (std::size_t i = 0; i < parts.size(); ++i) {
                show_part(own, parts[i]);
                picture(own, (L"own_" + std::to_wstring(i + 1)).c_str());
            }
            show_part(own, parts[0]);
            Env work = env;
            page_act(own, kDown, work, 100.0);
            page_act(own, kAccept, work, 100.0);
            picture(own, L"own_press");
            page_key(own, 'G', 0, work);
            own.part_hover = 1;
            picture(own, L"own_picked");
        }
    }
    // 3.4.0: the same pages as the start menu shows them, over its sunset.
''')

# The menus' LB (Tab in VODKA's own bindings) does something on the page now.
T = edit(T, '''                  act_of(VK_TAB) == -1 && plain_vk(VK_LSHIFT) == VK_SHIFT && plain_vk('J') == 'J',
              "the page answers the keys VODKA gives the menus' A, B, X, Menu and D-pad");
''', '''                  act_of(VK_TAB) == kPartUp && plain_vk(VK_LSHIFT) == VK_SHIFT && plain_vk('J') == 'J',
              "the page answers the keys VODKA gives the menus' A, B, X, Menu, LB and D-pad");
''')
