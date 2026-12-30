// This run's start, on the script tick's first run: the autosave there is
// now is the one from before the run, kept for Quit without saving.
void run_started(Plugin& p)
{
    RunStart start = look_at_start(saves_folders(), process_started());
    write_log(start.why.empty() ? VISE_LOG_INFO : VISE_LOG_WARN,
              !start.why.empty() ? "this run's autosaves stay on Quit without saving: " + start.why
              : !start.autosave.version ? std::string("no autosave from before this run (the story starts)")
              : "a copy of the autosave from before this run is kept: " + save_words(start.autosave, unix_now()));
    std::lock_guard<std::mutex> lock(p.quit_mutex);
    p.run_start = std::move(start);
}

// A/Enter on Quit: the question, or why the game can't save now
// (from the script tick's last reading, just before the pause menu opened).
int32_t VISE_CALL on_quit_select(void* user, vise_handle_t entry)
{
    auto* p = static_cast<Plugin*>(user);
    if (!p)
        return 0;
    // An Accept while the game runs: not a pick of the row (see on_select).
    const double moved = p->frame_moved_at.load();
    if (moved > 0.0 && seconds() - moved < kGameRuns)
        return 0;
    const double now = seconds();
    QuitPopup was;
    SaveCheck check;
    RunStart start;
    {
        std::lock_guard<std::mutex> lock(p->quit_mutex);
        was = p->quit;
        check = p->check;
        start = p->run_start;
    }
    // (Picked again while the note asks for the pause menu to be closed: the question anew.)
    if (was.stage != kQuitOff && was.stage != kQuitFailed && !(was.stage == kQuitResuming && was.by_hand && !was.page)) {
        write_log(VISE_LOG_INFO, std::string("Quit picked while ") + stage_name(was.stage) + ": nothing more");
        return 1;
    }
    const RunNow run = look_now(start, process_started());
    const std::optional<Refusal> refusal = save_refusal(check);
    Env keys;   // VODKA's keys, or those of a mod in its place (3.9.0)
    keys.layouts = keyboard_layouts();
    keys.list = [](const std::wstring& folder) { return list_folder(folder); };
    keys.read = [](const std::wstring& path) { return read_file(path); };
    take_controls(keys, p->runner, p->root, loaded_files());
    bool tried = false, ignore = false;
    p->quit_closed = false;   // a close told to the game before (without saving, and it didn't close) is over
    {
        std::lock_guard<std::mutex> lock(p->mutex);
        if (p->open || p->closing)
            return 1;   // Manage Mods' page has the pause menu's commands
        p->quit_controls = menus_controls(keys);
        p->quit_layouts = keys.layouts;
        p->keys = menu_keys(p->quit_controls);
        p->events.clear();
        p->wait_up.clear();
        for (const auto& k : p->keys) {
            if (key_down(k.first) && std::find(p->wait_up.begin(), p->wait_up.end(), k.first) == p->wait_up.end())
                p->wait_up.push_back(k.first);
        }
        p->pad.prev = pad_buttons(p->pad, now);   // A, which picked the row, counts once let go
        p->pad.held = -1;
        p->mouse_seen = false;
        std::tie(p->mouse_left, p->mouse_right) = mouse_buttons();
        p->quit_layout = QuitLayout{};
        p->quit_let_go_at = 0.0;
        const uint32_t menu = vodka_menu_key(p->quit_controls);
        std::lock_guard<std::mutex> lock2(p->quit_mutex);
        QuitPopup& q = p->quit;
        q = QuitPopup{};
        q.stage = refusal ? kQuitRefused : kQuitAsk;
        q.refusal = refusal ? *refusal : Refusal{};
        q.back_key = back_key_name(p->keys) == "Esc" ? "Esc" : "Backspace";
        q.menu_key = menu ? key_cap(menu, p->quit_layouts) : std::string{};
        q.since = now;
        q.page = true;
        q.tried = p->quit_tried;
        q.tried_why = p->quit_tried_why;
        say_saves(q, run, unix_now());
        tried = q.tried;
        ignore = q.ignore;
    }
    p->quit_consuming = true;
    const vise_status_t status = p->host->set_pause_page_active(p->host->ctx, entry, 1);
    if (status != VISE_OK) {
        write_log(VISE_LOG_WARN, std::string("Quit: the popup could not take the pause menu's buttons (") +
                                     status_name(status) + "); it stays closed");
        p->quit_consuming = false;
        std::lock_guard<std::mutex> lock(p->quit_mutex);
        p->quit = QuitPopup{};
        return 1;
    }
    write_log(VISE_LOG_INFO, std::string("Quit picked: ") + check_words(check) +
                                 (refusal ? "; the game can't save now: " + refusal->why : std::string("; asks first")) +
                                 (refusal ? (ignore ? "; Ok, Quit anyway or Quit without saving" : "; Ok or Quit anyway")
                                  : tried ? " (the last try didn't save)"
                                          : "") +
                                 "; " + saves_said(run, unix_now()));
    return 1;
}

