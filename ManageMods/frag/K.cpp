    // --- versions and pages ---
    {
        const char raw[] = "Achievements\0\0\0\x05" "3.2.0\0phone-kit\0\0\0\x05" "0.3.0\0ViceUnbound v1.0.0";
        const std::string bin(raw, sizeof raw);
        check(version_after(bin, {"Achievements"}, 12, false, false, 2) == "3.2.0" &&
                  version_after(bin, {"phone-kit"}, 12, false, false, 2) == "0.3.0" &&
                  version_after(bin, {"ViceUnbound"}, 12, false, false, 2) == "1.0.0",
              "a version a few bytes after the mod's name in its file");
        check(version_after("Weather update 1.2.3 and 2.0", {"Weather"}, 12, false, false, 2).empty() &&
                  version_after("Toasts 1.2", {"Toasts"}, 12, false, false, 2).empty() &&
                  version_after("Toasts 41.2.3.4x", {"Toasts"}, 12, false, false, 2).empty() &&
                  version_after("xToasts 2.0.0", {"to"}, 12, false, false, 2).empty(),
              "not a version: words between, one dot, letters after it, a short name");
        check(version_after("[1] modmee core 0.37.0 loaded\n[2] modmee core 0.37.1 loaded\n[3] modmee: ok\n",
                            {"modmee"}, 20, true, true, 1) == "0.37.1" &&
                  version_after("[x] VarIable Weather Everywhere 0.1.1 started", {"VarIableWeather", "VarIable Weather Everywhere"},
                                20, true, true, 1) == "0.1.1",
              "a log: the last version written after the mod's name");
        check(update_check_version("[u] update: up to date (0.3.2; latest release v0.3.2)\n") == "0.3.2" &&
                  update_check_version("nothing").empty(),
              "a log's update check");
        check(update_check_version("[u] update: up to date (0.3.2; latest release v0.3.2)\n"
                                   "  94398 update: v0.3.3 downloaded (SHA-256 checked); it loads at the next game start "
                                   "(0.3.2 kept as vi_radio.asi.old until it has run a minute)\n") == "0.3.3" &&
                  update_check_version("update: v0.3.3 downloaded (SHA-256 checked)\n"
                                       "update: up to date (0.3.3; latest release v0.3.3)\n") == "0.3.3" &&
                  update_check_version("update: v0.3.3 downloaded\nupdate: up to date (0.3.2; latest release v0.3.3)\n") ==
                      "0.3.2" &&
                  update_check_version("update: up to date (0.3.2; x)\nupdate: v0.3.3 failed: no network\n") == "0.3.2" &&
                  update_check_version("update: v0.3.3 downloaded\n") == "0.3.3",
              "a release the mod downloaded into its place counts, the last update line wins (vi_radio 0.3.3)");
        check(script_version("-- x\nlocal VERSION = \"0.3.0\"\n") == "0.3.0" &&
                  script_version("local API_VERSION = \"9.9.9\"\nversion='1.2'\n") == "1.2" &&
                  script_version("version = 3\n").empty(),
              "a script's VERSION");
        check(github_page("https://github.com/IkBrian/VI-Presence.git/") == "github.com/IkBrian/VI-Presence" &&
                  github_page("http://www.github.com/a/b") == "github.com/a/b" && github_page("github.com/a").empty() &&
                  github_page("https://gitlab.com/a/b").empty() && github_page("github.com/a/b c").empty() &&
                  maker_of("github.com/jazzuui/PhoneWallpaper") == "jazzuui" && maker_of("").empty(),
              "a mod's GitHub page, and who made it");
        int known_pages = 0;
        for (const Known& k : kKnown)
            known_pages += github_page(k.link) == k.link ? 1 : 0;
        check(known_pages == static_cast<int>(std::size(kKnown)), "the pages the page knows are GitHub pages");
    }

    // --- finding the mods ---
    wchar_t temp[MAX_PATH];
    GetTempPathW(MAX_PATH, temp);
    const std::wstring root = std::wstring(temp) + L"managemods_test_" + std::to_wstring(GetCurrentProcessId());
    const std::wstring larp = root + L"\\larp", user = larp + L"\\mods", runner = root + L"\\runner";
    const std::wstring apps = runner + L"\\scripts\\phone_kit\\apps";
    const auto build_fixture = [&] {
        remove_folder(root);
        for (const std::wstring& f : {root, larp, user, user + L"\\PhoneWallpaper", user + L"\\Lonely", larp + L"\\toasts",
                                      runner, runner + L"\\mods", runner + L"\\plugins", runner + L"\\plugins\\.disabled",
                                      runner + L"\\scripts", runner + L"\\scripts\\.disabled", runner + L"\\scripts\\sub",
                                      runner + L"\\scripts\\phone_kit", apps, apps + L"\\living-cars", apps + L"\\other-app"})
            CreateDirectoryW(f.c_str(), nullptr);
        for (const std::wstring& f :
             {user + L"\\Toasts.dll", user + L"\\Parked.dll.disabled", user + L"\\Shared.asi", user + L"\\notes.txt",
              runner + L"\\mods\\Living.asi", runner + L"\\mods\\Shared.asi", runner + L"\\plugins\\Editor.asi",
              runner + L"\\plugins\\PhoneWallpaper.asi", runner + L"\\plugins\\ManageMods.asi",
              runner + L"\\plugins\\ModSettings.asi", runner + L"\\plugins\\vise-luau.asi", runner + L"\\plugins\\vise-menu.asi",
              runner + L"\\plugins\\Refused.asi", runner + L"\\plugins\\.disabled\\hello.asi",
              runner + L"\\plugins\\.disabled\\Sleeper.asi", runner + L"\\scripts\\street_scene.luau",
              runner + L"\\scripts\\street_scene_settings.luau", runner + L"\\scripts\\sub\\inner.luau",
              runner + L"\\scripts\\.disabled\\napping.luau"})
            write_file(f, "MZ");
        write_file(user + L"\\Weather.dll", std::string("MZ\0\0Weather\0\0v2.4.1\0", 20));
        write_file(user + L"\\VI-Presence.dll", std::string(189952, 'x'));
        write_file(runner + L"\\scripts\\lone_script.luau", "local VERSION = \"0.3.0\"\nprint('hi')\n");
        write_file(runner + L"\\mods\\Living.log", "[12:00] Living core 1.9.0 loaded\n[12:01] living: ok\n");
        write_file(apps + L"\\living-cars\\app.json", "{\"catalog\": \"{mods}/release/mods/Living/phone/cars.json\"}");
        write_file(apps + L"\\other-app\\app.json", "{\"name\": \"other\"}");
        write_file(user + L"\\Weather.ini", kWeather);
        write_file(larp + L"\\toasts\\config.ini", kToasts);
        write_file(runner + L"\\plugins\\editor.ini", kEditor);
        write_file(user + L"\\PhoneWallpaper\\modsettings.ini", kPhoneWallpaperInfo);
        write_file(user + L"\\PhoneWallpaper\\PhoneWallpaper.ini", kSettingsMore);
        write_file(user + L"\\Lonely\\modsettings.ini",
                   "[mod]\r\nname=Lonely Mod\r\nfile=lonely.ini\r\nlive=0\r\n[key]\r\nid=go\r\nname=Go\r\ndefault=G\r\n"
                   "refuse=H\r\n");
    };
    build_fixture();

    const std::string vise_log =
        "[INFO] loaded plugin 'Editor.asi'\n"
        "[ERROR] plugin 'Refused.asi' rejected host ABI 1.8 (plugin declared ABI 1.7; vise_plugin_init returned "
        "abi_mismatch)\n";
    Places at;
    at.user_mods = user;
    at.runner_mods = runner + L"\\mods";
    at.plugins = runner + L"\\plugins";
    at.scripts = runner + L"\\scripts";
    at.self = L"ManageMods.asi";
    at.vise_own = vise_own_plugins(std::string("{\"bundled_plugins\": [\"plugins/vise-luau.asi\", "
                                               "\"plugins/vise-menu.asi\"]}"));
    at.vise_log = vise_log;

    Env env;
    env.layouts = finnish.empty() ? layouts : finnish;
    env.controls = read_controls("LookLeft = J\r\nA = Shift, Enter\r\nHeadlights = H\r\nX = Space, X\r\nY = F\r\n");
    std::vector<std::string> logged;
    env.read = [](const std::wstring& path) { return read_file(path); };
    env.write = [](const std::wstring& path, const std::string& bytes, std::string* error) {
        return write_file(path, bytes, error);
    };
    env.log = [&logged](const std::string& text) { logged.push_back(text); };
    env.list = [](const std::wstring& folder) { return list_folder(folder); };
    const std::wstring loaded_user_shared = lower(user + L"\\Shared.asi");
    env.loaded = [&](const std::wstring& path) {
        const std::wstring low = lower(path), name = lower(leaf(path));
        if (name == L"shared.asi")
            return low == loaded_user_shared;
        return name == L"toasts.dll" || name == L"weather.dll" || name == L"editor.asi" ||
               name == L"phonewallpaper.asi" || name == L"vise-luau.asi" || name == L"vi-presence.dll";
    };
    env.version = [](const std::wstring& path) { return lower(leaf(path)) == L"toasts.dll" ? std::string("3.2.0") : std::string(); };
    env.size = [](const std::wstring& path) { return file_size(path); };
    env.head = [](const std::wstring& path, DWORD n) { return read_head(path, n); };
    env.tail = [](const std::wstring& path, DWORD n) { return read_tail(path, n); };
    env.move = [](const std::wstring& from, const std::wstring& to, std::string* error) { return move_path(from, to, error); };
    std::vector<std::string> opened;
    env.open_link = [&opened](const std::string& url) {
        opened.push_back(url);
        return true;
    };
    int restarts = 0;
    std::string restart_error;
    env.restart = [&](std::string* error) {
        ++restarts;
        if (restart_error.empty())
            return true;
        if (error)
            *error = restart_error;
        return false;
    };
    env.backups = user + L"\\ManageMods\\backups";

    std::vector<ModRow> found = find_mods(at, env);
    {
        std::string names;
        for (const ModRow& m : found)
            names += (names.empty() ? "" : ", ") + m.name + (m.want_on ? "" : " (off)");
        std::printf("  found: %s\n", names.c_str());
        check(names == "Editor, Living, Lonely Mod, Lone script, Phone Wallpaper, Refused, Shared, Street Scene, "
                       "Toasts, VI-Presence, Weather, Napping (off), Parked (off), Sleeper (off)",
              "every mod, turned on first, then off, each by name (with settings or not): not VISE's own, not this "
              "one (nor Mod Settings)");
        bool groups_kept = true;
        for (const ModRow& m : found)
            groups_kept = groups_kept && m.group == group_of(m);
        check(groups_kept, "each mod knows its group");
        Page probe;
        probe.mods = found;
        const auto get = [&](const char* name) -> const ModRow& {
            const int i = mod_index(probe, name);
            static const ModRow none;
            return i < 0 ? none : probe.mods[static_cast<std::size_t>(i)];
        };
        check(get("Toasts").version == "3.2.0" && get("Weather").version == "2.4.1" && get("Living").version == "1.9.0" &&
                  get("Lone script").version == "0.3.0" && get("VI-Presence").version == "1.0.0" &&
                  get("Phone Wallpaper").version == "1.5.0" && get("Editor").version.empty(),
              "versions: the file's own, after its name in it, its log, a script's VERSION, a release by size, "
              "modsettings.ini's");
        check(get("VI-Presence").link == "github.com/IkBrian/VI-Presence" &&
                  get("VI-Presence").about.find("Discord") != std::string::npos && get("Toasts").link.empty(),
              "a mod the page knows: its name, what it does, its GitHub page");
        check(get("Toasts").running && lower(get("Toasts").file) == lower(larp + L"\\toasts\\config.ini") &&
                  lower(get("Weather").file) == lower(user + L"\\Weather.ini") &&
                  lower(get("Editor").file) == lower(runner + L"\\plugins\\editor.ini"),
              "settings files beside a mod, and in a folder of its name above the mods folder");
        const ModRow& living = get("Living");
        check(!living.running && living.state == "Not running: VODKA didn't load it" &&
                  living.problem == "It has no settings file the page can find." && get("Shared").running &&
                  lower(get("Shared").files[0].on_path) == loaded_user_shared,
              "a mod VODKA didn't load; one name in both mods folders is the first one's");
        check(living.files.size() == 2 && living.files[1].folder && living.files[1].on &&
                  lower(living.files[1].on_path) == lower(apps + L"\\living-cars") &&
                  lower(living.files[1].off_path) == lower(apps + L"\\.disabled\\living-cars"),
              "a mod's Phone Kit app is one of its files (its app.json names the mod's folder)");
        // A VISE plugin's Phone Kit apps by its folder in plugins\ (VISE 0.9.1
        // moved the runner's .asi mods there with their folders), in either
        // slash, with or without the old mods\ path beside it; a longer name
        // isn't the mod's folder (3.2.1).
        {
            const std::wstring top = root + L"_apps", run2 = top + L"\\runner";
            const std::wstring apps2 = run2 + L"\\scripts\\phone_kit\\apps";
            remove_folder(top);
            for (const std::wstring& f : {top, run2, run2 + L"\\mods", run2 + L"\\plugins", run2 + L"\\scripts",
                                          run2 + L"\\scripts\\phone_kit", apps2, apps2 + L"\\estate-homes",
                                          apps2 + L"\\estate-shops", apps2 + L"\\estate-cars", apps2 + L"\\stranger"})
                CreateDirectoryW(f.c_str(), nullptr);
            write_file(run2 + L"\\plugins\\Estate.asi", "MZ");
            write_file(apps2 + L"\\estate-homes\\app.json",
                       "{\"catalog\": \"{mods}/release/plugins/Estate/phone/homes.json\"}");
            write_file(apps2 + L"\\estate-shops\\app.json",
                       "{\"catalog\": [\"{mods}/release/plugins/Estate/phone/shops.json\", "
                       "\"{mods}/release/mods/Estate/phone/shops.json\"]}");
            write_file(apps2 + L"\\estate-cars\\app.json",
                       "{\"catalog\": \"{mods}\\\\release\\\\plugins\\\\Estate\\\\phone\\\\cars.json\"}");
            write_file(apps2 + L"\\stranger\\app.json",
                       "{\"catalog\": \"{mods}/release/plugins/EstateAgent/phone/list.json\"}");
            Places at2;
            at2.runner_mods = run2 + L"\\mods";
            at2.plugins = run2 + L"\\plugins";
            at2.scripts = run2 + L"\\scripts";
            at2.self = L"ManageMods.asi";
            at2.vise_own = vise_own_plugins(std::nullopt);
            const std::vector<ModRow> found2 = find_mods(at2, env);
            const ModRow* estate = nullptr;
            for (const ModRow& m : found2) {
                if (m.name == "Estate")
                    estate = &m;
            }
            std::vector<std::wstring> on2, off2;
            if (estate) {
                for (const ModFile& f : estate->files) {
                    on2.push_back(lower(f.on_path));
                    off2.push_back(lower(f.off_path));
                }
            }
            const auto has = [](const std::vector<std::wstring>& list, const std::wstring& path) {
                return std::find(list.begin(), list.end(), lower(path)) != list.end();
            };
            check(estate && estate->kind == kVisePlugin && estate->files.size() == 4 &&
                      has(off2, run2 + L"\\plugins\\.disabled\\Estate.asi") && has(on2, apps2 + L"\\estate-homes") &&
                      has(off2, apps2 + L"\\.disabled\\estate-homes") && has(on2, apps2 + L"\\estate-shops") &&
                      has(on2, apps2 + L"\\estate-cars") && !has(on2, apps2 + L"\\stranger"),
                  "a VISE plugin's Phone Kit apps: by its folder in plugins\\ (VISE 0.9.1) as well as in mods\\, "
                  "either slash; not an app of a longer name's folder");
            remove_folder(top);
        }
        // 3.5.3: ViceLiving 1.17: its helper plugin and its phone's script are
        // its files, with one switch for the three; its phone is its own (no
        // Phone Kit needed). What it puts back while it runs on after it was
        // turned off is turned off again.
        {
            const std::wstring top = root + L"_viceliving", run3 = top + L"\\runner";
            const std::wstring mods3 = run3 + L"\\mods", plugins3 = run3 + L"\\plugins", scripts3 = run3 + L"\\scripts";
            const std::wstring apps3 = scripts3 + L"\\phone_kit\\apps";
            const std::wstring own = plugins3 + L"\\ViceLiving.asi", link = plugins3 + L"\\ViceLivingLink.asi";
            const std::wstring phone = scripts3 + L"\\vice_living_phone.luau";
            const std::wstring own_off = plugins3 + L"\\.disabled\\ViceLiving.asi";
            const std::wstring link_off = plugins3 + L"\\.disabled\\ViceLivingLink.asi";
            const std::wstring phone_off = scripts3 + L"\\.disabled\\vice_living_phone.luau";
            const std::string phone_text = "-- Vice Living's phone\nlocal VERSION = \"1.16\"\n";
            const auto there = [](std::initializer_list<const std::wstring*> paths) {
                return std::all_of(paths.begin(), paths.end(), [](const std::wstring* p) { return path_exists(*p); });
            };
            const auto gone = [](std::initializer_list<const std::wstring*> paths) {
                return std::none_of(paths.begin(), paths.end(), [](const std::wstring* p) { return path_exists(*p); });
            };
            remove_folder(top);
            for (const std::wstring& f : {top, run3, mods3, plugins3, scripts3, scripts3 + L"\\phone_kit", apps3})
                CreateDirectoryW(f.c_str(), nullptr);
            write_file(own, std::string(2729472, 'x'));   // 1.17's size
            // The helper: a real .dll, to have it loaded as the game has it.
            wchar_t system[MAX_PATH] = {};
            GetSystemDirectoryW(system, MAX_PATH);
            const bool have_link = CopyFileW((std::wstring(system) + L"\\version.dll").c_str(), link.c_str(), FALSE) != 0;
            write_file(phone, phone_text);
            Places at3;
            at3.user_mods = mods3;
            at3.runner_mods = mods3;
            at3.plugins = plugins3;
            at3.scripts = scripts3;
            at3.self = L"ManageMods.asi";
            at3.vise_own = vise_own_plugins(std::nullopt);
            at3.vise_log = "[ERROR] plugin 'ViceLivingLink.asi' rejected host ABI 1.8 (plugin declared ABI 1.9; "
                           "vise_plugin_init returned abi_mismatch)\n";
            bool link_loads = true;
            Env le = env;
            le.turned = std::make_shared<std::vector<std::wstring>>();
            le.off = std::make_shared<OffFiles>();
            le.loaded = [&link_loads](const std::wstring& path) {
                const std::wstring name = lower(leaf(path));
                return name == L"viceliving.asi" || name == L"vise-luau.asi" || (link_loads && name == L"vicelivinglink.asi");
            };
            std::vector<std::string> said;
            le.log = [&said](const std::string& text) { said.push_back(text); };
            const auto find3 = [&] { return find_mods(at3, le); };
            const auto turn3 = [&](bool on) {   // its switch, then Ok
                Page p;
                p.mods = find3();
                if (p.mods.empty())
                    return false;
                set_on(p, 0, on);
                return commit(p, le) && !any_changes(p) && p.mods[0].on == on;
            };

            std::vector<ModRow> rows = find3();
            check(have_link && rows.size() == 1 && rows[0].name == "ViceLiving" && rows[0].kind == kVisePlugin &&
                      rows[0].files.size() == 3 && lower(rows[0].files[0].on_path) == lower(own) &&
                      lower(rows[0].files[1].on_path) == lower(link) && lower(rows[0].files[2].on_path) == lower(phone) &&
                      rows[0].on && rows[0].running && rows[0].state == "Running" && rows[0].why.empty(),
                  "3.5.3: ViceLiving's helper plugin and its phone's script are its files: one row");
            check(rows[0].version == "1.17" && rows[0].needs.empty(),
                  "3.5.3: its own file's release (1.17) before its phone's script (1.16); it needs no Phone Kit");
            link_loads = false;
            rows = find3();
            check(rows.size() == 1 && rows[0].running &&
                      rows[0].why.find("ViceLivingLink.asi: rejected host ABI 1.8 (") == 0 &&
                      mod_words(rows[0], false).find(" VISE's log: ViceLivingLink.asi: rejected host ABI 1.8 (") !=
                          std::string::npos,
                  "3.5.3: its helper refused by VISE: its row says so, and why");
            link_loads = true;
            write_file(own, "MZ");
            rows = find3();
            check(rows.size() == 1 && rows[0].version == "1.16",
                  "3.5.3: a file the page doesn't know: the version its phone's script says");

            // Off, with the helper loaded as the game has it: all three.
            HMODULE held = LoadLibraryExW(link.c_str(), nullptr, DONT_RESOLVE_DLL_REFERENCES);
            check(held && turn3(false) && gone({&own, &link, &phone}) && there({&own_off, &link_off, &phone_off}) &&
                      le.off->files.size() == 2,
                  "3.5.3: ViceLiving turned off: its three files, the helper the game has loaded too");
            keep_off(*le.off, le.log);
            check(gone({&own, &link, &phone}) && le.off->files.size() == 2, "3.5.3: nothing back: nothing to do");
            // It was turned off in the start menu: it runs once the game has
            // loaded, and puts the two back from its own folder.
            said.clear();
            CopyFileW(link_off.c_str(), link.c_str(), FALSE);
            write_file(phone, phone_text);
            keep_off(*le.off, le.log);
            check(gone({&own, &link, &phone}) && there({&own_off, &link_off, &phone_off}) &&
                      file_text(phone_off) == phone_text && le.off->files.empty() && said.size() == 2 &&
                      said[0].find("ViceLiving: '") == 0 && said[0].find("ViceLivingLink.asi' was back") != std::string::npos,
                  "3.5.3: the two it put back are turned off again, the helper's turned-off file still loaded");
            write_file(phone, phone_text);
            keep_off(*le.off, le.log);
            check(there({&phone, &phone_off}), "3.5.3: each once: put back again, it stays");
            if (held)
                FreeLibrary(held);

            // That file is there twice, the same: on, then off again.
            rows = find3();
            check(rows.size() == 1 && !rows[0].on && rows[0].files.size() == 3, "3.5.3: a file there twice counts once");
            check(turn3(true) && there({&own, &link, &phone, &phone_off}) && gone({&own_off, &link_off}) &&
                      le.off->files.empty(),
                  "3.5.3: ViceLiving turned on again");
            check(turn3(false) && gone({&own, &link, &phone}) && there({&own_off, &link_off, &phone_off}),
                  "3.5.3: off again: the same file there already is no obstacle, one of the two goes");

            // Another version put back: never over the one turned off.
            said.clear();
            write_file(phone, "-- another version\n");
            for (int i = 0; i < 4; ++i)
                keep_off(*le.off, le.log);
            const bool waits = said.empty() && le.off->files.size() == 2;
            keep_off(*le.off, le.log);
            check(waits && said.size() == 1 && said[0].find("can't be turned off again: there is a vice_living_phone.luau "
                                                            "there already") != std::string::npos &&
                      le.off->files.size() == 1 && there({&phone}) && file_text(phone_off) == phone_text,
                  "3.5.3: another version put back: not over the one turned off; five tries, then it stays");
            DeleteFileW(phone.c_str());
            // The mod itself put back by hand: its files are left alone.
            CopyFileW(own_off.c_str(), own.c_str(), FALSE);
            CopyFileW(link_off.c_str(), link.c_str(), FALSE);
            keep_off(*le.off, le.log);
            check(there({&own, &link}) && le.off->files.empty() && said.size() == 1,
                  "3.5.3: its own file back too: someone put the mod there, and nothing is touched");

            // ViceLiving 1.13, with its helper of then and its Phone Kit apps.
            for (const std::wstring* f : {&own_off, &link, &link_off, &phone, &phone_off})
                DeleteFileW(f->c_str());
            write_file(own, std::string(2373120, 'x'));
            write_file(link, "MZ link");
            CreateDirectoryW((apps3 + L"\\living-homes").c_str(), nullptr);
            write_file(apps3 + L"\\living-homes\\app.json",
                       "{\"catalog\": \"{mods}/release/plugins/ViceLiving/phone/homes.json\"}");
            rows = find3();
            check(rows.size() == 1 && rows[0].files.size() == 3 && rows[0].files[2].folder && rows[0].version == "1.13" &&
                      rows[0].needs == "Phone Kit",
                  "3.5.3: ViceLiving 1.13, its helper but no phone of its own: it needs Phone Kit still");

            // A copy of it turned off in the mods folder too: the helper and
            // the script go with the one that is on.
            remove_folder(apps3 + L"\\living-homes");
            write_file(phone, phone_text);
            write_file(mods3 + L"\\ViceLiving.asi.disabled", "MZ");
            rows = find3();
            const auto on_row = std::find_if(rows.begin(), rows.end(), [](const ModRow& m) { return m.on; });
            check(rows.size() == 2 && on_row != rows.end() && on_row->kind == kVisePlugin && on_row->files.size() == 3 &&
                      on_row->needs.empty() && rows[1].files.size() == 1 && !rows[1].on && rows[1].kind == kVodkaMod,
                  "3.5.3: in both folders, off in one: its helper and its script go with the one that is on");
            DeleteFileW((mods3 + L"\\ViceLiving.asi.disabled").c_str());

            // The helper without its mod.
            DeleteFileW(own.c_str());
            DeleteFileW(phone.c_str());
            rows = find3();
            check(rows.size() == 1 && rows[0].name == "ViceLivingLink" && rows[0].files.size() == 1,
                  "3.5.3: the helper without its mod: a row of its own");
            remove_folder(top);
        }
        check(!get("Refused").running && get("Refused").why.find("rejected host ABI 1.8") == 0,
              "a plugin VISE refused, and why, from its log");
        const ModRow& street = get("Street Scene");
        check(street.state == "Running" && street.files.size() == 2 && street.kind == kViseScript &&
                  street.problem == kStreetAppNote && !street.street && get("Lone script").running,
              "scripts: a script of another's name is part of it; Street Scene with its phone app: the app has "
              "its settings");
        const ModRow& parked = get("Parked");
        check(!parked.on && !parked.want_on && parked.state == "Off" && parked.kind == kVodkaMod &&
                  lower(parked.files[0].off_path) == lower(user + L"\\Parked.dll.disabled") &&
                  lower(parked.files[0].on_path) == lower(user + L"\\Parked.dll"),
              "a VODKA mod turned off: X.dll.disabled");
        check(!get("Sleeper").on && get("Sleeper").kind == kVisePlugin &&
                  lower(get("Sleeper").files[0].off_path) == lower(runner + L"\\plugins\\.disabled\\Sleeper.asi") &&
                  !get("Napping").on && get("Napping").kind == kViseScript &&
                  lower(get("Napping").files[0].on_path) == lower(runner + L"\\scripts\\napping.luau"),
              "a VISE plugin or script turned off: in its .disabled folder (VISE's own there is left out)");
        const ModRow& pw = get("Phone Wallpaper");
        check(pw.rows.size() == 9 + 1 + 4 + 1 && pw.rows[9].kind == Row::kHeading && pw.rows[9].label == "More settings" &&
                  pw.rows.back().kind == Row::kDefaults && pw.takes == Takes::kAtStart &&
                  is_toggle(*row_named(pw, L"camera")) && row_named(pw, L"max_height")->max == 2048 &&
                  row_named(pw, L"max_height")->step == 10 && pw.disk && !pw.draft,
              "a mod with a modsettings.ini: its keys, then its other settings, then Restore default keys");
        check(!get("Lonely Mod").running && get("Lonely Mod").state == "Its plugin wasn't found" &&
                  get("Lonely Mod").files.empty() && get("Lonely Mod").rows.size() == 2,
              "a modsettings.ini without its mod still shows");
    }

    const auto in_draft = [](const ModRow& m, const wchar_t* section, const wchar_t* key) {
        const IniFile ini = read_ini(settings_text(m).value_or(std::string{}));
        for (const Entry& e : ini.entries) {
            if (same_word(e.key, key) && same_word(e.section, section))
                return e.value;
        }
        return std::wstring(L"<none>");
    };
    const auto fresh_page = [&](Env& e) {
        Page p;
        p.root = user;
        p.layouts = e.layouts;
        p.back_key = "Backspace";
        p.alt_key = "F";
        at.turned = e.turned ? *e.turned : std::vector<std::wstring>{};
        p.mods = find_mods(at, e);
        return p;
    };
    double now = 100.0;
    const auto open_mod = [&](Page& p, const char* name) {
        p.mode = kList;
        p.mod = mod_index(p, name);
        p.status.clear();
        page_act(p, kAccept, env, now);
        return p.mode == kWindow;
    };
    // The window's Ok, then the list.
    const auto keep_window = [&](Page& p) {
        p.capture = false;
        p.on_buttons = true;
        p.button = 0;
        page_act(p, kAccept, env, now);
    };
    // Out of the page by a button of the question asked on the way out.
    const auto leave_by = [&](Page& p, int button) {
        p.mode = kList;
        page_act(p, kBack, env, now);
        if (p.mode == kLeave) {
            p.button = button;
            page_act(p, kAccept, env, now);
        }
    };

    // --- a mod's settings window ---
    {
        Page page = fresh_page(env);
        page.mod = mod_index(page, "Living");
        page_act(page, kAccept, env, now);
        check(page.mode == kList && page.status == "It has no settings file the page can find.",
              "A on a mod without settings: why, and the list stays");
        page_act(page, kDown, env, now);
        check(page.mod == mod_index(page, "Lonely Mod") && page.status.empty(), "down: the next mod");

        // Toasts: choices, numbers, a key held with others, text; nothing saved yet.
        const std::wstring toasts_ini = larp + L"\\toasts\\config.ini";
        check(open_mod(page, "Toasts"), "A on a mod: its settings window");
        ModRow& t = page.mods[static_cast<std::size_t>(page.mod)];
        check(page.row == row_index(t, L"language") && !page.on_buttons, "the window: its first setting");
        page_act(page, kRight, env, now);
        check(in_draft(t, L"", L"language") == L"en" && settings_text(t)->find("\nlanguage = en\n") != std::string::npos &&
                  file_text(toasts_ini) == kToasts && page.status == "Language is now en." && page.tone == kGood,
              "right: the next choice, with the file's spaces, kept by the page; the file not written yet");
        page_act(page, kLeft, env, now);
        page_act(page, kLeft, env, now);
        check(in_draft(t, L"", L"language") == L"fi", "left from the first choice: the last");
        page_act(page, kDown, env, now);
        page_act(page, kAccept, env, now);
        check(in_draft(t, L"", L"theme") == L"dark", "A on a choice: the next one");
        page.row = row_index(t, L"volume");
        page_act(page, kRight, env, now);
        check(in_draft(t, L"", L"volume") == L"81", "right on a number: one step up");
        page.repeats = 25;
        page_act(page, kRight, env, now);
        page_act(page, kRight, env, now);
        page.repeats = 0;
        check(in_draft(t, L"", L"volume") == L"100" && page.status.find("highest") == std::string::npos,
              "held long: ten steps at once, up to its highest");
        page_act(page, kRight, env, now);
        check(in_draft(t, L"", L"volume") == L"100" && page.status.find("highest") != std::string::npos,
              "at its highest it stays, and says so");
        page.row = row_index(t, L"scale");
        page_act(page, kRight, env, now);
        check(in_draft(t, L"", L"scale") == L"1.1", "a number with a decimal: steps of 0.1");
        page.row = row_index(t, L"seconds");
        for (int i = 0; i < 40; ++i)
            page_act(page, kLeft, env, now);
        check(in_draft(t, L"", L"seconds") == L"2.0", "down to its lowest, 2");
        page.row = row_index(t, L"key");
        page_act(page, kAccept, env, now);
        check(page.capture, "A on a key: waits for one");
        page_key(page, VK_LCONTROL, VISE_KEY_MOD_CTRL, env);
        check(page.capture, "Ctrl alone: still waiting");
        page_key(page, 'J', VISE_KEY_MOD_CTRL | VISE_KEY_MOD_SHIFT, env);
        check(!page.capture && in_draft(t, L"", L"key") == L"Ctrl+Shift+J" &&
                  shown(*row_named(t, L"key"), env.layouts) == "Ctrl+Shift+J",
              "keys held together, as the mod writes them");
        page_act(page, kAccept, env, now);
        page_key(page, VK_F7, 0, env);
        check(page.capture && page.tone == kWarn, "F7 refused");
        page_key(page, VK_F12, 0, env);
        check(!page.capture && in_draft(t, L"", L"key") == L"F12", "F12 alone");
        page.row = row_index(t, L"pad");
        page_act(page, kAccept, env, now);
        check(page.status.find("can't type text") != std::string::npos && in_draft(t, L"", L"pad") == L"LB+RB+Down",
              "text: the page says where to change it");
        check(t.rows.back().kind != Row::kUndo && file_text(toasts_ini) == kToasts && changed(t),
              "nothing saved yet: no Undo changes, the file as it was");
        page.row = first_row(t);
        page_act(page, kUp, env, now);
        check(page.on_buttons && page.button == 0, "up from the first setting: Ok and Cancel");
        page_act(page, kDown, env, now);
        check(!page.on_buttons && page.row == first_row(t), "down from them: the first setting");
        page_act(page, kBack, env, now);
        check(page.mode == kWindow && page.on_buttons && page.button == 0 && page.status.find("Keep the changes?") == 0,
              "B with changes: to Ok and Cancel first");
        page_act(page, kRight, env, now);
        page_act(page, kRight, env, now);
        check(page.button == 0, "left and right between Ok and Cancel");
        page_act(page, kAccept, env, now);
        check(page.mode == kList && settings_changed(t) && file_text(toasts_ini) == kToasts &&
                  page.status.find("saved when you leave") != std::string::npos,
              "Ok: the changes kept, saved once the page is left");

        // Weather: Cancel drops what the window changed.
        const std::wstring weather_ini = user + L"\\Weather.ini";
        check(open_mod(page, "Weather"), "Weather's window");
        ModRow& w = page.mods[static_cast<std::size_t>(page.mod)];
        check(page.row == row_index(w, L"enabled"), "the first setting under the first heading");
        page_act(page, kAccept, env, now);
        check(in_draft(w, L"weather", L"enabled") == L"0" && page.status == "Enabled is now Off.", "a toggle: on to off");
        page_act(page, kBack, env, now);
        page_act(page, kRight, env, now);
        page_act(page, kAccept, env, now);
        check(page.mode == kList && !settings_changed(w) && in_draft(w, L"weather", L"enabled") == L"1" &&
                  page.status == "The changes to Weather's settings are dropped.",
              "Cancel: what the window changed is dropped");
        open_mod(page, "Weather");
        ModRow& w2 = page.mods[static_cast<std::size_t>(page.mod)];
        page.row = row_index(w2, L"variance");
        page_act(page, kRight, env, now);
        check(in_draft(w2, L"weather", L"variance") == L"low" &&
                  page.status.find("(each lasts 3 to 8 hours)") != std::string::npos,
              "after the last choice the first, and what it means");
        page.row = row_index(w2, L"key_next_weather");
        const auto press = [&](uint32_t vk) {
            page_act(page, kAccept, env, now);
            page_key(page, vk, 0, env);
            return in_draft(page.mods[static_cast<std::size_t>(page.mod)], L"dev", L"key_next_weather");
        };
        check(press(VK_HOME) == L"Home" && press('J') == L"0x4A" && press(VK_F11) == L"F11" && press(VK_F13) == L"0x7C" &&
                  press(VK_NUMPAD5) == L"NumPad5" && press(VK_DELETE) == L"Delete",
              "a key as the mod's notes name keys: Home, J as 0x4A, F11, F13 as 0x7C, NumPad5, Delete");
        check(press(VK_NEXT) == L"PageDown" && in_draft(w2, L"dev", L"key_storm") == L"Delete" &&
                  page.status.find("Storm key took Del") != std::string::npos,
              "a key another key of the mod has: they swap");
        check(press(VK_INSERT) == L"PageDown" && page.capture && page.status.find("VISE") != std::string::npos,
              "Insert is VISE's menu key");
        page_key(page, VK_ESCAPE, 0, env);
        check(!page.capture, "Esc cancels the wait");
        // 3.5.2: VISE's own keys as its settings say (vise_own_keys).
        {
            using V = std::vector<uint32_t>;
            const auto vks = [](const std::vector<std::pair<uint32_t, std::string>>& keys) {
                V v;
                for (const auto& k : keys)
                    v.push_back(k.first);
                return v;
            };
            check(vks(vise_own_keys(std::nullopt, false, true, std::nullopt, true)) == V{VK_INSERT, VK_F4},
                  "VISE's keys by default: Insert and F4 open its menu, Insert reloads ViceHook");
            check(vks(vise_own_keys(std::nullopt, true, true, std::nullopt, false)) == V{VK_INSERT},
                  "with Kerosene.asi beside vise-menu.asi, Insert alone opens the menu");
            check(vks(vise_own_keys(std::string("{\"version\": 1, \"ui\": {\"toggle_vk\": 115}}"), false, true,
                                    std::string("[keys]\r\nreload_key=145\r\n"), true)) == V{VK_F4, VK_INSERT, VK_SCROLL},
                  "the menu on F4 (Insert kept), ViceHook's reload on Scroll Lock");
            check(vks(vise_own_keys(std::string("{\"ui\":{\"toggle_vk\":36}}"), false, true, std::nullopt, true)) ==
                      V{VK_HOME, VK_INSERT},
                  "the menu on Home: Home, and Insert as ViceHook's reload");
            check(vks(vise_own_keys(std::string("{\"ui\":{\"toggle_vk\":65}}"), false, true,
                                    std::string("[keys]\nreload_key=192\n"), true)) == V{VK_INSERT, VK_F4},
                  "a menu key VISE doesn't allow (A), and ~ to reload: VISE's own defaults");
            check(vks(vise_own_keys(std::nullopt, false, false, std::string("[keys]\nreload_key = 0x7A ; F11\n"), true)) ==
                          V{VK_F11} &&
                      vks(vise_own_keys(std::nullopt, false, false, std::string("[keys]\nreload_key=\n"), true)) ==
                          V{VK_INSERT},
                  "ViceHook.ini's number in hex, and an empty one: ViceHook's Insert");
            check(vks(vise_own_keys(std::nullopt, true, true, std::string("[keys]\nreload_key=0\n"), true)) ==
                          V{VK_INSERT} &&
                      vise_own_keys(std::nullopt, false, false, std::nullopt, false).empty(),
                  "reload_key=0: no reload key; no vise-menu.asi and no ViceHook.dll: no keys of theirs");
        }
        const auto refused = [&](uint32_t vk, const char* why) {
            const bool kept = press(vk) == L"PageDown" && page.capture && page.status.find(why) != std::string::npos;
            page_key(page, VK_ESCAPE, 0, env);
            return kept && !page.capture;
        };
        env.vise_keys = vise_own_keys(std::nullopt, false, true, std::nullopt, true);
        check(refused(VK_F4, "F4 opens VISE's menu."), "F4 is refused: it opens VISE's menu too, as Insert does");
        env.vise_keys = vise_own_keys(std::string("{\"ui\":{\"toggle_vk\":36}}"), false, true,
                                      std::string("[keys]\r\nreload_key=122\r\n"), true);
        check(refused(VK_HOME, "Home opens VISE's menu.") && refused(VK_F11, "F11 reloads ViceHook.") &&
                  press(VK_F4) == L"F4" && press(VK_NEXT) == L"PageDown",
              "the keys VISE's and ViceHook's settings name are refused; F4 is free then");
        env.vise_keys.clear();
        page.row = row_index(w2, L"force");
        page_act(page, kUp, env, now);
        check(page.row == row_index(w2, L"variance"), "up: the setting above");
        page.row = row_index(w2, L"key_next_weather");
        page_act(page, kUp, env, now);
        check(page.row == row_index(w2, L"force"), "up over a heading: the setting above it");
        keep_window(page);

        // Phone Wallpaper: modsettings.ini's keys, and its other settings.
        const std::wstring pw_ini = user + L"\\PhoneWallpaper\\PhoneWallpaper.ini";
        open_mod(page, "Phone Wallpaper");
        ModRow& pw = page.mods[static_cast<std::size_t>(page.mod)];
        page_act(page, kDown, env, now);
        page_act(page, kAccept, env, now);
        check(page.capture && page.status.find("Move left") != std::string::npos, "A on a key: waits for one");
        page_key(page, VK_RETURN, 0, env);
        check(page.capture && page.status.find("A button") != std::string::npos, "Enter is refused as the game's A button");
        page_key(page, 'H', VISE_KEY_MOD_SHIFT, env);
        check(!page.capture && pw.rows[1].vk == 'H' && pw.rows[1].held == 0 &&
                  lookup(read_pairs(*settings_text(pw)), L"move_left_key") == L"H" &&
                  page.status.find("Headlights") != std::string::npos,
              "H for Move left (Shift ignored), the game's Headlights said");
        page_act(page, kAccept, env, now);
        page_key(page, 'O', 0, env);
        check(lookup(read_pairs(*settings_text(pw)), L"move_left_key") == L"O" &&
                  lookup(read_pairs(*settings_text(pw)), L"zoom_in_key") == L"H" &&
                  page.status.find("Zoom in took H") != std::string::npos,
              "a key another key has is swapped with it");
        page_act(page, kExtra, env, now);
        check(pw.rows[1].vk == 'J' && lookup(read_pairs(*settings_text(pw)), L"move_left_key") == L"J",
              "X gives a key its default");
        if (!finnish.empty()) {
            page.row = 7;
            page_act(page, kAccept, env, now);
            page_key(page, VK_OEM_7, 0, env);
            check(lookup(read_pairs(*settings_text(pw)), L"fit_key") == L"\u00C4" && pw.rows[7].vk == VK_OEM_7,
                  "a key named by its character is written as it (\xC3\x84)");
        }
        page.row = row_index(pw, L"aspect");
        page_act(page, kRight, env, now);
        check(lookup(read_pairs(*settings_text(pw)), L"aspect") == L"0.65", "its other settings: aspect up a step");
        page.row = row_index(pw, L"camera");
        page_act(page, kAccept, env, now);
        check(lookup(read_pairs(*settings_text(pw)), L"camera") == L"0" && page.status.find("Camera is now Off.") == 0,
              "camera off");
        int defaults = -1;
        for (std::size_t i = 0; i < pw.rows.size(); ++i) {
            if (pw.rows[i].kind == Row::kDefaults)
                defaults = static_cast<int>(i);
        }
        page.row = defaults;
        page_act(page, kAccept, env, now);
        const Pairs restored = read_pairs(*settings_text(pw));
        check(lookup(restored, L"zoom_in_key") == L"O" && lookup(restored, L"fit_key") == L"\u00D6" &&
                  lookup(restored, L"camera") == L"0" && page.tone == kGood,
              "Restore default keys: the keys only, at one press");
        keep_window(page);

        // Lonely Mod: a refused key; no settings file yet.
        open_mod(page, "Lonely Mod");
        page_act(page, kAccept, env, now);
        page_key(page, 'H', 0, env);
        check(page.capture && page.status.find("can't use H") != std::string::npos, "a key the mod refuses");
        page_key(page, 'B', 0, env);
        check(!page.capture && lookup(read_pairs(*settings_text(page.mods[static_cast<std::size_t>(page.mod)])), L"go") == L"B",
              "a mod with no settings file yet: one is made for it");
        {
            Page menu = page;
            page_act(menu, kAccept, env, now);
            page_act(menu, kClose, env, now);
            check(menu.close && !menu.capture, "Menu closes the page, even while it waits for a key");
        }
        keep_window(page);
        // Other mods with the same key.
        open_mod(page, "Editor");
        ModRow& ed = page.mods[static_cast<std::size_t>(page.mod)];
        page.row = row_index(ed, L"editor_key");
        page_act(page, kAccept, env, now);
        page_key(page, 'B', 0, env);
        check(in_draft(ed, L"", L"editor_key") == L"0x42" &&
                  page.status.find("Lonely Mod uses it too (Go)") != std::string::npos,
              "a key another mod has is said");
        page.row = row_index(ed, L"copy_mode");
        page_act(page, kRight, env, now);
        check(page.status == "Copy mode is now 1 (clothes).", "a numbered choice and what it means");
        check(repeats(page, kUp) && !repeats(page, kLeft), "left and right don't repeat on a choice");
        page.row = row_index(ed, L"period");
        check(repeats(page, kRight), "they repeat on a number");
        keep_window(page);

        // Leaving: the question, then Ok saves it all.
        check(any_changes(page) && changes_words(page) ==
                                       "You changed the settings of Editor, Lonely Mod, Phone Wallpaper, Toasts and Weather.",
              "what changed, in words");
        check(change_count(page) == 5, "five mods' settings: five changes");
        page_act(page, kBack, env, now);
        check(page.mode == kLeave && page.button == kLeaveOk && !page.close, "B with changes: the question first");
        page_act(page, kLeft, env, now);
        check(page.button == kLeaveCancel, "left from Ok: round to Cancel");
        page_act(page, kRight, env, now);
        page_act(page, kBack, env, now);
        check(page.mode == kList && !page.close && any_changes(page), "B: back to the list, the changes kept");
        leave_by(page, kLeaveOk);
        check(page.close && !page.restart && !any_changes(page), "Ok: saved, and the page closes");
        check(value_in(toasts_ini, L"", L"language") == L"fi" && value_in(toasts_ini, L"", L"theme") == L"dark" &&
                  value_in(toasts_ini, L"", L"volume") == L"100" && value_in(toasts_ini, L"", L"key") == L"F12" &&
                  file_text(toasts_ini).find("\nlanguage = fi\n") != std::string::npos &&
                  value_in(weather_ini, L"weather", L"enabled") == L"1" &&
                  value_in(weather_ini, L"weather", L"variance") == L"low" &&
                  value_in(weather_ini, L"dev", L"key_next_weather") == L"PageDown" &&
                  lookup(read_pairs(file_text(pw_ini)), L"camera") == L"0" &&
                  lookup(read_pairs(file_text(user + L"\\Lonely\\lonely.ini")), L"go") == L"B" &&
                  value_in(runner + L"\\plugins\\editor.ini", L"", L"editor_key") == L"0x42",
              "the files written as the windows left them");
        check(backed_up(env, toasts_ini) && read_file(backup_path(env, toasts_ini)).value_or("") == kToasts,
              "a copy of each file from before kept (Undo changes)");
        bool told = false;
        for (const std::string& line : logged)
            told = told || (line.find("Toasts: ") == 0 && line.find("saved in") != std::string::npos);
        check(told, "what was saved is logged");

        // Undo changes: the file back as it was, once saved.
        Page again = fresh_page(env);
        open_mod(again, "Toasts");
        ModRow& t2 = again.mods[static_cast<std::size_t>(again.mod)];
        check(t2.rows.back().kind == Row::kUndo && in_draft(t2, L"", L"language") == L"fi", "Undo changes is there now");
        again.row = static_cast<int>(t2.rows.size()) - 1;
        page_act(again, kAccept, env, now);
        check(*settings_text(t2) == kToasts && in_draft(t2, L"", L"language") == L"auto" && file_text(toasts_ini) != kToasts,
              "Undo changes: as it was before, kept by the page");
        keep_window(again);
        leave_by(again, kLeaveOk);
        check(file_text(toasts_ini) == kToasts, "and saved: the file as it was, byte for byte");
    }

    // --- the arrows as mod keys, and keys the game gets nothing of (PhoneWallpaper 1.6.0) ---
    {
        check(key_code(L"Left", env.layouts) == VK_LEFT && key_code(L"right", env.layouts) == VK_RIGHT &&
                  key_code(L"Up", env.layouts) == VK_UP && key_code(L"DOWN", env.layouts) == VK_DOWN,
              "the arrows by name");
        check(key_label(VK_LEFT) == "Left" && key_label(VK_DOWN) == "Down" && key_text(VK_UP, env.layouts) == L"Up" &&
                  key_text(VK_RIGHT, env.layouts) == L"Right",
              "the arrows named and written back");
        // modsettings.ini as an early PhoneWallpaper 1.6.0 build wrote it (its keys; about= cut short).
        const char kWallpaper16[] =
            "[mod]\r\nname=Phone Wallpaper\r\nversion=1.6.0\r\nfile=PhoneWallpaper.ini\r\nlive=1\r\n"
            "[key]\r\nid=gallery_key\r\nname=Wallpaper window\r\ndefault=P\r\nrefuse=Left, Right, Up, Down\r\n"
            "[key]\r\nid=move_left_key\r\nname=Move left\r\ndefault=Left\r\nalone=1\r\n"
            "[key]\r\nid=move_right_key\r\nname=Move right\r\ndefault=Right\r\nalone=1\r\n"
            "[key]\r\nid=move_up_key\r\nname=Move up\r\ndefault=Up\r\nalone=1\r\n"
            "[key]\r\nid=move_down_key\r\nname=Move down\r\ndefault=Down\r\nalone=1\r\n"
            "[key]\r\nid=zoom_out_key\r\nname=Zoom out\r\ndefault=U\r\nalone=1\r\n"
            "[key]\r\nid=zoom_in_key\r\nname=Zoom in\r\ndefault=O\r\nalone=1\r\n"
            "[key]\r\nid=fit_key\r\nname=Fit the photo\r\ndefault=\xC3\x96\r\nalone=1\r\n"
            "[key]\r\nid=cancel_key\r\nname=Cancel\r\ndefault=N\r\nalone=0\r\n";
        const ModInfo info16 = read_mod_info(kWallpaper16);
        check(info16.keys.size() == 9 && !info16.keys[0].alone && info16.keys[0].refuse.size() == 4 &&
                  info16.keys[1].alone && info16.keys[7].alone && !info16.keys[8].alone,
              "alone=1 read; alone=0 and none are not");
        write_file(user + L"\\PhoneWallpaper\\modsettings.ini", kWallpaper16);
        write_file(user + L"\\PhoneWallpaper\\PhoneWallpaper.ini",
                   "gallery_key=P\r\nmove_left_key=Left\r\nmove_right_key=Right\r\nmove_up_key=Up\r\n"
                   "move_down_key=Down\r\nzoom_out_key=U\r\nzoom_in_key=O\r\nfit_key=\xC3\x96\r\ncancel_key=N\r\n");
        Env arrows = env;
        arrows.controls = read_controls("DpadUp = Up\r\nDpadDown = Down\r\nDpadLeft = Left\r\nDpadRight = E, Right\r\n"
                                        "Headlights = H\r\n");
        Page page = fresh_page(arrows);
        check(open_mod(page, "Phone Wallpaper"), "Phone Wallpaper 1.6.0's window");
        ModRow& pw = page.mods[static_cast<std::size_t>(page.mod)];
        const int left = row_index(pw, L"move_left_key"), right = row_index(pw, L"move_right_key"),
                  gallery = row_index(pw, L"gallery_key");
        check(left >= 0 && right >= 0 && gallery >= 0 && pw.rows[left].vk == VK_LEFT && pw.rows[right].vk == VK_RIGHT &&
                  shown(pw.rows[left], arrows.layouts) == "Left" && pw.rows[left].default_vk == VK_LEFT,
              "its move keys show as the arrows, not blank");
        check(pw.rows[left].alone && !pw.rows[gallery].alone && pw.rows[gallery].refuse.size() == 4,
              "the rows carry alone=1 and the Gallery key's refused arrows");
        page.row = left;
        page_act(page, kAccept, arrows, now);
        page_key(page, VK_RIGHT, 0, arrows);
        check(!page.capture && lookup(read_pairs(*settings_text(pw)), L"move_left_key") == L"Right" &&
                  lookup(read_pairs(*settings_text(pw)), L"move_right_key") == L"Left" &&
                  page.status == "Move left is now Right. Move right took Left.",
              "an arrow for an alone key: taken, swapped, no word of the game's D-pad");
        page.row = gallery;
        page_act(page, kAccept, arrows, now);
        page_key(page, VK_LEFT, 0, arrows);
        check(page.capture && page.status.find("can't use Left") != std::string::npos,
              "the Gallery key refuses the arrows (the Gallery uses them)");
        page_key(page, 'H', 0, arrows);
        check(!page.capture && page.status.find("The game also uses H for Headlights under VODKA.") != std::string::npos,
              "a key that isn't alone: the game's use of it is still said");
        page.row = row_index(pw, L"cancel_key");
        page_act(page, kAccept, arrows, now);
        page_key(page, VK_UP, 0, arrows);
        check(!page.capture && page.status.find("The game also uses Up for D-pad up under VODKA.") != std::string::npos,
              "an arrow for a key that isn't alone (alone=0): the game's D-pad is said, as for a letter");
        page.row = left;
        page_act(page, kExtra, arrows, now);
        check(lookup(read_pairs(*settings_text(pw)), L"move_left_key") == L"Left", "X gives an arrow default back");
        build_fixture();   // PhoneWallpaper 1.5.2's files again, for the tests below
    }

    // modsettings.ini as PhoneWallpaper 1.6.0 writes it now: ten keys, about= only for the
    // zoom keys, which have none by default (default= empty).
    const char kWallpaperSpace[] =
        "[mod]\r\nname=Phone Wallpaper\r\nversion=1.6.0\r\nfile=PhoneWallpaper.ini\r\nlive=1\r\n"
        "[key]\r\nid=gallery_key\r\nname=Wallpaper window\r\ndefault=P\r\nrefuse=Left, Right, Up, Down, Space\r\n"
        "[key]\r\nid=move_left_key\r\nname=Move left\r\ndefault=Left\r\nalone=1\r\n"
        "[key]\r\nid=move_right_key\r\nname=Move right\r\ndefault=Right\r\nalone=1\r\n"
        "[key]\r\nid=move_up_key\r\nname=Move up\r\ndefault=Up\r\nalone=1\r\n"
        "[key]\r\nid=move_down_key\r\nname=Move down\r\ndefault=Down\r\nalone=1\r\n"
        "[key]\r\nid=zoom_out_key\r\nname=Zoom out\r\nabout=In the wallpaper window: shows more of the "
        "photo. None by default: the mouse wheel and Num - zoom out.\r\ndefault=\r\nalone=1\r\n"
        "[key]\r\nid=zoom_in_key\r\nname=Zoom in\r\nabout=In the wallpaper window: shows less of the "
        "photo, bigger. None by default: the mouse wheel and Num + zoom in.\r\ndefault=\r\nalone=1\r\n"
        "[key]\r\nid=fit_key\r\nname=Fit the photo\r\ndefault=F\r\nalone=1\r\n"
        "[key]\r\nid=set_key\r\nname=Set as wallpaper\r\ndefault=Space\r\nalone=1\r\n"
        "[key]\r\nid=cancel_key\r\nname=Cancel\r\ndefault=R\r\nalone=1\r\n";
    // PhoneWallpaper.ini's keys as 1.6.0 writes them at its first start.
    const char kWallpaperSpaceKeys[] =
        "gallery_key=P\r\nmove_left_key=Left\r\nmove_right_key=Right\r\nmove_up_key=Up\r\nmove_down_key=Down\r\n"
        "zoom_out_key=\r\nzoom_in_key=\r\nfit_key=F\r\nset_key=Space\r\ncancel_key=R\r\n";
    // --- Space as a mod key (PhoneWallpaper 1.6.0's Set as wallpaper) ---
    {
        check(key_code(L"Space", env.layouts) == VK_SPACE && key_code(L"space", env.layouts) == VK_SPACE &&
                  key_label(VK_SPACE) == "Space" && key_text(VK_SPACE, env.layouts) == L"Space",
              "Space by name, named and written back");
        const ModInfo info = read_mod_info(kWallpaperSpace);
        check(info.keys.size() == 10 && info.keys[0].refuse.size() == 5 && info.keys[8].alone &&
                  info.keys[5].default_text.empty() && info.keys[6].default_text.empty(),
              "ten keys; the Gallery key refuses Space too; the zoom keys' default= is empty");
        write_file(user + L"\\PhoneWallpaper\\modsettings.ini", kWallpaperSpace);
        write_file(user + L"\\PhoneWallpaper\\PhoneWallpaper.ini", kWallpaperSpaceKeys);
        Env space = env;
        space.controls = read_controls("Handbrake = Space\r\nX = Space\r\nHeadlights = H\r\n");
        Page page = fresh_page(space);
        check(open_mod(page, "Phone Wallpaper"), "Phone Wallpaper 1.6.0's window, with Set as wallpaper");
        ModRow& pw = page.mods[static_cast<std::size_t>(page.mod)];
        const int set = row_index(pw, L"set_key"), fit = row_index(pw, L"fit_key"), gallery = row_index(pw, L"gallery_key");
        check(set >= 0 && fit >= 0 && gallery >= 0 && pw.rows[set].vk == VK_SPACE &&
                  shown(pw.rows[set], space.layouts) == "Space" && pw.rows[set].default_vk == VK_SPACE,
              "Set as wallpaper shows as Space, not blank");
        // While the page waits for a key, Space is the new key (not X's On/Off).
        page.row = fit;
        page_act(page, kAccept, space, now);
        page_key(page, VK_SPACE, 0, space);
        check(!page.capture && lookup(read_pairs(*settings_text(pw)), L"fit_key") == L"Space" &&
                  lookup(read_pairs(*settings_text(pw)), L"set_key") == L"F" &&
                  page.status.find("is now Space") != std::string::npos && page.status.find("took F") != std::string::npos &&
                  page.status.find("The game also uses") == std::string::npos,
              "Space for an alone key: taken, swapped, no word of the game's handbrake");
        page.row = gallery;
        page_act(page, kAccept, space, now);
        page_key(page, VK_SPACE, 0, space);
        check(page.capture && page.status.find("can't use Space") != std::string::npos,
              "the Gallery key refuses Space (the Gallery uses it)");
        page_key(page, VK_ESCAPE, 0, space);
        check(!page.capture && lookup(read_pairs(*settings_text(pw)), L"gallery_key") == L"P", "Esc: the Gallery key stays P");
        page.row = fit;
        page_act(page, kExtra, space, now);
        check(lookup(read_pairs(*settings_text(pw)), L"fit_key") == L"F" &&
                  lookup(read_pairs(*settings_text(pw)), L"set_key") == L"Space",
              "X gives Fit its F back, and Set as wallpaper its Space");
        // A key with none by default (1.6.0's zoom keys, default= empty).
        const int zoom_out = row_index(pw, L"zoom_out_key"), zoom_in = row_index(pw, L"zoom_in_key");
        check(zoom_out >= 0 && zoom_in >= 0 && pw.rows[zoom_out].declared && !pw.rows[zoom_out].default_vk &&
                  !pw.rows[zoom_out].vk && shown(pw.rows[zoom_out], space.layouts) == "None" &&
                  shown(pw.rows[zoom_in], space.layouts) == "None",
              "the zoom keys: none by default, shown as None");
        check(row_words(pw, pw.rows[zoom_out]).find("None by default: the mouse wheel") != std::string::npos &&
                  row_words(pw, pw.rows[zoom_out]).find("Default:") == std::string::npos,
              "a zoom key's info line: the mod's own words on it, no Default: of a key");
        page.row = zoom_out;
        page_act(page, kExtra, space, now);
        check(page.status.find("Zoom out already has its default: no key.") == 0 && page.tone == kPlain &&
                  lookup(read_pairs(*settings_text(pw)), L"zoom_out_key").empty(),
              "X on a zoom key with no key: it says that is its default, and changes nothing");
        page_act(page, kAccept, space, now);
        page_key(page, 'U', 0, space);
        check(!page.capture && lookup(read_pairs(*settings_text(pw)), L"zoom_out_key") == L"U" &&
                  shown(pw.rows[zoom_out], space.layouts) == "U",
              "Zoom out set to U");
        page_act(page, kExtra, space, now);
        check(page.status.find("Zoom out is back to its default: no key.") == 0 && page.tone == kGood &&
                  !pw.rows[zoom_out].vk && shown(pw.rows[zoom_out], space.layouts) == "None" &&
                  settings_text(pw)->find("zoom_out_key=\r\n") != std::string::npos,
              "X on it now: no key again, and zoom_out_key= stays in the file, empty");
        page.row = zoom_in;
        page_act(page, kAccept, space, now);
        page_key(page, 'O', 0, space);
        page.row = fit;
        page_act(page, kAccept, space, now);
        page_key(page, 'G', 0, space);
        check(lookup(read_pairs(*settings_text(pw)), L"zoom_in_key") == L"O" &&
                  lookup(read_pairs(*settings_text(pw)), L"fit_key") == L"G",
              "Zoom in set to O, Fit to G");
        int defaults = -1;
        for (std::size_t i = 0; i < pw.rows.size(); ++i) {
            if (pw.rows[i].kind == Row::kDefaults)
                defaults = static_cast<int>(i);
        }
        page.row = defaults;
        page_act(page, kAccept, space, now);
        const Pairs restored = read_pairs(*settings_text(pw));
        check(lookup(restored, L"zoom_in_key").empty() && lookup(restored, L"zoom_out_key").empty() &&
                  lookup(restored, L"fit_key") == L"F" && lookup(restored, L"set_key") == L"Space" &&
                  shown(pw.rows[zoom_in], space.layouts) == "None" && shown(pw.rows[fit], space.layouts) == "F",
              "Restore default keys: the zoom keys none again, Fit F");
        build_fixture();   // PhoneWallpaper 1.5.2's files again, for the tests below
    }

    // --- VODKA's own settings (F10): the page leaves them the input ---
    {
        const HINSTANCE self = GetModuleHandleW(nullptr);
        WNDCLASSW game_class{};
        game_class.lpfnWndProc = DefWindowProcW;
        game_class.hInstance = self;
        game_class.lpszClassName = L"ManageModsTestGame";
        WNDCLASSW input_class = game_class;
        input_class.lpszClassName = L"VodkaSettingsInput";
        check(RegisterClassW(&game_class) != 0 && RegisterClassW(&input_class) != 0, "test window classes");
        HWND game = CreateWindowExW(0, L"ManageModsTestGame", L"game", WS_OVERLAPPEDWINDOW, 0, 0, 640, 360, nullptr,
                                    nullptr, self, nullptr);
        check(game && !vodka_settings_in(game), "no VODKA input window in the game's: no settings open");
        HWND other = CreateWindowExW(0, L"ManageModsTestGame", L"child", WS_CHILD, 0, 0, 10, 10, game, nullptr, self,
                                     nullptr);
        check(other && !vodka_settings_in(game), "another child window: still none");
        HWND input = CreateWindowExW(WS_EX_NOPARENTNOTIFY, L"VodkaSettingsInput", nullptr, WS_CHILD | WS_VISIBLE, 0, 0,
                                     640, 360, game, nullptr, self, nullptr);
        check(input && vodka_settings_in(game), "VODKA's input window in the game's: its settings are open");
        check(!vodka_settings_in(other) && !vodka_settings_in(nullptr), "only the window it sits in counts");
        DestroyWindow(input);
        check(!vodka_settings_in(game), "the input window gone: the settings closed");
        DestroyWindow(game);
        check(!vodka_settings_in(game), "a window that is gone: none");
        UnregisterClassW(L"VodkaSettingsInput", self);
        UnregisterClassW(L"ManageModsTestGame", self);
    }

    // --- turning mods on and off ---
    {
        Page page = fresh_page(env);
        page.mod = mod_index(page, "Living");
        const int living_at = page.mod;
        page_act(page, kLeft, env, now);
        ModRow* living = &page.mods[static_cast<std::size_t>(page.mod)];
        check(living->name == "Living" && !living->want_on && living->on && page.mod == living_at &&
                  living->group == 0 && page.status == "Living turns off when the game restarts.",
              "left: off; it stays where it is while the page is up (in its group as it opened), the highlight on it");
        {
            std::vector<ModRow> next = page.mods;
            sort_mods(next);
            int pos = -1, last_on = -1;
            for (std::size_t i = 0; i < next.size(); ++i) {
                if (next[i].name == "Living")
                    pos = static_cast<int>(i);
                if (next[i].want_on)
                    last_on = static_cast<int>(i);
            }
            check(pos > last_on && next[static_cast<std::size_t>(pos)].group == 1 && next[static_cast<std::size_t>(pos) + 1].name == "Napping",
                  "the next time the page opens it is among the mods turned off, by its name");
        }
        page_act(page, kLeft, env, now);
        check(!page.mods[static_cast<std::size_t>(page.mod)].want_on && page.mods[static_cast<std::size_t>(page.mod)].name == "Living",
              "left again: it stays off");
        check(change_count(page) == 1, "one mod turned off: one change, 'the change'");
        page.mod = mod_index(page, "Parked");
        const int parked_at = page.mod;
        page_act(page, kRight, env, now);
        check(page.mods[static_cast<std::size_t>(page.mod)].name == "Parked" && page.mods[static_cast<std::size_t>(page.mod)].want_on &&
                  page.mod == parked_at && page.mods[static_cast<std::size_t>(page.mod)].group == 1,
              "right: on; it stays among the mods turned off until the page opens again");
        {
            std::vector<ModRow> next = page.mods;
            sort_mods(next);
            int pos = -1;
            for (std::size_t i = 0; i < next.size(); ++i)
                pos = next[i].name == "Parked" ? static_cast<int>(i) : pos;
            const std::size_t i = static_cast<std::size_t>(pos);
            check(pos > 0 && next[i].group == 0 && next[i - 1].name == "Lone script" && next[i + 1].name == "Phone Wallpaper",
                  "the next time: among the mods turned on, by its name");
        }
        page.mod = mod_index(page, "Sleeper");
        page_act(page, kExtra, env, now);
        page.mod = mod_index(page, "Napping");
        page_act(page, kExtra, env, now);
        check(page.mods[static_cast<std::size_t>(page.mod)].want_on &&
                  page.status == "Napping starts once saved, when you're back in the game.",
              "X turns it the other way; a script starts once the game goes on");
        page.mod = mod_index(page, "VI-Presence");
        page_act(page, kExtra, env, now);
        page.mod = mod_index(page, "Shared");
        page_act(page, kExtra, env, now);
        page.mod = mod_index(page, "Shared");
        page_act(page, kExtra, env, now);
        check(page.status == "Shared stays on." && !changed(page.mods[static_cast<std::size_t>(mod_index(page, "Shared"))]),
              "on and off again: no change");
        check(changes_words(page) == "You turned off Living and VI-Presence, and turned on Napping, Parked and Sleeper.",
              "the question says what changes");
        check(change_count(page) == 5, "five changes: the restart line says 'the changes'");
        page_act(page, kAlt, env, now);
        check(opened.empty() && page.status == "The page knows no GitHub page of Shared.", "Y on a mod without a page");
        page.mod = mod_index(page, "VI-Presence");
        page_act(page, kAlt, env, now);
        check(opened.size() == 1 && opened[0] == "https://github.com/IkBrian/VI-Presence" &&
                  page.status == "github.com/IkBrian/VI-Presence opens in your browser.",
              "Y: the mod's GitHub page in the browser");
        leave_by(page, kLeaveOk);
        check(page.close, "Ok: saved");
        check(!path_exists(runner + L"\\mods\\Living.asi") && path_exists(runner + L"\\mods\\Living.asi.disabled") &&
                  !path_exists(apps + L"\\living-cars") && path_exists(apps + L"\\.disabled\\living-cars\\app.json") &&
                  path_exists(user + L"\\Parked.dll") && !path_exists(user + L"\\Parked.dll.disabled") &&
                  path_exists(runner + L"\\plugins\\Sleeper.asi") && path_exists(runner + L"\\scripts\\napping.luau") &&
                  path_exists(user + L"\\VI-Presence.dll.disabled") && path_exists(apps + L"\\other-app"),
              "the files moved: X.dll.disabled, a plugin or script out of .disabled, a mod's phone app with it");
        check(env.turned->size() == 5, "the mods turned this run are kept");
        Page next = fresh_page(env);
        const auto get = [&](const char* name) -> const ModRow& { return next.mods[static_cast<std::size_t>(mod_index(next, name))]; };
        check(!get("Living").on && get("Living").files.size() == 2 && !get("Living").files[1].on &&
                  get("Parked").on && !get("Parked").running && get("Parked").state == "On: it starts when the game restarts" &&
                  tag_of(get("Parked")) == "After restart" && !get("VI-Presence").on && get("VI-Presence").running &&
                  get("VI-Presence").state == "Off: it runs until the game restarts" &&
                  tag_of(get("VI-Presence")) == "Until restart" && tag_of(get("Toasts")).empty() &&
                  tag_of(get("Refused")) == "Not running",
              "found again: as turned, and what runs until the game restarts");
        // Back on, and Living's app with it.
        next.mod = mod_index(next, "Living");
        page_act(next, kRight, env, now);
        leave_by(next, kLeaveOk);
        check(path_exists(runner + L"\\mods\\Living.asi") && path_exists(apps + L"\\living-cars\\app.json") &&
                  !path_exists(apps + L"\\.disabled\\living-cars"),
              "turned on again: its files back");

        // A file that can't move: the ones moved before it go back.
        CreateDirectoryW((apps + L"\\.disabled").c_str(), nullptr);
        write_file(apps + L"\\.disabled\\living-cars", "in the way");
        Page stuck = fresh_page(env);
        stuck.mod = mod_index(stuck, "Living");
        page_act(stuck, kLeft, env, now);
        leave_by(stuck, kLeaveOk);
        check(!stuck.close && stuck.mode == kList && stuck.tone == kWarn &&
                  stuck.status == "Couldn't save Living (living-cars: there is a living-cars there already). The rest is "
                                  "saved." &&
                  path_exists(runner + L"\\mods\\Living.asi") && !path_exists(runner + L"\\mods\\Living.asi.disabled") &&
                  path_exists(apps + L"\\living-cars\\app.json"),
              "a move refused: the mod's other files back where they were, and the page says so");
        DeleteFileW((apps + L"\\.disabled\\living-cars").c_str());

        // Cancel drops it all.
        const std::string weather_before = file_text(user + L"\\Weather.ini");
        Page cancel = fresh_page(env);
        cancel.mod = mod_index(cancel, "Toasts");
        page_act(cancel, kLeft, env, now);
        open_mod(cancel, "Weather");
        page_act(cancel, kAccept, env, now);
        keep_window(cancel);
        leave_by(cancel, kLeaveCancel);
        check(cancel.close && !any_changes(cancel) && cancel.mods[static_cast<std::size_t>(mod_index(cancel, "Toasts"))].want_on &&
                  path_exists(user + L"\\Toasts.dll") && file_text(user + L"\\Weather.ini") == weather_before,
              "Cancel: nothing saved, nothing moved");

        // Save & Restart: saved, then the game restarts.
        Page restart = fresh_page(env);
        restart.mod = mod_index(restart, "Toasts");
        page_act(restart, kLeft, env, now);
        restart_error = "the game's window wasn't found";
        leave_by(restart, kLeaveRestart);
        check(restarts == 1 && !restart.close && restart.mode == kList && restart.tone == kWarn &&
                  restart.status == "Saved. The game couldn't restart (the game's window wasn't found): restart it yourself." &&
                  path_exists(user + L"\\Toasts.dll.disabled"),
              "Save & Restart where the game can't restart: saved, and the page says so");
        Page restart2 = fresh_page(env);
        restart2.mod = mod_index(restart2, "Toasts");
        page_act(restart2, kRight, env, now);
        restart_error.clear();
        leave_by(restart2, kLeaveRestart);
        check(restarts == 2 && restart2.close && restart2.restart && path_exists(user + L"\\Toasts.dll"),
              "Save & Restart: saved, the game restarts, the page closes");
        Page quiet = fresh_page(env);
        page_act(quiet, kBack, env, now);
        check(quiet.close && quiet.mode == kList && restarts == 2, "B with nothing changed: no question, the page closes");

        // Closed by the Menu button: what changed is kept for the next time.
        Page menu = fresh_page(env);
        menu.mod = mod_index(menu, "Toasts");
        page_act(menu, kLeft, env, now);
        open_mod(menu, "Weather");
        page_act(menu, kAccept, env, now);
        keep_window(menu);
        page_act(menu, kClose, env, now);
        const std::vector<Pending> pending = pending_of(menu);
        check(menu.close && pending.size() == 2 && path_exists(user + L"\\Toasts.dll"), "Menu: closed, nothing saved");
        Page back = fresh_page(env);
        check(apply_pending(back, pending, env) == 2 &&
                  !back.mods[static_cast<std::size_t>(mod_index(back, "Toasts"))].want_on &&
                  in_draft(back.mods[static_cast<std::size_t>(mod_index(back, "Weather"))], L"weather", L"enabled") == L"0",
              "opened again: the changes are back, not saved yet");
        write_file(user + L"\\Weather.ini", std::string(kWeather) + "; changed meanwhile\r\n");
        Page changed_meanwhile = fresh_page(env);
        check(apply_pending(changed_meanwhile, pending, env) == 1 &&
                  !settings_changed(changed_meanwhile.mods[static_cast<std::size_t>(mod_index(changed_meanwhile, "Weather"))]),
              "a file changed meanwhile: its changes are dropped");
        write_file(user + L"\\Weather.ini", kWeather);

        // A mod another needs.
        Page needs;
        ModRow kit, living_app;
        kit.name = "Phone Kit";
        kit.key = L"phonekit";
        kit.files.push_back({L"x\\phone-kit.asi", L"x\\.disabled\\phone-kit.asi", true, false});
        living_app.name = "ViceLiving";
        living_app.key = L"viceliving";
        living_app.needs = "Phone Kit";
        living_app.files.push_back({L"y\\ViceLiving.asi", L"y\\ViceLiving.asi.disabled", false, false});
        living_app.on = living_app.want_on = false;
        needs.mods = {kit, living_app};
        sort_mods(needs.mods);
        needs.mod = mod_index(needs, "ViceLiving");
        page_act(needs, kRight, env, now);
        check(needs.tone == kGood, "turned on with what it needs on: fine");
        needs.mod = mod_index(needs, "Phone Kit");
        page_act(needs, kLeft, env, now);
        check(needs.tone == kWarn && needs.status.find("ViceLiving needs it.") != std::string::npos,
              "turning off a mod another needs: said");
        needs.mod = mod_index(needs, "ViceLiving");
        page_act(needs, kLeft, env, now);
        page_act(needs, kRight, env, now);
        check(needs.tone == kWarn && needs.status.find("It needs Phone Kit, which is off.") != std::string::npos,
              "turning on a mod whose need is off: said");
    }
    {
        Page empty;
        page_act(empty, kAccept, env, 0.0);
        page_act(empty, kBack, env, 0.0);
        check(empty.close, "the empty page closes on B");
        Page empty2;
        page_act(empty2, kClose, env, 0.0);
        check(empty2.close, "the empty page closes on Menu");
    }

    // --- Street Scene: its settings here once its phone app is gone ---
    const std::string street_kept =
        "{\"set_accept\":2,\"set_cops\":3,\"set_rivals\":3,\"set_rubber\":false,\"set_sound\":3,\"set_spots\":1}";
    const std::wstring st_runner = root + L"\\runner2", st_json = st_runner + L"\\scripts\\.data\\street_scene_settings.json";
    for (const std::wstring& f : {st_runner, st_runner + L"\\plugins", st_runner + L"\\scripts",
                                  st_runner + L"\\scripts\\.data"})
        CreateDirectoryW(f.c_str(), nullptr);
    write_file(st_runner + L"\\plugins\\vise-luau.asi", "MZ");
    write_file(st_runner + L"\\scripts\\street_scene.luau", "-- race");
    write_file(st_runner + L"\\scripts\\street_scene_settings.luau.before-mod-settings", "-- app");
    write_file(st_json, street_kept);
    Places st_at;
    st_at.plugins = st_runner + L"\\plugins";
    st_at.scripts = st_runner + L"\\scripts";
    st_at.self = L"ManageMods.asi";
    st_at.vise_own = at.vise_own;
    std::vector<std::pair<std::string, std::string>> sent;
    const auto street_env = [&](const wchar_t* backups) {
        Env e = env;
        e.loaded = [](const std::wstring& path) { return lower(leaf(path)) == L"vise-luau.asi"; };
        e.emit = [&sent](const std::string& name, const std::string& json) { sent.emplace_back(name, json); };
        e.street_rep = [] { return std::make_pair(std::string("Rookie  (120)"), std::string("Street at 200")); };
        e.backups = root + L"\\" + backups;
        e.backed_up = std::make_shared<std::vector<std::wstring>>();
        return e;
    };
    Env st_env = street_env(L"street_backups");
    {
        const auto members = json_members(street_kept);
        check(members && members->size() == 6 && (*members)[3].first == "set_rubber" &&
                  (*members)[3].second == "false" && json_object_text(*members) == street_kept,
              "Street Scene: its storage file read, and written back as it was");
        const auto odd = json_members("\xEF\xBB\xBF { \"a\" : \"x\\\"y\\u00e4\\ud83d\\ude00\" , \"b\": [1, {\"c\": \"]\"}], "
                                      "\"d\": null }\r\n");
        check(odd && odd->size() == 3 && json_text((*odd)[0].second) == std::string("x\"y\xC3\xA4\xF0\x9F\x98\x80") &&
                  (*odd)[1].second == "[1, {\"c\": \"]\"}]" && (*odd)[2].second == "null",
              "JSON: strings with escapes, lists and objects as written, null");
        check(!json_members("") && !json_members("[1]") && !json_members("{\"a\":1,}") &&
                  !json_members("{\"a\":1} x") && !json_members("{\"a\" 1}") && !json_members("{\"a\":\"open}") &&
                  !json_members("{\"a\":[1}") && json_members("{}") && json_members(" {} ")->empty(),
              "JSON: what isn't one object is refused");
        check(street_payload(street_kept) == "{\"spots\":1,\"rivals\":3,\"accept\":2,\"cops\":3,\"rubber\":false,\"sound\":3}",
              "Street Scene: its race script's settings event, from the file");
        check(street_payload("") == "{\"spots\":3,\"rivals\":3,\"accept\":2,\"cops\":3,\"rubber\":true,\"sound\":3}" &&
                  street_payload("not json") == street_payload("") &&
                  street_payload("{\"set_spots\":9,\"set_rivals\":2.5,\"set_rubber\":0,\"set_cops\":\"2\"}") ==
                      street_payload(""),
              "Street Scene: its phone app's defaults for what the file doesn't say, or says wrong");
        check(street_rep_texts("{\"rep\":120,\"tier\":\"Rookie\",\"boss\":false,\"next_name\":\"Street\",\"next_at\":200}") ==
                      std::make_pair(std::string("Rookie  (120)"), std::string("Street at 200")) &&
                  street_rep_texts("{\"rep\":950.0,\"tier\":\"Legend\",\"boss\":true,\"next_name\":\"\",\"next_at\":0}")
                          .second == "A boss racer wants you" &&
                  street_rep_texts("{\"rep\":950,\"tier\":\"Legend\",\"boss\":false,\"next_name\":\"\",\"next_at\":0}")
                          .second == "Top tier" &&
                  street_rep_texts("nope").first.empty(),
              "Street Scene: the rep and the next tier, as its phone app wrote them");

        Page sp;
        sp.mods = find_mods(st_at, st_env);
        sp.layouts = st_env.layouts;
        check(sp.mods.size() == 1 && sp.mods[0].name == "Street Scene" && sp.mods[0].link == "github.com/null-pointer-it/vise-street-scene",
              "Street Scene found; its phone app's script, put aside, is no mod");
        {
            const ModRow& sm = sp.mods[0];
            check(sm.street && lower(sm.file) == lower(st_json) && sm.running && sm.takes == Takes::kOnResume &&
                      sm.problem.empty() && sm.note.empty(),
                  "Street Scene without its phone app: its settings are here, in its storage file");
            std::string labels;
            for (const Row& r : sm.rows)
                labels += (labels.empty() ? "" : "|") + r.label + (r.kind == Row::kHeading ? "#" : "") +
                          (r.text.empty() ? "" : "=" + utf8(r.text));
            std::printf("  street scene: %s\n", labels.c_str());
            check(labels == "Street Rep#|Rep=Rookie  (120)|Next=Street at 200|Race Spots#|"
                            "Race Spots=Off|Rivals=Up to 3|Racing#|Drivers Accept=Sometimes|Cops=Normal|"
                            "Rubber Banding=0|Sounds=Normal|How To Race#|Honk Races|Race Spots|Car Meets",
                  "Street Scene's rows: its rep, its settings as the file has them, how to race (Call for a Race is "
                  "a phone tile since 3.3.0)");
            check(row_index(sm, L"call") < 0, "no Call for a Race row");
            check(mod_words(sm, true) == "A opens its settings." &&
                      mod_words(sm, false) == "Enter or a click opens its settings.",
                  "the list says what opens its settings: the pad's A, or Enter and a click");
        }
        const double t = 200.0;
        page_act(sp, kAccept, st_env, t);
        check(sp.mode == kWindow && sp.row == 1 &&
                  row_words(sp.mods[0], sp.mods[0].rows[1]) == "Win races to earn rep. Losing costs a little.",
              "A: its window, its first row, Rep, and what it means");
        page_act(sp, kAccept, st_env, t);
        page_act(sp, kRight, st_env, t);
        check(sent.empty() && sp.status.empty(), "Rep is to read: A and right do nothing");
        sp.row = row_index(sp.mods[0], L"set_spots");
        page_act(sp, kRight, st_env, t);
        check(*settings_text(sp.mods[0]) ==
                      "{\"set_accept\":2,\"set_cops\":3,\"set_rivals\":3,\"set_rubber\":false,\"set_sound\":3,\"set_spots\":2}" &&
                  read_file(st_json).value_or("") == street_kept && sent.empty() && sp.status == "Race Spots is now Rare.",
              "Race Spots to Rare: kept by the page, nothing sent yet");
        sp.row = row_index(sp.mods[0], L"set_rubber");
        page_act(sp, kAccept, st_env, t);
        check(settings_text(sp.mods[0])->find("\"set_rubber\":true") != std::string::npos &&
                  sp.status == "Rubber Banding is now On.",
              "Rubber Banding on");
        sp.on_buttons = true;
        sp.button = 0;
        page_act(sp, kAccept, st_env, t);
        sp.mode = kList;
        page_act(sp, kBack, st_env, t);
        page_act(sp, kAccept, st_env, t);
        check(sp.close && read_file(st_json).value_or("") ==
                              "{\"set_accept\":2,\"set_cops\":3,\"set_rivals\":3,\"set_rubber\":true,\"set_sound\":3,\"set_spots\":2}" &&
                  sent.size() == 1 && sent[0].first == "street_race:settings" &&
                  sent[0].second == "{\"spots\":2,\"rivals\":3,\"accept\":2,\"cops\":3,\"rubber\":true,\"sound\":3}",
              "saved on the way out: the file, and the race script gets the settings");
        Page undo;
        undo.mods = find_mods(st_at, st_env);
        page_act(undo, kAccept, st_env, t);
        undo.row = static_cast<int>(undo.mods[0].rows.size()) - 1;
        check(undo.mods[0].rows.back().kind == Row::kUndo, "Undo changes is there after saving");
        page_act(undo, kAccept, st_env, t);
        undo.on_buttons = true;
        undo.button = 0;
        page_act(undo, kAccept, st_env, t);
        undo.mode = kList;
        page_act(undo, kBack, st_env, t);
        page_act(undo, kAccept, st_env, t);
        check(read_file(st_json).value_or("") == street_kept && sent.size() == 2 && sent[1].second == street_payload(street_kept),
              "Undo changes, saved: the file as it was, and the race script gets it");

        // No file yet: the defaults, and saving makes the file (and .data).
        remove_folder(st_runner + L"\\scripts\\.data");
        Env fresh_env = street_env(L"fresh_backups");
        Page fresh;
        fresh.mods = find_mods(st_at, fresh_env);
        check(row_named(fresh.mods[0], L"set_spots")->text == L"Normal" &&
                  row_named(fresh.mods[0], L"set_rubber")->text == L"1",
              "no file yet: its phone app's defaults");
        page_act(fresh, kAccept, fresh_env, t);
        fresh.row = row_index(fresh.mods[0], L"set_cops");
        page_act(fresh, kLeft, fresh_env, t);
        fresh.on_buttons = true;
        page_act(fresh, kAccept, fresh_env, t);
        page_act(fresh, kBack, fresh_env, t);
        page_act(fresh, kAccept, fresh_env, t);
        check(read_file(st_json).value_or("") == "{\"set_cops\":2}" && sent.size() == 3 &&
                  sent[2].second == "{\"spots\":3,\"rivals\":3,\"accept\":2,\"cops\":2,\"rubber\":true,\"sound\":3}",
              "saving makes the file");

        // A file that isn't JSON: the defaults (said in the log); saving
        // replaces it, and Undo changes has it back.
        write_file(st_json, "{oops");
        Env bad_env = street_env(L"bad_backups");
        const std::size_t logged_before = logged.size();
        Page bad;
        bad.mods = find_mods(st_at, bad_env);
        bool told = false;
        for (std::size_t i = logged_before; i < logged.size(); ++i)
            told = told || logged[i].find("isn't the JSON it should be") != std::string::npos;
        check(told && row_named(bad.mods[0], L"set_sound")->text == L"Normal", "a file that isn't JSON: defaults, and the log says why");
        page_act(bad, kAccept, bad_env, t);
        bad.row = row_index(bad.mods[0], L"set_sound");
        page_act(bad, kRight, bad_env, t);
        bad.on_buttons = true;
        page_act(bad, kAccept, bad_env, t);
        page_act(bad, kBack, bad_env, t);
        page_act(bad, kAccept, bad_env, t);
        check(read_file(st_json).value_or("") == "{\"set_sound\":4}", "saving replaces it");
        Page bad2;
        bad2.mods = find_mods(st_at, bad_env);
        page_act(bad2, kAccept, bad_env, t);
        bad2.row = static_cast<int>(bad2.mods[0].rows.size()) - 1;
        page_act(bad2, kAccept, bad_env, t);
        bad2.on_buttons = true;
        page_act(bad2, kAccept, bad_env, t);
        page_act(bad2, kBack, bad_env, t);
        page_act(bad2, kAccept, bad_env, t);
        check(read_file(st_json).value_or("") == "{oops" && sent.back().second == street_payload(""),
              "and Undo changes puts it back (the race script gets the defaults)");
        write_file(st_json, street_kept);
    }

    // 3.5.0: no "1 / 13" under the list in the game's look either (the user:
    // "Remove the mod count from the in-game Manage Mods as well"): with more
    // mods than fit, the place where 3.4.0 drew it (36, 870), between the list
    // and the restart notice, looks as it does with two mods (all fit).
    build_fixture();
    {
        TestText gdi, few_gdi;
        TestCanvas canvas(1920, 1080), few_canvas(1920, 1080);
        const Painter paint = test_painter(canvas, gdi, false);
        const Painter few_paint = test_painter(few_canvas, few_gdi, false);
        Page many = fresh_page(env);
        Page few = fresh_page(env);
        while (!many.mods.empty() && many.mods.size() < 14)
            many.mods.push_back(many.mods.front());
        while (few.mods.size() > 2)
            few.mods.pop_back();
        const PageLayout L = draw_page(paint, 1920, 1080, many, now);
        const PageLayout F = draw_page(few_paint, 1920, 1080, few, now);
        int differ = 0;
        for (int y = 850; y < 905; ++y)
            for (int x = 30; x < 240; ++x) {
                const std::size_t i = (static_cast<std::size_t>(y) * 1920u + static_cast<std::size_t>(x)) * 4u;
                if (std::abs(canvas.rgba[i] - few_canvas.rgba[i]) + std::abs(canvas.rgba[i + 1] - few_canvas.rgba[i + 1]) +
                        std::abs(canvas.rgba[i + 2] - few_canvas.rgba[i + 2]) > 3)
                    ++differ;
            }
        const bool ok = L.mod_bar.count > L.mod_bar.room && L.mod_bar.room > 0 && F.mod_bar.count <= F.mod_bar.room &&
                        differ == 0 && L.notice.y > 905;
        if (!ok)
            std::printf("     (mods %d of %d shown, two mods: %d of %d; %d pixels differ; the notice at y %.0f)\n",
                        L.mod_bar.room, L.mod_bar.count, F.mod_bar.room, F.mod_bar.count, differ, L.notice.y);
        check(ok, "3.5.0: no \"1 / 13\" in the game's look either: with more mods than fit, nothing is drawn between "
                  "the list and the restart notice");
    }

    // 3.5.0: no "1 / 10" left of Ok under a mod's settings either, in both
    // looks (the user: "the settings panel count can go as well, and if it's
    // in the startup manage mods settings page also, remove it"): with more
    // settings than fit (the Editor's, made longer), that place looks the same
    // on their first setting as on their second, where 3.4.0 drew "1 / n",
    // then "2 / n".
    build_fixture();
    for (const bool start_look : {false, true}) {
        TestText first_gdi, second_gdi;
        TestCanvas first_canvas(1920, 1080), second_canvas(1920, 1080);
        Painter first_paint = test_painter(first_canvas, first_gdi, false);
        Painter second_paint = test_painter(second_canvas, second_gdi, false);
        first_paint.start_look = second_paint.start_look = start_look;
        Page sp = fresh_page(env);
        sp.mod = mod_index(sp, "Editor");
        bool placed = sp.mod >= 0;
        int first = -1, second = -1, differ = 0;
        PageLayout A, B;
        if (placed) {
            open_window(sp);
            ModRow& editor = sp.mods[static_cast<std::size_t>(sp.mod)];
            const int copy_mode = row_index(editor, L"copy_mode");
            while (copy_mode >= 0 && editor.rows.size() < 24)
                editor.rows.push_back(editor.rows[static_cast<std::size_t>(copy_mode)]);
            for (int r = 0; r < static_cast<int>(editor.rows.size()) && second < 0; ++r) {
                if (!selectable(editor.rows[static_cast<std::size_t>(r)]))
                    continue;
                (first < 0 ? first : second) = r;
            }
            sp.row = first;
            A = draw_page(first_paint, 1920, 1080, sp, now);
            sp.row = second;
            B = draw_page(second_paint, 1920, 1080, sp, now);
            placed = second >= 0 && sp.mode == kWindow && A.buttons.size() == 2 && B.buttons.size() == 2 &&
                     A.row_bar.count > A.row_bar.room && A.row_bar.room > 1 &&
                     std::abs(B.buttons[0].y - A.buttons[0].y) < 0.5;
        }
        if (placed) {
            const Box ok = A.buttons[0];
            const int x0 = static_cast<int>(A.window.x), x1 = static_cast<int>(ok.x) - 2;
            const int y0 = static_cast<int>(ok.y), y1 = static_cast<int>(ok.y + ok.h);
            placed = x1 - x0 > 100 && y1 - y0 > 20 && x0 >= 0 && y0 >= 0 && y1 <= 1080;
            for (int y = y0; placed && y < y1; ++y)
                for (int x = x0; x < x1; ++x) {
                    const std::size_t i = (static_cast<std::size_t>(y) * 1920u + static_cast<std::size_t>(x)) * 4u;
                    if (std::abs(first_canvas.rgba[i] - second_canvas.rgba[i]) +
                            std::abs(first_canvas.rgba[i + 1] - second_canvas.rgba[i + 1]) +
                            std::abs(first_canvas.rgba[i + 2] - second_canvas.rgba[i + 2]) > 3)
                        ++differ;
                }
        }
        if (!placed || differ != 0)
            std::printf("     (%s look: settings %d of %d shown, rows %d and %d; %d pixels differ left of Ok)\n",
                        start_look ? "the start menu's" : "the game's", A.row_bar.room, A.row_bar.count, first, second,
                        differ);
        check(placed && differ == 0, start_look ? "3.5.0: no \"1 / 10\" left of Ok under a mod's settings in the start "
                                                  "menu's look"
                                                : "3.5.0: no \"1 / 10\" left of Ok under a mod's settings in the game's "
                                                  "look either");
    }

    // --- the mouse ---
    build_fixture();
    {
        TestText gdi;
        TestCanvas canvas(1920, 1080);
        const Painter paint = test_painter(canvas, gdi, false);
        Env mouse_env = env;
        mouse_env.turned = std::make_shared<std::vector<std::wstring>>();
        Page mp = fresh_page(mouse_env);
        const auto center = [](const Box& b) { return std::make_pair(b.x + b.w / 2, b.y + b.h / 2); };
        PageLayout L = draw_page(paint, 1920, 1080, mp, now);
        const int living_row = mod_index(mp, "Living") - L.mod_first;
        check(L.mod_first == 0 && living_row >= 0 && living_row < static_cast<int>(L.switches.size()) &&
                  inside(L.switches[static_cast<std::size_t>(living_row)], L.mod_rows[static_cast<std::size_t>(living_row)]),
              "each row's switch is in its row");
        if (living_row < 0 || living_row >= static_cast<int>(L.switches.size())) {
            std::printf("FAIL the mouse test can't go on (%d rows shown)\n", static_cast<int>(L.switches.size()));
            return 1;
        }
        auto [sx, sy] = center(L.switches[static_cast<std::size_t>(living_row)]);
        page_click(mp, L, sx, sy, false, mouse_env, now);
        check(!mp.mods[static_cast<std::size_t>(mp.mod)].want_on && mp.mods[static_cast<std::size_t>(mp.mod)].name == "Living" &&
                  mp.mod == living_row && mp.mode == kList,
              "a click on a switch: the mod turns off and stays where it is, the highlight on it");
        mp.mod = 0;   // the list back at its top
        L = draw_page(paint, 1920, 1080, mp, now);
        page_hover(mp, L, L.mod_rows[2].x + 40, L.mod_rows[2].y + 10);
        check(mp.mod == L.mod_first + 2, "the mouse over a mod: it's highlighted");
        page_click(mp, L, L.mod_rows[0].x + 40, L.mod_rows[0].y + 10, false, mouse_env, now);
        check(mp.mode == kWindow && mp.mod == L.mod_first && mp.mods[static_cast<std::size_t>(mp.mod)].name == "Editor",
              "a click on a mod: its settings window");
        L = draw_page(paint, 1920, 1080, mp, now);
        check(L.window.w > 0 && L.buttons.size() == 2 && !L.rows.empty(), "the window's rows and buttons");
        if (L.buttons.size() != 2) {
            std::printf("FAIL the mouse test can't go on\n");
            return 1;
        }
        page_hover(mp, L, L.buttons[1].x + 5, L.buttons[1].y + 5);
        check(mp.on_buttons && mp.button == 1, "the mouse over Cancel: it's highlighted");
        const ModRow& editor = mp.mods[static_cast<std::size_t>(mp.mod)];
        const int copy_mode = row_index(editor, L"copy_mode");
        if (copy_mode >= L.row_first && copy_mode < L.row_first + static_cast<int>(L.rows.size())) {
            const Box& row = L.rows[static_cast<std::size_t>(copy_mode - L.row_first)];
            page_click(mp, L, row.x + 30, row.y + 10, false, mouse_env, now);
            check(mp.row == copy_mode && in_draft(mp.mods[static_cast<std::size_t>(mp.mod)], L"", L"copy_mode") == L"1",
                  "a click on a setting: A on it");
        } else {
            check(false, "Copy mode is on the window's first screen");
        }
        L = draw_page(paint, 1920, 1080, mp, now);
        std::tie(sx, sy) = center(L.buttons[0]);
        page_click(mp, L, sx, sy, false, mouse_env, now);
        check(mp.mode == kList && settings_changed(mp.mods[static_cast<std::size_t>(mp.mod)]), "a click on Ok: kept");
        L = draw_page(paint, 1920, 1080, mp, now);
        int hint_back = -1, hint_toggle = -1;
        for (std::size_t i = 0; i < L.hint_boxes.size(); ++i) {
            if (L.hint_boxes[i].second == kBack)
                hint_back = static_cast<int>(i);
            if (L.hint_boxes[i].second == kExtra)
                hint_toggle = static_cast<int>(i);
        }
        check(hint_back >= 0 && hint_toggle >= 0, "the hints for Back and On / Off are there");
        if (hint_toggle < 0)
            return 1;
        bool hints_apart = true;
        for (std::size_t i = 0; i + 1 < L.hint_boxes.size(); ++i)
            hints_apart = hints_apart && !overlap(L.hint_boxes[i].first, L.hint_boxes[i + 1].first);
        check(hints_apart, "the hints apart");
        std::tie(sx, sy) = center(L.hint_boxes[static_cast<std::size_t>(hint_toggle)].first);
        const bool was_on = mp.mods[static_cast<std::size_t>(mp.mod)].want_on;
        const std::string toggled = mp.mods[static_cast<std::size_t>(mp.mod)].name;
        page_click(mp, L, sx, sy, false, mouse_env, now);
        check(mp.mods[static_cast<std::size_t>(mp.mod)].name == toggled && mp.mods[static_cast<std::size_t>(mp.mod)].want_on != was_on,
              "a click on a hint: what it says (On / Off)");
        mp.mod = mod_index(mp, "VI-Presence");
        L = draw_page(paint, 1920, 1080, mp, now);
        check(L.link.w > 0 && inside(L.link, L.panel), "the GitHub page in the panel");
        std::tie(sx, sy) = center(L.link);
        const std::size_t before = opened.size();
        page_click(mp, L, sx, sy, false, mouse_env, now);
        check(opened.size() == before + 1 && opened.back() == "https://github.com/IkBrian/VI-Presence", "a click on it opens it");
        page_click(mp, L, 5, 5, true, mouse_env, now);
        check(mp.mode == kLeave, "a right click is B: the question, as things changed");
        L = draw_page(paint, 1920, 1080, mp, now);
        check(L.buttons.size() == 3 && inside(L.buttons[0], L.window) && inside(L.buttons[2], L.window),
              "the question's three buttons");
        if (L.buttons.size() != 3) {
            std::printf("FAIL the mouse test can't go on\n");
            return 1;
        }
        page_hover(mp, L, L.buttons[1].x + 5, L.buttons[1].y + 5);
        check(mp.button == kLeaveRestart, "the mouse over Save & Restart");
        std::tie(sx, sy) = center(L.buttons[2]);
        page_click(mp, L, sx, sy, false, mouse_env, now);
        check(mp.close && !any_changes(mp) && path_exists(user + L"\\Shared.asi") &&
                  file_text(runner + L"\\plugins\\editor.ini") == kEditor,
              "a click on Cancel: nothing saved, the page closes");
    }

    // --- the wheel and the scrollbars ---
    build_fixture();
    {
        TestText gdi;
        TestCanvas canvas(1920, 1080);
        const Painter paint = test_painter(canvas, gdi, false);
        Env wheel_env = env;
        wheel_env.turned = std::make_shared<std::vector<std::wstring>>();
        const auto center = [](const Box& b) { return std::make_pair(b.x + b.w / 2, b.y + b.h / 2); };
        Page few = fresh_page(wheel_env);
        few.mods.resize(3);
        PageLayout L = draw_page(paint, 1920, 1080, few, now);
        check(L.mod_bar.track.w == 0.0 && L.mod_bar.thumb.w == 0.0, "a list that fits has no scrollbar");
        page_wheel(few, L, -3, false, 0.0, 0.0);
        check(few.mod_top == 0 && few.mod == 0, "and the wheel leaves it be");

        Page wp = fresh_page(wheel_env);
        const int weather = mod_index(wp, "Weather");
        for (int i = 0; i < 8; ++i) {
            ModRow m = wp.mods[static_cast<std::size_t>(weather)];
            m.name = "Mod number " + std::to_string(i + 1);
            wp.mods.push_back(m);
        }
        sort_mods(wp.mods);
        const int count = static_cast<int>(wp.mods.size());
        wp.mod = 0;
        L = draw_page(paint, 1920, 1080, wp, now);
        const int room = L.mod_bar.room;
        check(L.mod_bar.track.w > 0.0 && L.mod_bar.count == count && room == static_cast<int>(L.mod_rows.size()) &&
                  room > 2 && room < count,
              "a list that doesn't fit: a scrollbar");
        check(L.mod_bar.track.x >= L.list.x + L.list.w && L.mod_bar.grab.x >= L.list.x + L.list.w &&
                  L.mod_bar.grab.x + L.mod_bar.grab.w <= L.panel.x && std::fabs(L.mod_bar.track.y - L.list.y) < 1.0 &&
                  L.mod_bar.track.y + L.mod_bar.track.h <= L.list.y + L.list.h + 1.0,
              "right of the list, as high as its rows, apart from the panel");
        check(inside(L.mod_bar.thumb, L.mod_bar.track) && std::fabs(L.mod_bar.thumb.y - L.mod_bar.track.y) < 0.5 &&
                  std::fabs(L.mod_bar.thumb.h - L.mod_bar.track.h * room / count) < 1.0,
              "its thumb at the top, as long as the part shown");

        page_wheel(wp, L, -1, false, 0.0, 0.0);
        check(wp.mod_top == 1 && wp.mod == 1, "a notch down: the list a row down, the highlight in sight");
        L = draw_page(paint, 1920, 1080, wp, now);
        check(wp.mod_top == 1 && L.mod_first == 1 && L.mod_bar.thumb.y > L.mod_bar.track.y,
              "and it stays there, its thumb lower");
        page_wheel(wp, L, -100, false, 0.0, 0.0);
        L = draw_page(paint, 1920, 1080, wp, now);
        check(wp.mod_top == count - room && wp.mod >= wp.mod_top && wp.mod < wp.mod_top + room &&
                  std::fabs(L.mod_bar.thumb.y + L.mod_bar.thumb.h - (L.mod_bar.track.y + L.mod_bar.track.h)) < 0.5,
              "a long turn: to the end of the list, no further, the thumb at the foot");
        {
            const auto [x3, y3] = center(L.mod_rows[3]);
            page_wheel(wp, L, 2, true, x3, y3);
            check(wp.mod_top == count - room - 2 && wp.mod == wp.mod_top + 3,
                  "two notches up over the list: two rows up, the highlight the mod under the mouse");
        }
        L = draw_page(paint, 1920, 1080, wp, now);
        check(wp.mod_top == count - room - 2, "and the list stays put");
        wp.mod = wp.mod_top + room - 1;
        L = draw_page(paint, 1920, 1080, wp, now);
        page_act(wp, kDown, wheel_env, now);
        L = draw_page(paint, 1920, 1080, wp, now);
        check(wp.mod_top == count - room - 1 && wp.mod == wp.mod_top + room - 1,
              "the keys after it: the list follows the highlight");
        page_hover(wp, L, L.mod_bar.grab.x + 2, L.mod_bar.track.y + 5);
        check(wp.bar_hover == kModBar, "the mouse over the scrollbar: it lights up");
        page_hover(wp, L, L.mod_rows[0].x + 40, L.mod_rows[0].y + 10);
        check(wp.bar_hover == kNoBar, "and not once it's off it");

        page_wheel(wp, L, 100, false, 0.0, 0.0);
        L = draw_page(paint, 1920, 1080, wp, now);
        check(wp.mod_top == 0, "back to the top");
        {
            const double tx = L.mod_bar.track.x + L.mod_bar.track.w / 2;
            const int before_mod = wp.mod;
            page_click(wp, L, tx, L.mod_bar.thumb.y + 10, false, wheel_env, now);
            check(wp.drag == kModBar && wp.mod_top == 0 && wp.mod == before_mod && wp.mode == kList,
                  "a press on the thumb takes it, and nothing else");
            page_drag(wp, L, L.mod_bar.thumb.y + 10 + (L.mod_bar.track.h - L.mod_bar.thumb.h) / (count - room) + 1);
            check(wp.mod_top == 1 && wp.mod >= 1, "dragged a row's worth: the list a row down");
            page_drag(wp, L, L.mod_bar.track.y + L.mod_bar.track.h + 300);
            check(wp.mod_top == count - room && wp.mod >= wp.mod_top && wp.mod < wp.mod_top + room,
                  "dragged past the foot: the end of the list, the highlight in sight");
            page_drag(wp, L, L.mod_bar.track.y - 300);
            check(wp.mod_top == 0 && wp.mod < room, "and past the top: its start");
            wp.drag = kNoBar;   // let go
            L = draw_page(paint, 1920, 1080, wp, now);
            page_click(wp, L, tx, L.mod_bar.track.y + L.mod_bar.track.h - 3, false, wheel_env, now);
            check(wp.drag == kModBar && wp.mod_top == count - room, "a press on the rail: the thumb jumps there");
            wp.drag = kNoBar;
        }
        L = draw_page(paint, 1920, 1080, wp, now);
        {
            bool apart = !L.switches.empty();
            for (const Box& sw : L.switches)
                apart = apart && !overlap(sw, L.mod_bar.grab);
            check(apart, "the switches apart from the scrollbar");
        }

        // The settings window: the Editor's, made longer (Cancel drops it),
        // a heading put in its middle.
        wp.mod = mod_index(wp, "Editor");
        open_window(wp);
        ModRow& editor = wp.mods[static_cast<std::size_t>(wp.mod)];
        const int copy_mode = row_index(editor, L"copy_mode");
        while (copy_mode >= 0 && editor.rows.size() < 24)
            editor.rows.push_back(editor.rows[static_cast<std::size_t>(copy_mode)]);
        Row heading;
        heading.kind = Row::kHeading;
        heading.label = "More";
        const int h = 5;
        editor.rows.insert(editor.rows.begin() + h, heading);
        const int rows = static_cast<int>(editor.rows.size());
        L = draw_page(paint, 1920, 1080, wp, now);
        const int wroom = L.row_bar.room;
        check(L.row_bar.track.w > 0.0 && L.row_bar.count == rows && wroom < rows && wroom > h + 1 &&
                  L.row_bar.track.x >= L.rows[0].x + L.rows[0].w && inside(L.row_bar.grab, L.window) &&
                  !overlap(L.row_bar.grab, L.rows[0]),
              "the window's settings: a scrollbar right of them, in the window");
        page_wheel(wp, L, -h, false, 0.0, 0.0);
        L = draw_page(paint, 1920, 1080, wp, now);
        check(wp.row_top == h && wp.row >= h && wp.row < h + wroom && selectable(editor.rows[static_cast<std::size_t>(wp.row)]),
              "the wheel moves the settings, the highlight on one in sight");
        {
            const auto [x0, y0] = center(L.rows[0]);
            page_wheel(wp, L, -1, true, x0, y0);
            check(wp.row_top == h + 1 && wp.row == h + 1, "a notch more, the mouse on the top row: that row");
        }
        L = draw_page(paint, 1920, 1080, wp, now);
        check(wp.row_top == h + 1, "the heading above doesn't pull the list back");
        {
            const int above = next_row(editor, h + 1, -1);
            const int above_top =
                above > 0 && editor.rows[static_cast<std::size_t>(above - 1)].kind == Row::kHeading ? above - 1 : above;
            page_act(wp, kUp, wheel_env, now);
            L = draw_page(paint, 1920, 1080, wp, now);
            check(above < h && wp.row == above && wp.row_top == above_top,
                  "Up from it: the row above the heading, the list with it");
        }
        page_act(wp, kDown, wheel_env, now);
        L = draw_page(paint, 1920, 1080, wp, now);
        page_wheel(wp, L, -1, false, 0.0, 0.0);
        page_act(wp, kDown, wheel_env, now);
        L = draw_page(paint, 1920, 1080, wp, now);
        check(wp.row >= wp.row_top && wp.row < wp.row_top + wroom, "the keys after the wheel: the highlight in sight");
        wp.capture = true;
        const int top_now = wp.row_top;
        page_wheel(wp, L, -2, false, 0.0, 0.0);
        check(wp.row_top == top_now, "waiting for a key, the wheel does nothing");
        wp.capture = false;
        {
            const double tx = L.row_bar.track.x + L.row_bar.track.w / 2;
            page_click(wp, L, tx, L.row_bar.track.y + L.row_bar.track.h - 2, false, wheel_env, now);
            check(wp.drag == kRowBar && wp.row_top == rows - wroom && wp.row >= wp.row_top && wp.mode == kWindow,
                  "the window's scrollbar pressed at its foot: the last settings");
            page_drag(wp, L, L.row_bar.track.y - 50);
            check(wp.row_top == 0 && wp.row < wroom, "dragged up: the first");
            wp.drag = kNoBar;
        }
        wp.on_buttons = true;
        wp.button = 1;
        L = draw_page(paint, 1920, 1080, wp, now);
        page_wheel(wp, L, -100, false, 0.0, 0.0);
        check(wp.on_buttons && wp.button == 1 && wp.row_top == rows - wroom && wp.row >= wp.row_top,
              "the highlight on Cancel: the wheel moves the settings, Cancel keeps it");
        close_window(wp, false);
        L = draw_page(paint, 1920, 1080, wp, now);
        wp.drag = kRowBar;
        page_drag(wp, L, 500);
        check(wp.drag == kNoBar, "a scrollbar held as its list goes: let go");
        set_on(wp, wp.mod, !wp.mods[static_cast<std::size_t>(wp.mod)].want_on);
        page_act(wp, kBack, wheel_env, now);
        check(wp.mode == kLeave, "a change, then Back: the question");
        L = draw_page(paint, 1920, 1080, wp, now);
        const int top_before = wp.mod_top, mode_before = wp.mode;
        page_wheel(wp, L, -1, false, 0.0, 0.0);
        check(wp.mod_top == top_before && wp.mode == mode_before, "the question on the way out: the wheel does nothing");
    }

    // --- Save & Restart's helper ---
    {
        HelperLine h;
        h.handle = 1234;
        h.app = L"C:\\Windows\\System32\\cmd.exe";
        h.cwd = L"C:\\game dir";
        h.log = L"C:\\logs\\restart.log";
        h.command = L"\"C:\\Windows\\System32\\cmd.exe\" /d /c \"\"%AL_EXE%\" %AL_ARGS% >>\"%AL_LOG%\" 2>&1\"";
        const auto back = read_helper_line(helper_line(h));
        check(back && back->handle == 1234 && back->app == h.app && back->cwd == h.cwd && back->log == h.log &&
                  back->command == h.command,
              "the helper's line, written and read back");
        check(!read_helper_line(L"x \"a\" \"b\" \"c\" d") && !read_helper_line(L"12 \"a\" \"b\"") &&
                  !read_helper_line(L"12 \"a\" \"b\" \"c\" "),
              "a line that isn't one is refused");
        wchar_t self_path[MAX_PATH] = {};
        GetModuleFileNameW(nullptr, self_path, MAX_PATH);
        SetEnvironmentVariableW(L"AL_EXE", L"C:\\game\\vodka.exe");
        SetEnvironmentVariableW(L"AL_LOG", L"C:\\game\\game.log");
        const HelperLine al = game_start(L"log");
        SetEnvironmentVariableW(L"AL_EXE", nullptr);
        SetEnvironmentVariableW(L"AL_LOG", nullptr);
        const HelperLine plain = game_start(L"log");
        check(lower(leaf(al.app)) == L"cmd.exe" &&
                  al.command == L"\"" + al.app + L"\" /d /c \"\"%AL_EXE%\" %AL_ARGS% >>\"%AL_LOG%\" 2>&1\"" &&
                  lower(al.cwd) == lower(parent(self_path)) && plain.app == self_path &&
                  plain.command == GetCommandLineW() && al.log == L"log",
              "the game started again as it was: AmericasLauncher's line through cmd, else its own");

        const auto spawn_sleeper = [&](int ms) -> HANDLE {
            STARTUPINFOW si{};
            si.cb = sizeof si;
            PROCESS_INFORMATION pi{};
            std::wstring cmd = L"\"" + std::wstring(self_path) + L"\" --sleep " + std::to_wstring(ms);
            if (!CreateProcessW(self_path, cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi))
                return nullptr;
            CloseHandle(pi.hThread);
            return pi.hProcess;
        };
        wchar_t system[MAX_PATH] = {};
        GetSystemDirectoryW(system, MAX_PATH);
        const std::wstring cmd_exe = std::wstring(system) + L"\\cmd.exe", rlog = root + L"\\ManageMods\\restart.log";
        const auto plan = [&](const std::wstring& marker) {
            HelperLine p;
            p.app = cmd_exe;
            p.cwd = root;
            p.log = rlog;
            p.command = L"\"" + cmd_exe + L"\" /d /c \"echo restarted>\"" + marker + L"\"\"";
            return p;
        };
        const auto run_helper = [&](const std::wstring& program, const std::wstring& args, const std::wstring& marker,
                                    const char* what) {
            HANDLE sleeper = spawn_sleeper(1500);
            std::string error;
            const bool started = sleeper && start_restart_helper(program, args, sleeper, plan(marker), &error);
            const bool early = path_exists(marker);
            for (int i = 0; i < 100 && started && !path_exists(marker); ++i)
                Sleep(100);
            const bool ended = sleeper && WaitForSingleObject(sleeper, 0) == WAIT_OBJECT_0;
            if (sleeper)
                CloseHandle(sleeper);
            if (!error.empty())
                std::printf("  helper: %s\n", error.c_str());
            check(started && !early && ended && file_text(marker).find("restarted") == 0, what);
        };
        run_helper(self_path, L"--restart-helper ", root + L"\\restarted.txt",
                   "the helper waits for the game to end, then starts it");
        check(file_text(rlog).find("was started again") != std::string::npos, "and logs it");
        if (!asi.empty()) {
            run_helper(std::wstring(system) + L"\\rundll32.exe", L"\"" + asi + L"\",RestartGame ",
                       root + L"\\restarted_rundll32.txt", "rundll32 running the plugin's RestartGame does it too");
        }
        HANDLE late = spawn_sleeper(5000);
        HANDLE dup = nullptr;
        DuplicateHandle(GetCurrentProcess(), late, GetCurrentProcess(), &dup, SYNCHRONIZE, FALSE, 0);
        HelperLine waits = plan(root + L"\\restarted_late.txt");
        waits.handle = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(dup));
        const int gave_up = run_restart_helper(helper_line(waits), 300);
        check(gave_up == 3 && !path_exists(root + L"\\restarted_late.txt") &&
                  file_text(rlog).find("didn't end within") != std::string::npos,
              "a game that doesn't end: not started again, and logged");
        if (late) {
            TerminateProcess(late, 0);
            CloseHandle(late);
        }
    }

    // --- Save & Quit (3.2.0): when the game can't save, the popup's buttons, the saves on disk ---
    {
        SaveCheck none;
        const auto unread = save_refusal(none);
        check(unread && unread->why.find("hasn't seen the game") != std::string::npos,
              "Save & Quit: nothing read yet, no save");
        SaveCheck calm;
        calm.have = true;
        calm.player = true;
        check(!save_refusal(calm), "Save & Quit: the player in a calm spot can save");
        check(check_words(calm) == "wanted 0, fighting 0", "Save & Quit: a calm reading in words");
        SaveCheck c = calm;
        c.wanted = 2;
        auto r = save_refusal(c);
        check(r && r->why == "The police are after you (2 stars)." &&
                  r->what == "Lose the police and move to a peaceful area to be able to save.",
              "Save & Quit: the police after you (2 stars): lose them, a peaceful area");
        c.wanted = 1;
        r = save_refusal(c);
        check(r && r->why == "The police are after you (1 star).", "Save & Quit: one star, said so");
        c = calm;
        c.fighting = 3;
        r = save_refusal(c);
        check(r && r->why == "You are in a fight." && r->what == "Move to a peaceful area to be able to save.",
              "Save & Quit: in a fight: move to a peaceful area");
        c = calm;
        c.mission = true;
        r = save_refusal(c);
        check(r && r->why == "A mission is on." && r->what.find("Finish or leave the mission") == 0,
              "Save & Quit: a mission on: finish or leave it");
        c = calm;
        c.cutscene = true;
        check(save_refusal(c) && save_refusal(c)->why == "A cutscene is playing.", "Save & Quit: a cutscene");
        c = calm;
        c.saving = true;
        check(save_refusal(c) && save_refusal(c)->why == "The game is saving already.", "Save & Quit: a save under way");
        c = calm;
        c.dead = true;
        c.wanted = 3;
        c.fighting = 2;
        check(save_refusal(c) && save_refusal(c)->why == "The player is dead or dying.",
              "Save & Quit: dead comes before the police and the fight");
        check(check_words(c) == "wanted 3, fighting 2, dead", "Save & Quit: a busy reading in words");
        c = calm;
        c.player = false;
        check(save_refusal(c) && save_refusal(c)->why == "The player isn't in the world yet.", "Save & Quit: no player");
        c = calm;
        c.arrested = true;
        check(save_refusal(c) && save_refusal(c)->why == "The player is being arrested.", "Save & Quit: being arrested");

        QuitPopup q;
        q.stage = kQuitAsk;
        check(quit_act(q, kRight) == kQuitStay && q.button == 1, "Save & Quit: Right goes to Cancel");
        check(quit_act(q, kRight) == kQuitStay && q.button == 0, "Save & Quit: Right again, back to Save & Quit");
        check(quit_act(q, kLeft) == kQuitStay && q.button == 1, "Save & Quit: Left from Save & Quit, round to Cancel");
        check(quit_act(q, kAccept) == kQuitGoBack, "Save & Quit: A on Cancel, back to the pause menu");
        q.button = 0;
        check(quit_act(q, kAccept) == kQuitGoSave, "Save & Quit: A on Save & Quit saves and quits");
        check(quit_act(q, kBack) == kQuitGoBack, "Save & Quit: B, back to the pause menu");
        check(quit_act(q, kClose) == kQuitGoBack, "Save & Quit: Menu, back (the game closes its pause menu too)");
        check(quit_act(q, kExtra) == kQuitStay && quit_act(q, kAlt) == kQuitStay, "Save & Quit: X and Y do nothing");
        q.stage = kQuitRefused;
        q.button = 0;
        check(quit_act(q, kAccept) == kQuitGoBack && quit_act(q, kBack) == kQuitGoBack,
              "Save & Quit: can't save: Ok and B go back");
        check(quit_act(q, kRight) == kQuitStay && q.button == 1 && quit_act(q, kAccept) == kQuitGoQuit,
              "Save & Quit: can't save: Right goes to Quit anyway, and A on it quits without saving");
        check(quit_act(q, kBack) == kQuitGoBack && quit_act(q, kClose) == kQuitGoBack,
              "Save & Quit: can't save: B and Menu go back from Quit anyway too");
        check(quit_act(q, kLeft) == kQuitStay && q.button == 0 && quit_act(q, kLeft) == kQuitStay && q.button == 1,
              "Save & Quit: can't save: Left goes round between Ok and Quit anyway");
        check(quit_buttons(q) == std::vector<QuitButton>{kButtonOk, kButtonQuitAnyway} &&
                  std::string(quit_button_label(kButtonQuitAnyway)) == "Quit anyway" &&
                  std::string(quit_button_words(kButtonQuitAnyway)) == "Closes the game now. The game will not be saved.",
              "Save & Quit: can't save: Ok and Quit anyway, which says the game will not be saved");
        q.stage = kQuitAsk;
        q.tried = true;
        q.tried_why = "The game didn't take the save.";
        q.button = 0;
        check(quit_buttons(q) == std::vector<QuitButton>{kButtonSave, kButtonQuitAnyway, kButtonCancel},
              "Save & Quit: after a try that didn't save, Quit anyway between Save & Quit and Cancel");
        check(quit_act(q, kRight) == kQuitStay && q.button == 1 && quit_act(q, kAccept) == kQuitGoQuit,
              "Save & Quit: ... Right, A: Quit anyway");
        check(quit_act(q, kRight) == kQuitStay && q.button == 2 && quit_act(q, kAccept) == kQuitGoBack,
              "Save & Quit: ... Right again, A: Cancel");
        check(quit_act(q, kRight) == kQuitStay && q.button == 0 && quit_act(q, kAccept) == kQuitGoSave,
              "Save & Quit: ... round to Save & Quit, A: it tries again");
        check(quit_act(q, kLeft) == kQuitStay && q.button == 2, "Save & Quit: ... Left from Save & Quit, round to Cancel");
        q.tried = false;
        q.button = 5;
        check(quit_act(q, kAccept) == kQuitGoBack && q.button == 1,
              "Save & Quit: a highlight past the buttons (three before, two now) is the last one, Cancel");
        q.stage = kQuitQuitting;
        q.button = 0;
        check(quit_buttons(q).empty() && quit_act(q, kAccept) == kQuitStay && quit_act(q, kBack) == kQuitStay &&
                  quit_act(q, kClose) == kQuitStay,
              "Save & Quit: closing the game (Quit anyway): no buttons, nothing goes back");
        q.close_failed = true;
        check(quit_buttons(q) == std::vector<QuitButton>{kButtonOk} && quit_act(q, kRight) == kQuitStay && q.button == 0 &&
                  quit_act(q, kAccept) == kQuitGoBack && quit_act(q, kBack) == kQuitGoBack,
              "Save & Quit: the game didn't close: Ok and B go back to the pause menu");
        check(std::string(stage_name(kQuitQuitting)) == "quitting without saving", "Save & Quit: the new stage's name");
        q.close_failed = false;
        q.button = 0;
        q.stage = kQuitResuming;
        check(quit_act(q, kAccept) == kQuitStay && quit_act(q, kClose) == kQuitStay && quit_act(q, kBack) == kQuitGoBack,
              "Save & Quit: closing the pause menu: only B (cancel) does anything");
        for (const QuitStage stage : {kQuitSaving, kQuitClosing, kQuitFailed, kQuitLeaving, kQuitOff}) {
            q.stage = stage;
            check(quit_act(q, kAccept) == kQuitStay && quit_act(q, kBack) == kQuitStay,
                  (std::string("Save & Quit: no buttons while ") + stage_name(stage)).c_str());
        }

        check(vodka_menu_key({}) == VK_ESCAPE, "Save & Quit: no bindings.ini read: VODKA's Menu is Esc");
        check(vodka_menu_key(read_controls("[Controller]\r\nMenu = Esc\r\nB = R, Backspace\r\n")) == VK_ESCAPE,
              "Save & Quit: bindings.ini's Menu = Esc");
        check(vodka_menu_key(read_controls("[Controller]\r\nMenu = F2\r\n")) == VK_F2, "Save & Quit: Menu moved to F2");
        check(vodka_menu_key(read_controls("[Controller]\r\nB = R, Backspace\r\n")) == 0,
              "Save & Quit: bindings.ini without a Menu key: none to press");

        check(version_of(L"v3011") == 3011 && version_of(L"V7") == 7 && version_of(L"v") == 0 &&
                  version_of(L"x12") == 0 && version_of(L"v12a") == 0 && version_of(L"v99999999999") == 0,
              "Save & Quit: version folders by name");

        // A saves folder as VODKA keeps it, in a data folder of the test's own.
        const std::wstring data = root + L"\\quitdata";
        const std::wstring saves = data + L"\\7952987A\\saves";
        const std::wstring user_box = saves + L"\\0009000000000001\\00000000-0000-0000-0000-00007952987a";
        const std::wstring other_box = saves + L"\\1\\0009000000000001\\00000000-0000-0000-0000-00007952987a";
        for (const std::wstring& f :
             {data, data + L"\\7952987A", saves, saves + L"\\0009000000000001", user_box, user_box + L"\\SARC0015~f3ad35e1a05a7da0",
              user_box + L"\\SARC0015~f3ad35e1a05a7da0\\v3011", user_box + L"\\SARC0000~f3a9b4e1a0576c96",
              user_box + L"\\SARC0000~f3a9b4e1a0576c96\\v25", saves + L"\\1", saves + L"\\1\\0009000000000001", other_box,
              other_box + L"\\SARC0015~f3ad35e1a05a7da0", other_box + L"\\SARC0015~f3ad35e1a05a7da0\\v1",
              data + L"\\achievements"})
            CreateDirectoryW(f.c_str(), nullptr);
        write_file(user_box + L"\\SARC0015~f3ad35e1a05a7da0\\v3011\\data", std::string(300, 'x'));
        write_file(user_box + L"\\SARC0015~f3ad35e1a05a7da0\\v3011\\header", std::string(40, 'h'));
        write_file(user_box + L"\\SARC0000~f3a9b4e1a0576c96\\v25\\data", std::string(500, 'm'));
        write_file(other_box + L"\\SARC0015~f3ad35e1a05a7da0\\v1\\data", std::string(10, 'o'));
        const std::wstring was_data = env_var(L"LARP_DATA_DIR");
        SetEnvironmentVariableW(L"LARP_DATA_DIR", (data + L"\\").c_str());
        const std::vector<std::wstring> folders = saves_folders();
        check(folders.size() == 1 && lower(folders[0]) == lower(saves), "Save & Quit: the saves folder from LARP_DATA_DIR");
        const std::vector<AutosaveBox> before = autosaves(folders);
        const auto box_of = [](const std::vector<AutosaveBox>& boxes, const std::wstring& path) -> const AutosaveBox* {
            for (const AutosaveBox& b : boxes) {
                if (lower(b.path) == lower(path))
                    return &b;
            }
            return nullptr;
        };
        const AutosaveBox* mine = box_of(before, user_box + L"\\SARC0015~f3ad35e1a05a7da0");
        const AutosaveBox* other = box_of(before, other_box + L"\\SARC0015~f3ad35e1a05a7da0");
        check(before.size() == 2 && mine && other, "Save & Quit: both autosave containers found, no manual save");
        check(mine && mine->version == 3011 && mine->bytes == 340, "Save & Quit: the autosave's last version and its bytes");
        check(other && other->version == 1 && other->bytes == 10, "Save & Quit: the other user's autosave");
        check(!newer_autosave(before, autosaves(folders)), "Save & Quit: nothing new yet");
        // The game writes a new version and drops the old one.
        CreateDirectoryW((user_box + L"\\SARC0015~f3ad35e1a05a7da0\\v3012").c_str(), nullptr);
        const AutosaveBox* coming = nullptr;
        std::vector<AutosaveBox> after = autosaves(folders);
        coming = newer_autosave(before, after);
        check(coming && coming->version == 3012 && coming->bytes == 0, "Save & Quit: a new version folder, empty so far");
        write_file(user_box + L"\\SARC0015~f3ad35e1a05a7da0\\v3012\\data", std::string(320, 'y'));
        write_file(user_box + L"\\SARC0015~f3ad35e1a05a7da0\\v3012\\header", std::string(40, 'h'));
        remove_folder(user_box + L"\\SARC0015~f3ad35e1a05a7da0\\v3011");
        after = autosaves(folders);
        coming = newer_autosave(before, after);
        check(coming && coming->version == 3012 && coming->bytes == 360 && lower(coming->path) == lower(mine ? mine->path : L""),
              "Save & Quit: the new save, its files in");
        // A manual save doesn't count; a first autosave in a new container does.
        CreateDirectoryW((user_box + L"\\SARC0000~f3a9b4e1a0576c96\\v26").c_str(), nullptr);
        check(newer_autosave(after, autosaves(folders)) == nullptr, "Save & Quit: a manual save is not the autosave");
        const std::wstring fresh = saves + L"\\0009000000000002\\00000000-0000-0000-0000-00007952987a";
        for (const std::wstring& f : {saves + L"\\0009000000000002", fresh, fresh + L"\\SARC0015~aa", fresh + L"\\SARC0015~aa\\v1"})
            CreateDirectoryW(f.c_str(), nullptr);
        const std::vector<AutosaveBox> later = autosaves(folders);
        coming = newer_autosave(after, later);
        check(coming && coming->version == 1 && lower(leaf(coming->path)) == L"sarc0015~aa",
              "Save & Quit: a first autosave in a container not there before");
        SetEnvironmentVariableW(L"LARP_DATA_DIR", nullptr);
        const std::wstring was_local = env_var(L"LOCALAPPDATA");
        SetEnvironmentVariableW(L"LOCALAPPDATA", root.c_str());
        check(saves_folders().empty(), "Save & Quit: no data folder: no saves folder");
        SetEnvironmentVariableW(L"LOCALAPPDATA", was_local.empty() ? nullptr : was_local.c_str());
        SetEnvironmentVariableW(L"LARP_DATA_DIR", was_data.empty() ? nullptr : was_data.c_str());
    }

    // --- 3.3.0: the pad or the keyboard, VODKA's settings' box, Call for a Race's icon ---
    build_fixture();
    {
        check(ini_value("[picture]\n; keep\npanel_position = default\nmenu_scale = 110%\n", "menu_scale") == "110%" &&
                  ini_value("[picture]\r\nMenu_Scale=85% ; smaller\r\n", "menu_scale") == "85%" &&
                  ini_value("; menu_scale = 90%\n", "menu_scale").empty() && ini_value("", "menu_scale").empty(),
              "an ini file's value, in any section, notes left out");
        check(menu_percent("default") == 100 && menu_percent("85%") == 85 && menu_percent(" 110 % ") == 110 &&
                  menu_percent("0.85") == 85 && menu_percent("115") == 115 && menu_percent("75%") == 75 &&
                  menu_percent("74") == 0 && menu_percent("116%") == 0 && menu_percent("1.2") == 0 &&
                  menu_percent("big") == 0 && menu_percent("") == 0 && menu_percent("nan") == 0,
              "VODKA's Settings menu size read as VODKA reads it (default, 75 to 115, with or without %, 0.75 to 1.15)");
        const auto same = [](const Box& a, const Box& b) { return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h; };
        check(same(vodka_settings_box(2560, 1440, 100), {432, 216, 1696, 1008}) &&
                  same(vodka_settings_box(1920, 1080, 100), {324, 162, 1272, 756}) &&
                  same(vodka_settings_box(1280, 720, 115), {152, 70, 975, 580}) &&
                  same(vodka_settings_box(3440, 1440, 100), {872, 216, 1696, 1008}),
              "VODKA's settings where VODKA puts them (1440p as seen in the game, 1080p, 720p at 115%, ultrawide)");
        {
            const Box hole = vodka_settings_box(1920, 1080, 100);
            const auto bands = bands_around(hole, 1920, 1080);
            double area = 0;
            bool apart = true;
            for (const Box& b : bands) {
                area += b.w * b.h;
                apart = apart && !overlap(b, hole);
                for (const Box& c : bands)
                    apart = apart && (&b == &c || !overlap(b, c));
            }
            check(bands.size() == 4 && apart && std::abs(area + hole.w * hole.h - 1920.0 * 1080.0) < 0.5,
                  "the page around VODKA's settings: four bands, none over them or each other, the rest of the screen");
            const auto whole = bands_around({}, 1920, 1080);
            check(whole.size() == 1 && same(whole[0], {0, 0, 1920, 1080}) &&
                      bands_around({0, 0, 1920, 1080}, 1920, 1080).empty(),
                  "nothing in the way: the whole screen; all of it in the way: nothing");
        }
        {
            const auto icon = race_icon(128);
            const auto px = [&](int x, int y) {
                const uint8_t* q = &icon[(static_cast<std::size_t>(y) * 128 + static_cast<std::size_t>(x)) * 4u];
                return (static_cast<uint32_t>(q[0]) << 24) | (static_cast<uint32_t>(q[1]) << 16) |
                       (static_cast<uint32_t>(q[2]) << 8) | q[3];
            };
            check(icon.size() == 128u * 128u * 4u && (px(0, 0) & 0xFF) == 0 && px(64, 12) == 0xFA468CFFu &&
                      px(36, 36) == 0xFFFFFFFFu && px(48, 36) == 0x14141CFFu && px(26, 100) == 0x14141CFFu,
                  "Call for a Race's icon: pink, rounded, a chequered flag on its pole");
        }
        {
            // A release the page knows by size comes before the mod's own log.
            ModRow vw;
            vw.name = "VarIable Weather Everywhere";
            vw.key = L"variableweather";
            vw.kind = kVodkaMod;
            ModFile f;
            f.on = true;
            f.on_path = L"C:\\mods\\VarIableWeather.dll";
            vw.files.push_back(f);
            Env ve;
            ve.version = [](const std::wstring&) { return std::string(); };
            ve.head = [](const std::wstring&, DWORD) { return std::string(); };
            ve.tail = [](const std::wstring& path, DWORD) {
                return lower(path) == L"c:\\mods\\variableweather.log"
                           ? std::string("[04:15:22.987] VarIable Weather Everywhere 0.1.1 loaded from C:\\mods\n")
                           : std::string();
            };
            uint64_t size = 405504;
            ve.size = [&size](const std::wstring&) { return size; };
            check(find_version(vw, ve) == "0.2.2", "VarIable Weather 0.2.2's file: its release, not the 0.1.1 its log names");
            size = 413696;
            check(find_version(vw, ve) == "0.2.3", "3.5.3: VarIable Weather 0.2.3's file");
            {
                ModRow vu;
                vu.name = "ViceUnbound";
                vu.key = L"viceunbound";
                vu.kind = kVisePlugin;
                ModFile uf;
                uf.on = true;
                uf.on_path = L"C:\\plugins\\ViceUnbound.asi";
                vu.files.push_back(uf);
                size = 141824;
                check(find_version(vu, ve) == "1.0.1", "3.5.3: ViceUnbound 1.0.1's file");
            }
            size = 400000;
            check(find_version(vw, ve) == "0.1.1", "a file the page doesn't know: the version its log names");
        }
        {
            // A mod's settings in VODKA's data folder (LARP_DATA_DIR\<name>,
            // where Achievements keeps them while the launcher sets it) before
            // the larp folder's (its place without LARP_DATA_DIR); the mods
            // folder the launcher hands over can be the one beside vodka.exe.
            const std::wstring data = root + L"\\homedata", beside = runner + L"\\mods";
            for (const std::wstring& f : {data, data + L"\\trophies", larp + L"\\trophies"})
                CreateDirectoryW(f.c_str(), nullptr);
            write_file(data + L"\\trophies\\config.ini", "[general]\r\ntoasts=1\r\n");
            write_file(larp + L"\\trophies\\config.ini", "[general]\r\ntoasts=0\r\n");
            Places hp;
            hp.user_mods = beside;
            hp.runner_mods = beside;
            const std::wstring dll = beside + L"\\Trophies.dll";
            check(settings_file(dll, hp, env).empty(),
                  "the mods folder beside vodka.exe and no homes: no settings found (3.2.1 lost Achievements' so)");
            hp.homes = {data, larp};
            check(lower(settings_file(dll, hp, env)) == lower(data + L"\\trophies\\config.ini"),
                  "a mod's settings: VODKA's data folder's before the larp folder's");
            hp.homes = {larp};
            check(lower(settings_file(dll, hp, env)) == lower(larp + L"\\trophies\\config.ini"),
                  "a mod's settings without LARP_DATA_DIR: the larp folder's");
            const std::wstring was = env_var(L"LARP_DATA_DIR"), local = env_var(L"LOCALAPPDATA");
            SetEnvironmentVariableW(L"LARP_DATA_DIR", (data + L"\\").c_str());
            std::vector<std::wstring> homes = settings_homes();
            check(homes.size() == 2 && lower(homes[0]) == lower(data) && lower(homes[1]) == lower(local + L"\\larp"),
                  "settings_homes: LARP_DATA_DIR (no slash after it), then the larp folder");
            SetEnvironmentVariableW(L"LARP_DATA_DIR", nullptr);
            homes = settings_homes();
            check(homes.size() == 1 && lower(homes[0]) == lower(local + L"\\larp"),
                  "settings_homes without LARP_DATA_DIR: the larp folder only");
            SetEnvironmentVariableW(L"LARP_DATA_DIR", was.empty() ? nullptr : was.c_str());
        }
        {
            // The tabs under the mod's name: Info shown (white, dark words),
            // Settings outlined and brighter under the mouse. A click on
            // Settings shows the mod's settings in the panel (Settings white
            // then), a click on Info its info again, the changes kept. Beside
            // them the list: the wheel moves nothing there, a click on another
            // mod shows its settings, a click on a switch goes back to the
            // list. Settings greyed out without settings: a click says why.
            TestText tg;
            TestCanvas tc(1920, 1080);
            Painter tpaint = test_painter(tc, tg, false);
            Rgba info_ink{}, settings_ink{};
            bool info_drawn = false, settings_drawn = false, facts_drawn = false;
            std::vector<std::pair<Box, Rgba>> fills;
            const auto tab_text = tpaint.text;
            const auto tab_fill = tpaint.fill;
            // The tabs' words: the first INFO and SETTINGS drawn (the facts
            // below name the settings file).
            tpaint.text = [&](double x, double y, const std::string& s, float size, int32_t weight, Rgba c) {
                if (s == kInfoTab && !info_drawn) {
                    info_ink = c;
                    info_drawn = true;
                }
                if (s == kSettingsTab && !settings_drawn) {
                    settings_ink = c;
                    settings_drawn = true;
                }
                facts_drawn = facts_drawn || s == "VERSION";
                tab_text(x, y, s, size, weight, c);
            };
            tpaint.fill = [&](const Box& b, Rgba c, float r) {
                fills.emplace_back(b, c);
                tab_fill(b, c, r);
            };
            const auto tab_draw = [&](Page& pg) {
                info_drawn = settings_drawn = facts_drawn = false;
                fills.clear();
                return draw_page(tpaint, 1920, 1080, pg, now);
            };
            // How opaque a box was filled (its last fill; -1: none).
            const auto fill_of = [&](const Box& b) {
                float a = -1.0f;
                for (const auto& [fb, fc] : fills) {
                    if (fb.x == b.x && fb.y == b.y && fb.w == b.w && fb.h == b.h)
                        a = fc.a;
                }
                return a;
            };
            const auto mid = [](const Box& b) { return std::make_pair(b.x + b.w / 2, b.y + b.h / 2); };
            Page tp = fresh_page(env);
            const int weather = mod_index(tp, "Weather");
            tp.mod = weather;
            PageLayout tl = tab_draw(tp);
            check(info_drawn && settings_drawn && tl.info_tab.w > 0 && tl.settings_tab.w > 0 && tl.info_tab.y > 236.6 &&
                      inside(tl.info_tab, tl.panel) && inside(tl.settings_tab, tl.panel) &&
                      tl.info_tab.x + tl.info_tab.w < tl.settings_tab.x && tl.info_tab.y == tl.settings_tab.y,
                  "the tabs under the mod's name in the info panel: Info, then Settings");
            check(info_ink.r < 0.5f && fill_of(tl.info_tab) > 0.99f && settings_ink.r > 0.9f && settings_ink.a > 0.99f &&
                      fill_of(tl.settings_tab) < 0.2f && facts_drawn && tl.rows.empty(),
                  "its info shown: Info white with dark words; Settings outlined, white words (the mod has settings)");
            const float settings_rest = fill_of(tl.settings_tab);
            const auto [sx, sy] = mid(tl.settings_tab);
            const auto [ix, iy] = mid(tl.info_tab);
            page_hover(tp, tl, sx, sy);
            tl = tab_draw(tp);
            check(tp.tab_hover == kTabSettings && fill_of(tl.settings_tab) > settings_rest + 0.05f && settings_ink.r > 0.9f &&
                      info_ink.r < 0.5f,
                  "the mouse over Settings: it brightens (Info is still the one shown)");
            page_hover(tp, tl, tl.mod_rows[0].x + 40, tl.mod_rows[0].y + 10);
            check(tp.tab_hover == kNoTab, "and not once the mouse is off it");
            tp.mod = weather;
            tl = tab_draw(tp);
            page_click(tp, tl, sx, sy, false, env, now);
            tl = tab_draw(tp);
            check(tp.mode == kWindow && tp.mod == weather && settings_ink.r < 0.5f && fill_of(tl.settings_tab) > 0.99f &&
                      info_ink.r > 0.9f && fill_of(tl.info_tab) < 0.2f && !tl.rows.empty() &&
                      inside(tl.rows[0], tl.panel) && tl.rows[0].y >= tl.settings_tab.y + tl.settings_tab.h &&
                      !facts_drawn && tl.buttons.size() == 2 && inside(tl.buttons[1], tl.panel),
                  "a click on Settings: the mod's settings in the panel under the tabs (Settings white, Info outlined), "
                  "Ok and Cancel under them, the facts gone");
            check(tl.mod_rows.size() > 1 && inside(tl.list, {0, 0, 1920, 1080}) && !overlap(tl.window, tl.list),
                  "the mod list still beside them");
            tp.row = row_index(tp.mods[static_cast<std::size_t>(weather)], L"variance");
            page_act(tp, kLeft, env, now);
            check(window_changed(tp), "a setting changed there");
            tl = tab_draw(tp);
            page_hover(tp, tl, ix, iy);
            tl = tab_draw(tp);
            check(tp.tab_hover == kTabInfo && fill_of(tl.info_tab) > 0.2f && info_ink.r > 0.9f,
                  "the mouse over Info: it brightens");
            page_click(tp, tl, ix, iy, false, env, now);
            tl = tab_draw(tp);
            check(tp.mode == kList && tp.mod == weather && settings_changed(tp.mods[static_cast<std::size_t>(weather)]) &&
                      info_ink.r < 0.5f && facts_drawn && tl.rows.empty() && tl.buttons.empty() &&
                      tp.status.find("saved when you leave") != std::string::npos,
                  "a click on Info: the mod's info again, the change kept (as Ok)");
            page_click(tp, tl, ix, iy, false, env, now);
            check(tp.mode == kList, "a click on Info with the info shown: nothing");
            page_click(tp, tl, sx, sy, false, env, now);
            tl = tab_draw(tp);
            check(tp.mode == kWindow && settings_changed(tp.mods[static_cast<std::size_t>(weather)]),
                  "Settings again: the change still there");
            {
                const int top_before = tp.row_top, row_before = tp.row;
                page_wheel(tp, tl, -3, true, tl.mod_rows[0].x + 40, tl.mod_rows[0].y + 10);
                check(tp.row_top == top_before && tp.row == row_before && tp.mode == kWindow && tp.mod == weather,
                      "the wheel over the list beside the settings: nothing moves");
                page_hover(tp, tl, tl.mod_rows[0].x + 40, tl.mod_rows[0].y + 10);
                check(tp.mod == weather && tp.mode == kWindow, "the mouse over the list: the settings stay");
            }
            const auto row_of = [&](int at) {
                const int i = at - tl.mod_first;
                return i >= 0 && i < static_cast<int>(tl.mod_rows.size()) ? tl.mod_rows[static_cast<std::size_t>(i)] : Box{};
            };
            {
                const Box here = row_of(weather);
                page_click(tp, tl, here.x + 40, here.y + 10, false, env, now);
                check(here.w > 0 && tp.mode == kWindow && tp.mod == weather, "a click on the mod shown: its settings stay");
            }
            const int toasts = mod_index(tp, "Toasts");
            {
                const Box other = row_of(toasts);
                page_click(tp, tl, other.x + 40, other.y + 10, false, env, now);
                check(other.w > 0 && tp.mode == kWindow && tp.mod == toasts &&
                          settings_changed(tp.mods[static_cast<std::size_t>(weather)]),
                      "a click on another mod: its settings, the first one's change kept");
            }
            tl = tab_draw(tp);
            const int presence = mod_index(tp, "VI-Presence");
            {
                const int i = presence - tl.mod_first;
                const bool shown = i >= 0 && i < static_cast<int>(tl.switches.size());
                const Box sw = shown ? tl.switches[static_cast<std::size_t>(i)] : Box{};
                const bool was_on = tp.mods[static_cast<std::size_t>(presence)].want_on;
                page_click(tp, tl, sw.x + sw.w / 2, sw.y + sw.h / 2, false, env, now);
                check(shown && tp.mode == kList && tp.mod == presence &&
                          tp.mods[static_cast<std::size_t>(presence)].want_on != was_on,
                      "a click on a switch beside the settings: back to the list, that mod turned on or off");
                set_on(tp, presence, was_on);
            }
            tp.mod = presence;
            tl = tab_draw(tp);
            check(!has_rows(tp.mods[static_cast<std::size_t>(tp.mod)]) && settings_ink.a < 0.5f && info_ink.r < 0.5f &&
                      fill_of(tl.settings_tab) < 0.1f,
                  "a mod without settings: its Settings tab is greyed out (Info shown)");
            page_hover(tp, tl, sx, sy);
            tl = tab_draw(tp);
            check(settings_ink.a < 0.5f && fill_of(tl.settings_tab) < 0.1f, "and stays grey under the mouse");
            page_click(tp, tl, sx, sy, false, env, now);
            check(tp.mode == kList && tp.status == "It has no settings file the page can find.",
                  "a click on a greyed-out tab: why, and the info stays");
        }
        // The hints name what is used now: the pad's buttons or the keyboard's.
        TestText gdi;
        TestCanvas canvas(1920, 1080);
        std::vector<std::string> drawn;
        Painter rec = test_painter(canvas, gdi, false);
        const auto plain_text = rec.text;
        rec.text = [&drawn, plain_text](double x, double y, const std::string& s, float size, int32_t weight, Rgba c) {
            drawn.push_back(s);
            plain_text(x, y, s, size, weight, c);
        };
        const auto has = [&drawn](const char* s) { return std::find(drawn.begin(), drawn.end(), s) != drawn.end(); };
        const auto has_alt = [](const PageLayout& L) {
            return std::any_of(L.hint_boxes.begin(), L.hint_boxes.end(), [](const auto& h) { return h.second == kAlt; });
        };
        Page dp = fresh_page(env);
        dp.mod = mod_index(dp, "VI-Presence");
        dp.pad = false;
        PageLayout L = draw_page(rec, 1920, 1080, dp, now);
        check(has("Space") && has("Backspace") && !has("X") && !has("Y") && !has("B") && !has("GitHub") && !has_alt(L) &&
                  L.link.w > 0,
              "the keyboard and the mouse: Space and Backspace named, no GitHub button (its link is a click)");
        drawn.clear();
        dp.pad = true;
        L = draw_page(rec, 1920, 1080, dp, now);
        check(has("X") && has("Y") && has("GitHub") && has("B") && !has("Space") && !has("Backspace") && has_alt(L),
              "the pad: X, Y for GitHub and B named, none of the keyboard's");
        drawn.clear();
        dp.mod = mod_index(dp, "Toasts");
        L = draw_page(rec, 1920, 1080, dp, now);
        check(has("A") && !has("Enter") && has("A opens its settings."), "the pad on a mod with settings: A opens them");
        drawn.clear();
        dp.pad = false;
        L = draw_page(rec, 1920, 1080, dp, now);
        check(has("Enter") && !has("A") && has("Enter or a click opens its settings."),
              "the keyboard on a mod with settings: Enter or a click opens them");
        QuitPopup q;
        q.stage = kQuitAsk;
        q.since = 90.0;
        q.back_key = "Backspace";
        q.menu_key = "Esc";
        drawn.clear();
        q.pad = true;
        draw_quit(rec, 1920, 1080, q, 100.0);
        check(has("A") && has("B") && !has("Enter") && !has("Backspace"), "Save & Quit on the pad: A and B");
        drawn.clear();
        q.pad = false;
        draw_quit(rec, 1920, 1080, q, 100.0);
        check(has("Enter") && has("Backspace") && !has("A") && !has("B"), "Save & Quit on the keyboard: Enter and Backspace");
    }

    // --- drawing ---
    build_fixture();
    if (!pictures.empty()) {
        CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        ComPtr<IWICImagingFactory> factory;
        CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory));
        TestText gdi;
        Env draw_env = env;
        draw_env.turned = std::make_shared<std::vector<std::wstring>>();
        Page base = fresh_page(draw_env);
        const auto paint_one = [&](Page& pg, int w, int h, const std::wstring& name, bool backdrop) {
            TestCanvas canvas(w, h);
            const PageLayout L = draw_page(test_painter(canvas, gdi, backdrop), static_cast<float>(w),
                                           static_cast<float>(h), pg, 100.0);
            bool covered = true;
            for (std::size_t i = 0; i < canvas.rgba.size() && covered; i += 4)
                covered = !(canvas.rgba[i] == 20 && canvas.rgba[i + 1] == 160 && canvas.rgba[i + 2] == 60);
            check(covered, "the page hides the pause menu");
            const Box screen{0, 0, static_cast<double>(w), static_cast<double>(h)};
            bool in = inside(L.panel, screen) && inside(L.list, screen) && inside(L.hints, screen) &&
                      inside(L.notice, screen) && (L.window.w == 0.0 || inside(L.window, screen));
            for (const Box& b : L.rows)
                in = in && inside(b, L.window);
            for (const Box& b : L.buttons)
                in = in && inside(b, L.window);
            for (std::size_t i = 0; i < L.switches.size(); ++i)
                in = in && inside(L.switches[i], L.mod_rows[i]);
            check(in, "the page's parts are where they belong");
            check(!overlap(L.list, L.panel) && !overlap(L.hints, L.panel) && !overlap(L.notice, L.list) &&
                      !overlap(L.notice, L.hints) && (L.info.h == 0.0 || !overlap(L.info, L.hints)),
                  "the list, the panel, the notice and the hints apart");
            bool rows_fit = true;
            for (const Box& b : L.rows)
                rows_fit = rows_fit && (L.info.h == 0.0 || b.y + b.h <= L.info.y + 1.0);
            for (const Box& b : L.buttons)
                rows_fit = rows_fit && (L.info.h == 0.0 || L.window.w == 0.0 || !overlap(b, L.info));
            check(rows_fit, "the settings end above the status lines, the buttons apart from them");
            check((L.mod_bar.track.w == 0.0 ||
                   (inside(L.mod_bar.grab, screen) && inside(L.mod_bar.thumb, L.mod_bar.track) &&
                    !overlap(L.mod_bar.grab, L.list) && !overlap(L.mod_bar.grab, L.panel))) &&
                      (L.row_bar.track.w == 0.0 ||
                       (inside(L.row_bar.grab, L.window) && inside(L.row_bar.thumb, L.row_bar.track) &&
                        (L.rows.empty() || !overlap(L.row_bar.grab, L.rows[0])))),
                  "the scrollbars beside their lists, their thumbs on them");
            check(save_png(factory.Get(), pictures + L"\\" + name + L".png", canvas.rgba, static_cast<UINT>(w),
                           static_cast<UINT>(h)),
                  "page painted");
        };
        const struct {
            int w, h;
            const wchar_t* name;
        } sizes[] = {{1920, 1080, L"1080p"}, {2560, 1440, L"1440p"}, {1280, 720, L"720p"},
                     {2560, 1080, L"ultrawide"}, {1440, 1080, L"4x3"}};
        for (const auto& size : sizes) {
            Page list = base;
            list.mod = mod_index(list, "Toasts");
            paint_one(list, size.w, size.h, std::wstring(L"list_") + size.name, true);
        }
        {
            Page pad_list = base;
            pad_list.mod = mod_index(pad_list, "VI-Presence");
            pad_list.pad = true;
            paint_one(pad_list, 1920, 1080, L"list_pad", true);
            // The tabs: Settings brighter under the mouse; greyed out for a
            // mod without settings; Info brighter under the mouse while the
            // settings are shown.
            Page tab_lit = base;
            tab_lit.mod = mod_index(tab_lit, "Weather");
            tab_lit.tab_hover = kTabSettings;
            paint_one(tab_lit, 1920, 1080, L"tab_lit", true);
            Page tab_grey = base;
            tab_grey.mod = mod_index(tab_grey, "VI-Presence");
            tab_grey.tab_hover = kTabSettings;
            paint_one(tab_grey, 1920, 1080, L"tab_grey", true);
            Page info_lit = base;
            info_lit.mod = mod_index(info_lit, "Weather");
            open_window(info_lit);
            info_lit.tab_hover = kTabInfo;
            paint_one(info_lit, 1920, 1080, L"tab_info_lit", true);
            // VODKA's settings (F10) open: the page around them, darkened
            // (drawn here as VISE does it: in bands, VODKA's panel then over
            // the hole, a dark stand-in for it).
            for (const auto& size : {std::make_pair(1920, 1080), std::make_pair(2560, 1440)}) {
                TestCanvas canvas(size.first, size.second);
                const float W = static_cast<float>(size.first), H = static_cast<float>(size.second);
                const Painter paint = test_painter(canvas, gdi, true);
                const Box hole = vodka_settings_box(W, H, 100);
                Page around = base;
                around.mod = mod_index(around, "Toasts");
                draw_page(paint, W, H, around, 100.0);
                for (int y = static_cast<int>(hole.y); y < static_cast<int>(hole.y + hole.h); ++y)
                    for (int x = static_cast<int>(hole.x); x < static_cast<int>(hole.x + hole.w); ++x) {
                        uint8_t* q = &canvas.rgba[(static_cast<std::size_t>(y) * size.first + x) * 4u];
                        q[0] = 24, q[1] = 26, q[2] = 32;
                    }
                for (const Box& band : bands_around(hole, W, H))
                    paint.fill(band, {0.0f, 0.0f, 0.0f, kAroundDim}, 0.0f);
                check(save_png(factory.Get(),
                               pictures + L"\\f10_around_" + std::to_wstring(size.second) + L"p.png", canvas.rgba,
                               static_cast<UINT>(size.first), static_cast<UINT>(size.second)),
                      "the page around VODKA's settings painted");
            }
            std::vector<uint8_t> icon = race_icon(128);
            check(save_png(factory.Get(), pictures + L"\\race_icon.png", icon, 128, 128), "Call for a Race's icon painted");
        }
        {
            Page changed_list = base;
            changed_list.mod = mod_index(changed_list, "Living");
            set_on(changed_list, changed_list.mod, false);
            changed_list.mod = mod_index(changed_list, "Parked");
            set_on(changed_list, changed_list.mod, true);
            changed_list.mod = mod_index(changed_list, "VI-Presence");
            changed_list.status.clear();
            paint_one(changed_list, 1920, 1080, L"list_changed", true);
            changed_list.mod = mod_index(changed_list, "Living");
            set_on(changed_list, changed_list.mod, true);
            set_on(changed_list, changed_list.mod, false);
            paint_one(changed_list, 1920, 1080, L"list_turned_off", true);
        }
        const auto window = [&](const char* mod, const wchar_t* row) {
            Page p = base;
            p.mod = mod_index(p, mod);
            open_window(p);
            p.row = row_index(p.mods[static_cast<std::size_t>(p.mod)], row);
            return p;
        };
        Page toasts = window("Toasts", L"theme");
        paint_one(toasts, 1920, 1080, L"window_toasts_choice", true);
        Page scale = window("Toasts", L"scale");
        paint_one(scale, 1920, 1080, L"window_toasts_number", true);
        Page weather = window("Weather", L"key_storm");
        paint_one(weather, 1920, 1080, L"window_weather_keys", true);
        Page waiting = window("Weather", L"key_next_weather");
        waiting.capture = true;
        say(waiting, "Press a key for Next weather key. B or Backspace cancels.", kPlain);
        paint_one(waiting, 1920, 1080, L"window_capture", true);
        Page editor = window("Editor", L"stock");
        paint_one(editor, 1920, 1080, L"window_editor_scrolled", true);
        check(editor.row_top > 0, "a long list of settings scrolls to the highlight");
        Page pw_keys = window("Phone Wallpaper", L"move_left_key");
        say(pw_keys, "Move left is now H. The game also uses H for Headlights under VODKA.", kGood);
        paint_one(pw_keys, 2560, 1440, L"window_pw_1440p", true);
        {
            // PhoneWallpaper 1.6.0's window: the zoom keys have none by default.
            write_file(user + L"\\PhoneWallpaper\\modsettings.ini", kWallpaperSpace);
            write_file(user + L"\\PhoneWallpaper\\PhoneWallpaper.ini", kWallpaperSpaceKeys);
            Page pw16 = fresh_page(draw_env);
            check(open_mod(pw16, "Phone Wallpaper"), "Phone Wallpaper 1.6.0's window, to draw");
            ModRow& m16 = pw16.mods[static_cast<std::size_t>(pw16.mod)];
            pw16.row = row_index(m16, L"zoom_out_key");
            say(pw16, "Zoom out is back to its default: no key.", kGood);
            paint_one(pw16, 1920, 1080, L"window_pw16_zoom_none", true);
            build_fixture();
        }
        Page pw_buttons = window("Phone Wallpaper", L"camera");
        pw_buttons.on_buttons = true;
        say(pw_buttons, "Keep the changes? Ok keeps them, Cancel drops them.", kPlain);
        paint_one(pw_buttons, 1920, 1080, L"window_buttons", true);
        Page refused = window("Phone Wallpaper", L"move_left_key");
        refused.capture = true;
        say(refused, "Enter is the game's A button under VODKA. Pick another key.", kWarn);
        paint_one(refused, 1280, 720, L"window_refused_720p", true);
        for (const std::wstring& f : {st_runner, st_runner + L"\\plugins", st_runner + L"\\scripts",
                                      st_runner + L"\\scripts\\.data"})
            CreateDirectoryW(f.c_str(), nullptr);
        write_file(st_runner + L"\\plugins\\vise-luau.asi", "MZ");
        write_file(st_runner + L"\\scripts\\street_scene.luau", "-- race");
        write_file(st_json, street_kept);
        const std::vector<ModRow> street_found = find_mods(st_at, st_env);
        check(street_found.size() == 1, "Street Scene for the pictures");
        Page street = base;
        street.mod = mod_index(street, "Street Scene");
        if (!street_found.empty())
            street.mods[static_cast<std::size_t>(street.mod)] = street_found[0];
        paint_one(street, 1920, 1080, L"street_list", true);
        open_window(street);
        street.row = row_index(street.mods[static_cast<std::size_t>(street.mod)], L"call");
        paint_one(street, 1920, 1080, L"window_street_call", true);
        Page leave = base;
        leave.mod = mod_index(leave, "Living");
        set_on(leave, leave.mod, false);
        open_mod(leave, "Toasts");
        page_act(leave, kRight, draw_env, now);
        keep_window(leave);
        leave.mode = kList;
        page_act(leave, kBack, draw_env, now);
        for (int b = 0; b < 3; ++b) {
            leave.button = b;
            paint_one(leave, 1920, 1080, std::wstring(L"leave_") + (b == 0 ? L"ok" : b == 1 ? L"restart" : L"cancel"), true);
        }
        leave.button = kLeaveRestart;
        paint_one(leave, 1280, 720, L"leave_restart_720p", true);
        Page off = base;
        off.mod = mod_index(off, "Refused");
        paint_one(off, 1920, 1080, L"refused_plugin", true);
        Page plain = toasts;
        paint_one(plain, 1920, 1080, L"plain_backdrop", false);
        Page none;
        none.root = user;
        paint_one(none, 1920, 1080, L"empty", true);
        Page many = base;
        for (int i = 0; i < 8; ++i) {
            ModRow m = base.mods[static_cast<std::size_t>(mod_index(base, "Weather"))];
            m.name = "Mod number " + std::to_string(i + 1);
            many.mods.push_back(m);
        }
        sort_mods(many.mods);
        many.mod = static_cast<int>(many.mods.size()) - 1;
        paint_one(many, 1920, 1080, L"many_mods", true);
        check(many.mod_top > 0, "a long list of mods scrolls to the highlight");
        many.mod = 0;
        paint_one(many, 1920, 1080, L"many_mods_top", true);
        {
            TestCanvas scratch(1920, 1080);
            const PageLayout ml = draw_page(test_painter(scratch, gdi, true), 1920, 1080, many, 100.0);
            page_wheel(many, ml, -3, true, ml.mod_rows[2].x + 40, ml.mod_rows[2].y + 10);
        }
        many.bar_hover = kModBar;
        paint_one(many, 1920, 1080, L"many_mods_wheel_hover", true);
        many.drag = kModBar;
        paint_one(many, 2560, 1440, L"many_mods_dragged_1440p", true);
        many.drag = kNoBar;
        many.bar_hover = kNoBar;
        Page long_window = window("Editor", L"stock");
        long_window.bar_hover = kRowBar;
        paint_one(long_window, 1280, 720, L"window_editor_bar_720p", true);
        // Save & Quit's popup over the pause menu, and its notes over the game (3.2.0).
        {
            const auto paint_quit = [&](const QuitPopup& q, int w, int h, const std::wstring& name, double now) {
                TestCanvas canvas(w, h);
                const QuitLayout L =
                    draw_quit(test_painter(canvas, gdi, false), static_cast<float>(w), static_cast<float>(h), q, now);
                const Box screen{0, 0, static_cast<double>(w), static_cast<double>(h)};
                bool in = L.window.w > 0.0 && inside(L.window, screen);
                for (const Box& b : L.buttons)
                    in = in && inside(b, L.window);
                for (const auto& hb : L.hint_boxes)
                    in = in && inside(hb.first, L.window);
                bool apart = true;
                for (const Box& b : L.buttons) {
                    for (const auto& hb : L.hint_boxes)
                        apart = apart && !overlap(b, hb.first);
                }
                for (std::size_t i = 1; i < L.hint_boxes.size(); ++i)
                    apart = apart && L.hint_boxes[i - 1].first.x + L.hint_boxes[i - 1].first.w <= L.hint_boxes[i].first.x + 1.0;
                check(in, ("Save & Quit: the parts of " + utf8(name) + " where they belong").c_str());
                check(apart, ("Save & Quit: the buttons and hints of " + utf8(name) + " apart").c_str());
                check(save_png(factory.Get(), pictures + L"\\" + name + L".png", canvas.rgba, static_cast<UINT>(w),
                               static_cast<UINT>(h)),
                      ("Save & Quit: " + utf8(name) + " painted").c_str());
                return L;
            };
            QuitPopup ask;
            ask.stage = kQuitAsk;
            ask.since = 90.0;
            const QuitLayout al = paint_quit(ask, 1920, 1080, L"quit_ask", 100.0);
            check(al.buttons.size() == 2 && al.hint_boxes.size() == 3, "Save & Quit: the question has two buttons, three hints");
            ask.button = 1;
            paint_quit(ask, 2560, 1080, L"quit_ask_cancel_ultrawide", 100.0);
            ask.button = 0;
            // The mouse on it: over Cancel, a click on Save & Quit, the right button, a hint.
            if (al.buttons.size() == 2 && al.hint_boxes.size() == 3) {
                QuitPopup m = ask;
                quit_hover(m, al, al.buttons[1].x + 10, al.buttons[1].y + 10);
                check(m.button == 1, "Save & Quit: the mouse over Cancel highlights it");
                check(quit_click(m, al, al.buttons[0].x + 10, al.buttons[0].y + 10, false) == kQuitGoSave && m.button == 0,
                      "Save & Quit: a click on Save & Quit saves and quits");
                check(quit_click(m, al, 5, 5, true) == kQuitGoBack, "Save & Quit: the right button is B");
                check(quit_click(m, al, al.hint_boxes[2].first.x + 4, al.hint_boxes[2].first.y + 4, false) == kQuitGoBack,
                      "Save & Quit: a click on the Back hint goes back");
                check(quit_click(m, al, 5, 5, false) == kQuitStay, "Save & Quit: a click beside it does nothing");
            }
            SaveCheck fight;
            fight.have = fight.player = true;
            fight.fighting = 2;
            QuitPopup no = ask;
            no.stage = kQuitRefused;
            no.refusal = *save_refusal(fight);
            const QuitLayout nl2 = paint_quit(no, 1920, 1080, L"quit_cant_save_fight", 100.0);
            check(nl2.buttons.size() == 2 && nl2.hint_boxes.size() == 3,
                  "Save & Quit: can't save: Ok and Quit anyway, three hints");
            if (nl2.buttons.size() == 2) {
                QuitPopup m = no;
                quit_hover(m, nl2, nl2.buttons[1].x + 10, nl2.buttons[1].y + 10);
                check(m.button == 1, "Save & Quit: the mouse over Quit anyway highlights it");
                check(quit_click(m, nl2, nl2.buttons[1].x + 10, nl2.buttons[1].y + 10, false) == kQuitGoQuit,
                      "Save & Quit: a click on Quit anyway quits without saving");
                check(quit_click(m, nl2, nl2.buttons[0].x + 10, nl2.buttons[0].y + 10, false) == kQuitGoBack &&
                          m.button == 0,
                      "Save & Quit: a click on Ok goes back");
            }
            no.button = 1;
            paint_quit(no, 1920, 1080, L"quit_cant_save_quit_anyway", 100.0);
            paint_quit(no, 1280, 720, L"quit_cant_save_quit_anyway_720p", 100.0);
            no.button = 0;
            SaveCheck police = fight;
            police.fighting = 0;
            police.wanted = 3;
            no.refusal = *save_refusal(police);
            paint_quit(no, 2560, 1440, L"quit_cant_save_police_1440p", 100.0);
            SaveCheck mission = fight;
            mission.fighting = 0;
            mission.mission = true;
            no.refusal = *save_refusal(mission);
            paint_quit(no, 1280, 720, L"quit_cant_save_mission_720p", 100.0);
            QuitPopup going = ask;
            going.stage = kQuitResuming;
            going.since = 99.5;
            paint_quit(going, 1920, 1080, L"quit_closing_menu", 100.0);
            going.since = 90.0;
            paint_quit(going, 1440, 1080, L"quit_closing_menu_late_4x3", 100.0);
            QuitPopup again = ask;
            again.tried = true;
            again.tried_why = "The save didn't reach the disk in time.";
            again.button = 1;
            const QuitLayout tl = paint_quit(again, 1920, 1080, L"quit_ask_after_a_failed_try", 100.0);
            check(tl.buttons.size() == 3 && tl.hint_boxes.size() == 3,
                  "Save & Quit: after a try that didn't save: three buttons, three hints");
            paint_quit(again, 1280, 720, L"quit_ask_after_a_failed_try_720p", 100.0);
            paint_quit(again, 2560, 1080, L"quit_ask_after_a_failed_try_ultrawide", 100.0);
            QuitPopup quitting = ask;
            quitting.stage = kQuitQuitting;
            quitting.since = 99.0;
            const QuitLayout ql = paint_quit(quitting, 1920, 1080, L"quit_anyway_closing", 100.0);
            check(ql.buttons.empty() && ql.hint_boxes.empty(), "Save & Quit: closing the game: no buttons, no hints");
            quitting.close_failed = true;
            const QuitLayout qf = paint_quit(quitting, 2560, 1440, L"quit_anyway_didnt_close_1440p", 100.0);
            check(qf.buttons.size() == 1 && qf.hint_boxes.size() == 2, "Save & Quit: the game didn't close: Ok, two hints");
            QuitPopup saving = ask;
            saving.stage = kQuitSaving;
            saving.since = 99.0;
            const QuitLayout sl = paint_quit(saving, 1920, 1080, L"quit_note_saving", 100.0);
            check(sl.buttons.empty() && sl.hint_boxes.empty() && sl.window.y < 1080 * 0.25,
                  "Save & Quit: the saving note, at the top, no buttons");
            QuitPopup saved = saving;
            saved.stage = kQuitClosing;
            paint_quit(saved, 1920, 1080, L"quit_note_saved", 100.0);
            QuitPopup failed = saving;
            failed.stage = kQuitFailed;
            failed.refusal = *save_refusal(fight);
            paint_quit(failed, 1920, 1080, L"quit_note_couldnt_save", 100.0);
            failed.refusal = {"The save didn't reach the disk in time.", "Try again in a moment."};
            paint_quit(failed, 1280, 720, L"quit_note_not_in_time_720p", 100.0);
        }
        factory.Reset();
        CoUninitialize();
    }
    // --- from the start menu (3.4.0) ---
    build_fixture();
    {
        Env se = env;
        se.turned = std::make_shared<std::vector<std::wstring>>();
        se.backed_up = std::make_shared<std::vector<std::wstring>>();
        se.controls = read_controls("A = Shift, Enter\r\nB = R, Backspace\r\nX = Space, X\r\nY = F\r\nMenu = Esc\r\n");
        int start_emits = 0;
        se.emit = [&start_emits](const std::string&, const std::string&) { ++start_emits; };
        const auto open_start = [&](StartMenuPage& s) {
            at.turned.clear();
            start_page_open(s, find_mods(at, se), user, se, false);
        };
        const auto key = [&](StartMenuPage& s, uint32_t vk, int held = 0, bool repeat = false) {
            return start_input(s, kStartKeyDown, static_cast<int>(vk), held, repeat ? 1 : 0, now);
        };
        const auto key_up = [&](StartMenuPage& s, uint32_t vk) { return start_input(s, kStartKeyUp, static_cast<int>(vk), 0, 0, now); };
        {
            StartMenuPage s;
            open_start(s);
            const auto act_of = [&s](uint32_t vk) {
                for (const auto& k : s.keys)
                    if (k.first == vk)
                        return static_cast<int>(k.second);
                return -1;
            };
            check(s.page.start && s.page.mode == kList && !s.page.mods.empty() && start_state(s) == 0,
                  "3.4.0: the start menu's page opens on the list");
            check(act_of(VK_ESCAPE) == kBack && act_of(VK_BACK) == kBack && act_of(VK_RETURN) == kAccept &&
                      std::none_of(s.keys.begin(), s.keys.end(), [](const auto& k) { return k.second == kClose; }) &&
                      s.page.back_key == "Esc",
                  "3.4.0: from the start menu, Menu (Esc) is Back: no key closes the page at once, and Esc is named for Back");
            check(key(s, VK_RETURN, 0, true) == 0 && s.page.mode == kList,
                  "3.4.0: Enter held as the page opened (it picked the row) does nothing until let go");
            check(key(s, VK_DOWN) == 1 && s.page.mod == 1 && key(s, VK_DOWN, 0, true) == 1 && s.page.mod == 2,
                  "3.4.0: Down moves the highlight, and repeats while held");
            check(key(s, VK_DOWN, VISE_KEY_MOD_ALT) == 0 && s.page.mod == 2 && key(s, 'Q') == 0 && s.page.mod == 2,
                  "3.4.0: Alt with a key (Alt+F4 is Start Menu's) and keys of nothing do nothing");
            key_up(s, VK_RETURN);
            s.page.mod = mod_index(s.page, "Phone Wallpaper");
            check(key(s, VK_RETURN) == 1 && s.page.mode == kWindow, "3.4.0: Enter shows the mod's settings");
            const ModRow& pw = s.page.mods[static_cast<std::size_t>(s.page.mod)];
            int key_row = -1;
            for (std::size_t r = 0; r < pw.rows.size() && key_row < 0; ++r)
                if (pw.rows[r].kind == Row::kKey)
                    key_row = static_cast<int>(r);
            s.page.row = key_row;
            key_up(s, VK_RETURN);
            const std::string key_before = key_row >= 0 ? shown(pw.rows[static_cast<std::size_t>(key_row)], s.page.layouts) : "";
            check(key_row >= 0 && key(s, VK_RETURN) == 1 && s.page.capture, "3.4.0: Enter on a key waits for the new key");
            check(key(s, VK_ESCAPE) == 1 && !s.page.capture && s.page.mode == kWindow && start_state(s) == 0 &&
                      shown(s.page.mods[static_cast<std::size_t>(s.page.mod)].rows[static_cast<std::size_t>(key_row)],
                            s.page.layouts) == key_before,
                  "3.4.0: Esc while waiting for a key cancels it: the key as it was, the settings still shown");
            key_up(s, VK_RETURN);
            key_up(s, VK_ESCAPE);
            check(key(s, VK_ESCAPE) == 1 && s.page.mode == kList && start_state(s) == 0,
                  "3.4.0: Esc in a mod's settings goes back to the list");
            key_up(s, VK_ESCAPE);
            check(key(s, VK_ESCAPE) == 1 && s.page.close && start_state(s) == 1,
                  "3.4.0: Esc with nothing changed: back to the start menu, no question");
            check(key(s, VK_DOWN) == 0, "3.4.0: a closed page takes nothing");
        }
        // The way out: Ok, Save & Restart, Cancel, and Start Menu letting go.
        const int restarts_before = restarts;
        {
            StartMenuPage s;
            open_start(s);
            s.page.mod = mod_index(s.page, "Toasts");
            check(key(s, VK_SPACE) == 1 && !s.page.mods[static_cast<std::size_t>(s.page.mod)].want_on,
                  "3.4.0: Space turns a mod off");
            key_up(s, VK_SPACE);
            check(key(s, VK_ESCAPE) == 1 && s.page.mode == kLeave && s.page.button == kLeaveOk && start_state(s) == 0,
                  "3.4.0: Esc with a change asks first, Ok lit");
            key_up(s, VK_ESCAPE);
            check(key(s, VK_RETURN) == 1 && start_state(s) == 1 && path_exists(user + L"\\Toasts.dll.disabled") &&
                      restarts == restarts_before,
                  "3.4.0: Ok saves and goes back to the start menu (the mod turned off), no restart");
        }
        {
            StartMenuPage s;
            open_start(s);
            s.page.mod = mod_index(s.page, "Toasts");
            key(s, VK_SPACE);
            key_up(s, VK_SPACE);
            key(s, VK_ESCAPE);
            key_up(s, VK_ESCAPE);
            restart_error = "no helper";
            check(key(s, VK_RIGHT) == 1 && s.page.button == kLeaveRestart && key(s, VK_RETURN) == 1 &&
                      start_state(s) == 0 && s.page.mode == kList && restarts == restarts_before + 1 &&
                      s.page.status == "Saved. The game couldn't restart (no helper): restart it yourself." &&
                      path_exists(user + L"\\Toasts.dll"),
                  "3.4.0: Save & Restart where the helper couldn't start: saved, the page stays and says so");
            restart_error.clear();
            key_up(s, VK_RETURN);
            key(s, VK_SPACE);
            key_up(s, VK_SPACE);
            key(s, VK_ESCAPE);
            key_up(s, VK_ESCAPE);
            key(s, VK_RIGHT);
            check(key(s, VK_RETURN) == 1 && start_state(s) == 2 && restarts == restarts_before + 2 &&
                      path_exists(user + L"\\Toasts.dll.disabled"),
                  "3.4.0: Save & Restart: saved, the helper started, the page says 2 (Start Menu closes the game)");
        }
        {
            StartMenuPage s;
            open_start(s);
            s.page.mod = mod_index(s.page, "Toasts");
            key(s, VK_SPACE);
            key_up(s, VK_SPACE);
            key(s, VK_ESCAPE);
            key_up(s, VK_ESCAPE);
            key(s, VK_RIGHT);
            key_up(s, VK_RIGHT);
            key(s, VK_RIGHT);
            check(s.page.button == kLeaveCancel && key(s, VK_RETURN) == 1 && start_state(s) == 1 &&
                      path_exists(user + L"\\Toasts.dll.disabled") && !path_exists(user + L"\\Toasts.dll"),
                  "3.4.0: Cancel: nothing saved, nothing moved, back to the start menu");
        }
        {
            StartMenuPage s;
            open_start(s);
            s.page.mod = mod_index(s.page, "Toasts");
            key(s, VK_SPACE);
            const bool changed = any_changes(s.page);
            start_drop(s);
            check(changed && s.page.close && start_state(s) == 1 && !any_changes(s.page) &&
                      path_exists(user + L"\\Toasts.dll.disabled"),
                  "3.4.0: Start Menu letting go of the page drops what changed, as Cancel");
            check(start_emits == 0, "3.4.0: no events to scripts from the start menu");
        }
        // The pad.
        {
            StartMenuPage s;
            open_start(s);
            const auto pad = [&](int buttons, double at_time, int lx = 0, int ly = 0) {
                return start_input(s, kStartPad, buttons, lx, ly, at_time);
            };
            pad(XINPUT_GAMEPAD_A, 10.0);
            check(s.page.pad && s.page.mode == kList && s.page.mod == 0,
                  "3.4.0: A held as the page opened makes the pad what is used, and does nothing until let go");
            pad(0, 10.1);
            check(pad(XINPUT_GAMEPAD_DPAD_DOWN, 10.2) == 1 && s.page.mod == 1, "3.4.0: the pad's Down moves the highlight");
            pad(XINPUT_GAMEPAD_DPAD_DOWN, 10.5);
            const int held_one = s.page.mod;
            pad(XINPUT_GAMEPAD_DPAD_DOWN, 10.61);
            const int held_two = s.page.mod;
            pad(XINPUT_GAMEPAD_DPAD_DOWN, 10.65);
            const int held_three = s.page.mod;
            pad(XINPUT_GAMEPAD_DPAD_DOWN, 10.71);
            check(held_one == 1 && held_two == 2 && held_three == 2 && s.page.mod == 3,
                  "3.4.0: held, it repeats after 0.4 s, then every 0.09 s");
            pad(0, 10.8);
            check(pad(0, 10.9, 0, -30000) == 1 && s.page.mod == 4, "3.4.0: the left stick tilted down is Down");
            pad(0, 11.0);
            key(s, VK_UP);
            check(!s.page.pad && s.page.mod == 3, "3.4.0: a key makes the keyboard what is used");
            pad(XINPUT_GAMEPAD_START, 11.1);
            check(s.page.pad && start_state(s) == 1, "3.4.0: Start (Menu) is Back: nothing changed, the page closes");
        }
        // The mouse, and the picture.
        {
            StartMenuPage s;
            open_start(s);
            const int w = 1920, h = 1080, stride = w * 4 + 32;
            std::vector<uint8_t> pic(static_cast<std::size_t>(stride) * h, 0x5a);
            for (int y = 0; y < h; ++y)
                for (int x = 0; x < w; ++x) {
                    uint8_t* p = &pic[static_cast<std::size_t>(y) * stride + static_cast<std::size_t>(x) * 4u];
                    p[0] = 40;
                    p[1] = 30;
                    p[2] = 90;
                    p[3] = 255;
                }
            const std::vector<uint8_t> clean = pic;
            check(start_draw(s, pic.data(), w, h, stride, now) && !s.layout.mod_rows.empty(),
                  "3.4.0: the page draws into Start Menu's picture");
            bool padding = true;
            for (int y = 0; y < h && padding; ++y)
                for (int i = w * 4; i < stride; ++i)
                    padding = padding && pic[static_cast<std::size_t>(y) * stride + static_cast<std::size_t>(i)] == 0x5a;
            const auto at_px = [&](const std::vector<uint8_t>& v, int x, int y) {
                return &v[static_cast<std::size_t>(y) * stride + static_cast<std::size_t>(x) * 4u];
            };
            const int gap_x = static_cast<int>((s.layout.list.x + s.layout.list.w + s.layout.panel.x) / 2.0) + 30;
            check(padding && std::memcmp(at_px(pic, gap_x, 640), at_px(clean, gap_x, 640), 4) == 0 &&
                      std::memcmp(at_px(pic, w / 2, 20), at_px(clean, w / 2, 20), 4) == 0,
                  "3.4.0: the start menu's look leaves its picture where the page has nothing (no backdrop; the top "
                  "middle free for its card), and the rows' ends past the width alone");
            // 3.5.0: its parts in dark boxes (the list's, the details', the
            // boxes under them), the title, the gaps and the hints on the
            // picture; the hints in Start Menu's grey, nothing whiter.
            {
                const auto darker = [&](int x, int y) { return at_px(pic, x, y)[2] + 30 < at_px(clean, x, y)[2]; };
                const Box& hb = s.layout.hints;
                bool grey = hb.w > 0.0, inked = false;
                for (int y = static_cast<int>(hb.y); y < static_cast<int>(hb.y + hb.h); ++y)
                    for (int x = static_cast<int>(hb.x); x < static_cast<int>(hb.x + hb.w); ++x) {
                        const uint8_t* p = at_px(pic, x, y);
                        grey = grey && p[2] <= 142 && p[1] <= 136 && p[0] <= 150;
                        inked = inked || p[2] >= 110;
                    }
                // (48, 48): where a box behind the title would be, left of
                // its first letter; (100, 158): the list's box's top line;
                // y 820: between the boxes above and the boxes under them.
                const uint8_t* top = at_px(pic, 100, 158);
                const bool coral = std::abs(top[2] - 245) <= 2 && std::abs(top[1] - 126) <= 2 && std::abs(top[0] - 86) <= 2;
                check(!darker(48, 48) && darker(25, 500) && darker(1140, 500) && darker(1890, 790) && !darker(1083, 500) &&
                          !darker(100, 820) && !darker(1880, 820) && coral &&
                          !darker(static_cast<int>(hb.x) - 10, static_cast<int>(hb.y + hb.h / 2)) &&
                          std::abs(hb.x + hb.w - 1880) < 0.5 && std::abs(hb.h - 28) < 0.5 && grey && inked,
                      "3.5.0: the start menu's look (the user's pick, D lined up): the title on the picture; plum "
                      "boxes behind the list and the details, a coral line along their tops, apart from the boxes "
                      "under them; the hints as Start Menu's (28 high, in its grey, on the picture with no box, "
                      "ending 40 in from the right)");
                // No "4 / 13" in the start menu's look: with more mods than
                // fit, the restart notice keeps its place under the list.
                {
                    StartMenuPage many;
                    open_start(many);
                    while (!many.page.mods.empty() && many.page.mods.size() < 12)
                        many.page.mods.push_back(many.page.mods.front());
                    std::vector<uint8_t> drawn = clean;
                    check(start_draw(many, drawn.data(), w, h, stride, now) &&
                              many.layout.mod_bar.count > many.layout.mod_bar.room && many.layout.mod_bar.room > 0 &&
                              std::abs(many.layout.notice.y - 828) < 0.5,
                          "3.5.0: no \"4 / 13\" in the start menu's look: with more mods than fit, the restart notice "
                          "stays at the list's foot");
                }
                StartMenuPage q;
                open_start(q);
                q.page.hints = false;
                std::vector<uint8_t> bare = clean;
                check(start_draw(q, bare.data(), w, h, stride, now) && q.layout.hints.w == 0.0 && q.layout.hint_boxes.empty() &&
                          std::memcmp(at_px(bare, 1890, 1040), at_px(clean, 1890, 1040), 4) == 0 &&
                          std::memcmp(at_px(bare, 1500, 1032), at_px(clean, 1500, 1032), 4) == 0,
                      "3.5.0: no key hints (Open's flag 2): none drawn, no box, nothing to click");
            }
            check(!start_draw(s, pic.data(), w, h, w * 4 - 4, now) && !start_draw(s, nullptr, w, h, stride, now),
                  "3.4.0: no picture, or rows too short: not drawn");
            const Box r1 = s.layout.mod_rows[1], r2 = s.layout.mod_rows[2];
            const int x1 = static_cast<int>(r1.x + 200), y1 = static_cast<int>(r1.y + r1.h / 2);
            check(start_input(s, kStartMove, x1, y1, 0, now) == 0 && s.page.mod == 0,
                  "3.4.0: the mouse first seen moves nothing");
            check(start_input(s, kStartMove, x1 + 4, y1, 0, now) == 1 && s.page.mod == 1 && !s.page.pad,
                  "3.4.0: the mouse moved over a mod highlights it");
            check(start_input(s, kStartMove, x1 + 6, y1, 0, now) == 0, "3.4.0: a move that changes nothing: no new picture");
            const Box tab = s.layout.settings_tab;
            start_input(s, kStartMove, static_cast<int>(r2.x + 200), static_cast<int>(r2.y + r2.h / 2), 0, now);
            check(s.page.mod == 2, "3.4.0: the highlight follows the mouse");
            start_draw(s, pic.data(), w, h, stride, now);
            check(start_input(s, kStartButtonDown, static_cast<int>(r2.x + 200), static_cast<int>(r2.y + r2.h / 2), 1, now) == 1 &&
                      start_state(s) == 1,
                  "3.4.0: the right button is Back: nothing changed, the page closes");
            (void)tab;
        }
        {
            StartMenuPage s;
            open_start(s);
            s.own_backdrop = true;
            const int w = 1280, h = 720;
            std::vector<uint8_t> pic(static_cast<std::size_t>(w) * h * 4u, 0);
            check(start_draw(s, pic.data(), w, h, w * 4, now), "3.4.0: flag 1: the game's look over its own backdrop");
            bool covered = true;
            for (std::size_t i = 0; i < pic.size() && covered; i += 4)
                covered = !(pic[i] == 0 && pic[i + 1] == 0 && pic[i + 2] == 0);
            check(covered, "3.4.0: flag 1: the backdrop covers all of the picture");
        }
        if (!pictures.empty()) {
            CoInitializeEx(nullptr, COINIT_MULTITHREADED);
            ComPtr<IWICImagingFactory> factory;
            CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory));
            StartMenuPage s;
            open_start(s);
            const auto back = start_backdrop(factory.Get(), start_back, 1920, 1080);
            check(paint_start(factory.Get(), s, back, 1920, 1080, pictures + L"\\start_list.png"),
                  "3.4.0: the start menu's list painted");
            s.page.mod = mod_index(s.page, "Phone Wallpaper");
            key(s, VK_RETURN);
            check(paint_start(factory.Get(), s, back, 1920, 1080, pictures + L"\\start_settings.png"),
                  "3.4.0: a mod's settings painted in the start menu's look");
            key_up(s, VK_RETURN);
            key(s, VK_ESCAPE);
            key_up(s, VK_ESCAPE);
            s.page.mod = mod_index(s.page, "Toasts");
            key(s, VK_SPACE);
            key(s, VK_ESCAPE);
            check(s.page.mode == kLeave && paint_start(factory.Get(), s, back, 1920, 1080, pictures + L"\\start_leave.png"),
                  "3.4.0: the question on the way out painted in the start menu's look");
            start_drop(s);
            factory.Reset();
            CoUninitialize();
        }
    }
    // The plugin's own door for Start Menu, loaded outside VISE (as Start
    // Menu would find it, with no VISE: nothing logged).
    build_fixture();
    if (!asi.empty()) {
        const std::wstring copy = runner + L"\\plugins\\ManageMods.asi";
        const bool copied = CopyFileW(asi.c_str(), copy.c_str(), FALSE) != 0;
        const std::wstring mods_was = env_var(L"LARP_MODS_DIR");
        SetEnvironmentVariableW(L"LARP_MODS_DIR", user.c_str());
        HMODULE dll = copied ? LoadLibraryW(copy.c_str()) : nullptr;
        check(dll != nullptr, "3.4.0: the plugin loads outside VISE");
        if (dll) {
            using ApiFn = int32_t (*)();
            using OpenFn = void* (*)(int32_t, void*);
            using InputFn = int32_t (*)(void*, int32_t, int32_t, int32_t, int32_t);
            using DrawFn = int32_t (*)(void*, uint8_t*, int32_t, int32_t, int32_t);
            using StateFn = int32_t (*)(void*);
            using CloseFn = void (*)(void*);
            const auto api = reinterpret_cast<ApiFn>(GetProcAddress(dll, "ManageModsStartApi"));
            const auto open = reinterpret_cast<OpenFn>(GetProcAddress(dll, "ManageModsStartOpen"));
            const auto input = reinterpret_cast<InputFn>(GetProcAddress(dll, "ManageModsStartInput"));
            const auto draw = reinterpret_cast<DrawFn>(GetProcAddress(dll, "ManageModsStartDraw"));
            const auto state = reinterpret_cast<StateFn>(GetProcAddress(dll, "ManageModsStartState"));
            const auto close = reinterpret_cast<CloseFn>(GetProcAddress(dll, "ManageModsStartClose"));
            check(api && open && input && draw && state && close && api() == 1,
                  "3.4.0: the start menu's six functions are there, API 1");
            if (api && open && input && draw && state && close) {
                void* page = open(0, nullptr);
                check(page != nullptr && state(page) == 0, "3.4.0: Start Menu opens the page (the mods from LARP_MODS_DIR)");
                std::vector<uint8_t> pic(1280u * 720u * 4u, 40);
                const std::vector<uint8_t> clean = pic;
                check(draw(page, pic.data(), 1280, 720, 1280 * 4) == 0 && pic != clean && draw(page, nullptr, 1280, 720, 1280 * 4) == -1,
                      "3.4.0: it draws into Start Menu's picture (none: -1)");
                check(input(page, kStartKeyDown, VK_DOWN, 0, 0) == 1 && state(page) == 0,
                      "3.4.0: a key moves the highlight, the page stays open");
                check(input(page, kStartKeyDown, VK_ESCAPE, 0, 0) == 1 && state(page) == 1,
                      "3.4.0: Esc with nothing changed: back to the start menu");
                close(page);
                check(state(page) == 1 && input(page, kStartKeyDown, VK_DOWN, 0, 0) == 0 &&
                          draw(page, pic.data(), 1280, 720, 1280 * 4) == -1,
                      "3.4.0: a page let go is gone: its handle counts for nothing");
                close(page);   // twice: nothing
                void* own = open(1, nullptr);
                std::vector<uint8_t> dark(640u * 360u * 4u, 0);
                check(own != nullptr && draw(own, dark.data(), 640, 360, 640 * 4) == 0 && dark[0] + dark[1] + dark[2] > 0,
                      "3.4.0: flag 1: the game's look over its own backdrop");
                close(own);
                // 3.5.0: flag 2, no key hints: the page's foot right of its
                // middle is left to Start Menu's picture (with the hints it
                // isn't); the flag goes with flag 1 too.
                {
                    const auto foot_changed = [&](int32_t flags) {
                        void* p = open(flags, nullptr);
                        std::vector<uint8_t> foot(1280u * 720u * 4u, 40);
                        const std::vector<uint8_t> was = foot;
                        const bool drawn = p && draw(p, foot.data(), 1280, 720, 1280 * 4) == 0;
                        if (p)
                            close(p);
                        if (!drawn)
                            return -1;
                        int changed = 0;
                        for (int y = 690; y < 712; ++y)
                            for (int x = 700; x < 1268; ++x)
                                changed += std::memcmp(&foot[(static_cast<std::size_t>(y) * 1280u + x) * 4u],
                                                       &was[(static_cast<std::size_t>(y) * 1280u + x) * 4u], 4) != 0;
                        return changed;
                    };
                    const int with = foot_changed(0), without = foot_changed(2);
                    check(with > 200 && without == 0, "3.5.0: flag 2: no key hints at the page's foot (flag 0: hints)");
                    void* both = open(3, nullptr);
                    std::vector<uint8_t> dim(640u * 360u * 4u, 0);
                    check(both != nullptr && draw(both, dim.data(), 640, 360, 640 * 4) == 0,
                          "3.5.0: flags 1 and 2 together: the game's look without hints");
                    if (both)
                        close(both);
                }
                check(input(nullptr, kStartKeyDown, VK_DOWN, 0, 0) == 0 && state(nullptr) == 1, "3.4.0: no page: nothing");
            }
            FreeLibrary(dll);
        }
        SetEnvironmentVariableW(L"LARP_MODS_DIR", mods_was.empty() ? nullptr : mods_was.c_str());
        DeleteFileW(copy.c_str());
    }
    remove_folder(root);
    std::printf("%s (%d failed)\n", failures ? "FAILED" : "all passed", failures);
    return failures ? 1 : 0;
}

#endif