// The pause menu's commands while the popup is up: all its own. The Menu key
// isn't one of them: the game takes it past VISE's router (in the game none came
// after Save & Quit pressed it, and the pause menu closed 0.5 s on).
int32_t VISE_CALL on_quit_command(void* user, vise_handle_t, const vise_pause_command_v1*)
{
    auto* p = static_cast<Plugin*>(user);
    return p && p->quit_consuming.load() ? 1 : 0;
}

// Gives VISE a row for the pause menu itself (3.7.1). VISE 0.9.8 lists a
// plugin's row on its VISE Plugins page unless the row has this flag. Before
// 0.9.8 every row is in the pause menu itself, and VISE refuses one with any
// flag (VISE_ERR_INVALID_ARG, nothing added): the row is given again without.
constexpr uint32_t kPauseMenuItself = 1u;   // VISE_PAUSE_ENTRY_FLAG_TOP_LEVEL in 0.9.8's vise.h
vise_status_t give_row(Plugin& p, vise_pause_entry_desc_v1& desc, vise_handle_t& entry)
{
    desc.flags = kPauseMenuItself;
    vise_status_t status = p.host->register_pause_entry(p.host->ctx, &desc, &entry);
    if (status == VISE_ERR_INVALID_ARG) {
        desc.flags = 0;
        status = p.host->register_pause_entry(p.host->ctx, &desc, &entry);
    }
    return status;
}

// Puts Quit in the pause menu, right below Manage Mods: VISE_OK, or why not.
vise_status_t add_quit_row(Plugin& p)
{
    vise_pause_entry_desc_v1 desc{};
    desc.size = sizeof desc;
    desc.label = {kQuitLabel, sizeof kQuitLabel - 1};
    desc.on_select = &on_quit_select;
    desc.on_command = &on_quit_command;
    desc.user = &p;
    // Where the rows keep their icons (frag M): the game's own for it, from VISE
    // 0.9.7 on; before, that of Settings.
    desc.icon_kind = VISE_PAUSE_ICON_STOCK;
    desc.icon_index = 6u;
    vise_handle_t entry{};
    vise_status_t status = give_row(p, desc, entry);
    if (status == VISE_ERR_INVALID_ARG) {
        desc.icon_kind = VISE_PAUSE_ICON_DEFAULT;
        desc.icon_index = 0u;
        status = give_row(p, desc, entry);
    }
    // Another plugin has a row of that name already: the name from before 3.7.0.
    p.quit_label = kQuitLabel;
    if (status == VISE_ERR_ALREADY_REGISTERED) {
        p.quit_label = kQuitLabelBefore;
        desc.label = {kQuitLabelBefore, sizeof kQuitLabelBefore - 1};
        status = give_row(p, desc, entry);
    }
    if (status == VISE_OK) {
        p.quit_entry = entry;
        p.have_quit_entry = true;
    }
    return status;
}

// The game went on at least a few frames since this stage's first tick.
bool quit_ran_on(Plugin& p, uint32_t frame)
{
    if (!p.quit_tick_start) {
        p.quit_tick_start = true;
        p.quit_frame = frame;
        return false;
    }
    return frame - p.quit_frame >= 3u;
}

// Not saved after all: a note says why a while, and the game goes on.
void quit_fail(Plugin& p, const Refusal& r, const std::string& log)
{
    {
        std::lock_guard<std::mutex> lock(p.quit_mutex);
        p.quit.stage = kQuitFailed;
        p.quit.refusal = r;
        p.quit_tried = true;   // the next pick says so
        p.quit_tried_why = r.why;
        p.quit.since = seconds();
        p.quit.until = p.quit.since + kQuitNoteTime;
    }
    write_log(VISE_LOG_WARN, "Save & Quit: not saved, the game goes on: " + log);
}

// The script tick, after the frame count (Quit's part): while nothing
// is up, whether the game could save now; with the popup up, whether the game
// went on behind it; once Save & Quit was pressed, the save, and the game's
// close once the save is on disk.
void quit_tick(Plugin& p, uint32_t frame, double dt)
{
    if (!p.have_quit_entry.load())
        return;
    const double now = seconds();
    QuitStage stage;
    {
        std::lock_guard<std::mutex> lock(p.quit_mutex);
        stage = p.quit.stage;
    }
    if (stage != p.quit_tick_stage) {
        p.quit_tick_stage = stage;
        p.quit_tick_start = false;   // each stage's frames from its own first tick
    }
    switch (stage) {
    case kQuitOff:
    case kQuitFailed:
    case kQuitLeaving:
        if (now - p.check_at >= 0.2 || p.check_at == 0.0) {
            const SaveCheck c = read_check(p);
            p.check_at = now;
            const std::string words = check_words(c);
            std::lock_guard<std::mutex> lock(p.quit_mutex);
            p.check = c;
            if (words != p.check_said) {
                p.check_said = words;
                p.check_changed = true;
            }
        }
        if (p.check_changed) {
            // What it reads now, in the log as it changes (a few times a minute at most).
            if (now - p.check_logged_at >= 10.0) {
                p.check_logged_at = now;
                p.check_changed = false;
                std::string words;
                {
                    std::lock_guard<std::mutex> lock(p.quit_mutex);
                    words = p.check_said;
                }
                const std::string place = player_place(p);
                write_log(VISE_LOG_INFO, "Quit reads: " + words + (place.empty() ? "" : " (" + place + ")"));
            }
        }
        return;
    case kQuitAsk:
    case kQuitRefused:
    case kQuitQuitting:
        // The game runs behind the popup: it closed its pause menu.
        if (quit_ran_on(p, frame)) {
            std::lock_guard<std::mutex> lock(p.quit_mutex);
            p.quit.menu_gone = true;
        }
        return;
    case kQuitResuming: {
        if (!quit_ran_on(p, frame))
            return;
        double waited = 0.0;
        {
            std::lock_guard<std::mutex> lock(p.quit_mutex);
            if (p.quit.stage != kQuitResuming)
                return;   // dropped a moment ago (3.9.0)
            p.quit.menu_gone = true;
            waited = now - p.quit.since;
        }
        // The pause menu is closed: once more whether the game can save, then the save.
        const SaveCheck c = read_check(p);
        {
            std::lock_guard<std::mutex> lock(p.quit_mutex);
            p.check = c;
        }
        if (const auto r = save_refusal(c)) {
            quit_fail(p, *r, "it can't save now (" + check_words(c) + ")");
            return;
        }
        vise_native_ctx_v1 call{};
        p.quit_have_writes = native(p, kSaveWrites, "VISE::_STORY_SAVE_WRITE_COUNT", {}, call);
        p.quit_writes = p.quit_have_writes ? call.returns[0] : 0;
        p.quit_writes_at = 0.0;
        const bool asked = native(p, kRequestSave, "MISC::_REQUEST_SCRIPT_SAVE", {}, call);
        const bool taken = asked && truth(call);
        if (!taken) {
            quit_fail(p, {"The game didn't take the save.", "Move to a peaceful area to be able to save."},
                      asked ? "MISC::_REQUEST_SCRIPT_SAVE said no" : "VISE refused MISC::_REQUEST_SCRIPT_SAVE");
            return;
        }
        p.quit_played = 0.0;
        p.quit_next_look = 0.0;
        p.quit_new.clear();
        p.quit_new_version = 0;
        p.quit_new_bytes = 0;
        p.quit_steady_since = 0.0;
        {
            std::lock_guard<std::mutex> lock(p.quit_mutex);
            if (p.quit.stage == kQuitResuming) {
                p.quit.stage = kQuitSaving;
                p.quit.since = now;
            }
        }
        const std::string place = player_place(p);
        char after[48];
        std::snprintf(after, sizeof after, "the pause menu closed %.1f s after the press; ", waited);
        write_log(VISE_LOG_INFO, "Save & Quit: the game took the save (" + std::string(after) + check_words(c) +
                                     (p.quit_have_writes ? "; VISE's count of story saves: " + std::to_string(p.quit_writes)
                                                         : std::string("; no count of saves from VISE")) +
                                     (place.empty() ? "" : "; " + place) + "); the game closes once it is on disk");
        return;
    }
    case kQuitSaving: {
        p.quit_played += std::clamp(dt, 0.0, 0.25);   // seconds of play (none while the pause menu is up)
        bool done = false;
        std::string how;
        if (now >= p.quit_next_look) {
            p.quit_next_look = now + 0.25;
            std::vector<AutosaveBox> before;
            bool have_saves = false;
            {
                std::lock_guard<std::mutex> lock(p.quit_mutex);
                before = p.quit_before;
                have_saves = p.quit_have_saves;
            }
            if (have_saves) {
                const std::vector<AutosaveBox> boxes = autosaves(saves_folders());
                if (const AutosaveBox* b = newer_autosave(before, boxes)) {
                    if (b->path != p.quit_new || b->version != p.quit_new_version || b->bytes != p.quit_new_bytes) {
                        if (p.quit_new_version == 0)
                            write_log(VISE_LOG_INFO, "Save & Quit: the save is coming in: " + utf8(leaf(b->path)) +
                                                         "\\v" + std::to_string(b->version) + " (" +
                                                         std::to_string(b->bytes) + " bytes so far)");
                        p.quit_new = b->path;
                        p.quit_new_version = b->version;
                        p.quit_new_bytes = b->bytes;
                        p.quit_steady_since = now;
                    } else if (b->bytes > 0 && now - p.quit_steady_since >= kQuitSteady) {
                        done = true;
                        how = utf8(leaf(b->path)) + "\\v" + std::to_string(b->version) + ", " +
                              std::to_string(b->bytes) + " bytes";
                    }
                }
            }
            if (!have_saves && p.quit_have_writes) {
                // No saves folder found: VISE's count of the story saves the
                // game sent to storage going up, and a moment more for the files.
                vise_native_ctx_v1 call{};
                if (native(p, kSaveWrites, "VISE::_STORY_SAVE_WRITE_COUNT", {}, call) && call.returns[0] > p.quit_writes) {
                    if (p.quit_writes_at == 0.0)
                        p.quit_writes_at = now;
                    else if (now - p.quit_writes_at >= 2.0) {
                        done = true;
                        how = "VISE counted the save (no saves folder found to look in)";
                    }
                }
            }
        }
        if (done) {
            {
                std::lock_guard<std::mutex> lock(p.quit_mutex);
                p.quit.stage = kQuitClosing;
                p.quit.since = now;
                p.quit.until = now + 0.6;
            }
            write_log(VISE_LOG_INFO, "Save & Quit: saved (" + how + "); the game closes");
            return;
        }
        if (p.quit_played >= kQuitSaveWait) {
            bool have_saves = false;
            {
                std::lock_guard<std::mutex> lock(p.quit_mutex);
                have_saves = p.quit_have_saves;
            }
            quit_fail(p, {"The save didn't reach the disk in time.", "Try again in a moment."},
                      "nothing on disk after " + std::to_string(static_cast<int>(kQuitSaveWait)) + " s of play" +
                          (have_saves ? std::string{} : std::string(" (no saves folder found; VISE's count stayed)")));
        }
        return;
    }
    case kQuitClosing: {
        double at = 0.0;
        {
            std::lock_guard<std::mutex> lock(p.quit_mutex);
            at = p.quit.until;
        }
        if (now >= at && !p.quit_closed.exchange(true)) {
            const HWND window = game_window();
            const bool posted = window && PostMessageW(window, WM_CLOSE, 0, 0);
            write_log(posted ? VISE_LOG_INFO : VISE_LOG_WARN,
                      posted ? std::string("Save & Quit: the game closes now (its window's close)")
                             : "Save & Quit: the game's window didn't take the close (Windows error " +
                                   std::to_string(GetLastError()) + "); close the game yourself, the save is done");
        }
        return;
    }
    }
}
