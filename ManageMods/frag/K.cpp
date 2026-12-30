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
                                   "  12345 update: v0.3.3 downloaded (SHA-256 checked); it loads at the next game start "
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
                      mod_words(rows[0]).find(" VISE's log: ViceLivingLink.asi: rejected host ABI 1.8 (") !=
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
                  pw.rows.back().kind == Row::kDefaults && row_named(pw, L"camera")->takes == Takes::kAtStart &&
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
                  living->group == 0 && page.status == "Living is off: the game isn't running it now.",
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

    // --- 3.7.2: a restart is asked for only when a change needs one ---
    {
        // What a mod's notes say of when a change counts.
        const auto all_say = [](Takes want, std::initializer_list<const wchar_t*> notes) {
            bool ok = true;
            for (const wchar_t* n : notes) {
                if (takes_of(n) != want) {
                    std::printf("  (not as it should be: %s)\n", utf8(n).c_str());
                    ok = false;
                }
            }
            return ok;
        };
        check(all_say(Takes::kAtOnce,
                      {L"modmee.ini - read again whenever it changes (no restart needed)",
                       L"A lock screen. Off: none. A change counts as soon as the file is saved.",
                       L"Save this file and your status changes within a few seconds, even while you play.",
                       L"This file is read again when it changes.", L"Takes effect immediately.",
                       L"You do not need to restart the game.", L"You don't need to restart.",
                       L"A restart isn\u2019t required.", L"Restart not needed", L"Changes work without restarting the game",
                       L"Doesn't need the game restarted", L"The mod reloads its settings while the game runs",
                       L"Hot-reload: just save"}),
              "3.7.2: notes that say a change counts at once");
        check(all_say(Takes::kAtStart,
                      {L"Lines starting with ; are notes. Change a value, save, and restart the game.",
                       L"MyMod (VISE plugin MyMod.asi): settings, read at game start.",
                       L"auto, on or off. Restart the game after changing this.", L"needs a restart",
                       L"Nothing changes until you restart the game", L"Takes effect after a game restart",
                       L"Loaded once, at startup", L"counts from the next start"}),
              "3.7.2: notes that ask for a restart, or say it is read as the game starts");
        check(all_say(Takes::kUnknown,
                      {L"", L"on or off", L"Restarts the race when you lose it.", L"the restart_key of the race",
                       L"How long the gun takes to reload", L"Fires all the rockets at once.",
                       L"The car explodes immediately", L"1 shows a tip naming the photo once it is set, 0 does not.",
                       L"the look goes on with its outfit at once; the new clothes stay",
                       L"Read again while you play; a new font needs a restart.", L"Changes are not applied at once",
                       L"This file is not read again while the game runs", L"Do not change it while playing"}),
              "3.7.2: notes that say neither, or both ways: not known");

        // ... and which settings of a file they are about.
        const auto counts = [](const char* text, std::initializer_list<std::pair<const wchar_t*, Takes>> want) {
            const IniFile ini = read_ini(text, L"mymod.ini");
            bool ok = true;
            for (const auto& [key, takes] : want) {
                const Entry* e = entry(ini, key);
                if (!e || e->takes != takes) {
                    std::printf("  (%s: %d)\n", utf8(key).c_str(), e ? static_cast<int>(e->takes) : -1);
                    ok = false;
                }
            }
            return ok;
        };
        check(counts("; MyMod (VISE plugin MyMod.asi): settings, read at game start.\r\n;\r\n"
                     "; aspect: width / height. The phone's is 0.64.\r\naspect=0.64\r\n"
                     "; tips: 1 shows a tip, 0 does not.\r\ntips=1\r\n\r\n"
                     "; lock: a lock screen; Up again opens the phone. A change counts as soon as the\r\n"
                     ";   file is saved.\r\nlock=1\r\n\r\n; folder: that folder.\r\nfolder=\r\n",
                     {{L"aspect", Takes::kAtStart}, {L"tips", Takes::kAtStart}, {L"lock", Takes::kAtOnce},
                      {L"folder", Takes::kAtStart}}),
              "3.7.2: what the file's title says goes for each setting, but one that says otherwise");
        check(counts("; Toasts. Also changed in the game: open the list, then Settings.\n; theme: plain or dark\n"
                     "theme = plain\n; hold: on or off. Restart the game after changing this.\nhold = on\n; size: 1 to 9\n"
                     "size = 2\n",
                     {{L"theme", Takes::kUnknown}, {L"hold", Takes::kAtStart}, {L"size", Takes::kUnknown}}),
              "3.7.2: what one setting's notes say goes for that one alone");
        check(counts("; Save this file and your status changes within a few seconds, even while you play.\n\n[main]\n"
                     "name = x\n\n[dev]\n; These are read at game start.\n\nfast = 1\n; slow: how slow\nslow = 2\n[more]\n"
                     "size = 3\n",
                     {{L"name", Takes::kAtOnce}, {L"fast", Takes::kAtStart}, {L"slow", Takes::kAtStart},
                      {L"size", Takes::kAtOnce}}),
              "3.7.2: a [section]'s notes go for its settings, the ones before any [section] for the file");
        check(counts("; Races 1.2. Changes apply while you play.\n[races]\nmany = 3\n; Restart the game after a change.\n"
                     "[cops]\nmany_cops = 2\n[more]\nsize = 1\n",
                     {{L"many", Takes::kAtOnce}, {L"many_cops", Takes::kAtStart}, {L"size", Takes::kAtOnce}}),
              "3.7.2: the file's first notes right above its first [section] go for the file, notes above a later one "
              "for that one");
        check(counts("; My mod. Restart the game after a change.\nspeed = 3\nsize = 2\n",
                     {{L"speed", Takes::kAtStart}, {L"size", Takes::kAtStart}}) &&
                  counts("; on or off, takes effect immediately\nenabled = 1\n; how many\ncount = 3\n",
                         {{L"enabled", Takes::kAtOnce}, {L"count", Takes::kUnknown}}),
              "3.7.2: the first notes right above the first setting: a restart may be meant for the whole file, no "
              "restart is that setting's");
        check(counts("; fov: the view. Restart the game after changing it.\n; fov = 90\n\nsize = 2\n",
                     {{L"size", Takes::kUnknown}}),
              "3.7.2: the notes of a setting put aside go for no other");

        // On the page: the mods as they are, some settings and switches changed.
        build_fixture();
        Env re = env;
        re.turned = std::make_shared<std::vector<std::wstring>>();
        re.backed_up = std::make_shared<std::vector<std::wstring>>();
        re.off = std::make_shared<OffFiles>();
        re.backups = user + L"\\ManageMods\\backups372";
        Page p = fresh_page(re);
        const auto mod = [&p](const char* name) -> ModRow& {
            return p.mods[static_cast<std::size_t>(std::max(0, mod_index(p, name)))];
        };
        const auto set = [&](const char* name, const wchar_t* id, const wchar_t* value) {
            ModRow& m = mod(name);
            std::string error;
            const int at_row = row_index(m, id);
            return at_row >= 0 && save_rows(m, {{at_row, value}}, error);
        };
        const auto turn = [&](const char* name, bool on) { set_on(p, mod_index(p, name), on); };
        const auto says = [&](const char* words, const char* ok_words) {
            const std::string is = restart_words(p), ok_is = leave_words(kLeaveOk, false, waits_of(p));
            const bool same = is == words && ok_is == std::string("Saves the changes and goes back to the pause menu.") + ok_words;
            if (!same)
                std::printf("  (says: %s | %s)\n", is.c_str(), ok_is.c_str());
            return same;
        };
        const char* const at_start = " They take effect the next time the game starts.";
        const char* const at_once = " They take effect when you're back in the game.";
        check(row_named(mod("Phone Wallpaper"), L"move_left_key")->takes == Takes::kAtOnce &&
                  row_named(mod("Phone Wallpaper"), L"camera")->takes == Takes::kAtStart &&
                  row_named(mod("Lonely Mod"), L"go")->takes == Takes::kAtStart &&
                  row_named(mod("Weather"), L"variance")->takes == Takes::kAtStart &&
                  row_named(mod("Editor"), L"period")->takes == Takes::kAtOnce &&
                  row_named(mod("Toasts"), L"volume")->takes == Takes::kUnknown,
              "3.7.2: when each mod takes a change: live= for the keys, its notes for the rest");

        check(set("Editor", L"period", L"1.1") && says("No game restart is needed for the change.", at_once) &&
                  leave_words(kLeaveOk, true, waits_of(p)) ==
                      "Saves the changes and goes back to the start menu. They take effect when the game has loaded.",
              "3.7.2: a mod that reads its file again: no restart");
        check(set("Phone Wallpaper", L"move_left_key", L"H") && says("No game restart is needed for the changes.", at_once),
              "3.7.2: and a key of a mod with live=1: no restart");
        check(set("Weather", L"fair_share", L"41") &&
                  says("A game restart is required for the changes to Weather. The rest don't need one.", ""),
              "3.7.2: one that is read as the game starts beside them: whose, and that the rest don't need it");
        check(set("Phone Wallpaper", L"camera", L"0") &&
                  says("A game restart is required for the changes to Phone Wallpaper and Weather. The rest don't need one.",
                       ""),
              "3.7.2: a mod with a key and such a setting changed: a restart for that mod's changes");
        drop_changes(p, re);
        check(set("Weather", L"fair_share", L"41") &&
                  says("A game restart is required for the change to take effect.", at_start) &&
                  set("Phone Wallpaper", L"camera", L"0") &&
                  says("A game restart is required for the changes to take effect.", at_start),
              "3.7.2: only such ones: a restart is required, as the page always said");
        drop_changes(p, re);
        check(set("Toasts", L"volume", L"90") && says("A game restart may be required for the change to take effect.", "") &&
                  set("Editor", L"period", L"1.1") &&
                  says("A game restart may be required for some of the changes to take effect.", "") &&
                  set("Weather", L"fair_share", L"41") &&
                  says("A game restart is required for some of the changes to take effect.", ""),
              "3.7.2: a mod whose notes don't say: a restart may be required");
        drop_changes(p, re);
        check(set("Lonely Mod", L"go", L"B") && says("The change takes effect once the mod runs.", "") &&
                  set("Editor", L"period", L"1.1") && says("No game restart is needed for the changes.", ""),
              "3.7.2: settings of a mod that isn't there wait for the mod");
        drop_changes(p, re);
        check(set("Editor", L"period", L"1.1") && set("Editor", L"period", L"1.0") && !any_changes(p),
              "3.7.2: changed and changed back: nothing to save");

        // Switches: what the game loads as it starts, and scripts.
        turn("Lone script", false);
        check(says("No game restart is needed for the change.", at_once) &&
                  p.status == "Lone script stops once saved, when you're back in the game." &&
                  status_words(mod("Lone script")) == "Off once saved: it stops when you're back in the game" &&
                  status_words(mod("Lone script"), true) == "Off once saved: it stops when the game has loaded",
              "3.7.2: a mod that is a script: VISE stops it while the game runs, no restart");
        turn("VI-Presence", false);
        check(says("A game restart is required for the changes to VI-Presence. The rest don't need one.", "") &&
                  p.status == "VI-Presence turns off when the game restarts." &&
                  status_words(mod("VI-Presence")) == "Off once saved: it stops when the game restarts",
              "3.7.2: one the game loaded: a restart");
        turn("Lone script", true);
        turn("Parked", true);
        check(says("A game restart is required for the changes to take effect.", at_start) &&
                  p.status == "Parked turns on when the game restarts.",
              "3.7.2: and one it didn't load, turned on");
        turn("Parked", false);
        turn("VI-Presence", true);
        turn("Refused", false);
        check(says("No game restart is needed for the change.", at_once) &&
                  p.status == "Refused is off: the game isn't running it now." &&
                  status_words(mod("Refused")) == "Off once saved: the game isn't running it now",
              "3.7.2: one the game doesn't run, turned off: no restart");
        turn("Refused", true);
        p.start = true;
        turn("Napping", true);
        check(p.status == "Napping starts once saved, when the game has loaded.",
              "3.7.2: a script turned on in the start menu starts when the game has loaded");
        p.start = false;
        drop_changes(p, re);

        // Saved, then put back as the running game has it.
        const auto was_logged = [&logged](const std::string& text) {
            return std::any_of(logged.begin(), logged.end(),
                               [&](const std::string& line) { return line.find(text) != std::string::npos; });
        };
        turn("VI-Presence", false);
        turn("Parked", true);
        turn("Lone script", false);
        set("Weather", L"fair_share", L"41");
        logged.clear();
        leave(p);
        press_leave(p, kLeaveOk, re);
        check(p.close &&
                  was_logged("left with Ok: You turned off Lone script and VI-Presence, turned on Parked, and changed the "
                             "settings of Weather. A game restart is required for the changes to VI-Presence, Weather and "
                             "Parked. The rest don't need one.") &&
                  was_logged("Lone script: turned off (VISE takes it when the game goes on)") &&
                  was_logged("VI-Presence: turned off (from the next start)") &&
                  was_logged("Parked: turned on (from the next start)"),
              "3.7.2: saved; the log says when each counts");
        p = fresh_page(re);
        check(!mod("VI-Presence").on && mod("Parked").on && !mod("Lone script").on &&
                  row_named(mod("Weather"), L"fair_share")->saved == L"41" &&
                  row_named(mod("Weather"), L"fair_share")->started == L"40",
              "3.7.2: opened again: the value saved, and the one the game started with");
        turn("VI-Presence", true);
        check(says("No game restart is needed for the change.", at_once) &&
                  p.status == "VI-Presence is on again: the game still runs it." &&
                  status_words(mod("VI-Presence")) == "On once saved: the game still runs it",
              "3.7.2: turned off this run and on again: no restart");
        turn("VI-Presence", false);
        turn("Parked", false);
        check(says("No game restart is needed for the change.", at_once) &&
                  p.status == "Parked is off: the game isn't running it now.",
              "3.7.2: turned on this run and off again: no restart");
        turn("Parked", true);
        check(!any_changes(p) && set("Weather", L"fair_share", L"40") &&
                  says("No game restart is needed for the change.", at_once) && set("Weather", L"fair_share", L"40.0") &&
                  says("No game restart is needed for the change.", at_once) && set("Weather", L"fair_share", L"42") &&
                  says("A game restart is required for the change to take effect.", at_start),
              "3.7.2: a setting back to what the game started with: no restart; another value: one");
        drop_changes(p, re);
        {
            open_mod(p, "Weather");
            ModRow& w = mod("Weather");
            p.row = static_cast<int>(w.rows.size()) - 1;
            check(w.rows.back().kind == Row::kUndo, "3.7.2: Undo changes is there");
            page_act(p, kAccept, re, now);
            check(any_changes(p) && says("No game restart is needed for the change.", at_once),
                  "3.7.2: Undo changes: back to what the game started with, no restart");
            keep_window(p);
        }
        drop_changes(p, re);

        // One of the files can't be moved: the page stays, and says of the ones moved what is so.
        CreateDirectoryW((apps + L"\\.disabled").c_str(), nullptr);
        write_file(apps + L"\\.disabled\\living-cars", "in the way");
        turn("Lone script", true);
        turn("Living", false);
        leave(p);
        press_leave(p, kLeaveOk, re);
        check(!p.close && mod("Lone script").on && tag_of(mod("Lone script")).empty() && p.tone == kWarn,
              "3.7.2: a script turned on is no \"Not running\" while the page stays for another file");
        DeleteFileW((apps + L"\\.disabled\\living-cars").c_str());

        // Many names: they would not fit, so none is named.
        {
            Page many;
            const char* const names[] = {"VarIable Weather Everywhere", "Phone Wallpaper", "ViceLiving"};
            for (const char* name : names) {
                ModRow m;
                m.name = name;
                m.key = match_name(from_utf8(name));
                m.files.push_back({L"x\\a.dll", L"x\\a.dll.disabled", true, false});
                m.want_on = false;
                many.mods.push_back(m);
            }
            ModRow script = many.mods[0];
            script.name = "Street Scene";
            script.watched = true;
            many.mods.push_back(script);
            check(restart_words(many) == "A game restart is required for some of the changes to take effect.",
                  "3.7.2: too many names to fit: \"some of the changes\"");
            many.mods.erase(many.mods.begin());
            check(restart_words(many) ==
                      "A game restart is required for the changes to Phone Wallpaper and ViceLiving. The rest don't need one.",
                  "3.7.2: the mods that need it, by name");
        }

        // Each sentence fits where it stands, in the pause menu's look and the start menu's.
        {
            std::vector<uint8_t> pixels(1920u * 1080u * 4u, 0);
            PixelCanvas canvas(pixels.data(), 1920, 1080, 1920 * 4, true);
            GdiText start_text, game_text;
            const Painter looks[] = {cpu_painter(canvas, game_text, true, false), cpu_painter(canvas, start_text, false, true)};
            const std::string widest = "A game restart is required for the changes to Phone Wallpaper, VarIable Weather and Mo. "
                                       "The rest don't need one.";
            bool fit = true;
            for (const Painter& paint : looks) {
                for (const std::string& text :
                     {std::string(kNotice), widest,
                      std::string("A game restart may be required for some of the changes to take effect."),
                      std::string("The changes take effect once the mods run.")}) {
                    fit = fit && wrap(paint, text, 26, VISE_TEXT_WEIGHT_REGULAR, 945, 9).size() <= 2 &&
                          wrap(paint, text, kAskWords, VISE_TEXT_WEIGHT_REGULAR, kAskIn, 9).size() <= 3;
                }
                fit = fit && wrap(paint, kNotice, 26, VISE_TEXT_WEIGHT_REGULAR, 945, 9).size() == 1;
                for (const bool start : {false, true}) {
                    for (const Waits& w : {Waits{true, false, false, false}, Waits{false, false, true, false}, Waits{}})
                        fit = fit && wrap(paint, leave_words(kLeaveOk, start, w), kAskUnder, VISE_TEXT_WEIGHT_REGULAR, kAskIn, 9).size() <= 3;
                }
            }
            check(fit, "3.7.2: the sentences fit under the list and in the question, in both looks");
        }
        build_fixture();
    }

    // --- 3.8.0: a mod that runs on its own (an editor in a copy of the game, say), a mod of several files, keys by their number codes ---
    {
        check(key_by_code(L"66") == 'B' && key_by_code(L" 9 ") == VK_TAB && key_by_code(L"254") == 254u &&
                  !key_by_code(L"255") && !key_by_code(L"0") && !key_by_code(L"F11") && !key_by_code(L"-5") &&
                  !key_by_code(L"1234") && !key_by_code(L"6 6") && !key_by_code(L""),
              "3.8.0: a key's number code: 66 is B, 9 is Tab, up to 254");
        const auto by_code = [](const char* text) { return keys_by_code(read_ini(text), {}); };
        check(by_code("key_open=66\nkey_page=9\n") && by_code("hotkey = 113\n") && by_code("key_a=66\nkey_b=0\nkey_c=\n"),
              "3.8.0: a file with a code of two digits or more names its keys by codes");
        check(!by_code("key_a=F11\nkey_b=66\n") && !by_code("key_a=7\n") && !by_code("key_a=B\n") &&
                  !by_code("size=66\n") && !by_code("license_key=12345\n") && !by_code("") &&
                  by_code("key_open=66\nkey_repeat_ms=400\n"),
              "3.8.0: not one with a key's name in it, or with 7 alone (the key 7), or without keys; a number that is no "
              "key's code says nothing");
        check(default_by_code(L"B", layouts) == 'B' && default_by_code(L"66", layouts) == 'B' &&
                  default_by_code(L"Shift", layouts) == VK_SHIFT && default_by_code(L"Tab", layouts) == VK_TAB &&
                  default_by_code(L"Left", layouts) == VK_LEFT && default_by_code(L"9", layouts) == '9' &&
                  default_by_code(L"09", layouts) == VK_TAB && default_by_code(L"Caps Lock", layouts) == VK_CAPITAL &&
                  !default_by_code(L"", layouts) && !default_by_code(L"Mouse4", layouts),
              "3.8.0: a default= for such a file: a key's name (Shift and Tab too) or its code");
        const std::vector<std::wstring> day = {L"How the day goes: 1 = like the real clock, 2 = twice as fast, 3 = standing still"};
        check(choices_of(day, L"2", {}) == std::vector<std::wstring>{L"1", L"2", L"3"} &&
                  meaning_of(day, L"1") == L"like the real clock" && meaning_of(day, L"3") == L"standing still",
              "3.8.0: \"How the day goes: 1 = ..., 2 = ...\": 1 is one of the choices, and what it means");
        check(choices_of({L"The weather there: own = the island's own; game = as in Leonida"}, L"own", {}) ==
                  std::vector<std::wstring>{L"own", L"game"},
              "3.8.0: the same for words");

        // A program as it lies beside the game: its launcher, and its editor's
        // settings file, in a folder of its own. In the game's mods folder: a
        // folder with a modsettings.ini for the editor, and the travel mod.
        const std::wstring a = root + L"\\own", mods8 = a + L"\\mods", run8 = a + L"\\runner", door = a + L"\\elsewhere";
        for (const std::wstring& f : {a, mods8, mods8 + L"\\MapEditor", mods8 + L"\\MapTrips", run8, run8 + L"\\mods",
                                      run8 + L"\\plugins", run8 + L"\\scripts", door})
            CreateDirectoryW(f.c_str(), nullptr);
        const std::wstring launcher = door + L"\\Map Launcher.exe", its_ini = door + L"\\its_settings.ini";
        const std::string editor_ini =
            "; Settings of Map Editor. A change made here counts when it starts the next time.\r\n\r\n"
            "[Editor]\r\n; Distances and speeds in miles instead of kilometers.\r\nmiles=0\r\n"
            "; How fast the camera flies: 0.25 to 4.00\r\nfly_speed=1.00\r\n"
            "; Not a setting: the part of the settings page that was open last.\r\nopen_part=7\r\n\r\n"
            "[Memory]\r\n; Not a setting: where the camera was.\r\ncamera=1 2 3\r\n\r\n"
            "[Keys]\r\n; Opens and closes the editor.\r\nkey_open=66\r\n; Flies faster while held.\r\nkey_faster=16\r\n"
            "; Goes to the next page.\r\nkey_page=9\r\n; Lifts the road.\r\nkey_higher=192\r\n; Hides the cars.\r\nkey_cars=0\r\n";
        const std::string editor_info =
            "; what the page shows of it\r\n[mod]\r\nname=Map Editor\r\nabout=The island editor.\r\n"
            "link=github.com/someone/maps\r\nprogram=" + utf8(launcher) + "\r\nfile=" + utf8(its_ini) + "\r\n\r\n"
            "[key]\r\nid=key_open\r\nname=Open and close the editor\r\ndefault=B\r\nrefuse=1, 2\r\n"
            "[key]\r\nid=key_faster\r\nname=Fly faster\r\nabout=While held.\r\ndefault=Shift\r\n"
            "[key]\r\nid=key_cars\r\nname=Hide the cars\r\ndefault=\r\n";
        const std::string travel_info =
            "[mod]\r\nname=Map Trips\r\nabout=Travel to islands.\r\nfile=MapTrips.ini\r\nneeds=ViceUnbound\r\n"
            "parts=MapTrips.asi, MapWorld.asi, guide.luau, sea.dll\r\n[key]\r\nid=travel_key\r\nname=Travel menu\r\n"
            "default=F11\r\n[key]\r\nid=lost_key\r\nname=Lost\r\ndefault=J\r\n";
        const std::string travel_ini =
            "; Settings of Map Trips. A change counts as soon as the file is saved.\r\n\r\n[Time and weather]\r\n"
            "; The clock's pace, 1.0 is the game's own: 0.1 to 10.0\r\ntime_pace=1.0\r\n"
            "; The weather on the islands: As in Leonida, Clear, Cloudy, Rain or Storm\r\nweather=As in Leonida\r\n\r\n"
            "[Travel]\r\n; How you get there: Plane, Boat or Both\r\nhow_you_travel=Plane\r\ntravel_key=F11\r\n\r\n[Islands]\r\n"
            "; Read at game start.\r\n\r\n; Palms and a small town.\r\nSanta Marea=1\r\nCoral Key=0\r\n";
        const auto build8 = [&] {
            write_file(launcher, "MZ");
            write_file(its_ini, editor_ini);
            write_file(mods8 + L"\\MapEditor\\modsettings.ini", editor_info);
            write_file(mods8 + L"\\MapTrips\\modsettings.ini", travel_info);
            write_file(mods8 + L"\\MapTrips\\MapTrips.ini", travel_ini);
            write_file(mods8 + L"\\sea.dll", "MZ sea");
            for (const wchar_t* f : {L"MapTrips.asi", L"MapWorld.asi", L"Other.asi", L"ViceUnbound.asi", L"vise-luau.asi"})
                write_file(run8 + L"\\plugins\\" + f, std::string("MZ ") + utf8(f));
            for (const wchar_t* f : {L"guide.luau", L"map_trips_menu.luau"})
                write_file(run8 + L"\\scripts\\" + f, "-- " + utf8(f));
        };
        build8();
        Places at8 = at;
        at8.user_mods = mods8;
        at8.runner_mods = run8 + L"\\mods";
        at8.plugins = run8 + L"\\plugins";
        at8.scripts = run8 + L"\\scripts";
        at8.homes.clear();
        at8.vise_log = "[ERROR] plugin 'MapWorld.asi' rejected host ABI 1.8 (abi_mismatch)\n";
        Env e8 = env;
        e8.backups = a + L"\\backups";
        e8.backed_up = std::make_shared<std::vector<std::wstring>>();
        e8.turned = std::make_shared<std::vector<std::wstring>>();
        e8.off = std::make_shared<OffFiles>();
        e8.loaded = [](const std::wstring& path) { return lower(leaf(path)) != L"mapworld.asi"; };
        e8.version = [](const std::wstring& path) {
            return lower(leaf(path)) == L"map launcher.exe" ? std::string("1.10.0") : std::string();
        };
        Page p;
        const auto fresh8 = [&] {
            p = Page{};
            p.mods = find_mods(at8, e8);
            p.layouts = e8.layouts;
        };
        const auto mod = [&p](const char* name) -> ModRow& {
            return p.mods[static_cast<std::size_t>(std::max(0, mod_index(p, name)))];
        };
        const auto list_of = [&](const ModRow& m) {
            std::string out;
            for (const Row& r : m.rows)
                out += (out.empty() ? "" : "|") + r.label + (r.kind == Row::kHeading ? "#" : "") +
                       (r.text.empty() ? "" : "=" + shown(r, e8.layouts));
            return out;
        };
        const auto press = [&](const char* name, const wchar_t* id, uint32_t vk) {   // a new key for one of its keys
            p.mod = mod_index(p, name);
            if (p.mode != kWindow)
                open_window(p);
            p.row = row_index(mod(name), id);
            page_act(p, kAccept, e8, 0.0);
            page_key(p, vk, 0, e8);
            if (p.capture)
                page_act(p, kBack, e8, 0.0);   // refused: waiting for a key no longer
        };
        const auto now_in = [&](const wchar_t* key) { return value_in(its_ini, L"Keys", key); };

        fresh8();
        std::string names;
        for (const ModRow& m : p.mods)
            names += (names.empty() ? "" : "|") + m.name;
        check(names == "Map Editor|Map Trips|Other|ViceUnbound",
              ("3.8.0: the list: the editor, the travel mod as one row, the others (" + names + ")").c_str());
        {
            const ModRow& ed = mod("Map Editor");
            check(ed.kind == kOwnProgram && ed.running && ed.files.empty() && ed.version == "1.10.0" &&
                      ed.state == "Runs on its own, not in this game" && status_words(ed) == ed.state &&
                      tag_of(ed) == "Runs on its own" && std::string(kind_words(ed.kind)) == "Its own program" &&
                      ed.link == "github.com/someone/maps" && mod_words(ed) == "Enter or a click opens its settings.",
                  "3.8.0: program=: a mod that runs on its own, its version from that program's file");
            const std::string o_umlaut = key_cap(192, e8.layouts);
            check(list_of(ed) == "Editor#|Miles=Off|Fly speed=1.00|Keys#|Open and close the editor=B|Fly faster=Shift|"
                                 "Page key=Tab|Higher key=" + o_umlaut + "|Hide the cars=None|Restore default keys",
                  ("3.8.0: its settings: no line it keeps for itself, its keys under their [section], by their names (" +
                   list_of(ed) + ")").c_str());
            const Row& open_row = ed.rows[static_cast<std::size_t>(row_index(ed, L"key_open"))];
            const Row& faster = ed.rows[static_cast<std::size_t>(row_index(ed, L"key_faster"))];
            check(row_words(ed, open_row).find("Default: B.") != std::string::npos &&
                      row_words(ed, faster) == "While held. Default: Shift." && faster.default_text == L"16",
                  "3.8.0: their defaults by name too");
        }

        // Nothing to turn on or off; a change counts when it starts again.
        p.mod = mod_index(p, "Map Editor");
        page_act(p, kExtra, e8, 0.0);
        check(!any_changes(p) && p.status == "Map Editor runs on its own: there is nothing to turn on or off here.",
              "3.8.0: Space on it: nothing to turn on or off");
        open_window(p);
        p.row = row_index(mod("Map Editor"), L"miles");
        page_act(p, kRight, e8, 0.0);
        check(mod("Map Editor").rows[static_cast<std::size_t>(p.row)].text == L"1" &&
                  restart_words(p) == "The change takes effect the next time Map Editor starts." &&
                  leave_words(kLeaveOk, false, waits_of(p)) == "Saves the changes and goes back to the pause menu." &&
                  value_in(its_ini, L"Editor", L"miles") == L"0",
              "3.8.0: a change of its settings: it takes effect the next time it starts (nothing saved yet)");
        close_window(p, true);

        // Its keys: a new one is written as a number; one it can't use is
        // refused; a key another of its keys has is swapped; Space gives the
        // default back, Shift too.
        press("Map Editor", L"key_open", 'H');   // this game's headlights
        check(p.status == "Open and close the editor is now H." &&
                  mod("Map Editor").rows[static_cast<std::size_t>(p.row)].text == L"72",
              ("3.8.0: a new key, kept by its number; no word of this game's own keys (" + p.status + ")").c_str());
        press("Map Editor", L"key_open", 'K');
        press("Map Editor", L"key_open", '1');
        check(mod("Map Editor").rows[static_cast<std::size_t>(p.row)].text == L"75", "3.8.0: refuse= counts for it too");
        press("Map Editor", L"key_open", VK_TAB);
        check(mod("Map Editor").rows[static_cast<std::size_t>(p.row)].text == L"75", "3.8.0: Tab is no key to pick, as ever");
        press("Map Editor", L"key_faster", 'K');
        {
            const ModRow& ed = mod("Map Editor");
            check(ed.rows[static_cast<std::size_t>(row_index(ed, L"key_faster"))].text == L"75" &&
                      ed.rows[static_cast<std::size_t>(row_index(ed, L"key_open"))].text == L"16" &&
                      p.status.find("Open and close the editor took Shift.") != std::string::npos,
                  "3.8.0: a key another of its keys has: the two change places");
        }
        p.row = row_index(mod("Map Editor"), L"key_faster");
        page_act(p, kExtra, e8, 0.0);
        {
            const ModRow& ed = mod("Map Editor");
            check(ed.rows[static_cast<std::size_t>(row_index(ed, L"key_faster"))].text == L"16" &&
                      ed.rows[static_cast<std::size_t>(row_index(ed, L"key_open"))].text == L"75",
                  "3.8.0: Space gives Fly faster its Shift back");
        }
        press("Map Editor", L"key_cars", 'H');
        const bool cars_h = mod("Map Editor").rows[static_cast<std::size_t>(p.row)].text == L"72";
        page_act(p, kExtra, e8, 0.0);
        check(cars_h && mod("Map Editor").rows[static_cast<std::size_t>(p.row)].text == L"0" &&
                  p.status == "Hide the cars is back to its default: no key.",
              "3.8.0: no key by default: 0 in such a file");
        press("Map Editor", L"key_page", 'N');
        press("Map Editor", L"key_open", 'N');   // the next page's, which modsettings.ini doesn't list
        {
            const ModRow& ed = mod("Map Editor");
            check(ed.rows[static_cast<std::size_t>(row_index(ed, L"key_open"))].text == L"78" &&
                      ed.rows[static_cast<std::size_t>(row_index(ed, L"key_page"))].text == L"75",
                  "3.8.0: also with a key only the settings file has");
        }
        press("Map Editor", L"key_open", 'K');
        close_window(p, true);
        leave(p);
        press_leave(p, kLeaveOk, e8);
        check(p.close && now_in(L"key_open") == L"75" && now_in(L"key_faster") == L"16" && now_in(L"key_page") == L"78" &&
                  now_in(L"key_higher") == L"192" && now_in(L"key_cars") == L"0" &&
                  value_in(its_ini, L"Editor", L"miles") == L"1" && value_in(its_ini, L"Memory", L"camera") == L"1 2 3",
              "3.8.0: saved into the file in its own folder");
        {
            std::string want = editor_ini;
            for (const auto& [from, to] : {std::pair<const char*, const char*>{"miles=0", "miles=1"},
                                           {"key_open=66", "key_open=75"}, {"key_page=9", "key_page=78"}})
                want.replace(want.find(from), std::strlen(from), to);
            check(file_text(its_ini) == want, "3.8.0: only those values changed there: notes, sections and its own lines stay");
        }
        fresh8();
        p.mod = mod_index(p, "Map Editor");
        open_window(p);
        restore_defaults(p, mod("Map Editor"));
        check(mod("Map Editor").draft && mod("Map Editor").draft->find("key_open=66\r\n") != std::string::npos &&
                  mod("Map Editor").draft->find("key_faster=16\r\n") != std::string::npos &&
                  mod("Map Editor").draft->find("key_cars=0\r\n") != std::string::npos,
              "3.8.0: Restore default keys writes their numbers");

        // A key only the settings file has, with one's default: they change places.
        write_file(its_ini, "[Keys]\r\nkey_open=78\r\nkey_faster=16\r\nkey_page=66\r\nkey_cars=0\r\n");
        fresh8();
        p.mod = mod_index(p, "Map Editor");
        open_window(p);
        restore_defaults(p, mod("Map Editor"));
        check(mod("Map Editor").draft &&
                  *mod("Map Editor").draft == "[Keys]\r\nkey_open=66\r\nkey_faster=16\r\nkey_page=78\r\nkey_cars=0\r\n" &&
                  p.status == "All 3 keys of Map Editor are back to their defaults.",
              "3.8.0: Restore default keys leaves no two keys the same");

        // Written by somebody else while the page is open: both changes are there.
        write_file(its_ini, editor_ini);
        fresh8();
        p.mod = mod_index(p, "Map Editor");
        open_window(p);
        page_act(p, kRight, e8, 0.0);   // miles, its first setting
        press("Map Editor", L"key_open", 'K');
        close_window(p, true);
        {
            std::string other = editor_ini;
            other.replace(other.find("fly_speed=1.00"), 14, "fly_speed=2.50");
            other.replace(other.find("key_page=9"), 10, "key_page=77");
            write_file(its_ini, other + "\r\n[New]\r\nadded=1\r\n");
            leave(p);
            press_leave(p, kLeaveOk, e8);
            std::string want = other + "\r\n[New]\r\nadded=1\r\n";
            want.replace(want.find("miles=0"), 7, "miles=1");
            want.replace(want.find("key_open=66"), 11, "key_open=75");
            check(p.close && file_text(its_ini) == want, "3.8.0: written by somebody else meanwhile: both changes are in it");
        }

        // Being written right then: the page waits until it stands still (half a file is never taken for it).
        write_file(its_ini, editor_ini);
        fresh8();
        p.mod = mod_index(p, "Map Editor");
        open_window(p);
        page_act(p, kRight, e8, 0.0);
        close_window(p, true);
        {
            const std::string other = editor_ini + "\r\n[New]\r\nadded=1\r\n";
            Env half = e8;
            int reads = 0;
            half.read = [&](const std::wstring& path) {
                if (lower(path) != lower(its_ini))
                    return read_file(path);
                if (++reads == 1)
                    return std::optional<std::string>(editor_ini.substr(0, 90));   // half of it
                if (reads == 2)
                    write_file(its_ini, other);
                return read_file(path);
            };
            leave(p);
            press_leave(p, kLeaveOk, half);
            std::string want = other;
            want.replace(want.find("miles=0"), 7, "miles=1");
            check(p.close && reads >= 3 && file_text(its_ini) == want, "3.8.0: being written right then: the whole new file, with the change in it");
        }

        // keys=codes says for certain how its keys are written; a default the page can't read is left alone.
        write_file(mods8 + L"\\MapEditor\\modsettings.ini",
                   "[mod]\r\nname=Map Editor\r\nprogram=" + utf8(launcher) + "\r\nfile=" + utf8(its_ini) + "\r\nkeys=codes\r\n"
                   "[key]\r\nid=key_open\r\nname=Open\r\ndefault=Mouse4\r\n");
        write_file(its_ini, "key_open=0\r\nkey_page=9\r\n");
        fresh8();
        press("Map Editor", L"key_page", 'K');
        press("Map Editor", L"key_open", 'N');
        page_act(p, kExtra, e8, 0.0);
        check(mod("Map Editor").draft && *mod("Map Editor").draft == "key_open=78\r\nkey_page=75\r\n" &&
                  p.status == "Open has no default here.",
              "3.8.0: keys=codes: numbers even where the file doesn't show it; a default it can't read is none");
        restore_defaults(p, mod("Map Editor"));
        check(*mod("Map Editor").draft == "key_open=78\r\nkey_page=75\r\n", "3.8.0: and Restore default keys leaves that key");

        // A new key for one of the editor's keys, pressed with `held`. True: taken; `asked`: what the page said before.
        std::string asked;
        const auto press_with = [&](const wchar_t* id, uint32_t vk, uint32_t held) {
            p.mod = mod_index(p, "Map Editor");
            if (p.mode != kWindow)
                open_window(p);
            p.row = row_index(mod("Map Editor"), id);
            page_act(p, kAccept, e8, 0.0);
            asked = p.status;
            page_key(p, vk, held, e8);
            const bool taken = !p.capture;
            p.capture = false;
            return taken;
        };
        const auto text_of = [&](const wchar_t* id) {
            const ModRow& ed = mod("Map Editor");
            return ed.rows[static_cast<std::size_t>(row_index(ed, id))].text;
        };
        fresh8();
        check(press_with(L"key_page", 'K', VISE_KEY_MOD_CTRL) && text_of(L"key_page") == L"75" &&
                  asked == "Press a key for Page key. Esc cancels.",
              "3.8.0: keys=codes alone: nothing can be held with a key");

        // Keys held together, kept as one number.
        {
            const KeyCodes with = key_codes(L"codes, Ctrl 256, Shift 512, Alt 1024");
            const auto reads = [&](const wchar_t* text, uint32_t want, uint32_t want_held) {
                uint32_t vk = 0, held = 0;
                return read_code(text, with, vk, held) == (want != 0) && vk == want && held == want_held &&
                       (!want || code_text(vk, held, with) == text);
            };
            check(with.on && with.ctrl == 256 && with.shift == 512 && with.alt == 1024 && reads(L"66", 'B', 0) &&
                      reads(L"322", 'B', VISE_KEY_MOD_CTRL) && reads(L"624", VK_F1, VISE_KEY_MOD_SHIFT) &&
                      reads(L"1347", 'C', VISE_KEY_MOD_CTRL | VISE_KEY_MOD_ALT) && code_text(0, VISE_KEY_MOD_CTRL, with) == L"0",
                  "3.8.0: keys held together as one number: 1347 is Ctrl+Alt+C");
            check(reads(L"0", 0, 0) && reads(L"256", 0, 0) && reads(L"1791", 0, 0) && reads(L"2114", 0, 0) &&
                      reads(L"-66", 0, 0) && reads(L"1234567890", 0, 0) && reads(L"", 0, 0),
                  "3.8.0: Ctrl alone, a number with something else in it: no key");
            const KeyCodes odd = key_codes(L"codes, Ctrl 128, Shift 300, Alt 512, Win 1024");
            const KeyCodes twice = key_codes(L"codes, Ctrl 256, Shift 256");
            check(key_codes(L"codes").on && !key_codes(L"codes").ctrl && !key_codes(L"names, Ctrl 256").on &&
                      !key_codes(L"names, Ctrl 256").ctrl && !key_codes(L"").on && odd.on && !odd.ctrl && !odd.shift &&
                      odd.alt == 512 && twice.ctrl == 256 && !twice.shift,
                  "3.8.0: keys=: a number no key could be read back from is left out");
            uint32_t also = 0;
            check(default_by_code(L"Ctrl+R", layouts, with, &also) == 'R' && also == VISE_KEY_MOD_CTRL &&
                      default_by_code(L"1347", layouts, with, &also) == 'C' &&
                      also == (VISE_KEY_MOD_CTRL | VISE_KEY_MOD_ALT) && default_by_code(L"Shift", layouts, with, &also) == VK_SHIFT &&
                      also == 0 && !default_by_code(L"Ctrl+R", layouts) &&
                      !default_by_code(L"Alt+R", layouts, key_codes(L"codes, Ctrl 256"), &also),
                  "3.8.0: a default= held with others, where the mod takes that");
        }
        write_file(mods8 + L"\\MapEditor\\modsettings.ini",
                   "[mod]\r\nname=Map Editor\r\nprogram=" + utf8(launcher) + "\r\nfile=" + utf8(its_ini) +
                       "\r\nkeys=codes, Ctrl 256, Shift 512, Alt 1024\r\nkeys_refused=1, Ctrl+1, Ctrl+Z, Delete\r\n"
                       "keys_needed=key_open\r\n[key]\r\nid=key_open\r\nname=Open\r\ndefault=B\r\n"
                       "[key]\r\nid=key_paint\r\nname=Paint\r\ndefault=\r\n"
                       "[key]\r\nid=key_roads\r\nname=Roads\r\ndefault=Ctrl+R\r\nrefuse=K\r\n");
        const std::string held_ini =
            "[Keys]\r\nkey_open=322\r\nkey_paint=0\r\nkey_roads=1347\r\nkey_page=9\r\nkey_cars=4000\r\n";
        write_file(its_ini, held_ini);
        fresh8();
        check(list_of(mod("Map Editor")) == "Keys#|Open=Ctrl+B|Paint=None|Roads=Ctrl+Alt+C|Page key=Tab|Cars key=4000|"
                                            "Restore default keys|Undo changes",
              ("3.8.0: keys held together by their names; a number that is no key as it is (" + list_of(mod("Map Editor")) +
               ")").c_str());
        check(press_with(L"key_paint", 'K', VISE_KEY_MOD_CTRL) && text_of(L"key_paint") == L"331" &&
                  asked == "Press a key for Paint, alone or with Ctrl, Shift or Alt. Esc cancels." &&
                  p.status == "Paint is now Ctrl+K.",
              "3.8.0: Ctrl+K taken, as one number");
        check(press_with(L"key_page", 'K', 0) && text_of(L"key_page") == L"75" && text_of(L"key_paint") == L"331",
              "3.8.0: K alone is another key than Ctrl+K");
        check(press_with(L"key_page", 'K', VISE_KEY_MOD_CTRL) && text_of(L"key_page") == L"331" &&
                  text_of(L"key_paint") == L"75" && p.status == "Page key is now Ctrl+K. Paint took K.",
              "3.8.0: Ctrl+K, which another has: the two change places");
        check(!press_with(L"key_page", 'Z', VISE_KEY_MOD_CTRL) &&
                  p.status == "Map Editor can't use Ctrl+Z for Page key. Pick another key." &&
                  !press_with(L"key_page", '1', 0) && !press_with(L"key_page", '1', VISE_KEY_MOD_CTRL) &&
                  !press_with(L"key_page", VK_DELETE, 0) && text_of(L"key_page") == L"331" &&
                  !press_with(L"key_roads", 'K', 0) && text_of(L"key_roads") == L"1347",
              "3.8.0: keys_refused= counts for all its keys, refuse= for one");
        check(press_with(L"key_page", 'Z', 0) && text_of(L"key_page") == L"90" &&
                  press_with(L"key_page", '1', VISE_KEY_MOD_ALT) && text_of(L"key_page") == L"1073" &&
                  press_with(L"key_page", VK_DELETE, VISE_KEY_MOD_SHIFT) && text_of(L"key_page") == L"558" &&
                  press_with(L"key_page", VK_NUMPAD1, 0) && text_of(L"key_page") == L"97",
              "3.8.0: each for itself: Z alone, Alt+1 and the number pad's 1 are fine");
        check(!press_with(L"key_page", 'M', VISE_KEY_MOD_CTRL | VISE_KEY_MOD_SHIFT | VISE_KEY_MOD_ALT) &&
                  p.status == "Three keys together at most. Pick another key." && text_of(L"key_page") == L"97" &&
                  press_with(L"key_page", 'M', VISE_KEY_MOD_CTRL | VISE_KEY_MOD_SHIFT) && text_of(L"key_page") == L"845",
              "3.8.0: three keys together at most");
        p.row = row_index(mod("Map Editor"), L"key_paint");
        page_act(p, kExtra, e8, 0.0);
        check(text_of(L"key_paint") == L"0" && !press_with(L"key_paint", 'B', VISE_KEY_MOD_CTRL) &&
                  p.status == "Ctrl+B is taken: Open can't be without a key. Pick another key." &&
                  text_of(L"key_open") == L"322" && text_of(L"key_paint") == L"0",
              "3.8.0: keys_needed=: that key isn't left without one");
        check(press_with(L"key_page", 'B', VISE_KEY_MOD_CTRL) && text_of(L"key_page") == L"322" && text_of(L"key_open") == L"845",
              "3.8.0: but it can change places with another");
        check(press_with(L"key_open", 'B', VISE_KEY_MOD_ALT) && text_of(L"key_open") == L"1090", "3.8.0: Alt+B");
        page_act(p, kExtra, e8, 0.0);
        const std::string back_to_b = p.status;
        page_act(p, kExtra, e8, 0.0);
        check(text_of(L"key_open") == L"66" && back_to_b == "Open is now B." && p.status == "Open has its default, B, already.",
              "3.8.0: Alt+B isn't its default, B is");
        p.row = row_index(mod("Map Editor"), L"key_roads");
        check(row_words(mod("Map Editor"), mod("Map Editor").rows[static_cast<std::size_t>(p.row)]) == "Roads. Default: Ctrl+R.",
              "3.8.0: a default held with Ctrl, by its name");
        page_act(p, kExtra, e8, 0.0);
        check(text_of(L"key_roads") == L"338", "3.8.0: and given back");
        check(stops_wait(p, VK_BACK, kBack) && stops_wait(p, VK_ESCAPE, kBack) && stops_wait(p, VK_ESCAPE, kClose) &&
                  !stops_wait(p, 'R', kBack) && stops_wait(p, 'M', kClose) && !stops_wait(p, VK_SPACE, kExtra),
              "3.8.0: Backspace and Esc end the wait for a key; R, which is B under VODKA, is a new one");
        close_window(p, true);
        leave(p);
        press_leave(p, kLeaveOk, e8);
        fresh8();
        check(file_text(its_ini) == "[Keys]\r\nkey_open=66\r\nkey_paint=0\r\nkey_roads=338\r\nkey_page=322\r\nkey_cars=4000\r\n" &&
                  list_of(mod("Map Editor")) == "Keys#|Open=B|Paint=None|Roads=Ctrl+R|Page key=Ctrl+B|Cars key=4000|"
                                                "Restore default keys|Undo changes",
              ("3.8.0: saved, and read again (" + list_of(mod("Map Editor")) + ")").c_str());
        write_file(its_ini, "[Keys]\r\nkey_open=322\r\nkey_paint=77\r\nkey_roads=75\r\nkey_page=66\r\nkey_cars=338\r\n");
        fresh8();
        p.mod = mod_index(p, "Map Editor");
        open_window(p);
        restore_defaults(p, mod("Map Editor"));
        check(mod("Map Editor").draft &&
                  *mod("Map Editor").draft ==
                      "[Keys]\r\nkey_open=66\r\nkey_paint=0\r\nkey_roads=338\r\nkey_page=322\r\nkey_cars=75\r\n" &&
                  shown(mod("Map Editor").rows[static_cast<std::size_t>(row_index(mod("Map Editor"), L"key_page"))], e8.layouts) ==
                      "Ctrl+B",
              "3.8.0: Restore default keys with keys held together: no two the same");

        // Corner cases.
        const auto editor_with = [&](const std::string& info, const std::string& ini) {
            write_file(mods8 + L"\\MapEditor\\modsettings.ini",
                       "[mod]\r\nname=Map Editor\r\nprogram=" + utf8(launcher) + "\r\nfile=" + utf8(its_ini) +
                           "\r\nkeys=codes, Ctrl 256, Shift 512, Alt 1024\r\n" + info);
            write_file(its_ini, ini);
            fresh8();
            p.mod = mod_index(p, "Map Editor");
            open_window(p);
        };
        const auto restored = [&](const char* name) {
            restore_defaults(p, mod(name));
            return mod(name).draft.value_or("");
        };
        const std::string open_b = "[key]\r\nid=key_open\r\nname=Open\r\ndefault=B\r\n",
                          paint_none = "[key]\r\nid=key_paint\r\nname=Paint\r\ndefault=\r\n",
                          roads_ctrl_r = "[key]\r\nid=key_roads\r\nname=Roads\r\ndefault=Ctrl+R\r\n";
        editor_with(open_b + paint_none + roads_ctrl_r, "[Keys]\r\nkey_open=9\r\nkey_paint=0\r\nkey_roads=66\r\nkey_page=338\r\n");
        check(restored("Map Editor") == "[Keys]\r\nkey_open=66\r\nkey_paint=0\r\nkey_roads=338\r\nkey_page=9\r\n",
              "3.8.0: Restore default keys, a key that changed places twice: it gets the one that is free");
        editor_with("keys_needed=key_page\r\n" + open_b + paint_none, "[Keys]\r\nkey_open=0\r\nkey_paint=75\r\nkey_page=66\r\n");
        check(restored("Map Editor") == "[Keys]\r\nkey_open=0\r\nkey_paint=0\r\nkey_page=66\r\n" &&
                  p.status == "The keys of Map Editor are back to their defaults, all but Open: Page key can't be without B.",
              ("3.8.0: Restore default keys takes no needed key away (" + p.status + ")").c_str());
        editor_with("keys_needed=key_open\r\n[key]\r\nid=key_open\r\nname=Open\r\ndefault=\r\n" + roads_ctrl_r,
                    "[Keys]\r\nkey_open=338\r\nkey_roads=66\r\n");
        check(restored("Map Editor") == "[Keys]\r\nkey_open=66\r\nkey_roads=338\r\n" &&
                  p.status == "The key of Map Editor is back to its default.",
              "3.8.0: Restore default keys, one without a default of its own makes way for another's");
        write_file(mods8 + L"\\MapTrips\\modsettings.ini",
                   "[mod]\r\nname=Map Trips\r\nfile=MapTrips.ini\r\nkeys_needed=travel_key\r\nkeys_refused=Ctrl+Z\r\n"
                   "[key]\r\nid=travel_key\r\nname=Travel menu\r\ndefault=\r\n[key]\r\nid=lost_key\r\nname=Lost\r\ndefault=J\r\n");
        write_file(mods8 + L"\\MapTrips\\MapTrips.ini",
                   "travel_key=J\r\nlost_key=F11\r\n; Opens the list. Keys held together work too (Ctrl+Shift+A).\r\nlist_key=Ctrl+M\r\n");
        fresh8();
        check(restored("Map Trips").find("travel_key=F11\r\nlost_key=J\r\n") == 0, "3.8.0: the same where keys are written by name");
        {
            p.mod = mod_index(p, "Map Trips");
            open_window(p);
            p.row = row_index(mod("Map Trips"), L"list_key");
            page_act(p, kAccept, e8, 0.0);
            page_key(p, 'Z', VISE_KEY_MOD_CTRL, e8);
            const bool kept = p.capture && p.status.find("can't use Ctrl+Z") != std::string::npos;
            page_key(p, 'Z', 0, e8);
            check(kept && !p.capture && mod("Map Trips").rows[static_cast<std::size_t>(p.row)].text == L"Z",
                  "3.8.0: keys_refused= with keys held together, written by name");
        }
        editor_with("[key]\r\nid=key_open\r\nname=Open\r\ndefault=B\r\nrefuse=90\r\n", "[Keys]\r\nkey_open=66\r\nkey_page=90\r\n");
        check(!press_with(L"key_page", 'B', 0) && p.status == "B is taken: Open can't use Z in its place. Pick another key." &&
                  text_of(L"key_open") == L"66" && text_of(L"key_page") == L"90" && !press_with(L"key_open", 'Z', 0),
              ("3.8.0: a key that changes places goes to no setting that can't take it; refuse= by number (" + p.status + ")").c_str());
        page_act(p, kAccept, e8, 0.0);
        page_key(p, VK_BACK, 0, e8);
        check(!p.capture && p.status == "Open stays B." && !stops_wait(p, VK_CONTROL, kBack) && !stops_wait(p, VK_SHIFT, kBack),
              "3.8.0: Backspace always ends the wait, Ctrl and Shift never do");
        editor_with("[key]\r\nid=key_open\r\nname=Open\r\ndefault=0\r\n", "[Keys]\r\nkey_open=66\r\n");
        p.row = row_index(mod("Map Editor"), L"key_open");
        page_act(p, kExtra, e8, 0.0);
        check(text_of(L"key_open") == L"0" && p.status == "Open is back to its default: no key.", "3.8.0: default=0 among numbers: no key");

        // One key may do several things (keys_shared=1): nothing changes places, and the page says who has it too.
        const std::string shared_keys = "[Keys]\r\nkey_open=66\r\nkey_paint=0\r\nkey_roads=338\r\nkey_page=9\r\nkey_cars=0\r\n";
        editor_with("keys_shared=1\r\nkeys_needed=key_open\r\nkeys_refused=1\r\n" + open_b + paint_none + roads_ctrl_r, shared_keys);
        check(press_with(L"key_paint", 'B', 0) && text_of(L"key_paint") == L"66" && text_of(L"key_open") == L"66" &&
                  p.status == "Paint is now B. Open uses it too.",
              ("3.8.0: keys_shared=1: one key for two things (" + p.status + ")").c_str());
        check(press_with(L"key_page", 'B', 0) && p.status == "Page key is now B. Open and Paint use it too." &&
                  press_with(L"key_cars", 'B', 0) && p.status == "Cars key is now B. Open, Paint and 1 more use it too." &&
                  press_with(L"key_cars", 'B', 0) && p.status == "Cars key is B already.",
              ("3.8.0: ... for three and four (" + p.status + ")").c_str());
        check(press_with(L"key_open", 'N', 0) && text_of(L"key_open") == L"78" && text_of(L"key_paint") == L"66" &&
                  p.status == "Open is now N." && !press_with(L"key_open", '1', 0) && press_with(L"key_open", 'R', VISE_KEY_MOD_CTRL) &&
                  text_of(L"key_roads") == L"338" && p.status == "Open is now Ctrl+R. Roads uses it too.",
              ("3.8.0: ... one of them gets another key, the others keep theirs (" + p.status + ")").c_str());
        check(restored("Map Editor") == "[Keys]\r\nkey_open=66\r\nkey_paint=0\r\nkey_roads=338\r\nkey_page=66\r\nkey_cars=66\r\n" &&
                  p.status == "All 3 keys of Map Editor are back to their defaults.",
              ("3.8.0: ... Restore default keys leaves the keys without a default alone (" + p.status + ")").c_str());
        editor_with("keys_shared=0\r\n" + open_b + paint_none, shared_keys);
        check(press_with(L"key_page", 'B', 0) && text_of(L"key_open") == L"9" && p.status == "Page key is now B. Open took Tab.",
              ("3.8.0: keys_shared=0: they change places (" + p.status + ")").c_str());
        // ... and with keys written by name, one of them in the settings file alone.
        for (const bool shared : {true, false}) {
            write_file(mods8 + L"\\MapTrips\\modsettings.ini",
                       std::string("[mod]\r\nname=Map Trips\r\nfile=MapTrips.ini\r\n") + (shared ? "keys_shared=1\r\n" : "") +
                           "[key]\r\nid=travel_key\r\nname=Travel menu\r\ndefault=J\r\n");
            write_file(mods8 + L"\\MapTrips\\MapTrips.ini",
                       "travel_key=J\r\n; Opens the list. Keys held together work too (Ctrl+Shift+A).\r\nlist_key=F11\r\n");
            fresh8();
            p.mod = mod_index(p, "Map Trips");
            open_window(p);
            const auto give = [&](const wchar_t* id, uint32_t vk) {
                p.row = row_index(mod("Map Trips"), id);
                page_act(p, kAccept, e8, 0.0);
                page_key(p, vk, 0, e8);
                p.capture = false;
                return p.status;
            };
            const std::string one = give(L"travel_key", VK_F11), none = give(L"list_key", 'J'), two = give(L"list_key", VK_F11);
            check(one.find("Travel menu is now F11.") == 0 && none.find("List key is now J.") == 0 && two.find("List key is now F11.") == 0 &&
                      (one.find(" List key uses it too.") != std::string::npos) == shared &&
                      (two.find(" Travel menu uses it too.") != std::string::npos) == shared && none.find(" Travel menu uses it too.") == std::string::npos &&
                      mod("Map Trips").draft.value_or("").find("travel_key=F11\r\n") == 0 &&
                      mod("Map Trips").draft.value_or("").find("\r\nlist_key=F11\r\n") != std::string::npos,
                  ((shared ? "3.8.0: keys_shared=1 with keys by name, one in the settings file alone (" : "3.8.0: ... without it: no word of it (") +
                   one + " | " + none + " | " + two + ")")
                      .c_str());
        }

        // A key the settings file has no line for yet (a newer version that hasn't run): with the others, not at the end.
        const std::string with_tools = "[Keys]\r\nkey_open=66\r\nkey_roads=338\r\n\r\n[Tools]\r\nsize=40\r\n";
        editor_with(open_b + paint_none + roads_ctrl_r, with_tools);
        check(list_of(mod("Map Editor")).find("Keys#|Open=B|Roads=Ctrl+R|Paint=None|Tools#|Size=40|") == 0,
              ("3.8.0: a key without a line stands with the others (" + list_of(mod("Map Editor")) + ")").c_str());
        check(press_with(L"key_paint", 'P', 0) &&
                  mod("Map Editor").draft == "[Keys]\r\nkey_open=66\r\nkey_roads=338\r\nkey_paint=80\r\n\r\n[Tools]\r\nsize=40\r\n",
              "3.8.0: and its line goes there too");
        write_file(its_ini, with_tools + "added=1\r\n");
        close_window(p, true);
        leave(p);
        press_leave(p, kLeaveOk, e8);
        check(file_text(its_ini) == "[Keys]\r\nkey_open=66\r\nkey_roads=338\r\nkey_paint=80\r\n\r\n[Tools]\r\nsize=40\r\nadded=1\r\n",
              "3.8.0: also when somebody else wrote the file meanwhile");
        build8();

        // Its settings file not made yet, its launcher gone, a settings file that isn't there.
        DeleteFileW(its_ini.c_str());
        fresh8();
        check(!has_rows(mod("Map Editor")) &&
                  mod_words(mod("Map Editor")) ==
                      "Its settings file, its_settings.ini, isn't there yet: Map Editor makes it.",
              "3.8.0: its settings file isn't there yet: the page says so");
        DeleteFileW(launcher.c_str());
        fresh8();
        check(mod("Map Editor").kind == kOwnProgram && !mod("Map Editor").running &&
                  mod("Map Editor").state == "Its program wasn't found" && tag_of(mod("Map Editor")) == "Not found" &&
                  mod("Map Editor").version.empty() &&
                  mod("Map Editor").problem == "Its settings file, its_settings.ini, wasn't found.",
              "3.8.0: its program is gone: the page says so");
        // A plugin of that name in the game: program= counts for nothing.
        build8();
        write_file(run8 + L"\\plugins\\MapEditor.asi", "MZ");
        fresh8();
        check(mod("Map Editor").kind == kVisePlugin && mod("Map Editor").files.size() == 1 &&
                  mod("Map Editor").state == "Running",
              "3.8.0: with a plugin of its own in the game it is a mod of the game, with a switch");
        DeleteFileW((run8 + L"\\plugins\\MapEditor.asi").c_str());

        // The travel mod: several files, one row and one switch; what it needs.
        fresh8();
        {
            const ModRow& tr = mod("Map Trips");
            check(tr.files.size() == 5 && lower(leaf(tr.files[0].on_path)) == L"maptrips.asi" && tr.needs == "ViceUnbound" &&
                      tr.why == "MapWorld.asi: rejected host ABI 1.8 (abi_mismatch)",
                  "3.8.0: parts=: the plugin, its helper, a mod of VODKA's and two scripts are one mod; needs=: what it needs");
            check(list_of(tr) == "Time and weather#|Time pace=1.0|Weather=As in Leonida|Travel#|How you travel=Plane|"
                                 "Travel menu=F11|Lost=J|Islands#|Santa Marea=On|Coral Key=Off|Restore default keys",
                  ("3.8.0: its key stands under its [section], one without a line after it (" + list_of(tr) + ")").c_str());
        }
        set_on(p, mod_index(p, "ViceUnbound"), false);
        check(p.tone == kWarn && p.status.find("Map Trips") != std::string::npos,
              "3.8.0: turning off what it needs is said");
        set_on(p, mod_index(p, "ViceUnbound"), true);
        set_on(p, mod_index(p, "Map Trips"), false);
        leave(p);
        press_leave(p, kLeaveOk, e8);
        check(!path_exists(run8 + L"\\plugins\\MapTrips.asi") && !path_exists(run8 + L"\\plugins\\MapWorld.asi") &&
                  !path_exists(run8 + L"\\scripts\\guide.luau") && !path_exists(run8 + L"\\scripts\\map_trips_menu.luau") &&
                  !path_exists(mods8 + L"\\sea.dll") && path_exists(mods8 + L"\\sea.dll.disabled") &&
                  path_exists(run8 + L"\\plugins\\.disabled\\MapWorld.asi") && path_exists(run8 + L"\\plugins\\Other.asi"),
              "3.8.0: turned off, all its files go");
        fresh8();
        check(!mod("Map Trips").on && mod("Map Trips").files.size() == 5 && p.mods.size() == 4,
              "3.8.0: off, it is still one row");
        set_on(p, mod_index(p, "Map Trips"), true);
        leave(p);
        press_leave(p, kLeaveOk, e8);
        fresh8();
        check(mod("Map Trips").on && path_exists(run8 + L"\\plugins\\MapWorld.asi") && path_exists(mods8 + L"\\sea.dll"),
              "3.8.0: turned on, all of them come back");
        DeleteFileW((run8 + L"\\plugins\\MapTrips.asi").c_str());
        fresh8();
        check(mod_index(p, "MapWorld") >= 0 && mod("Map Trips").files.empty() &&
                  mod("Map Trips").state == "Its plugin wasn't found",
              "3.8.0: without the mod its helper is a mod of its own");

        // A part that was turned off by itself: the page says so, and its switch, turned and back, mends it.
        build8();
        fresh8();
        check(mod_index(p, "MapWorld") < 0 && mod("Map Trips").state == "Running", "3.8.0: all of it on: it runs");
        {
            std::string error;
            const std::wstring world = run8 + L"\\plugins\\MapWorld.asi", world_off = run8 + L"\\plugins\\.disabled\\MapWorld.asi";
            move_path(world, world_off, &error);
            fresh8();
            check(mod("Map Trips").on && mod("Map Trips").state == "Running, without MapWorld.asi" &&
                      tag_of(mod("Map Trips")) == "Partly off" && !any_changes(p) &&
                      mod_words(mod("Map Trips")).find("MapWorld.asi is off: turn the mod off and on again here") !=
                          std::string::npos,
                  "3.8.0: a part of it is off: the page says which");
            const int at_row = mod_index(p, "Map Trips");
            set_on(p, at_row, false);
            check(any_changes(p) && status_words(mod("Map Trips")) == "Off once saved: it stops when the game restarts",
                  "3.8.0: its switch turned: off, all of it");
            set_on(p, at_row, true);
            check(any_changes(p) && status_words(mod("Map Trips")) == "On once saved, all of it" &&
                      p.status == "Map Trips turns on, all of it, when the game restarts." &&
                      restart_words(p) == "A game restart is required for the change to take effect." &&
                      changes_words(p) == "You turned on Map Trips.",
                  "3.8.0: and back: on, all of it, after a restart");
            leave(p);
            press_leave(p, kLeaveOk, e8);
            check(p.close && path_exists(world) && !path_exists(world_off), "3.8.0: saved, the part is on again");
            fresh8();
            check(mod("Map Trips").state == "Running" && tag_of(mod("Map Trips")).empty(), "3.8.0: and nothing to say any more");
            // The other way round: the mod off, a part of it on.
            move_path(run8 + L"\\plugins\\MapTrips.asi", run8 + L"\\plugins\\.disabled\\MapTrips.asi", &error);
            e8.loaded = [](const std::wstring& path) {
                return lower(leaf(path)) != L"mapworld.asi" && lower(leaf(path)) != L"maptrips.asi";
            };
            fresh8();
            check(!mod("Map Trips").on && mod("Map Trips").state.find("Off, but not ") == 0 &&
                      tag_of(mod("Map Trips")) == "Partly on",
                  "3.8.0: the mod off, a part of it on: said too");
            set_on(p, mod_index(p, "Map Trips"), true);
            set_on(p, mod_index(p, "Map Trips"), false);
            leave(p);
            press_leave(p, kLeaveOk, e8);
            check(p.close && !path_exists(world) && path_exists(world_off) && !path_exists(mods8 + L"\\sea.dll"),
                  "3.8.0: its switch turned and back: off, all of it");
            fresh8();
            set_on(p, mod_index(p, "Map Trips"), true);
            leave(p);
            press_leave(p, kLeaveOk, e8);
            e8.loaded = [](const std::wstring& path) { return lower(leaf(path)) != L"mapworld.asi"; };
        }

        // A part with a folder of its own gets no row for it; a file that two mods name stays a mod of its own.
        CreateDirectoryW((mods8 + L"\\MapWorld").c_str(), nullptr);
        write_file(mods8 + L"\\MapWorld\\modsettings.ini", "[mod]\r\nname=Map World\r\nversion=2.0\r\n");
        fresh8();
        check(p.mods.size() == 4 && mod_index(p, "Map World") < 0, "3.8.0: a part's own folder makes no row beside its mod's");
        CreateDirectoryW((mods8 + L"\\Other").c_str(), nullptr);
        write_file(mods8 + L"\\Other\\modsettings.ini", "[mod]\r\nname=Other\r\nparts=MapWorld.asi\r\n");
        fresh8();
        check(p.mods.size() == 5 && mod_index(p, "Map World") >= 0 && mod("Map Trips").files.size() == 4 &&
                  mod("Other").files.size() == 1,
              "3.8.0: a file two mods name stays a mod of its own");
        for (const wchar_t* f : {L"\\Other\\modsettings.ini", L"\\MapWorld\\modsettings.ini"})
            DeleteFileW((mods8 + f).c_str());
        // Two files of one name, a mod of VODKA's and a VISE plugin: one of them can be the other's part.
        CreateDirectoryW((mods8 + L"\\Twin").c_str(), nullptr);
        write_file(mods8 + L"\\Twin.dll", "MZ");
        write_file(run8 + L"\\plugins\\Twin.asi", "MZ");
        fresh8();
        const bool two_rows = p.mods.size() == 6;
        write_file(mods8 + L"\\Twin\\modsettings.ini", "[mod]\r\nname=Twin\r\nparts=Twin.asi\r\n");
        fresh8();
        check(two_rows && p.mods.size() == 5 && mod("Twin").kind == kVodkaMod && mod("Twin").files.size() == 2,
              "3.8.0: Twin.dll with parts=Twin.asi: one mod");
        for (const std::wstring& f : {mods8 + L"\\Twin\\modsettings.ini", mods8 + L"\\Twin.dll", run8 + L"\\plugins\\Twin.asi"})
            DeleteFileW(f.c_str());

        // A mod that is a script can name its parts too, whatever their names.
        CreateDirectoryW((mods8 + L"\\Tour").c_str(), nullptr);
        write_file(mods8 + L"\\Tour\\modsettings.ini", "[mod]\r\nname=Tour\r\nparts=TourHelper.asi, a.luau, tour.luau, none.asi\r\n");
        write_file(run8 + L"\\plugins\\TourHelper.asi", "MZ");
        write_file(run8 + L"\\scripts\\a.luau", "-- a");
        write_file(run8 + L"\\scripts\\tour.luau", "-- tour");
        fresh8();
        check(mod("Tour").kind == kViseScript && mod("Tour").files.size() == 3 && !mod("Tour").watched &&
                  lower(leaf(mod("Tour").files[0].on_path)) == L"tour.luau" && mod_index(p, "A") < 0,
              "3.8.0: a script with a helper plugin and another script: one mod, and a restart for its switch");
        DeleteFileW((run8 + L"\\plugins\\TourHelper.asi").c_str());
        fresh8();
        check(mod("Tour").files.size() == 2 && mod("Tour").watched, "3.8.0: scripts alone: none needed");
        for (const std::wstring& f : {mods8 + L"\\Tour\\modsettings.ini", run8 + L"\\scripts\\a.luau", run8 + L"\\scripts\\tour.luau"})
            DeleteFileW(f.c_str());

        // Drawn: no switch for the editor, its word in that place, and it counts
        // as neither on nor off.
        build8();
        fresh8();
        for (const bool start : {false, true}) {
            std::vector<uint8_t> pixels(1920u * 1080u * 4u, 0);
            PixelCanvas canvas(pixels.data(), 1920, 1080, 1920 * 4, true);
            GdiText gdi;
            Painter paint = cpu_painter(canvas, gdi, !start, start);
            std::vector<std::string> drawn;
            const auto plain_text = paint.text;
            paint.text = [&drawn, plain_text](double x, double y, const std::string& s, float size, int32_t weight, Rgba c) {
                drawn.push_back(s);
                plain_text(x, y, s, size, weight, c);
            };
            const auto has8 = [&drawn](const std::string& s) { return std::find(drawn.begin(), drawn.end(), s) != drawn.end(); };
            p.start = start;
            p.mode = kList;
            p.status.clear();
            p.mod = mod_index(p, "Map Editor");
            const PageLayout L = draw_page(paint, 1920, 1080, p, 0.0);
            check(L.switches.size() == 4 && L.switches[0].w == 0.0 && L.switches[1].w > 0.0 && has8("Runs on its own") &&
                      has8("Map Editor") && has8("v1.10.0") && has8("3 on  \xC2\xB7  0 off") && has8("Its own program") &&
                      has8("Runs on its own, not in this game") && !has8("On / Off") && !has8("Not found"),
                  start ? "3.8.0: drawn in the start menu's look: no switch, its word there, 3 on and 0 off"
                        : "3.8.0: drawn in the pause menu's look: no switch, its word there, 3 on and 0 off");
            const Box row = L.mod_rows[0], other = L.switches[1];
            page_click(p, L, other.x + other.w / 2, row.y + row.h / 2, false, e8, 0.0);
            check(!any_changes(p), "3.8.0: a click where the others have their switch turns nothing off");
            if (p.mode == kWindow)
                close_window(p, false);
            check(wrap(paint, "The changes take effect the next time Map Editor starts.", 26, VISE_TEXT_WEIGHT_REGULAR, 945, 9)
                              .size() == 1 &&
                      wrap(paint, "The changes take effect the next time Map Editor starts.", 28, VISE_TEXT_WEIGHT_REGULAR, 820, 9)
                              .size() == 1,
                  "3.8.0: that sentence fits on a line");
        }
        // The page's own texts of the mods it knows fit where they stand.
        {
            std::vector<uint8_t> pixels(1920u * 1080u * 4u, 0);
            PixelCanvas canvas(pixels.data(), 1920, 1080, 1920 * 4, true);
            GdiText start_text, game_text;
            const Painter looks[] = {cpu_painter(canvas, game_text, true, false), cpu_painter(canvas, start_text, false, true)};
            for (const Known& k : kKnown) {
                bool fit = true;
                for (const Painter& paint : looks)
                    fit = fit && wrap(paint, k.about, 33.5f, VISE_TEXT_WEIGHT_REGULAR, 676, 9).size() <= 3;
                check(fit, ("3.8.0: what the page says of " + std::string(k.name) + " fits in its three lines").c_str());
            }
        }

        // --- a mod whose keys are the game's own controls: any key will do (3.9.0) ---
        {
            std::string wrong;
            const auto word_is = [&](uint32_t vk, const std::wstring& word) {
                if (any_key(word) != vk || any_key(upper(word)) != vk || any_key_word(vk) != word)
                    wrong += " " + utf8(word);
            };
            for (const AnyKey& k : kAnyKeys)
                word_is(k.vk, k.word);
            for (uint32_t i = 0; i < 26; ++i)
                word_is('A' + i, std::wstring(1, static_cast<wchar_t>(L'A' + i)));
            for (uint32_t i = 0; i < 10; ++i) {
                word_is('0' + i, std::to_wstring(i));
                word_is(VK_NUMPAD0 + i, L"Num" + std::to_wstring(i));
            }
            for (uint32_t i = 1; i <= 24; ++i)
                word_is(VK_F1 + i - 1, L"F" + std::to_wstring(i));
            check(wrong.empty(), ("3.9.0: keys=all: each key has its word, read back as that key (" + wrong + ")").c_str());
            const std::pair<const wchar_t*, uint32_t> also_read[] = {
                {L"caps lock", VK_CAPITAL}, {L"CAPS_LOCK", VK_CAPITAL}, {L" Page Up ", VK_PRIOR}, {L"pgdn", VK_NEXT},
                {L"numpad7", VK_NUMPAD7},   {L"Num 7", VK_NUMPAD7},     {L"wheel down", kWheelDown}, {L"LMB", VK_LBUTTON},
                {L"mouse 4", VK_XBUTTON1},  {L"mb5", VK_XBUTTON2},      {L"Escape", VK_ESCAPE},   {L"return", VK_RETURN},
                {L"Left Shift", VK_LSHIFT}, {L"control", VK_CONTROL},   {L"del", VK_DELETE},      {L"<", VK_OEM_102}};
            for (const auto& [word, vk] : also_read)
                wrong += any_key(word) == vk ? "" : " " + utf8(word);
            check(wrong.empty(), ("3.9.0: ... written another way too (" + wrong + ")").c_str());
            for (const wchar_t* none : {L"", L" ", L"none", L"None", L"unbound", L"off"})
                wrong += !any_key(none) && says_no_key(none) ? "" : " \"" + utf8(none) + "\"";
            for (const wchar_t* no_word : {L"Mouse6", L"Ctrl+A", L"F25", L"66", L"0x4A", L"wheel"})
                wrong += !any_key(no_word) && !says_no_key(no_word) ? "" : " " + utf8(no_word);
            check(wrong.empty() && any_key_word(VK_LWIN).empty() && any_key_word(0).empty(),
                  ("3.9.0: ... no key, and words that are none (" + wrong + ")").c_str());
            check(same_any_key(VK_SHIFT, VK_LSHIFT) && same_any_key(VK_RSHIFT, VK_SHIFT) && !same_any_key(VK_LSHIFT, VK_RSHIFT) &&
                      !same_any_key('7', VK_NUMPAD7) && same_any_key(kWheelUp, kWheelUp) && !same_any_key(0, 0),
                  "3.9.0: Shift is its left and its right one, 7 is not Num 7");
            check(is_extended(VK_HOME) && is_extended(VK_UP) && is_extended(VK_DELETE) && is_extended(VK_NEXT) && !is_extended(VK_NUMPAD7) &&
                      !is_extended(VK_ESCAPE) && !is_extended(VK_RETURN) && !is_extended('P') && !is_extended(VK_SPACE) && !is_extended(VK_SNAPSHOT),
                  "3.9.0: the keys that Windows wants marked as pressed by a program");
            check(any_key_cap(VK_LBUTTON, e8.layouts) == "Left Mouse" && any_key_cap(kWheelUp, e8.layouts) == "Wheel Up" &&
                      any_key_cap(VK_CAPITAL, e8.layouts) == "Caps Lock" && any_key_cap(VK_ADD, e8.layouts) == "Num +" &&
                      any_key_cap(VK_OEM_COMMA, e8.layouts) == "Comma" && any_key_cap(VK_OEM_PERIOD, e8.layouts) == "Period" &&
                      any_key_cap(VK_LSHIFT, e8.layouts) == "Left Shift" && any_key_cap(VK_SHIFT, e8.layouts) == "Shift" &&
                      any_key_cap(VK_OEM_3, e8.layouts) == key_cap(VK_OEM_3, e8.layouts),
                  "3.9.0: how the page names them");
        }
        {
            const std::wstring own = mods8 + L"\\OwnControls", own_ini = own + L"\\OwnControls.ini";
            const std::string own_mod =
                "[mod]\r\nname=Own Controls\r\nabout=Your own keys.\r\nfile=OwnControls.ini\r\nlive=1\r\nkeys=all\r\nkeys_shared=1\r\n"
                "keys_refused=F13, F14\r\nkeys_needed=stop_2\r\n"
                "menu_keys=A yes yes_2, B no no_2, X more more_2, Y extra, Menu stop stop_2\r\nesc_back=esc_leaves\r\n\r\n";
            const auto key9 = [](const char* id, const char* name, const char* key) {
                return std::string("[key]\r\nid=") + id + "\r\nname=" + name + "\r\ndefault=" + key + "\r\n\r\n";
            };
            const std::string own_info =
                own_mod + key9("walk", "Walk forward", "W") + key9("run", "Run", "Shift") + key9("hit", "Hit", "Mouse1") +
                key9("next_tool", "Next tool", "WheelDown") + key9("wave", "Wave", "") + key9("yes", "Yes", "Shift") +
                key9("yes_2", "Yes (second key)", "Enter") + key9("no", "No", "R") + key9("no_2", "No (second key)", "Backspace") +
                key9("more", "More", "Space") + key9("more_2", "More (second key)", "X") + key9("extra", "Extra", "F") +
                key9("stop", "Stop", "Esc") + key9("stop_2", "Stop (second key)", "P");
            const std::string own_text =
                "; Your keys.\r\n\r\n[On foot]\r\nwalk=W\r\nrun=Shift\r\nhit=Mouse1\r\nnext_tool=wheel down\r\nwave=none\r\n\r\n"
                "[Menus]\r\nyes=Shift\r\nyes_2=Enter\r\nno=R\r\nno_2=Backspace\r\nmore=Space\r\nmore_2=X\r\nextra=F\r\n"
                "stop=Esc\r\nstop_2=P\r\n; Esc goes back: 1 = yes, 0 = no\r\nesc_leaves=0\r\n\r\n[Other]\r\n"
                "; How fast: 0.10 to 10.00\r\npace=1.43\r\n";
            CreateDirectoryW(own.c_str(), nullptr);
            write_file(mods8 + L"\\OwnControls.dll", "MZ own controls");
            write_file(own + L"\\modsettings.ini", own_info);
            write_file(own_ini, own_text);
            const auto vise_before = e8.vise_keys;
            e8.vise_keys = {{VK_F4, "opens VISE's menu"}};
            double t9 = 100.0;
            const auto fresh9 = [&] {   // the page anew; its mod keeps the keys from the game while it waits for one
                fresh8();
                p.keeps_keys = true;
                p.mod = mod_index(p, "Own Controls");
                open_window(p);
            };
            const auto row9 = [&](const wchar_t* id) -> const Row& {
                const ModRow& m = mod("Own Controls");
                return m.rows[static_cast<std::size_t>(row_index(m, id))];
            };
            const auto text9 = [&](const wchar_t* id) { return row9(id).text; };
            const auto begin9 = [&](const wchar_t* id) {   // the page waits for a key for that setting
                t9 += 10.0;
                p.capture = p.on_buttons = false;
                p.row = row_index(mod("Own Controls"), id);
                page_act(p, kAccept, e8, t9);
                return p.capture;
            };
            const auto press9 = [&](const wchar_t* id, uint32_t vk, int act = -1) {   // True: taken
                begin9(id);
                wait_key(p, vk, 0, true, false, act, e8, t9);
                if (p.capture && is_modifier(vk))
                    wait_key(p, vk, 0, false, false, act, e8, t9);
                const bool taken = !p.capture;
                p.capture = false;
                return taken;
            };
            fresh9();
            check(mod("Own Controls").kind == kVodkaMod && mod("Own Controls").running &&
                      list_of(mod("Own Controls")) ==
                          "On foot#|Walk forward=W|Run=Shift|Hit=Left Mouse|Next tool=Wheel Down|Wave=None|Menus#|Yes=Shift|"
                          "Yes (second key)=Enter|No=R|No (second key)=Backspace|More=Space|More (second key)=X|Extra=F|Stop=Esc|"
                          "Stop (second key)=P|Esc leaves=Off|Other#|Pace=1.43|Restore default keys",
                  ("3.9.0: keys=all: its settings, any key by its name (" + list_of(mod("Own Controls")) + ")").c_str());
            check(row_words(mod("Own Controls"), row9(L"hit")).find("Default: Left Mouse.") != std::string::npos &&
                      row9(L"wave").default_known && row9(L"wave").default_text == L"none",
                  ("3.9.0: their defaults, none too (" + row_words(mod("Own Controls"), row9(L"hit")) + ")").c_str());

            // Every key can be picked, and is written by its word.
            check(begin9(L"walk") && p.status == "Press a key or a mouse button for Walk forward, or turn the wheel. Esc cancels; "
                                                 "hold it to pick Esc.",
                  ("3.9.0: what the page asks for (" + p.status + ")").c_str());
            std::string wrong;
            for (const int vk : {VK_TAB, VK_RETURN, VK_BACK, VK_CAPITAL, VK_DELETE, VK_INSERT, VK_LEFT, VK_PRIOR, VK_F4, VK_F5,
                                 VK_F8, VK_F10, VK_ADD, VK_OEM_4, VK_OEM_6, VK_OEM_102, VK_OEM_COMMA, VK_PAUSE, VK_LSHIFT,
                                 VK_RCONTROL, VK_MENU, VK_SPACE, int{'7'}, VK_NUMPAD7, int{'Q'}}) {
                const uint32_t key = static_cast<uint32_t>(vk);
                if (!press9(L"walk", key) || text9(L"walk") != any_key_word(plain_vk(key)))
                    wrong += " " + any_key_cap(key, e8.layouts);
            }
            check(wrong.empty(), ("3.9.0: any key can be picked: Tab, Enter, Backspace, F5 to F10, Shift by itself (" + wrong + ")").c_str());
            check(press9(L"walk", VK_SHIFT) && p.status == "Walk forward is now Shift. Run and Yes use it too." &&
                      press9(L"more", VK_SHIFT) && p.status == "More is now Shift. Yes, Walk forward and 1 more use it too." &&
                      text9(L"run") == L"Shift",
                  ("3.9.0: what has it too, those under the same heading first (" + p.status + ")").c_str());
            check(press9(L"walk", VK_F7) && p.status == "Walk forward is now F7. VODKA uses it too." && press9(L"walk", VK_F4) &&
                      p.status == "Walk forward is now F4. It opens VISE's menu too." && press9(L"walk", VK_F11) &&
                      p.status == "Walk forward is now F11. Map Trips uses it too (Travel menu).",
                  ("3.9.0: VODKA's, VISE's and another mod's keys: said, not refused (" + p.status + ")").c_str());
            check(!press9(L"walk", VK_F13) && p.status == "Own Controls can't use F13 for Walk forward. Pick another key." &&
                      !press9(L"walk", VK_LWIN) && p.status == "Windows can't be a key here. Pick another key." &&
                      text9(L"walk") == L"F11",
                  ("3.9.0: keys_refused= counts; a key without a word (" + p.status + ")").c_str());
            press9(L"walk", 'W');
            e8.controls = read_controls("[Controller]\r\nHeadlights = H\r\n");
            check(press9(L"walk", 'H') && p.status == "Walk forward is now H.",
                  ("3.9.0: no word of what VODKA makes of a key (" + p.status + ")").c_str());
            e8.controls.clear();

            // Held keys, and keys let go, are none; AltGr is Alt, not the Ctrl Windows sends before it.
            begin9(L"walk");
            wait_key(p, 'K', 0, false, false, -1, e8, t9);
            wait_key(p, 'K', 0, true, true, -1, e8, t9);
            check(p.capture && text9(L"walk") == L"H", "3.9.0: a key held since before, or let go: not taken");
            bool alt_gr = true;
            e8.alt_gr = [&alt_gr] { return alt_gr; };
            wait_key(p, VK_CONTROL, VISE_KEY_MOD_CTRL, true, false, -1, e8, t9);
            const bool waits_on = p.capture;
            wait_key(p, VK_MENU, VISE_KEY_MOD_CTRL | VISE_KEY_MOD_ALT, true, false, -1, e8, t9);
            wait_key(p, VK_CONTROL, VISE_KEY_MOD_ALT, false, false, -1, e8, t9);
            const bool alt_held = p.capture;
            wait_key(p, VK_MENU, 0, false, false, -1, e8, t9);
            check(waits_on && alt_held && !p.capture && text9(L"walk") == L"Alt", "3.9.0: AltGr: Alt");
            alt_gr = false;
            check(press9(L"walk", VK_CONTROL) && text9(L"walk") == L"Ctrl", "3.9.0: and Ctrl is Ctrl");
            e8.alt_gr = nullptr;

            // Shift, Ctrl and Alt once they are let go: Alt+Tab gives no key, nor the click that comes back.
            begin9(L"walk");
            wait_key(p, VK_SHIFT, 0, false, false, -1, e8, t9);   // (it opened the wait: let go now)
            const bool opened_it = p.capture;
            wait_key(p, VK_SHIFT, VISE_KEY_MOD_SHIFT, true, false, -1, e8, t9);
            wait_key(p, VK_SHIFT, VISE_KEY_MOD_SHIFT, true, true, -1, e8, t9);
            const bool held_down = p.capture;
            wait_key(p, 'K', VISE_KEY_MOD_SHIFT, true, false, -1, e8, t9);
            check(opened_it && held_down && !p.capture && text9(L"walk") == L"K", "3.9.0: Shift held, then K: K");
            begin9(L"walk");
            wait_key(p, VK_CONTROL, VISE_KEY_MOD_CTRL, true, false, -1, e8, t9);
            wait_key(p, VK_F13, VISE_KEY_MOD_CTRL, true, false, -1, e8, t9);   // (it can't be one)
            wait_key(p, VK_CONTROL, 0, false, false, -1, e8, t9);
            check(p.capture && text9(L"walk") == L"K", "3.9.0: ... with another key between it isn't one");
            begin9(L"walk");
            wait_in_front(p, false, e8, t9);
            const bool never_there = p.capture;   // (a window that never was in front: a test's)
            wait_in_front(p, true, e8, t9);
            wait_key(p, VK_MENU, VISE_KEY_MOD_ALT, true, false, -1, e8, t9);
            wait_in_front(p, true, e8, t9);
            const bool with_alt = p.capture;
            wait_in_front(p, false, e8, t9);
            check(never_there && with_alt && !p.capture && text9(L"walk") == L"K" && p.status == "Walk forward stays K." && !p.close,
                  ("3.9.0: Alt+Tab: the wait is over, the key stays (" + p.status + ")").c_str());
            begin9(L"walk");
            wait_in_front(p, false, e8, t9);
            check(p.capture, "3.9.0: ... and the next wait begins anew");
            press9(L"walk", VK_CONTROL);

            // Esc: let go at once it cancels, held it is the key.
            begin9(L"walk");
            wait_key(p, VK_ESCAPE, 0, false, false, kClose, e8, t9);
            const bool not_yet = p.capture;   // (held since before the wait: let go now)
            wait_key(p, VK_ESCAPE, 0, true, false, kClose, e8, t9);
            wait_key(p, VK_ESCAPE, 0, true, true, kClose, e8, t9 + 0.5);
            const bool still = p.capture && !p.close;
            wait_key(p, VK_ESCAPE, 0, false, false, kClose, e8, t9 + 0.55);
            check(not_yet && still && !p.capture && !p.close && p.status == "Walk forward stays Ctrl.",
                  ("3.9.0: a short press of Esc cancels, the page stays (" + p.status + ")").c_str());
            begin9(L"walk");
            wait_key(p, VK_ESCAPE, 0, true, false, kClose, e8, t9);
            wait_key(p, VK_ESCAPE, 0, true, true, kClose, e8, t9 + 0.3);
            const bool held_on = p.capture;
            wait_key(p, VK_ESCAPE, 0, true, true, kClose, e8, t9 + 0.63);
            check(held_on && !p.capture && text9(L"walk") == L"Esc" && p.status == "Walk forward is now Esc. Stop uses it too.",
                  ("3.9.0: Esc held is the new key (" + p.status + ")").c_str());
            press9(L"walk", 'W');
            begin9(L"walk");
            wait_key(p, VK_ESCAPE, 0, true, false, kClose, e8, t9);
            wait_key(p, VK_ESCAPE, 0, false, false, kClose, e8, t9 + 0.9);
            check(!p.capture && text9(L"walk") == L"Esc", "3.9.0: also without its repeats");
            check(press9(L"walk", 'P', kClose) && text9(L"walk") == L"P" && !p.close && press9(L"walk", VK_BACK, kBack) &&
                      text9(L"walk") == L"Backspace" && press9(L"walk", VK_DELETE, kClear) && text9(L"walk") == L"Delete",
                  "3.9.0: the keys of the page itself are keys too: P (Menu), Backspace, Delete");
            // ... where the game takes the keys all the same (VODKA's keyboard mode), Menu closes everything, Backspace cancels.
            p.keeps_keys = false;
            p.back_key = "Backspace";
            check(begin9(L"walk") && p.status.find("or turn the wheel. Backspace cancels.") != std::string::npos &&
                      press9(L"walk", VK_BACK, kBack) && text9(L"walk") == L"Delete" && p.status == "Walk forward stays Del." &&
                      press9(L"walk", 'R', kBack) && text9(L"walk") == L"R",
                  ("3.9.0: with VODKA's own keys: Backspace cancels, R is a key (" + p.status + ")").c_str());
            begin9(L"walk");
            wait_key(p, VK_ESCAPE, 0, true, false, kClose, e8, t9);
            check(p.close, "3.9.0: ... and Esc closes the page with the pause menu");

            // The mouse.
            fresh9();
            std::vector<uint8_t> pixels(1920u * 1080u * 4u, 0);
            PixelCanvas canvas(pixels.data(), 1920, 1080, 1920 * 4, true);
            GdiText gdi;
            Painter paint = cpu_painter(canvas, gdi, false, true);
            std::vector<std::string> drawn;
            std::vector<std::pair<Box, std::string>> placed;   // (where each begins)
            const auto plain_text = paint.text;
            paint.text = [&drawn, &placed, plain_text](double x, double y, const std::string& s, float size, int32_t weight, Rgba c) {
                drawn.push_back(s);
                placed.push_back({Box{x, y, 1.0, 1.0}, s});
                plain_text(x, y, s, size, weight, c);
            };
            const auto has9 = [&drawn](const std::string& s) { return std::find(drawn.begin(), drawn.end(), s) != drawn.end(); };
            const auto draw9 = [&] {
                drawn.clear();
                placed.clear();
                return draw_page(paint, 1920, 1080, p, t9);
            };
            const auto hints9 = [&](const PageLayout& at) {   // the hints at the foot, left to right: "Esc=Cancel"
                std::string all;
                for (const auto& [b, act] : at.hint_boxes) {
                    std::vector<std::pair<double, std::string>> in;
                    for (const auto& [where, text] : placed) {
                        if (where.x >= b.x && where.x < b.x + b.w && where.y >= b.y - 30.0 && where.y < b.y + b.h + 30.0)
                            in.emplace_back(where.x, text);
                    }
                    std::sort(in.begin(), in.end());
                    for (std::size_t i = 0; i < in.size(); ++i)
                        all += (i ? "=" : all.empty() ? "" : "|") + in[i].second;
                }
                return all;
            };
            const auto click9 = [&](const PageLayout& L, const Box& b, bool right, double after) {
                page_click(p, L, b.x + b.w / 2, b.y + b.h / 2, right, e8, t9 + after);
            };
            p.row = row_index(mod("Own Controls"), L"run");
            PageLayout L = draw9();
            check(has9("Del") && has9("No key") && has9("Default") && !has9("PgUp / PgDn"),
                  "3.9.0: the hints on such a key: Default, and Del: No key");
            const Box run_row = L.rows[static_cast<std::size_t>(p.row - L.row_first)];
            t9 += 10.0;
            click9(L, run_row, false, 0.0);
            const bool waits = p.capture;
            L = draw9();
            const std::string esc_hint = hints9(L);
            click9(L, run_row, false, 0.2);
            const bool double_click = p.capture;
            click9(L, run_row, false, 0.6);
            check(waits && esc_hint == "Esc=Cancel" && double_click && !p.capture && text9(L"run") == L"Mouse1" &&
                      p.status == "Run is now Left Mouse. Hit uses it too.",
                  ("3.9.0: a click on a key, then another: the left button; a double click isn't (" + p.status + " | " + esc_hint + ")").c_str());
            begin9(L"run");
            click9(L, run_row, true, 0.0);
            const bool right_one = !p.capture && text9(L"run") == L"Mouse2" && p.mode == kWindow;
            p.mouse_swapped = true;
            begin9(L"run");
            click9(L, run_row, true, 0.0);
            const bool swapped = !p.capture && text9(L"run") == L"Mouse1";
            p.mouse_swapped = false;
            check(right_one && swapped, "3.9.0: the right button is a key, not Back; swapped, as it is on the mouse");
            begin9(L"run");
            wait_mouse(p, VK_MBUTTON, e8, t9);
            const bool middle = text9(L"run") == L"Mouse3" && !p.capture;
            begin9(L"run");
            wait_mouse(p, VK_XBUTTON2, e8, t9);
            check(middle && text9(L"run") == L"Mouse5" && !p.capture && p.status == "Run is now Mouse 5.", "3.9.0: the wheel's and the side buttons");
            p.wheel_at = t9 + 10.0 - 0.1;   // the wheel turned the list a moment before
            begin9(L"run");
            wait_mouse(p, kWheelUp, e8, t9);
            wait_mouse(p, kWheelUp, e8, t9 + 0.2);
            const bool turning = p.capture;
            wait_mouse(p, kWheelUp, e8, t9 + 0.6);
            check(turning && !p.capture && text9(L"run") == L"WheelUp", "3.9.0: a turn of the wheel, once it stood still");
            check(!wheel_moves(p, t9 + 0.7) && !wheel_moves(p, t9 + 0.95) && wheel_moves(p, t9 + 1.3) && wheel_moves(p, t9 + 1.35),
                  "3.9.0: ... the rest of that turn moves nothing");
            begin9(L"run");
            L = draw9();
            click9(L, L.hint_boxes.at(0).first, false, 1.0);
            check(!p.capture && text9(L"run") == L"WheelUp" && p.status == "Run stays Wheel Up.", "3.9.0: a click on Cancel at the foot cancels");
            page_wheel(p, L, -1, false, 0.0, 0.0);
            wait_mouse(p, kWheelDown, e8, t9 + 5.0);
            check(text9(L"run") == L"WheelUp", "3.9.0: the mouse sets nothing while the page doesn't wait");

            // Delete takes a key away; Space gives the default back; all of them.
            p.row = row_index(mod("Own Controls"), L"run");
            page_act(p, kClear, e8, t9);
            const std::string gone = p.status;
            const bool none_now = text9(L"run") == L"none" && shown(row9(L"run"), e8.layouts) == "None";
            draw9();
            const bool no_hint = !has9("Del");
            page_act(p, kClear, e8, t9);
            check(none_now && gone == "Run has no key now." && no_hint && p.status == "Run has no key already.",
                  ("3.9.0: Delete: the key goes (" + gone + " | " + p.status + ")").c_str());
            p.row = row_index(mod("Own Controls"), L"stop_2");
            page_act(p, kClear, e8, t9);
            check(text9(L"stop_2") == L"P" && p.status == "Stop (second key) can't be without a key.", "3.9.0: not one that keys_needed= names");
            p.row = row_index(mod("Own Controls"), L"run");
            page_act(p, kExtra, e8, t9);
            press9(L"wave", VK_TAB);
            const std::string tab_now = p.status;
            page_act(p, kExtra, e8, t9);
            check(text9(L"run") == L"Shift" && tab_now == "Wave is now Tab." && text9(L"wave") == L"none" &&
                      p.status == "Wave is back to its default: no key.",
                  ("3.9.0: Default gives a key back, or none (" + p.status + ")").c_str());
            press9(L"walk", VK_UP);
            press9(L"hit", 'G');
            press9(L"wave", 'J');
            std::string all_back = own_text;   // each in its own word, as the mod's default= has it
            all_back.replace(all_back.find("wheel down"), 10, "WheelDown");
            check(restored("Own Controls") == all_back, "3.9.0: Restore default keys: all as they were");
            press9(L"walk", 'T');
            close_window(p, true);
            leave(p);
            press_leave(p, kLeaveOk, e8);
            {
                std::string want = all_back;
                want.replace(want.find("walk=W"), 6, "walk=T");
                check(p.close && file_text(own_ini) == want, "3.9.0: saved: the words in the file, nothing else");
            }
            write_file(own_ini, "[On foot]\r\nwalk=Banana\r\nrun=leftshift\r\n");
            fresh9();
            check(shown(row9(L"walk"), e8.layouts) == "Banana" && shown(row9(L"run"), e8.layouts) == "Left Shift" &&
                      press9(L"run", VK_SHIFT) && p.status.rfind("Run is now Shift.", 0) == 0 && text9(L"run") == L"Shift" &&
                      press9(L"run", VK_SHIFT) && p.status == "Run is Shift already." &&
                      shown(row9(L"stop"), e8.layouts) == "Esc",
                  ("3.9.0: a word that is no key stands as it is; a setting without a line has its default (" + p.status + ")").c_str());
            write_file(own_ini, "run=RShift\r\n");
            fresh9();
            p.row = row_index(mod("Own Controls"), L"run");
            page_act(p, kExtra, e8, t9);
            check(text9(L"run") == L"Shift" && p.status.rfind("Run is now Shift.", 0) == 0, ("3.9.0: Default widens it too (" + p.status + ")").c_str());
            write_file(own_ini, own_text);

            // Other mods' keys as before; but P (Menu) is one where the game gets none meanwhile, and Esc cancels.
            fresh9();
            close_window(p, false);
            p.mod = mod_index(p, "Map Trips");
            open_window(p);
            const auto trip = [&](uint32_t vk, int act) {
                t9 += 10.0;
                p.capture = false;
                p.row = row_index(mod("Map Trips"), L"lost_key");
                page_act(p, kAccept, e8, t9);
                wait_key(p, vk, 0, true, false, act, e8, t9);
                const std::string out = p.capture ? "waits" : p.close ? "closed" : shown(mod("Map Trips").rows[static_cast<std::size_t>(p.row)], e8.layouts);
                return out;
            };
            check(trip('P', kClose) == "P" && trip(VK_ESCAPE, kClose) == "P" && trip(VK_BACK, kBack) == "P" && trip('R', kBack) == "R" &&
                      trip(VK_TAB, -1) == "waits" && trip(VK_F9, -1) == "waits",
                  "3.9.0: a mod with keys by name: P can be one, Esc and Backspace cancel, Tab and F9 are none, as ever");
            t9 += 10.0;
            p.capture = false;
            p.back_key = "R";
            page_act(p, kAccept, e8, t9);
            L = draw9();
            check(p.status.find(" for ") != std::string::npos && p.status.find(". Esc cancels.") != std::string::npos && hints9(L) == "Esc=Cancel",
                  ("3.9.0: ... it says Esc then, not R, which can be the key (" + p.status + " | " + hints9(L) + ")").c_str());
            p.back_key = "Backspace";
            click9(L, L.info_tab, false, 1.0);
            wait_mouse(p, VK_MBUTTON, e8, t9 + 1.0);
            wait_mouse(p, kWheelUp, e8, t9 + 1.0);
            check(p.capture && p.mode == kWindow, "3.9.0: ... and the mouse is none there");
            click9(L, L.info_tab, true, 1.0);
            check(!p.capture && p.mode == kWindow, "3.9.0: its right button cancels, as ever");
            p.keeps_keys = false;
            check(trip('P', kClose) == "closed", "3.9.0: where the game gets the keys, Menu closes the page");
            page_act(p, kClear, e8, t9);
            check(!can_clear(mod("Map Trips").rows[static_cast<std::size_t>(p.row)]) && p.status.empty(),
                  "3.9.0: Delete does nothing to a key kept by name");

            // PgUp and PgDn: from heading to heading.
            fresh9();
            const auto at_row = [&] { return mod("Own Controls").rows[static_cast<std::size_t>(p.row)].label; };
            std::string way = at_row();
            for (const Act act : {kPartDown, kPartDown, kPartDown, kPartDown, kPartUp, kPartUp, kDown, kPartUp, kPartUp, kPartUp}) {
                page_act(p, act, e8, t9);
                way += "|" + at_row();
            }
            const std::string end9 = mod("Own Controls").rows.back().label;   // (Undo changes, once something was saved)
            check(way == "Walk forward|Yes|Pace|" + end9 + "|" + end9 + "|Pace|Yes|Yes (second key)|Yes|Walk forward|Walk forward",
                  ("3.9.0: PgDn and PgUp: the first setting under the next heading, or the one before (" + way + ")").c_str());
            page_act(p, kPartDown, e8, t9);
            L = draw9();
            check(L.row_first == row_index(mod("Own Controls"), L"yes") - 1 && repeats(p, kPartDown) && !repeats(p, kClear),
                  "3.9.0: the heading is the first in sight");
            p.on_buttons = true;
            page_act(p, kPartUp, e8, t9);
            check(!p.on_buttons, "3.9.0: PgUp leaves Ok and Cancel");

            // A hundred keys: the hint for it, and the wheel goes three rows a notch.
            std::string many_info = own_mod, many_text;
            for (int i = 0; i < 100; ++i) {
                const std::string id = "act_" + std::to_string(i);
                many_info += key9(id.c_str(), ("Act " + std::to_string(i)).c_str(), "K");
                many_text += (i % 25 == 0 ? "[Part " + std::to_string(i / 25) + "]\r\n" : std::string()) + id + "=K\r\n";
            }
            write_file(own + L"\\modsettings.ini", many_info);
            write_file(own_ini, many_text);
            fresh9();
            L = draw9();
            const bool many_hint = has9("PgUp / PgDn") && has9("Heading") && L.row_bar.count == static_cast<int>(mod("Own Controls").rows.size());
            bool apart = true;
            for (std::size_t i = 1; i < L.hint_boxes.size(); ++i)
                apart = apart && L.hint_boxes[i - 1].first.x + L.hint_boxes[i - 1].first.w <= L.hint_boxes[i].first.x + 1.0;
            page_wheel(p, L, -1, false, 0.0, 0.0);
            check(many_hint && apart && L.hint_boxes.size() == 6 && L.hint_boxes[0].first.x > 0.0 && p.row_top == 3,
                  ("3.9.0: a hundred keys: PgUp / PgDn at the foot, three rows a notch (" + std::to_string(L.hint_boxes.size()) + " hints, first at " +
                   std::to_string(L.hint_boxes.empty() ? 0.0 : L.hint_boxes[0].first.x) + ")")
                      .c_str());
            check(press9(L"act_3", 'K') && p.status == "Act 3 is K already." && press9(L"act_3", 'L') && press9(L"act_3", 'K') &&
                      p.status == "Act 3 is now K. Act 0, Act 1 and 97 more use it too.",
                  ("3.9.0: ... and what has it too stays short (" + p.status + ")").c_str());
            write_file(own + L"\\modsettings.ini", own_info);
            write_file(own_ini, own_text);

            // Numbers that the page only takes for codes: Delete leaves such a key alone, unless the mod's notes say keys=codes.
            const auto numbers = [&](const char* how) {
                write_file(own + L"\\modsettings.ini", std::string("[mod]\r\nname=Own Controls\r\nfile=OwnControls.ini\r\n") + how +
                                                           "\r\n[key]\r\nid=key_open\r\nname=Open\r\ndefault=66\r\n");
                write_file(own_ini, "key_open=66\r\nkey_shut=112\r\n");
                fresh9();
                p.row = row_index(mod("Own Controls"), L"key_open");
                p.status.clear();
                const bool by_code = row9(L"key_open").style.codes && row9(L"key_open").vk == 'B';
                const std::string can = can_clear(row9(L"key_open")) ? "can " : "can't ";
                page_act(p, kClear, e8, t9);
                return (by_code ? "" : "no code ") + can + utf8(text9(L"key_open")) + " " + p.status;
            };
            const std::string guessed = numbers(""), told = numbers("keys=codes");
            check(guessed == "can't 66 " && told == "can 0 Open has no key now.",
                  ("3.9.0: Delete and number codes: only where the notes say so (" + guessed + " | " + told + ")").c_str());
            write_file(own + L"\\modsettings.ini", own_info);
            write_file(own_ini, own_text);

            // The menus' keys, of the mod that has the game's keys in VODKA's place.
            const auto of_mod = [&](const std::string& text, bool running = true) {
                write_file(own_ini, text);
                return mod_controls(mods8, e8, [running](const std::wstring& name) { return running && name == L"OwnControls"; });
            };
            const auto acts = [](const ModControls& c, bool start) {
                const auto keys = start ? start_keys(c.controls) : menu_keys(c.controls);
                std::string out;
                for (const uint32_t vk : {static_cast<uint32_t>(VK_SHIFT), static_cast<uint32_t>(VK_RETURN), static_cast<uint32_t>('R'),
                                          static_cast<uint32_t>(VK_BACK), static_cast<uint32_t>(VK_SPACE), static_cast<uint32_t>('X'),
                                          static_cast<uint32_t>('F'), static_cast<uint32_t>(VK_ESCAPE), static_cast<uint32_t>('P'),
                                          static_cast<uint32_t>(VK_DELETE), static_cast<uint32_t>(VK_NEXT), static_cast<uint32_t>('G')}) {
                    const auto k = std::find_if(keys.begin(), keys.end(), [vk](const auto& key) { return key.first == vk; });
                    out += k == keys.end() ? "-" : std::to_string(static_cast<int>(k->second)) + (static_cast<int>(k->second) > 9 ? "." : "");
                }
                return out;
            };
            // (kAccept 4, kBack 5, kExtra 6, kAlt 7, kClose 8, kClear 9, kPartDown 11)
            const ModControls its_keys = of_mod(own_text);
            check(its_keys.mod == "Own Controls" && acts(its_keys, false) == "445566788911.-" && acts(its_keys, true) == "445566755911.-" &&
                      vodka_menu_key(its_keys.controls) == VK_ESCAPE,
                  ("3.9.0: menu_keys=: the page answers that mod's keys (" + acts(its_keys, false) + ", " + acts(its_keys, true) + ")").c_str());
            const auto changed9 = [&](std::initializer_list<std::pair<const char*, const char*>> lines) {
                std::string text = own_text;
                for (const auto& [from, to] : lines)
                    text.replace(text.find(std::string("\n") + from) + 1, std::strlen(from), to);
                return text;
            };
            const ModControls leaves = of_mod(changed9({{"esc_leaves=0", "esc_leaves=1"}}));
            check(acts(leaves, false) == "445566758911.-" && vodka_menu_key(leaves.controls) == 'P',
                  ("3.9.0: esc_back=: Esc goes back, P is Menu (" + acts(leaves, false) + ")").c_str());
            const ModControls no_menu = of_mod(changed9({{"stop=Esc", "stop=none"}, {"stop_2=P", "stop_2=none"}}));
            check(acts(no_menu, false) == "44556678-911.-",
                  ("3.9.0: no key for Menu: Esc is (" + acts(no_menu, false) + ")").c_str());
            const ModControls by_mouse = of_mod(changed9({{"stop=Esc", "stop=Mouse4"}, {"stop_2=P", "stop_2=none"}, {"yes=Shift", "yes=G"},
                                                          {"yes_2=Enter", "yes_2=none"}, {"no_2=Backspace", "no_2=Enter"}}));
            check(acts(by_mouse, false) == "-5556675-911.4" && vodka_menu_key(by_mouse.controls) == 0,
                  ("3.9.0: Menu on the mouse: no key to press for it (" + acts(by_mouse, false) + ")").c_str());
            Page named;
            named.layouts = e8.layouts;
            name_keys(named, menu_keys(by_mouse.controls));
            check(named.accept_key == "G" && named.back_key == "Esc" && named.extra_key == "Space" && named.alt_key == "F",
                  ("3.9.0: the hints name those keys (" + named.accept_key + ", " + named.back_key + ")").c_str());
            name_keys(named, menu_keys(its_keys.controls));
            check(named.accept_key == "Enter" && named.back_key == "Backspace" && named.extra_key == "Space",
                  "3.9.0: Enter, Backspace and Space where they do it");
            check(back_key_name({{'R', kBack}, {VK_ESCAPE, kClose}}) == "R" && back_key_name({{VK_ESCAPE, kClose}}) == "Right Mouse",
                  "3.9.0: Back by another key, or the mouse alone");
            check(of_mod(own_text, false).mod.empty() && of_mod(own_text, false).controls.empty(), "3.9.0: a mod that doesn't run has no say");
            check(acts(of_mod(changed9({{"stop=Esc", "stop=Banana"}, {"yes=Shift", "yes=whatever"}, {"esc_leaves=0", "esc_leaves=maybe"}})), false) ==
                      "445566788911.-",
                  "3.9.0: a word that is no key there: its default, as the mod goes by; esc_back= only by 1, on, yes or true");
            check(vodka_menu_key(of_mod(changed9({{"stop_2=P", "stop_2=none"}, {"esc_leaves=0", "esc_leaves=Yes"}})).controls) == 0,
                  "3.9.0: Esc goes back and is the only one for Menu: no key to press for it");
            DeleteFileW(own_ini.c_str());
            check(acts(mod_controls(mods8, e8, [](const std::wstring&) { return true; }), false) == "445566788911.-",
                  "3.9.0: without its settings file: its defaults");
            write_file(own_ini, own_text);
            Env with_mod = e8;
            with_mod.controls = read_controls("[Controller]\r\nA = Shift, Enter\r\nMenu = F2\r\n");
            check(menus_controls(with_mod).size() == 3 && (with_mod.keys_by = its_keys.mod, with_mod.menus = its_keys.controls, true) &&
                      menus_controls(with_mod).size() == 9,
                  "3.9.0: VODKA's keys, or that mod's in their place");
            {
                QuitPopup q;
                q.stage = kQuitAsk;
                const int button = q.button;
                check(quit_act(q, kClear) == kQuitStay && quit_act(q, kPartDown) == kQuitStay && quit_act(q, kPartUp) == kQuitStay &&
                          q.button == button && q.stage == kQuitAsk,
                      "3.9.0: Delete, PgUp and PgDn do nothing in Quit's popup");
            }

            // From the start menu: the mouse's other buttons, the wheel, Esc.
            {
                with_mod.controls.clear();
                StartMenuPage s;
                start_page_open(s, find_mods(at8, with_mod), mods8, with_mod, false);
                s.page.mod = mod_index(s.page, "Own Controls");
                double now9 = 500.0;
                const auto send = [&](int kind, int a, int b = 0, int c = 0) { return start_input(s, kind, a, b, c, now9); };
                const auto tap = [&](uint32_t vk) {
                    send(kStartKeyDown, static_cast<int>(vk));
                    send(kStartKeyUp, static_cast<int>(vk));
                };
                tap(VK_SHIFT);   // the mod's key for A
                const auto its_row = [&]() -> const Row& {
                    return s.page.mods[static_cast<std::size_t>(s.page.mod)].rows[static_cast<std::size_t>(s.page.row)];
                };
                const bool in_settings = s.page.mode == kWindow && s.page.keeps_keys && s.page.back_key == "Esc";
                std::string got;
                for (const int c : {2, 3, 4, 1}) {
                    now9 += 10.0;
                    tap(VK_RETURN);
                    got += (s.page.capture ? "" : "!") + std::string();
                    send(kStartButtonDown, 900, 500, c);
                    send(kStartButtonUp, 900, 500, c);
                    got += utf8(its_row().text) + (s.page.capture ? "? " : " ");
                }
                now9 += 10.0;
                tap(VK_RETURN);
                send(kStartWheel, -1, 900, 500);
                got += utf8(its_row().text);
                check(in_settings && got == "Mouse3 Mouse4 Mouse5 Mouse2 WheelDown", ("3.9.0: from the start menu: the mouse's buttons and its wheel (" + got + ")").c_str());
                now9 += 10.0;
                tap(VK_RETURN);
                send(kStartKeyDown, VK_ESCAPE);
                now9 += 0.2;
                send(kStartKeyUp, VK_ESCAPE);
                const bool cancelled = !s.page.capture && !s.page.close && s.page.mode == kWindow && its_row().text == L"WheelDown";
                now9 += 10.0;
                tap(VK_RETURN);
                send(kStartKeyDown, VK_ESCAPE);
                for (int i = 0; i < 30 && s.page.capture; ++i) {
                    now9 += 0.03;
                    send(kStartKeyDown, VK_ESCAPE, 0, 1);
                }
                const bool held_esc = !s.page.capture && its_row().text == L"Esc";
                now9 += 0.03;
                send(kStartKeyDown, VK_ESCAPE, 0, 1);   // still held: not Back
                send(kStartKeyUp, VK_ESCAPE);
                check(cancelled && held_esc && s.page.mode == kWindow && !s.page.on_buttons, "3.9.0: ... Esc cancels, held it is the key, and no more than that");
                now9 += 10.0;
                tap(VK_RETURN);
                tap('P');
                const bool p_key = its_row().text == L"P" && !s.page.capture;
                now9 += 10.0;
                send(kStartButtonDown, 900, 500, 2);
                send(kStartButtonDown, 900, 500, 3);
                check(p_key && its_row().text == L"P" && s.page.mode == kWindow && !s.page.on_buttons,
                      "3.9.0: ... P is a key there; the other buttons do nothing else on the page");
                // What ended the wait does nothing more: PgDn held on, the rest of the wheel's turn.
                now9 += 10.0;
                tap(VK_RETURN);
                const int stood = s.page.row, top = s.page.row_top;
                send(kStartKeyDown, VK_NEXT);
                for (int i = 0; i < 5; ++i)
                    send(kStartKeyDown, VK_NEXT, 0, 1);
                const bool still_there = s.page.row == stood && its_row().text == L"PageDown";
                send(kStartKeyUp, VK_NEXT);
                tap(VK_NEXT);
                const bool goes_on = s.page.row != stood;
                s.page.row = stood;
                now9 += 10.0;
                tap(VK_RETURN);
                send(kStartWheel, -1, 900, 500);
                const std::wstring turned = its_row().text;
                s.page.row_top = top;
                const PageLayout list = draw_page(paint, 1920, 1080, s.page, now9);
                s.layout = list;
                for (int i = 0; i < 4; ++i) {
                    now9 += 0.1;
                    send(kStartWheel, -1, 1400, 500);
                }
                const bool rests = s.page.row == stood && s.page.row_top == list.row_first;
                now9 += 1.0;
                send(kStartWheel, -1, 1400, 500);
                check(still_there && goes_on && turned == L"WheelDown" && rests && s.page.row_top == list.row_first + 1,
                      "3.9.0: ... a held PgDn and the rest of the wheel's turn do nothing more; a new turn does");
                s.page.row = stood;
                // Another window in front.
                now9 += 10.0;
                tap(VK_RETURN);
                send(kStartKeyDown, VK_MENU, VISE_KEY_MOD_ALT);
                const bool changed_it = send(kStartAway, 0) == 1;
                check(changed_it && !s.page.capture && its_row().text == L"WheelDown" && send(kStartAway, 0) == 0 && s.page.mode == kWindow,
                      "3.9.0: ... Alt+Tab ends the wait");
                // Ctrl and Alt as the menus' keys.
                s.page.mode = kList;
                s.keys = start_keys({{VK_CONTROL, "Yes", L"a"}, {VK_MENU, "No", L"b"}});
                send(kStartKeyDown, VK_CONTROL, VISE_KEY_MOD_CTRL);
                send(kStartKeyUp, VK_CONTROL);
                const bool by_ctrl = s.page.mode == kWindow;
                send(kStartKeyDown, VK_MENU, VISE_KEY_MOD_ALT | VISE_KEY_MOD_CTRL);
                const bool both_held = s.page.mode == kWindow && !s.page.on_buttons;
                send(kStartKeyUp, VK_MENU);
                send(kStartKeyDown, VK_MENU, VISE_KEY_MOD_ALT);
                check(by_ctrl && both_held && (s.page.mode == kList || s.page.on_buttons), "3.9.0: ... Ctrl and Alt can be the menus' keys");
            }
            // --- a mod's own line in the pause menu, and the page it opens (3.10.0) ---
            {
                const auto with_line = [&](const std::string& line, const char* more = "") {   // its notes, with pause_menu=
                    std::string info = own_info + more;
                    info.replace(info.find("menu_keys="), 0, line);
                    return info;
                };
                std::vector<std::string> said;
                const auto line_of = [&](const std::string& info, bool running = true) {
                    write_file(own + L"\\modsettings.ini", info);
                    said.clear();
                    return own_line(lines_asked(mods8, e8), [running](const std::wstring& name) { return running || name == L"MapTrips"; },
                                    [&said](const std::string& s) { said.push_back(s); });
                };
                const auto words_of = [](const OwnLine& l) { return utf8(l.folder) + "|" + l.mod + "|" + l.label; };
                check(words_of(line_of(own_info)) == "||" && words_of(line_of(with_line("pause_menu=\r\n"))) == "||" && said.empty(),
                      "3.10.0: no line of its own without pause_menu=");
                check(words_of(line_of(with_line("pause_menu= Your Keys \r\n"))) == "OwnControls|Own Controls|Your Keys" && said.empty(),
                      "3.10.0: pause_menu=: whose the line is, and what it says");
                check(words_of(line_of(with_line("pause_menu=Your Keys\r\n"), false)) == "||" && said.empty(),
                      "3.10.0: ... not while the mod doesn't run");
                std::string refused;
                for (const char* no : {"Mods", "mods", "Manage Mods", "manage mods", "Quit", "QUIT", "A line of twenty-five char"})
                    refused += line_of(with_line(std::string("pause_menu=") + no + "\r\n")).folder.empty() && said.size() == 1 ? "" : std::string(" ") + no;
                refused += line_of(with_line("pause_menu=A line of twenty-four ch\r\n")).folder.empty() ? " 24" : "";
                check(refused.empty(), ("3.10.0: ... nor one that is there already, or too long (" + refused + ")").c_str());
                std::string trips = travel_info;
                trips.replace(trips.find("[mod]\r\n") + 7, 0, "pause_menu=Trips\r\n");
                write_file(mods8 + L"\\MapTrips\\modsettings.ini", trips);
                const OwnLine first = line_of(with_line("pause_menu=Your Keys\r\n"));
                const bool in_log = said.size() == 1 && said[0].rfind("Own Controls asks for a line", 0) == 0;
                const OwnLine alone_there = line_of(with_line("pause_menu=Your Keys\r\n"), false);
                check(words_of(first) == "MapTrips|Map Trips|Trips" && in_log && words_of(alone_there) == "MapTrips|Map Trips|Trips" && said.empty(),
                      ("3.10.0: two that ask: the first one has it, and the log says so (" + words_of(first) + ")").c_str());
                write_file(mods8 + L"\\MapTrips\\modsettings.ini", travel_info);

                // The keys that change the tabs: LB and RB of the menus, where they do nothing else.
                std::string its_info = with_line("pause_menu=Your Keys\r\n", (key9("tab_back", "Tab back", "Q") + key9("tab_on", "Tab on", "E")).c_str());
                its_info.replace(its_info.find("Menu stop stop_2"), 0, "LB tab_back, RB tab_on, ");
                std::string its_text = own_text;
                its_text.replace(its_text.find("stop=Esc"), 0, "tab_back=Q\r\ntab_on=E\r\n");
                const auto restore = [&] {
                    write_file(own + L"\\modsettings.ini", its_info);
                    write_file(own_ini, its_text);
                };
                restore();
                const auto act_of = [](const std::vector<std::pair<uint32_t, Act>>& keys, uint32_t vk) {
                    const auto k = std::find_if(keys.begin(), keys.end(), [vk](const auto& key) { return key.first == vk; });
                    return k == keys.end() ? -1 : static_cast<int>(k->second);
                };
                const auto its_controls = [&](const std::string& text) {
                    write_file(own_ini, text);
                    const auto c = mod_controls(mods8, e8, [](const std::wstring& name) { return name == L"OwnControls"; }).controls;
                    write_file(own_ini, its_text);
                    return c;
                };
                const auto with_text = [&](std::initializer_list<std::pair<const char*, const char*>> lines) {
                    std::string text = its_text;
                    for (const auto& [from, to] : lines)
                        text.replace(text.find(std::string("\n") + from) + 1, std::strlen(from), to);
                    return text;
                };
                const auto tab_keys = menu_keys(its_controls(its_text));
                check(act_of(tab_keys, 'Q') == kPartUp && act_of(tab_keys, 'E') == kPartDown && act_of(tab_keys, VK_PRIOR) == kPartUp &&
                          act_of(tab_keys, VK_NEXT) == kPartDown,
                      "3.10.0: menu_keys= LB and RB: the tab before and after, as PgUp and PgDn");
                const auto tab_clash = menu_keys(its_controls(with_text({{"no=R", "no=Q"}, {"tab_on=E", "tab_on=Enter"}})));
                check(act_of(tab_clash, 'Q') == kBack && act_of(tab_clash, VK_RETURN) == kAccept, "3.10.0: ... but for keys that do something else there");
                Page called;
                called.layouts = e8.layouts;
                const auto names_of = [&](const std::vector<std::pair<uint32_t, Act>>& keys) {
                    name_keys(called, keys);
                    return called.tab_keys[0] + " " + called.tab_keys[1] + " " + called.first_back;
                };
                const std::string by_mod = names_of(tab_keys), by_page = names_of(tab_clash),
                                  stock = names_of(menu_keys(read_controls("[Controller]\r\nA = Shift, Enter\r\nB = R, Backspace\r\nMenu = Esc\r\n")));
                const std::vector<std::pair<uint32_t, Act>> no_back{{VK_RETURN, kAccept}, {VK_ESCAPE, kClose}};
                check(quit_back_name(tab_keys, e8.layouts, true) == "R" && quit_back_name(tab_keys, e8.layouts, false) == "Backspace" &&
                          quit_back_name(no_back, e8.layouts, true) == "Right Mouse",
                      "3.10.0: Back's name in Quit's popup: the pause menu's own where a mod has the game's keys; no key for it: the mouse's");
                check(by_mod == "Q E R" && by_page == "PgUp PgDn Q" && stock == "PgUp PgDn R",
                      ("3.10.0: ... their names on the page, and Back's as the game's menus have it (" + by_mod + ", " + by_page + ", " + stock + ")").c_str());

                // The page as that line opens it.
                const auto own_page = [&] {
                    p = Page{};
                    for (const ModRow& m : find_mods(at8, e8)) {
                        if (m.name == "Own Controls")
                            p.mods = {m};
                    }
                    p.layouts = e8.layouts;
                    p.keeps_keys = p.alone = true;
                    p.title = "YOUR KEYS";
                    name_keys(p, tab_keys);
                    open_window(p);
                    t9 += 20.0;
                };
                own_page();
                const auto here = [&] { return mod("Own Controls").rows[static_cast<std::size_t>(p.row)].label; };
                std::string tabs;
                for (const Part& part : parts_of(p.mods[0]))
                    tabs += part.name + "=" + p.mods[0].rows[static_cast<std::size_t>(part.row)].label + "|";
                check(p.mode == kWindow && here() == "Walk forward" && tabs == "On foot=Walk forward|Menus=Yes|Other=Pace|",
                      ("3.10.0: the page: a tab for each heading (" + tabs + ")").c_str());
                L = draw9();
                std::string listed_there;
                for (std::size_t i = 0; i < L.rows.size(); ++i)
                    listed_there += p.mods[0].rows[static_cast<std::size_t>(L.row_first) + i].label + "|";
                check(listed_there == "Walk forward|Run|Hit|Next tool|Wave|" && L.parts.size() == 3 && has9("YOUR KEYS") && has9("ON FOOT") && has9("MENUS") &&
                          has9("OTHER") && has9("Q") && has9("E") && has9("WALK FORWARD") && has9("DEFAULT") && L.row_bar.count == 5,
                      ("3.10.0: ... with its title, its tabs between their keys, and one tab's settings (" + listed_there + ")").c_str());
                check(!has9("INSTALLED MODS") && !has9("Ok") && !has9("Cancel") && !has9("Own Controls") && !has9("SETTINGS") && !has9("INFO") && L.buttons.empty() &&
                          L.mod_rows.empty() && L.switches.empty() && L.info_tab.w == 0.0 && L.settings_tab.w == 0.0 && L.link.w == 0.0,
                      "3.10.0: ... no list of mods, no Info tab, no Ok");
                std::vector<std::pair<Box, int>> foot;
                for (const auto& h : L.hint_boxes) {
                    if (h.first.y > 900.0)
                        foot.push_back(h);
                }
                PageLayout at_foot;
                at_foot.hint_boxes = foot;
                check(hints9(at_foot) == "Up / Down=Move|Enter=Change|Space=Default|Del=No key|R=Back" && L.hint_boxes.size() == foot.size() + 2,
                      ("3.10.0: ... and the hints at its foot (" + hints9(at_foot) + ")").c_str());
                {   // Back's name on the usual page: the game's own hint's where a mod has its keys, else (and in the start menu) as ever
                    std::string named_there;
                    for (const auto& [mods_keys, in_start] : {std::pair<bool, bool>{true, false}, {false, false}, {true, true}}) {
                        Page usual;
                        usual.mods = p.mods;
                        usual.layouts = e8.layouts;
                        usual.keeps_keys = mods_keys;
                        usual.start = in_start;
                        name_keys(usual, tab_keys);
                        std::swap(p, usual);
                        const std::string all = hints9(draw9());
                        std::swap(p, usual);
                        named_there += all.substr(all.find_last_of('|') + 1) + " ";
                    }
                    check(named_there == "R=Back Backspace=Back Backspace=Back ",
                          ("3.10.0: Back's name on the usual page: as in the pause menu, where a mod has the game's keys (" + named_there + ")").c_str());
                }

                // Up and Down stay in the tab, round its ends; LB, RB, PgUp and PgDn go from tab to tab.
                std::string trail = here();
                for (const Act act : {kUp, kDown, kDown, kPartDown, kUp, kDown, kPartDown, kDown, kPartDown, kPartUp, kPartUp, kLeft, kRight}) {
                    page_act(p, act, e8, t9);
                    trail += "|" + here();
                }
                check(trail == "Walk forward|Wave|Walk forward|Run|Yes|Esc leaves|Yes|Pace|Restore default keys|Walk forward|Pace|Yes|Yes|Yes" && !p.on_buttons,
                      ("3.10.0: Up and Down stay in the tab, the tabs' keys go round them (" + trail + ")").c_str());

                // The mouse: a tab, its keys, the tab under it.
                L = draw9();
                click9(L, L.parts[2].first, false, 0.0);
                const std::string by_tab = here();
                L = draw9();
                page_act(p, kDown, e8, t9);
                click9(L, L.parts[2].first, false, 0.0);
                const std::string same_tab = here();
                click9(L, L.hint_boxes[L.hint_boxes.size() - 1].first.y < 200.0 ? L.hint_boxes.back().first : L.hint_boxes[0].first, false, 0.0);
                const auto on_top = [&](int act) {   // the key box beside the tabs that does `act`
                    for (const auto& [b, does] : L.hint_boxes) {
                        if (does == act && b.y < 200.0)
                            return b;
                    }
                    return Box{};
                };
                p.row = parts_of(p.mods[0])[2].row;
                L = draw9();
                click9(L, on_top(kPartDown), false, 0.0);
                const std::string on = here();
                click9(L, on_top(kPartUp), false, 0.0);
                check(by_tab == "Pace" && same_tab == "Restore default keys" && on == "Walk forward" && here() == "Pace",
                      ("3.10.0: a click on a tab, and on the keys beside them (" + by_tab + ", " + same_tab + ", " + on + ", " + here() + ")").c_str());
                L = draw9();
                const auto over = [&](const Box& b) {
                    page_hover(p, L, b.x + b.w / 2, b.y + b.h / 2);
                    return p.part_hover;
                };
                const int over_first = over(L.parts[0].first), over_row = over(L.rows[1]);
                p.row = row_index(p.mods[0], L"walk");
                page_act(p, kAccept, e8, t9);
                const int while_waiting = over(L.parts[0].first);
                page_act(p, kBack, e8, t9);
                check(over_first == 0 && over_row == -1 && while_waiting == -1 && !p.close, "3.10.0: the tab under the mouse, not while it waits for a key");

                // Saved by itself, a moment after the last change.
                own_page();
                const std::string before = its_text;
                const auto saves = [&](double after, bool at_once = false) { return save_itself(p, e8, t9 + after, at_once); };
                const bool nothing_yet = !saves(0.0) && !saves(5.0, true) && file_text(own_ini) == before;
                press9(L"walk", 'T');
                const bool not_at_once = !saves(0.0) && !saves(0.3) && file_text(own_ini) == before;
                const bool then_saved = saves(0.45);
                std::string want = its_text;
                want.replace(want.find("walk=W"), 6, "walk=T");
                check(nothing_yet && not_at_once && then_saved && file_text(own_ini) == want && !settings_changed(p.mods[0]) && !saves(9.0) &&
                          p.status == "Walk forward is now T." && !p.close && p.mode == kWindow,
                      ("3.10.0: a change is saved by itself, a moment later (" + p.status + ")").c_str());
                press9(L"walk", 'K');
                saves(0.0);
                press9(L"walk", 'T');
                check(!saves(0.1) && !saves(5.0, true) && file_text(own_ini) == want, "3.10.0: ... changed back before that: nothing to save");
                p.row = row_index(p.mods[0], L"pace");
                bool early = false;
                for (int i = 0; i < 20; ++i) {   // held: a step every tenth of a second
                    page_act(p, kRight, e8, t9 + 0.1 * i);
                    early = saves(0.1 * i) || early;
                }
                const std::wstring pace = text9(L"pace");
                check(!early && saves(1.9 + 0.41) && file_text(own_ini).find("pace=" + utf8(pace) + "\r\n") != std::string::npos && pace != L"1.43",
                      ("3.10.0: ... a number held on: saved once, when it stands (" + utf8(pace) + ")").c_str());
                t9 += 10.0;
                press9(L"run", 'J');
                page_act(p, kBack, e8, t9 + 0.1);
                check(p.close && p.mode == kWindow && !p.on_buttons && saves(0.1, true) && file_text(own_ini).find("run=J\r\n") != std::string::npos &&
                          pending_of(p).empty(),
                      "3.10.0: Back closes the page without a question: what isn't saved yet is, at once");

                // It can't be saved: said, tried again every few seconds.
                own_page();
                {
                    const auto write_before = e8.write;
                    int tries = 0;
                    e8.write = [&tries](const std::wstring&, const std::string&, std::string* error) {
                        ++tries;
                        if (error)
                            *error = "in use";
                        return false;
                    };
                    press9(L"run", 'H');
                    const std::string stays = file_text(own_ini);
                    saves(0.0);
                    const bool failed = !saves(0.5) && p.status.rfind("Couldn't save ", 0) == 0 && p.status.find("It is tried again.") != std::string::npos;
                    const int after_first = tries;
                    const bool waits_a_while = !saves(1.0) && !saves(3.0) && tries == after_first;
                    saves(3.6);
                    const int after_second = tries;
                    const std::string words = p.status;
                    e8.write = write_before;
                    const bool untouched = file_text(own_ini) == stays && settings_changed(p.mods[0]);
                    const bool at_last = saves(6.7) && p.status == "Saved." && file_text(own_ini).find("run=H\r\n") != std::string::npos;
                    check(failed && after_first > 0 && waits_a_while && after_second > after_first && untouched && at_last,
                          ("3.10.0: a save that fails: the page says so and tries again (" + words + ")").c_str());
                    e8.write = [](const std::wstring&, const std::string&, std::string*) { return false; };
                    press9(L"run", 'U');
                    p.close = true;
                    check(!saves(0.0, true) && pending_of(p).size() == 1, "3.10.0: ... still not when it closes: kept for the next time");
                    e8.write = write_before;
                }

                restore();

                // A double click (or a double Enter) on the line that opens the page is one: the second isn't for what lies there.
                own_page();
                p.opened_at = t9;
                L = draw9();
                const Box on_run = L.rows[1], on_menus = L.parts[1].first;
                click9(L, on_run, false, 0.2);
                const bool no_wait = !p.capture;
                click9(L, on_menus, false, 0.3);
                page_act(p, kAccept, e8, t9 + 0.45);
                const bool nothing_done = no_wait && !p.capture && here() == "Walk forward" && !settings_changed(p.mods[0]) && p.status.empty();
                page_act(p, kDown, e8, t9 + 0.45);
                const std::string moves = here();
                click9(L, on_menus, false, 0.55);
                const std::string later_on = here();
                page_act(p, kAccept, e8, t9 + 0.6);
                check(nothing_done && moves == "Run" && later_on == "Yes" && p.capture,
                      ("3.10.0: a double click on its line only opens it (" + moves + ", " + later_on + ")").c_str());
                fresh9();
                close_window(p, true);
                p.opened_at = t9;
                L = draw9();
                const Box its_switch = L.switches[static_cast<std::size_t>(p.mod - L.mod_first)];
                const bool was_on = mod("Own Controls").want_on;
                click9(L, its_switch, false, 0.2);
                const bool left_alone = mod("Own Controls").want_on == was_on;
                click9(L, its_switch, false, 0.6);
                check(left_alone && mod("Own Controls").want_on != was_on, "3.10.0: ... nor does one on Mods");

                // A tab's key, and the mouse still where it was: the highlight stays in the new tab.
                own_page();
                L = draw9();
                page_act(p, kPartDown, e8, t9);
                page_hover(p, L, L.rows[2].x + 5.0, L.rows[2].y + 5.0);
                const std::string in_new = here();
                click9(L, L.rows[2], false, 0.0);
                check(in_new == "Yes" && here() == "Yes" && !p.capture, ("3.10.0: a tab's key with the mouse on a row of the old one (" + in_new + ")").c_str());

                // A key without a line in the file gets one: the highlight goes along. No save while the page waits for a key.
                {
                    std::string shorter = its_text;
                    shorter.erase(shorter.find("run=Shift\r\n"), 11);
                    write_file(own_ini, shorter);
                    own_page();
                    const int before_at = row_index(p.mods[0], L"run");
                    press9(L"run", 'J');
                    const bool on_it = here() == "Run";
                    p.row = row_index(p.mods[0], L"run");
                    page_act(p, kAccept, e8, t9 + 0.1);
                    const bool held_back = p.capture && !saves(0.0) && !saves(5.0) && p.capture && file_text(own_ini) == shorter;
                    p.capture = false;
                    const bool saved_then = saves(5.1);
                    const int after_at = row_index(p.mods[0], L"run");
                    check(on_it && held_back && saved_then && file_text(own_ini).find("run=J\r\n") != std::string::npos && here() == "Run" && p.row == after_at,
                          ("3.10.0: a key that gets its line: the highlight stays on it; nothing is saved while it waits for a key (row " +
                           std::to_string(before_at) + ", then " + std::to_string(after_at) + ")").c_str());
                    // ... and with others under it: the rows between move, it doesn't.
                    write_file(own_ini, shorter);
                    own_page();
                    press9(L"run", 'J');
                    p.row = row_index(p.mods[0], L"pace");
                    page_act(p, kRight, e8, t9);
                    const bool saved_too = !saves(0.0) && saves(0.5);
                    check(saved_too && here() == "Pace" && p.row == row_index(p.mods[0], L"pace"), "3.10.0: ... nor does it leave another setting");
                }
                restore();

                // What Mods kept and the mod's own page saved since: the newer change counts, the others are still there.
                {
                    fresh9();
                    press9(L"walk", 'H');
                    press9(L"run", 'J');
                    std::vector<Pending> kept = pending_of(p);
                    own_page();
                    press9(L"walk", 'T');
                    const std::optional<std::string> was = p.mods[0].disk;
                    const bool saved_one = saves(0.0, true);
                    for (Pending& k : kept)
                        follow_save(k, p.mods[0], was, e8);
                    const std::string noted = kept.size() == 1 && kept[0].edits.size() == 1 ? kept[0].edits[0] : std::string("?");
                    const std::string left = kept.size() == 1 && kept[0].draft ? *kept[0].draft : std::string();
                    check(saved_one && noted == "run=J" && left.find("walk=T\r\n") != std::string::npos && left.find("run=J\r\n") != std::string::npos &&
                              kept[0].disk == p.mods[0].disk,
                          ("3.10.0: the same setting changed on both pages: the newer change counts (" + noted + ")").c_str());
                    press9(L"run", 'K');
                    const std::optional<std::string> then = p.mods[0].disk;
                    const bool saved_two = saves(0.0, true);
                    for (Pending& k : kept)
                        follow_save(k, p.mods[0], then, e8);
                    check(saved_two && kept.size() == 1 && !kept[0].draft && kept[0].edits.empty(), "3.10.0: ... nothing left of what was kept");
                }
                restore();

                // All keys back to their defaults, and Undo changes: a second press, not a double click.
                own_page();
                const auto at_end = [&](Row::Kind kind) {
                    for (std::size_t i = 0; i < p.mods[0].rows.size(); ++i) {
                        if (p.mods[0].rows[i].kind == kind)
                            p.row = static_cast<int>(i);
                    }
                    return p.mods[0].rows[static_cast<std::size_t>(p.row)].kind == kind;
                };
                const auto enter = [&](double after) {
                    page_act(p, kAccept, e8, t9 + after);
                    return settings_changed(p.mods[0]);
                };
                const bool there = at_end(Row::kDefaults);
                const bool first_press = enter(0.0), doubled = enter(0.2);
                const std::string asks = p.status;
                page_act(p, kUp, e8, t9 + 0.5);
                page_act(p, kDown, e8, t9 + 0.6);
                const bool moved_away = enter(1.0), too_late = enter(8.0), again = enter(8.5);
                check(there && !first_press && !doubled && asks.rfind("Press it once more: ", 0) == 0 && !moved_away && !too_late && again && text9(L"run") == L"Shift",
                      ("3.10.0: Restore default keys asks for a second press (" + asks + ")").c_str());
                saves(9.0);
                saves(9.5);
                const bool can_undo = at_end(Row::kUndo);
                const std::string stood = file_text(own_ini);
                const bool undo_first = enter(20.0), undo_second = enter(20.5);
                const std::string undone = p.status;
                saves(21.0);
                saves(21.5);
                check(can_undo && !undo_first && undo_second && file_text(own_ini) != stood && undone == "Everything here is as it was before the first change.",
                      ("3.10.0: ... Undo changes too (" + undone + ")").c_str());
                {
                    fresh9();
                    p.row = row_index(mod("Own Controls"), L"walk");
                    press9(L"walk", 'M');
                    at_end(Row::kDefaults);
                    for (std::size_t i = 0; i < mod("Own Controls").rows.size(); ++i) {
                        if (mod("Own Controls").rows[i].kind == Row::kDefaults)
                            p.row = static_cast<int>(i);
                    }
                    page_act(p, kAccept, e8, t9);
                    check(text9(L"walk") == L"W" && !save_itself(p, e8, t9 + 9.0, true) && settings_changed(mod("Own Controls")),
                          "3.10.0: on the usual page one press does it, and nothing is saved by itself");
                }
                restore();

                // A tab with more settings than fit: the wheel, the scrollbar and the highlight stay in it.
                std::string many = its_info, many_lines;
                for (int i = 0; i < 100; ++i) {
                    const std::string id = "act_" + std::to_string(i);
                    many += key9(id.c_str(), ("Act " + std::to_string(i)).c_str(), "K");
                    many_lines += (i % 25 == 0 ? "[Part " + std::to_string(i / 25) + "]\r\n" : std::string()) + id + "=K\r\n";
                }
                write_file(own + L"\\modsettings.ini", many);
                write_file(own_ini, many_lines);
                own_page();
                page_act(p, kPartDown, e8, t9);   // Part 1: its 25
                const auto span = shown_span(p, p.mods[0]);
                L = draw9();
                const bool begins = here() == "Act 25" && span.to - span.from == 25 && L.row_first == span.from && L.row_bar.count == 25 && L.rows.size() == 13;
                std::string out_of_it;
                const auto stays_in = [&](const char* what) {
                    L = draw9();
                    if (p.row < span.from || p.row >= span.to || L.row_first < span.from || L.row_first + static_cast<int>(L.rows.size()) > span.to)
                        out_of_it += std::string(" ") + what;
                };
                for (int i = 0; i < 12; ++i) {
                    page_wheel(p, L, -1, false, 0.0, 0.0);
                    stays_in("wheel down");
                }
                const bool at_bottom = L.row_first == span.to - 13;
                for (int i = 0; i < 12; ++i) {
                    page_wheel(p, L, 1, false, 0.0, 0.0);
                    stays_in("wheel up");
                }
                const bool at_top = L.row_first == span.from;
                const ScrollBar bar = L.row_bar;
                page_click(p, L, bar.grab.x + bar.grab.w / 2, bar.grab.y + bar.grab.h - 1.0, false, e8, t9);
                stays_in("the bar's end");
                const bool dragged = L.row_first == span.to - 13;
                page_drag(p, L, bar.grab.y);
                stays_in("the bar's top");
                const bool dragged_up = L.row_first == span.from;
                p.drag = kNoBar;
                p.row = span.from;
                p.row_fit = -1;
                page_act(p, kUp, e8, t9);
                stays_in("up, round its end");
                check(begins && at_bottom && at_top && dragged && dragged_up && here() == "Act 49" && L.row_first == span.to - 13 && out_of_it.empty(),
                      ("3.10.0: a long tab: the wheel, its scrollbar and the highlight stay in it (" + here() + out_of_it + ")").c_str());

                // Many tabs, long ones: smaller, then those before the shown one go; never past the edge.
                std::string long_lines;
                for (int i = 0; i < 100; ++i)
                    long_lines += (i % 5 == 0 ? "[A heading with many words " + std::to_string(i / 5) + "]\r\n" : std::string()) + "act_" + std::to_string(i) + "=K\r\n";
                write_file(own_ini, long_lines);
                own_page();
                const int tab_count = static_cast<int>(parts_of(p.mods[0]).size());
                std::string bad_tabs;
                for (int i = 0; i < tab_count; ++i) {
                    L = draw9();
                    bool shown_there = false;
                    double end = 0.0;
                    for (const auto& [b, part] : L.parts) {
                        shown_there = shown_there || part == i;
                        end = std::max(end, b.x + b.w);
                    }
                    if (!shown_there || end > 1886.0 || on_top(kPartDown).x + on_top(kPartDown).w > 1887.0 || on_top(kPartDown).x < end)
                        bad_tabs += " " + std::to_string(i);
                    page_act(p, kPartDown, e8, t9);
                }
                check(tab_count == 20 && bad_tabs.empty(), ("3.10.0: more tabs than fit: the one shown is always there (" + std::to_string(tab_count) + bad_tabs + ")").c_str());

                // No heading, or one: no tabs, no keys beside them.
                write_file(own + L"\\modsettings.ini", "[mod]\r\nname=Own Controls\r\nfile=OwnControls.ini\r\nkeys=all\r\n" + key9("walk", "Walk forward", "W") +
                                                           key9("run", "Run", "Shift"));
                write_file(own_ini, "walk=W\r\nrun=Shift\r\n");
                own_page();
                L = draw9();
                const std::string only = here();
                page_act(p, kPartDown, e8, t9);
                check(L.parts.empty() && on_top(kPartDown).w == 0.0 && !has9("GENERAL") && L.rows.size() == p.mods[0].rows.size() && !only.empty(),
                      "3.10.0: a mod without headings: its settings, no tabs");
                write_file(own_ini, "[On foot]\r\nwalk=W\r\nrun=Shift\r\n");
                own_page();
                L = draw9();
                check((L.parts.empty() || L.parts.size() == 2) && has9("ON FOOT"), "3.10.0: one heading: its name stands there");

                // What it says of a setting, and when a change counts.
                {
                    ModRow m;
                    Row r;
                    r.kind = Row::kKey;
                    r.label = "Jump";
                    const std::string at_foot_words = saves_words(nullptr);
                    r.takes = Takes::kAtStart;
                    const std::string later = saves_words(&r);
                    check(at_foot_words == "Changes are saved automatically." && later.rfind(at_foot_words + " ", 0) == 0 && later.back() == '.',
                          ("3.10.0: at the foot: saved by itself, and when a change takes effect (" + later + ")").c_str());
                }
                restore();
                write_file(own + L"\\modsettings.ini", own_info);
                write_file(own_ini, own_text);
            }
            e8.vise_keys = vise_before;
            for (const std::wstring& f : {own_ini, own + L"\\modsettings.ini", mods8 + L"\\OwnControls.dll"})
                DeleteFileW(f.c_str());
            RemoveDirectoryW(own.c_str());
        }
        build_fixture();
    }

    // --- Street Scene: its settings here once its phone app is gone ---
    const std::string street_kept =
        "{\"set_accept\":3,\"set_cops\":2,\"set_rivals\":2,\"set_rubber\":false,\"set_sound\":4,\"set_spots\":3}";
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
        check(street_payload(street_kept) == "{\"spots\":3,\"rivals\":2,\"accept\":3,\"cops\":2,\"rubber\":false,\"sound\":4}",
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
            check(sm.street && lower(sm.file) == lower(st_json) && sm.running && sm.watched &&
                      row_named(sm, L"set_spots")->takes == Takes::kOnResume && sm.problem.empty() && sm.note.empty(),
                  "Street Scene without its phone app: its settings are here, in its storage file");
            std::string labels;
            for (const Row& r : sm.rows)
                labels += (labels.empty() ? "" : "|") + r.label + (r.kind == Row::kHeading ? "#" : "") +
                          (r.text.empty() ? "" : "=" + utf8(r.text));
            std::printf("  street scene: %s\n", labels.c_str());
            check(labels == "Street Rep#|Rep=Rookie  (120)|Next=Street at 200|Race Spots#|"
                            "Race Spots=Normal|Rivals=Up to 2|Racing#|Drivers Accept=Often|Cops=Low|"
                            "Rubber Banding=0|Sounds=Loud|How To Race#|Honk Races|Race Spots|Car Meets",
                  "Street Scene's rows: its rep, its settings as the file has them, how to race (Call for a Race is "
                  "a phone tile since 3.3.0)");
            check(row_index(sm, L"call") < 0, "no Call for a Race row");
            check(mod_words(sm) == "Enter or a click opens its settings.", "the list says what opens its settings");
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
                      "{\"set_accept\":3,\"set_cops\":2,\"set_rivals\":2,\"set_rubber\":false,\"set_sound\":4,\"set_spots\":4}" &&
                  read_file(st_json).value_or("") == street_kept && sent.empty() && sp.status == "Race Spots is now Often.",
              "Race Spots to Often: kept by the page, nothing sent yet");
        check(restart_words(sp) == "No game restart is needed for the change." &&
                  leave_words(kLeaveOk, false, waits_of(sp)) ==
                      "Saves the changes and goes back to the pause menu. They take effect when you're back in the game.",
              "3.7.2: Street Scene takes its settings as the game goes on: no restart");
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
                              "{\"set_accept\":3,\"set_cops\":2,\"set_rivals\":2,\"set_rubber\":true,\"set_sound\":4,\"set_spots\":4}" &&
                  sent.size() == 1 && sent[0].first == "street_race:settings" &&
                  sent[0].second == "{\"spots\":4,\"rivals\":2,\"accept\":3,\"cops\":2,\"rubber\":true,\"sound\":4}",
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

    // 3.5.0: no "1 / 13" under the list in the game's look either: with more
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
    // looks: with more settings than fit (the Editor's, made longer), that place looks the same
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
        check(unread && unread->why.find("hasn't been running long enough") != std::string::npos,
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
        check(quit_buttons(q) == std::vector<QuitButton>{kButtonSave, kButtonQuitUnsaved, kButtonCancel} && q.button == 0,
              "3.6.0: Save & Quit: the question always has Quit without saving between Save & Quit (lit) and Cancel");
        check(std::string(quit_button_label(kButtonQuitUnsaved)) == "Quit without saving" &&
                  quit_button_words(q, kButtonQuitUnsaved) == "Closes the game now: anything since your last save is lost.",
              "3.6.0: Save & Quit: Quit without saving says what is lost");
        check(quit_act(q, kRight) == kQuitStay && q.button == 1, "Save & Quit: Right goes to Quit without saving");
        check(quit_act(q, kAccept) == kQuitGoUnsaved, "3.6.0: Save & Quit: A on Quit without saving quits without saving");
        check(quit_act(q, kBack) == kQuitGoBack && quit_act(q, kClose) == kQuitGoBack,
              "3.6.0: Save & Quit: B and Menu go back from Quit without saving too");
        check(quit_act(q, kRight) == kQuitStay && q.button == 2, "Save & Quit: Right again, to Cancel");
        check(quit_act(q, kRight) == kQuitStay && q.button == 0, "Save & Quit: Right once more, back to Save & Quit");
        check(quit_act(q, kLeft) == kQuitStay && q.button == 2, "Save & Quit: Left from Save & Quit, round to Cancel");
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
                  quit_button_words(q, kButtonQuitAnyway) == "Closes the game now. The game will not be saved.",
              "Save & Quit: can't save: Ok and Quit anyway, which says the game will not be saved");
        q.stage = kQuitAsk;
        q.tried = true;
        q.tried_why = "The game didn't take the save.";
        q.button = 0;
        check(quit_buttons(q) == std::vector<QuitButton>{kButtonSave, kButtonQuitUnsaved, kButtonCancel},
              "Save & Quit: after a try that didn't save: the same three buttons");
        check(quit_act(q, kRight) == kQuitStay && q.button == 1 && quit_act(q, kAccept) == kQuitGoUnsaved,
              "Save & Quit: ... Right, A: Quit without saving");
        check(quit_act(q, kRight) == kQuitStay && q.button == 2 && quit_act(q, kAccept) == kQuitGoBack,
              "Save & Quit: ... Right again, A: Cancel");
        check(quit_act(q, kRight) == kQuitStay && q.button == 0 && quit_act(q, kAccept) == kQuitGoSave,
              "Save & Quit: ... round to Save & Quit, A: it tries again");
        check(quit_act(q, kLeft) == kQuitStay && q.button == 2, "Save & Quit: ... Left from Save & Quit, round to Cancel");
        q.tried = false;
        q.button = 5;
        check(quit_act(q, kAccept) == kQuitGoBack && q.button == 2,
              "Save & Quit: a highlight past the buttons is the last one, Cancel");
        q.stage = kQuitQuitting;
        q.button = 0;
        check(quit_buttons(q).empty() && quit_act(q, kAccept) == kQuitStay && quit_act(q, kBack) == kQuitStay &&
                  quit_act(q, kClose) == kQuitStay,
              "Save & Quit: closing the game without saving: no buttons, nothing goes back");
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

        // 3.7.0: the row is named Quit, and Quit without saving can ignore this run's autosaves.
        check(std::string(kQuitLabel) == "Quit" && std::string(quit_button_label(kButtonSave)) == "Save & Quit",
              "3.7.0: the pause menu's row is named Quit; its popup's button that saves is Save & Quit");
        {
            QuitPopup i;
            i.stage = kQuitAsk;
            check(!i.ignore && i.unsaved_does == "Closes the game now: anything since your last save is lost." &&
                      i.closing == "The game will not be saved.",
                  "3.7.0: Quit: nothing known of the saves: 3.6.0's words");
            i.ignore = true;
            check(quit_buttons(i) == std::vector<QuitButton>{kButtonSave, kButtonQuitUnsaved, kButtonCancel},
                  "3.7.0: Quit: autosaves to ignore: the question has the same buttons");
            i.tried = true;
            check(quit_buttons(i) == std::vector<QuitButton>{kButtonSave, kButtonQuitAnyway, kButtonQuitUnsaved},
                  "3.7.0: Quit: ... after a try that didn't save: Save & Quit, Quit anyway, Quit without saving");
            i.button = 1;
            check(quit_act(i, kAccept) == kQuitGoQuit, "3.7.0: Quit: ... A on Quit anyway: the last autosave stays");
            i.button = 2;
            check(quit_act(i, kAccept) == kQuitGoUnsaved, "3.7.0: Quit: ... A on Quit without saving: they are ignored");
            check(quit_act(i, kBack) == kQuitGoBack && quit_act(i, kClose) == kQuitGoBack,
                  "3.7.0: Quit: ... B and Menu go back");
            i.stage = kQuitRefused;
            i.tried = false;
            i.button = 0;
            check(quit_buttons(i) == std::vector<QuitButton>{kButtonOk, kButtonQuitAnyway, kButtonQuitUnsaved},
                  "3.7.0: Quit: can't save, autosaves to ignore: Ok, Quit anyway, Quit without saving");
            check(quit_act(i, kRight) == kQuitStay && i.button == 1 && quit_act(i, kAccept) == kQuitGoQuit &&
                      quit_act(i, kRight) == kQuitStay && i.button == 2 && quit_act(i, kAccept) == kQuitGoUnsaved &&
                      quit_act(i, kRight) == kQuitStay && i.button == 0 && quit_act(i, kAccept) == kQuitGoBack,
                  "3.7.0: Quit: ... Right goes through them, A presses each");
        }
        const auto at_local = [](WORD year, WORD month, WORD day, WORD hour, WORD minute) {
            SYSTEMTIME l{}, u{};
            l.wYear = year;
            l.wMonth = month;
            l.wDay = day;
            l.wHour = hour;
            l.wMinute = minute;
            FILETIME f{};
            TzSpecificLocalTimeToSystemTime(nullptr, &l, &u);
            SystemTimeToFileTime(&u, &f);
            return unix_seconds(f);
        };
        {
            const unsigned long long then = at_local(2026, 12, 23, 3, 40);
            check(when_words(at_local(2026, 12, 23, 0, 5), then) == "today, 00:05" &&
                      when_words(at_local(2026, 12, 22, 20, 15), then) == "yesterday, 20:15" &&
                      when_words(at_local(2026, 12, 22, 0, 1), then) == "yesterday, 00:01" &&
                      when_words(at_local(2026, 12, 21, 23, 59), then) == "21 Dec, 23:59" &&
                      when_words(at_local(2025, 11, 30, 10, 0), then) == "30 Nov 2025",
                  "3.7.0: when a save was made: today, yesterday, a day this year, a day of another year");
            check(when_words(at_local(2026, 12, 31, 23, 50), at_local(2027, 1, 1, 0, 10)) == "yesterday, 23:50" &&
                      when_words(at_local(2026, 3, 29, 22, 0), at_local(2026, 3, 30, 0, 30)) == "yesterday, 22:00" &&
                      when_words(at_local(2026, 3, 28, 23, 40), at_local(2026, 3, 30, 0, 30)) == "28 Mar, 23:40" &&
                      when_words(at_local(2026, 10, 25, 0, 10), at_local(2026, 10, 25, 23, 50)) == "today, 00:10",
                  "3.7.0: ... across the new year and the days the clocks change");
        }


        check(vodka_menu_key({}) == VK_ESCAPE, "Save & Quit: no bindings.ini read: VODKA's Menu is Esc");
        check(vodka_menu_key(read_controls("[Controller]\r\nMenu = Esc\r\nB = R, Backspace\r\n")) == VK_ESCAPE,
              "Save & Quit: bindings.ini's Menu = Esc");
        check(vodka_menu_key(read_controls("[Controller]\r\nMenu = F2\r\n")) == VK_F2, "Save & Quit: Menu moved to F2");
        check(vodka_menu_key(read_controls("[Controller]\r\nB = R, Backspace\r\n")) == 0,
              "Save & Quit: bindings.ini without a Menu key: none to press");

        check(version_of(L"v1211") == 1211 && version_of(L"V7") == 7 && version_of(L"v") == 0 &&
                  version_of(L"x12") == 0 && version_of(L"v12a") == 0 && version_of(L"v99999999999") == 0,
              "Save & Quit: version folders by name");

        // A saves folder as VODKA keeps it, in a data folder of the test's own.
        const std::wstring data = root + L"\\quitdata";
        const std::wstring saves = data + L"\\7952987A\\saves";
        const std::wstring user_box = saves + L"\\0009000000000001\\00000000-0000-0000-0000-00007952987a";
        const std::wstring other_box = saves + L"\\1\\0009000000000001\\00000000-0000-0000-0000-00007952987a";
        for (const std::wstring& f :
             {data, data + L"\\7952987A", saves, saves + L"\\0009000000000001", user_box, user_box + L"\\SARC0015~f3ad35e1a05a7da0",
              user_box + L"\\SARC0015~f3ad35e1a05a7da0\\v1211", user_box + L"\\SARC0000~f3a9b4e1a0576c96",
              user_box + L"\\SARC0000~f3a9b4e1a0576c96\\v7", saves + L"\\1", saves + L"\\1\\0009000000000001", other_box,
              other_box + L"\\SARC0015~f3ad35e1a05a7da0", other_box + L"\\SARC0015~f3ad35e1a05a7da0\\v1",
              data + L"\\achievements"})
            CreateDirectoryW(f.c_str(), nullptr);
        write_file(user_box + L"\\SARC0015~f3ad35e1a05a7da0\\v1211\\data", std::string(300, 'x'));
        write_file(user_box + L"\\SARC0015~f3ad35e1a05a7da0\\v1211\\header", std::string(40, 'h'));
        write_file(user_box + L"\\SARC0000~f3a9b4e1a0576c96\\v7\\data", std::string(500, 'm'));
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
        check(mine && mine->version == 1211 && mine->bytes == 340, "Save & Quit: the autosave's last version and its bytes");
        check(other && other->version == 1 && other->bytes == 10, "Save & Quit: the other user's autosave");
        check(!newer_autosave(before, autosaves(folders)), "Save & Quit: nothing new yet");
        // The game writes a new version and drops the old one.
        CreateDirectoryW((user_box + L"\\SARC0015~f3ad35e1a05a7da0\\v1212").c_str(), nullptr);
        const AutosaveBox* coming = nullptr;
        std::vector<AutosaveBox> after = autosaves(folders);
        coming = newer_autosave(before, after);
        check(coming && coming->version == 1212 && coming->bytes == 0, "Save & Quit: a new version folder, empty so far");
        write_file(user_box + L"\\SARC0015~f3ad35e1a05a7da0\\v1212\\data", std::string(320, 'y'));
        write_file(user_box + L"\\SARC0015~f3ad35e1a05a7da0\\v1212\\header", std::string(40, 'h'));
        remove_folder(user_box + L"\\SARC0015~f3ad35e1a05a7da0\\v1211");
        after = autosaves(folders);
        coming = newer_autosave(before, after);
        check(coming && coming->version == 1212 && coming->bytes == 360 && lower(coming->path) == lower(mine ? mine->path : L""),
              "Save & Quit: the new save, its files in");
        // A manual save doesn't count; a first autosave in a new container does.
        CreateDirectoryW((user_box + L"\\SARC0000~f3a9b4e1a0576c96\\v8").c_str(), nullptr);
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

    // --- Quit without saving ignores the run's autosaves (3.7.0): saves as VODKA keeps them ---
    {
        const std::wstring data = root + L"\\quitsaves", title = data + L"\\7952987A", saves = title + L"\\saves";
        const std::wstring game = saves + L"\\0009000000000001\\00000000-0000-0000-0000-00007952987a";
        const std::wstring autosave = game + L"\\SARC0015~f3ad35e1a05a7da0", by_hand = game + L"\\SARC0000~f3a9b4e1a0576c96";
        const std::wstring home = title + L"\\ManageMods", ignored = home + L"\\ignored autosaves", note = home + L"\\quit.ini";
        const std::wstring at_start = home + L"\\autosave at start", not_back = home + L"\\not put back";
        const std::wstring copy = at_start + L"\\SARC0015~f3ad35e1a05a7da0\\v1239";
        const std::wstring lists = saves + L"\\playthroughs", first = lists + L"\\1 - A Quiet Beginning 12%";
        const std::vector<std::wstring> folders{saves};
        const auto set_date = [](const std::wstring& path, unsigned long long when) {
            const unsigned long long v = when * 10000000ull + 116444736000000000ull + 1234567ull;
            const FILETIME f{static_cast<DWORD>(v & 0xFFFFFFFFull), static_cast<DWORD>(v >> 32)};
            const HANDLE h = CreateFileW(path.c_str(), FILE_WRITE_ATTRIBUTES, 7, nullptr, OPEN_EXISTING, 0, nullptr);
            SetFileTime(h, nullptr, nullptr, &f);
            CloseHandle(h);
        };
        const auto date_of = [](const std::wstring& path) {
            WIN32_FILE_ATTRIBUTE_DATA a{};
            GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &a);
            return (static_cast<unsigned long long>(a.ftLastWriteTime.dwHighDateTime) << 32) | a.ftLastWriteTime.dwLowDateTime;
        };
        // A save: the data, the header (its time and title), the scene, how many, and the manifest with their names.
        const auto put_save = [&](const std::wstring& container, unsigned version, unsigned long long when,
                                  const std::wstring& words, char fill, std::size_t scene = 40) {
            const std::wstring v = container + L"\\v" + std::to_wstring(version);
            make_folders(v);
            std::string header(296, '\0');
            std::memcpy(&header[0x10], &when, 8);
            for (std::size_t i = 0; i < words.size(); ++i) {
                header[0x24 + i * 2] = static_cast<char>(words[i] & 0xFF);
                header[0x25 + i * 2] = static_cast<char>(words[i] >> 8);
            }
            const std::string name = utf8(leaf(container)).substr(0, 8);
            std::string manifest;
            for (const std::string& s : {name, name, std::string("Save Game Data"), std::string("Save Game Header"),
                                         std::string("VISE Street Scene")}) {
                const uint32_t n = static_cast<uint32_t>(s.size());
                manifest.append(reinterpret_cast<const char*>(&n), 4);
                manifest += s;
            }
            write_file(v + L"\\0", std::string(1200 + version % 100, fill));
            write_file(v + L"\\1", header);
            write_file(v + L"\\2", std::string(scene, fill));
            write_file(v + L"\\blobs", std::string("\3\0\0\0", 4));
            write_file(v + L"\\manifest", manifest);
            for (const wchar_t* f : {L"\\0", L"\\1", L"\\2", L"\\blobs", L"\\manifest"})
                set_date(v + f, when);
        };
        // VODKA reading a container: the highest whole version is the save, and the ones below it go (0: none).
        const auto vodka_reads = [&](const std::wstring& container) {
            const unsigned long save = read_story_save(container).version;
            for (const std::wstring& v : subfolders(container)) {
                if (version_of(v) && version_of(v) < save)
                    remove_folder(container + L"\\" + v);
            }
            return save;
        };
        // The game's next autosave: a new version, the last one dropped.
        const auto game_autosaves = [&](unsigned version, unsigned long long when, char fill) {
            put_save(autosave, version, when, L"(Autosave) Side Door", fill);
            vodka_reads(autosave);
        };
        const auto versions = [&] {   // the autosave's, and whatever else is in its folder
            std::vector<std::wstring> out;
            for (const auto& e : list_folder(autosave))
                out.push_back(e.first);
            std::sort(out.begin(), out.end());
            return out;
        };
        const auto in_folder = [&](const std::wstring& folder) {
            std::vector<std::wstring> out = subfolders(folder);
            std::sort(out.begin(), out.end());
            return out;
        };
        const auto ignored_now = [&] { return in_folder(ignored); };
        using Names = std::vector<std::wstring>;
        const unsigned long long clock = unix_now(), started = clock - 3600, before_run = started - 600;
        // The saves as a run starts: one by hand, the autosave, and Start Menu's playthrough.
        const auto fresh = [&] {
            remove_folder(data);
            put_save(by_hand, 8, started - 2 * 86400, L"A Quiet Beginning", 'm');
            put_save(autosave, 1239, before_run, L"(Autosave) A Quiet Beginning", 'a');
            make_folders(first);
            write_file(lists + L"\\playthroughs.ini", "[state]\r\ncurrent=1\r\npicked=1\r\nnext=3\r\nfolders=named\r\n\r\n"
                                                      "[1]\r\nname=Main\r\n[2]\r\nname=Other\r\n");
            write_file(first + L"\\progress.ini", "[progress]\r\npercent=12.12\r\n");
        };
        // The autosave from before the run is the save, as version `n`: whole, its files and their dates as they were.
        const auto is_back = [&](unsigned long n) {
            const std::wstring v = autosave + L"\\v" + std::to_wstring(n);
            const StorySave s = read_story_save(autosave);
            return s.version == n && s.when == before_run && s.title == "(Autosave) A Quiet Beginning" &&
                   list_folder(v).size() == 5 && file_text(v + L"\\0") == std::string(1239, 'a') &&
                   file_text(v + L"\\2") == std::string(40, 'a') && file_text(v + L"\\blobs") == std::string("\3\0\0\0", 4) &&
                   date_of(v + L"\\manifest") == before_run * 10000000ull + 116444736000000000ull + 1234567ull &&
                   !path_exists(autosave + L"\\ManageMods");
        };
        const auto half = [&] { return file_text(first + L"\\progress.ini") == "[progress]\r\npercent=12.12\r\n"; };
        const auto more = [&] { write_file(first + L"\\progress.ini", "[progress]\r\npercent=51.30\r\n"); };
        const std::string was = when_words(before_run, clock);
        std::string log;
        bool failed = false;

        fresh();
        const StorySave read = read_story_save(autosave);
        check(read.version == 1239 && read.when == before_run && read.title == "(Autosave) A Quiet Beginning" &&
                  save_words(read, clock) == "SARC0015~f3ad35e1a05a7da0 v1239 (" + was + ")",
              "3.7.0: a story save as VODKA keeps it: its version, when it was made, its title");
        make_folders(autosave + L"\\v1250");                                        // empty
        make_folders(autosave + L"\\v1251.new");                                    // half written
        put_save(autosave, 1252, clock, L"(Autosave) Side Door", 'x');              // its manifest cut
        write_file(autosave + L"\\v1252\\manifest", file_text(autosave + L"\\v1252\\manifest").substr(0, 50));
        put_save(autosave, 1253, clock, L"(Autosave) Side Door", 'x');              // a file gone
        DeleteFileW((autosave + L"\\v1253\\2").c_str());
        put_save(autosave, 1254, clock, L"(Autosave) Side Door", 'x');              // its manifest cut between two names
        write_file(autosave + L"\\v1254\\manifest", file_text(autosave + L"\\v1254\\manifest").substr(0, 62));
        check(read_story_save(autosave).version == 1239, "3.7.0: ... a version that isn't whole isn't one, by VODKA's own rules");
        DeleteFileW((autosave + L"\\v1254\\blobs").c_str());
        check(read_story_save(autosave).version == 1254, "3.7.0: ... (without its count, as VODKA once wrote them, that one is)");
        check(autosave_name(L"SARC0015~f3ad35e1a05a7da0") && autosave_name(L"sarc0015") && !autosave_name(L"SARC0014~a") &&
                  !autosave_name(L"SARC00150~a") && !autosave_name(L"SARC0000~f3a9b4e1a0576c96") &&
                  !autosave_name(L"SARC0015~f3ad35e1a05a7da0.gone"),
              "3.7.0: the autosave's container by its name");
        check(container_name(kAutosave) && container_name(L"Player~333dc56ddffd8ea0") && !container_name(L"SARC0015") &&
                  !container_name(L"SARC0015~f3ad35e1a05a7da") && !container_name(L"SARC0015~f3ad35e1a05a7dag") &&
                  !container_name(L"SARC0015~f3ad35e1a05a7da0.gone") && !container_name(L""),
              "3.7.0: VODKA's containers by their names, not the ones it has deleted");
        fresh();
        const std::wstring other = data + L"\\4D5307E6\\saves";   // another title's, listed first, with an autosave too
        put_save(other + L"\\0009000000000001\\00000000-0000-0000-0000-00004d5307e6\\SARC0015~f3ad35e1a05a7da0", 9, clock,
                 L"(Autosave) Elsewhere", 'e');
        check(lower(game_saves_folder({other, saves})) == lower(game) && game_saves_folder({other}).empty() &&
                  game_saves_folder({}).empty() && lower(our_folder(game)) == lower(home),
              "3.7.0: the game's own saves folder among the titles'");
        make_folders(game + L"\\SARC0003~f3a9b7e1a0577baf.gone\\v1");
        check(story_saves(game).size() == 2 && autosave_of(story_saves(game)).version == 1239,
              "3.7.0: its saves, and the autosave among them; not one VODKA has deleted");
        check(current_playthrough(saves) == 1 && lower(playthrough_progress(saves, 1)) == lower(first + L"\\progress.ini") &&
                  playthrough_progress(saves, 2).empty() && playthrough_progress(saves, 0).empty(),
              "3.7.0: Start Menu's current playthrough and its story %");
        make_folders(lists + L"\\1");
        check(playthrough_progress(saves, 1).empty(), "3.7.0: ... two folders with its number: none is taken");
        {
            const std::wstring a = data + L"\\a", b = data + L"\\b";
            write_file(a + L"\\0", "one");   // (no folder yet: nothing)
            make_folders(a);
            check(files_mark(a) == 0 && files_mark(b) == 0, "3.7.0: what is in a version: nothing there: 0");
            write_file(a + L"\\0", "one");
            write_file(a + L"\\1", "");
            std::string why;
            const bool copied = copy_files(a, b, true, why);
            const unsigned long long mark = files_mark(a);
            const bool like = files_mark(b) == mark && mark != 0;
            write_file(b + L"\\0", "onf");
            const bool other_byte = files_mark(b) != mark;
            write_file(b + L"\\0", "one");
            MoveFileExW((b + L"\\1").c_str(), (b + L"\\2").c_str(), 0);
            const bool other_name = files_mark(b) != mark;
            std::string again;
            check(copied && like && other_byte && other_name && !copy_files(a, b, true, again) &&
                      again == "a file of it couldn't be copied (Windows error 80)" && !copy_files(a + L"\\c", b, true, again) &&
                      again == "it isn't there, or can't be read",
                  "3.7.0: ... the same for a copy, another for one byte or name; a copy never writes over a file");
        }

        // As the run starts.
        fresh();
        check(finish_quit(folders, failed).empty() && !failed, "3.7.0: no Quit without saving before: nothing to finish");
        const RunStart start = look_at_start(folders, started);
        check(start.why.empty() && start.autosave.version == 1239 && start.autosave.when == before_run &&
                  start.playthrough == 1 && start.progress == "[progress]\r\npercent=12.12\r\n" &&
                  lower(start.game) == lower(game) && lower(start.home) == lower(home),
              "3.7.0: as the run starts: the autosave there is, the playthrough and its %");
        check(file_text(copy + L"\\0") == std::string(1239, 'a') && list_folder(copy).size() == 5 &&
                  date_of(copy + L"\\manifest") == date_of(autosave + L"\\v1239\\manifest") && start.mark == files_mark(copy) &&
                  start.mark && is_back(1239) && versions() == Names{L"v1239"},
              "3.7.0: ... it is copied, its files' dates too, and stays where it is");

        // No autosave yet in this run.
        RunNow run = look_now(start, started);
        QuitPopup said;
        said.stage = kQuitAsk;
        say_saves(said, run, clock);
        check(run.why.empty() && run.known && !run.made && run.back.version == 1239 && !said.ignore &&
                  said.unsaved_does == "Closes the game now: back to your save from " + was + "." && said.anyway_does.empty() && said.closing == "The game will not be saved.",
              "3.7.0: no autosave in this run yet: the popup says which save you go back to");
        check(ignore_this_run(start, started, log) == kIgnoredNow && log == "the game made no autosave in this run" && is_back(1239) &&
                  versions() == Names{L"v1239"} && ignored_now().empty() && ini_value(file_text(note), "done") == "1",
              "3.7.0: ... Quit without saving: nothing to ignore, nothing changed, noted");
        game_autosaves(1240, unix_now() + 1, 'z');
        std::string finished = finish_quit(folders, failed);
        check(!failed && finished.find("Quit without saving, last time: the game made one more autosave while it closed; that run's "
                                       "autosaves are ignored: the last one, SARC0015~f3ad35e1a05a7da0 v1240 (") == 0 &&
                  is_back(1241) && ignored_now().size() == 1 && !path_exists(note),
              "3.7.0: ... the run's first one made as the game closed is ignored at the next start");

        // The game autosaves, twice.
        fresh();
        const RunStart s1 = look_at_start(folders, started);
        game_autosaves(1240, clock - 200, 'b');
        game_autosaves(1241, clock - 120, 'c');
        more();
        const std::string last_at = when_words(clock - 120, clock);
        run = look_now(s1, started);
        say_saves(said, run, clock);
        check(run.why.empty() && run.known && run.made && run.last.version == 1241 && run.back.version == 1239 && !run.by_hand &&
                  said.ignore &&
                  quit_button_words(said, kButtonQuitUnsaved) ==
                      "Ignores this run's autosaves: back to your save from " + was + "." &&
                  quit_button_words(said, kButtonQuitAnyway) == "Closes the game now and keeps the last autosave (" + last_at + ").",
              "3.7.0: the game has autosaved: the popup says they are ignored, and which save you go back to");
        QuitPopup refused;
        refused.stage = kQuitRefused;
        say_saves(refused, run, clock);
        check(refused.ignore && quit_button_words(refused, kButtonQuitUnsaved) ==
                                    "Ignores this run's autosaves: back to your save from " + was + ".",
              "3.7.0: ... where the game can't save, Quit without saving says it all");
        check(saves_said(run, clock) == "this run's last autosave SARC0015~f3ad35e1a05a7da0 v1241 (" + last_at +
                                          "); without this run's the newest save is SARC0015~f3ad35e1a05a7da0 v1239 (" + was + ")",
              "3.7.0: ... and the log");
        check(ignore_this_run(s1, started, log) == kIgnoredNow && is_back(1242),
              "3.7.0: Quit without saving: the autosave from before the run is the save again, whole, its date too");
        check(versions() == Names{L"v1241", L"v1242"} && file_text(autosave + L"\\v1241\\0") == std::string(1241, 'c'),
              "3.7.0: ... as VODKA makes a save: a new version beside the last one, which isn't touched");
        const Names put_aside = ignored_now();
        check(put_aside.size() == 1 && put_aside[0].size() == 19 + 10 && put_aside[0].substr(19) == L" Side Door" &&
                  read_story_save(ignored + L"\\" + put_aside[0] + L"\\SARC0015~f3ad35e1a05a7da0").version == 1241 &&
                  file_text(ignored + L"\\" + put_aside[0] + L"\\SARC0015~f3ad35e1a05a7da0\\v1241\\0") == std::string(1241, 'c'),
              "3.7.0: ... a copy of the run's last one is kept, whole, named by its time and mission");
        check(log.find("this run's autosaves are ignored: the last one, SARC0015~f3ad35e1a05a7da0 v1241 (") == 0 &&
                  log.find("the one from before it is back: SARC0015~f3ad35e1a05a7da0 v1242 (" + was + ")") != std::string::npos &&
                  log.find("Start Menu's % is as it was too") != std::string::npos,
              "3.7.0: ... the log says so");
        check(half() && read_story_save(by_hand).version == 8, "3.7.0: ... Start Menu's % goes back with it; the save by hand stays");
        const std::string noted = file_text(note);
        check(ini_value(noted, "container") == "SARC0015~f3ad35e1a05a7da0" && ini_value(noted, "done") == "1" &&
                  ini_value(noted, "last_time") == std::to_string(clock - 120) && ini_value(noted, "start_version") == "1239" &&
                  ini_value(noted, "start_time") == std::to_string(before_run) && ini_value(noted, "by_hand") == "0" &&
                  ini_value(noted, "start_mark") == std::to_string(s1.mark) && ini_value(noted, "playthrough") == "1",
              "3.7.0: ... and a note for the next start");
        check(vodka_reads(autosave) == 1242 && versions() == Names{L"v1242"} && is_back(1242),
              "3.7.0: ... VODKA reads it: that is the save, and the run's goes");

        // The game didn't close: pressed again, and once more after another autosave.
        run = look_now(s1, started);
        say_saves(said, run, clock);
        check(!run.made && run.back.version == 1242 && !said.ignore &&
                  said.unsaved_does == "Closes the game now: back to your save from " + was + ".",
              "3.7.0: the game didn't close, picked again: the save to go back to is there already");
        check(ignore_this_run(s1, started, log) == kIgnoredNow && log == "the game made no autosave in this run" && is_back(1242) &&
                  ignored_now().size() == 1 && ini_value(file_text(note), "done") == "1",
              "3.7.0: ... pressed again: nothing more to ignore");
        game_autosaves(1243, unix_now() + 2, 'z');   // as it closes, after that second press
        finished = finish_quit(folders, failed);
        check(!failed && finished.find("the game made one more autosave while it closed") != std::string::npos && is_back(1244) &&
                  ignored_now().size() == 2 && !path_exists(note),
              "3.7.0: ... one more made as it closed then is ignored at the next start");
        game_autosaves(1245, clock - 60, 'd');
        check(ignore_this_run(s1, started, log) == kIgnoredNow && is_back(1246) && ignored_now().size() == 3,
              "3.7.0: ... and one made after the game went on, at the next press");

        // The next start.
        check(finish_quit(folders, failed).empty() && !failed && is_back(1246) && !path_exists(note) && ignored_now().size() == 3,
              "3.7.0: the next start: all as it should be: nothing done, the note gone");
        const auto quit_unsaved = [&] {   // a run with one autosave, quit without saving
            fresh();
            const RunStart s = look_at_start(folders, started);
            game_autosaves(1240, clock - 200, 'b');
            return ignore_this_run(s, started, log) == kIgnoredNow && is_back(1241);
        };
        check(quit_unsaved(), "3.7.0: another run, quit without saving");
        game_autosaves(1242, unix_now() + 2, 'z');   // the game's own, as it closed
        more();
        finished = finish_quit(folders, failed);
        check(!failed && finished.find("Quit without saving, last time: the game made one more autosave while it closed; that run's "
                                       "autosaves are ignored") == 0 &&
                  is_back(1243) && !path_exists(note) && ignored_now().size() == 2 && half() &&
                  finished.find("Start Menu's % is as it was too") != std::string::npos,
              "3.7.0: the next start: one the game made while it closed is ignored too, Start Menu's % with it");
        check(quit_unsaved(), "3.7.0: another run, quit without saving");
        game_autosaves(1242, clock - 200, 'b');   // put back by hand: the one that was ignored
        check(finish_quit(folders, failed).empty() && !failed && read_story_save(autosave).version == 1242 && !path_exists(note),
              "3.7.0: the next start: an ignored one the player has put back by hand stays");
        check(quit_unsaved(), "3.7.0: another run, quit without saving");
        game_autosaves(1242, unix_now() + 600, 'z');   // a run without Manage Mods in between
        check(finish_quit(folders, failed).empty() && !failed && read_story_save(autosave).version == 1242 && !path_exists(note) &&
                  in_folder(not_back).empty(),
              "3.7.0: the next start: a later run's autosave stays");
        check(quit_unsaved(), "3.7.0: another run, quit without saving");
        remove_folder(autosave);   // the player has deleted it
        check(finish_quit(folders, failed).empty() && !failed && !path_exists(autosave) && !path_exists(note),
              "3.7.0: the next start: an autosave the player has deleted since stays deleted");
        check(quit_unsaved(), "3.7.0: another run, quit without saving");
        game_autosaves(1242, unix_now() + 2, 'z');
        write_file(lists + L"\\playthroughs.ini", "[state]\r\ncurrent=2\r\n");
        check(finish_quit(folders, failed).empty() && !failed && read_story_save(autosave).version == 1242 && !path_exists(note),
              "3.7.0: the next start: another playthrough's saves aren't touched");
        // The game didn't close, and the player quits another way after all: the note goes.
        fresh();
        const RunStart s0 = look_at_start(folders, started);
        game_autosaves(1240, clock - 200, 'b');
        check(ignore_this_run(s0, started, log) == kIgnoredNow && path_exists(note), "3.7.0: another run, quit without saving");
        drop_quit_note(s0);
        game_autosaves(1242, unix_now() + 2, 's');
        check(!path_exists(note) && finish_quit(folders, failed).empty() && read_story_save(autosave).version == 1242,
              "3.7.0: ... the note dropped (Save & Quit, Quit anyway): the next start leaves the save alone");
        drop_quit_note(RunStart{});

        // Saved by hand in the run: that one stays the newest.
        fresh();
        RunStart s2 = look_at_start(folders, started);
        put_save(by_hand, 9, clock - 300, L"Side Door", 'n');
        game_autosaves(1240, clock - 200, 'b');
        more();
        run = look_now(s2, started);
        say_saves(said, run, clock);
        check(run.by_hand && run.back.version == 9 &&
                  said.unsaved_does ==
                      "Ignores this run's autosaves: back to the save you made " + when_words(clock - 300, clock) + ".",
              "3.7.0: saved by hand in this run: the popup says you go back to that one");
        check(ignore_this_run(s2, started, log) == kIgnoredNow && is_back(1241) && read_story_save(by_hand).version == 9 && !half() &&
                  log.find("Start Menu's %") == std::string::npos && ini_value(file_text(note), "by_hand") == "1",
              "3.7.0: ... Quit without saving: that save and its % stay, the autosave after it is ignored");
        game_autosaves(1242, unix_now() + 2, 'z');
        check(finish_quit(folders, failed).find("one more autosave") != std::string::npos && !failed && is_back(1243) && !half(),
              "3.7.0: ... the same at the next start");

        // A new story: no save at all before the run.
        const auto new_story = [&] {
            fresh();
            remove_folder(by_hand);
            remove_folder(autosave);
            return look_at_start(folders, started);
        };
        RunStart s3 = new_story();
        check(s3.why.empty() && s3.autosave.version == 0 && s3.copy.empty() && subfolders(at_start).empty(),
              "3.7.0: a new story: no autosave from before the run");
        game_autosaves(1, clock - 200, 'b');
        run = look_now(s3, started);
        say_saves(said, run, clock);
        check(run.made && run.back.version == 0 && saves_said(run, clock).find("the newest save is none") != std::string::npos &&
                  said.unsaved_does == "Ignores this run's autosaves: no older save, so the story starts over.",
              "3.7.0: ... the popup says that the story starts over");
        check(ignore_this_run(s3, started, log) == kIgnoredNow && !path_exists(autosave) && ignored_now().size() == 1 &&
                  read_story_save(ignored + L"\\" + ignored_now()[0] + L"\\SARC0015~f3ad35e1a05a7da0").version == 1 &&
                  log.find("there was none before it") != std::string::npos,
              "3.7.0: ... Quit without saving: no autosave there, as before the run; a copy is kept");
        check(path_exists(autosave + L".gone\\v1\\0") && story_saves(game).empty() && autosaves(folders).empty(),
              "3.7.0: ... taken away as VODKA deletes a save, and no save any more");
        check(finish_quit(folders, failed).empty() && !failed && !path_exists(autosave) && !path_exists(note),
              "3.7.0: ... the next start: right as it is");
        game_autosaves(1, clock - 100, 'c');   // the game went on after all, and VODKA hasn't looked yet
        check(ignore_this_run(s3, started, log) == kIgnoredNow && !path_exists(autosave) && ignored_now().size() == 2 &&
                  file_text(autosave + L".gone\\v1\\0") == std::string(1201, 'c'),
              "3.7.0: ... again, with the last one taken away still there");
        s3 = new_story();
        game_autosaves(1, clock - 200, 'b');
        HANDLE open = CreateFileW((autosave + L"\\v1\\0").c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
        check(ignore_this_run(s3, started, log) == kIgnoredNextStart && read_story_save(autosave).version == 1 && ignored_now().empty() &&
                  ini_value(file_text(note), "done") == "0" &&
                  log.find("this run's autosaves couldn't be ignored now, tried again when the game starts next: Windows refused "
                           "it (error ") == 0,
              "3.7.0: ... a file of it is open elsewhere: it stays, noted for the next start");
        finished = finish_quit(folders, failed);
        check(failed && finished.find("Quit without saving, last time: that run's autosaves couldn't be ignored: Windows refused it "
                                      "(error ") == 0 &&
                  read_story_save(autosave).version == 1 && !path_exists(note) && in_folder(not_back).empty(),
              "3.7.0: ... still open then: it stays, and the log says so");
        CloseHandle(open);
        write_quit_note(s3, read_story_save(autosave), false, false);
        finished = finish_quit(folders, failed);
        check(!failed && finished.find("Quit without saving, last time: finished now; that run's autosaves are ignored") == 0 &&
                  !path_exists(autosave) && ignored_now().size() == 1 && !path_exists(note),
              "3.7.0: ... closed by then: the next start does it");
        s3 = new_story();
        check(ignore_this_run(s3, started, log) == kIgnoredNow && log == "the game made no autosave in this run" &&
                  ini_value(file_text(note), "container") == "SARC0015~f3ad35e1a05a7da0" && !path_exists(autosave),
              "3.7.0: ... Quit without saving before the first autosave: noted");
        game_autosaves(1, unix_now() + 1, 'z');
        check(finish_quit(folders, failed).find("one more autosave while it closed") != std::string::npos && !failed &&
                  !path_exists(autosave) && ignored_now().size() == 1,
              "3.7.0: ... the first one made as the game closed is ignored at the next start");
        s3 = new_story();
        check(ignore_this_run(s3, started, log) == kIgnoredNow, "3.7.0: ... Quit without saving once more");
        put_save(autosave, 70, before_run, L"(Autosave) A Quiet Beginning", 'k');   // an older one, put there by the player
        check(finish_quit(folders, failed).empty() && !failed && read_story_save(autosave).version == 70,
              "3.7.0: ... an older autosave the player puts there meanwhile stays");

        // When this run's can't be told from the ones before.
        fresh();
        put_save(autosave, 1240, started, L"(Autosave) A Quiet Beginning", 'b');
        RunStart s4 = look_at_start(folders, started);
        run = look_now(s4, started);
        said = {};
        said.stage = kQuitAsk;
        say_saves(said, run, clock);
        check(s4.why == "the game had made an autosave before it could be looked at" && !said.ignore &&
                  said.unsaved_does == "Closes the game now: back to the last autosave (" + when_words(started, clock) + ")." &&
                  saves_said(run, clock) == "this run's autosaves can't be ignored: " + s4.why,
              "3.7.0: an autosave made before the first look: not ignored, and the popup says so");
        check(ignore_this_run(s4, started, log) == kNotIgnored && read_story_save(autosave).version == 1240 && ignored_now().empty() &&
                  !path_exists(note) && log == "this run's autosaves stay: " + s4.why,
              "3.7.0: ... Quit without saving leaves it");
        fresh();
        DeleteFileW((autosave + L"\\v1239\\manifest").c_str());
        s4 = look_at_start(folders, started);
        run = look_now(s4, started);
        said = {};
        said.stage = kQuitAsk;
        say_saves(said, run, clock);
        check(s4.why == "the autosave there was as the game started can't be read" && !run.known && !said.ignore &&
                  said.unsaved_does == QuitPopup{}.unsaved_does,
              "3.7.0: an autosave that can't be read: not touched, 3.6.0's words");
        s4 = look_at_start({data + L"\\nothing"}, started);
        run = look_now(s4, started);
        check(s4.why == "the game's saves folder wasn't found" && !run.known && ignore_this_run(s4, started, log) == kNotIgnored &&
                  look_at_start({}, started).why == s4.why && !path_exists(data + L"\\ManageMods"),
              "3.7.0: no saves folder: nothing done");
        fresh();
        s4 = look_at_start(folders, started);
        game_autosaves(1240, clock - 200, 'b');
        write_file(lists + L"\\playthroughs.ini", "[state]\r\ncurrent=2\r\n");
        run = look_now(s4, started);
        check(run.why == "the playthrough has changed since the game started" && ignore_this_run(s4, started, log) == kNotIgnored &&
                  read_story_save(autosave).version == 1240,
              "3.7.0: another playthrough than at the start: not touched");
        check(!RunStart{}.why.empty() && ignore_this_run(RunStart{}, started, log) == kNotIgnored, "3.7.0: never looked at: nothing done");

        // Something has the run's autosave open: the one from before comes back all the same.
        fresh();
        s4 = look_at_start(folders, started);
        game_autosaves(1240, clock - 200, 'b');
        open = CreateFileW((autosave + L"\\v1240\\0").c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
        check(ignore_this_run(s4, started, log) == kIgnoredNow && is_back(1241) && ignored_now().size() == 1 && half(),
              "3.7.0: a file of the run's autosave is open elsewhere: the one from before is the save again all the same");
        CloseHandle(open);
        fresh();
        s4 = look_at_start(folders, started);
        game_autosaves(1240, clock - 200, 'b');
        open = CreateFileW((autosave + L"\\v1240\\0").c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
        check(ignore_this_run(s4, started, log) == kIgnoredNow && is_back(1241) && ignored_now().empty() &&
                  log.find(", couldn't be copied: a file of it couldn't be copied (Windows error 32); the one from before it is back") !=
                      std::string::npos,
              "3.7.0: ... and when nothing else may read it: only the copy of it isn't kept, and the log says so");
        CloseHandle(open);
        // A number that is taken: by a version cut short, by a file.
        fresh();
        s4 = look_at_start(folders, started);
        game_autosaves(1240, clock - 200, 'b');
        make_folders(autosave + L"\\v1241");
        write_file(autosave + L"\\v1244", "x");
        check(ignore_this_run(s4, started, log) == kIgnoredNow && is_back(1245) &&
                  versions() == Names{L"v1240", L"v1241", L"v1244", L"v1245"},
              "3.7.0: it takes a number above every one there, as VODKA counts them");
        // The autosave is gone (deleted in the game's own menu, say).
        fresh();
        s4 = look_at_start(folders, started);
        remove_folder(autosave);
        check(ignore_this_run(s4, started, log) == kIgnoredNow && is_back(1) && log.find("there was no autosave any more; the one from before it "
                                                                         "is back") == 0,
              "3.7.0: the autosave gone in this run: the one from before is the save again");

        // The copy from before the run can't be read as the player quits.
        fresh();
        s4 = look_at_start(folders, started);
        game_autosaves(1240, clock - 200, 'b');
        more();
        open = CreateFileW((copy + L"\\0").c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
        check(ignore_this_run(s4, started, log) == kIgnoredNextStart && read_story_save(autosave).version == 1240 && versions() == Names{L"v1240"} &&
                  ignored_now().empty() && !half() && ini_value(file_text(note), "done") == "0" &&
                  log == "this run's autosaves couldn't be ignored now, tried again when the game starts next: a file of it "
                         "couldn't be copied (Windows error 32)",
              "3.7.0: the copy from before the run can't be read: the autosave stays as it is, noted for the next start");
        CloseHandle(open);
        finished = finish_quit(folders, failed);
        check(!failed && finished.find("Quit without saving, last time: finished now; that run's autosaves are ignored") == 0 &&
                  is_back(1241) && ignored_now().size() == 1 && !path_exists(note) && half(),
              "3.7.0: ... the next start does it, Start Menu's % with it");
        // Still not then: the copy is kept where the run's start doesn't drop it.
        fresh();
        s4 = look_at_start(folders, started);
        game_autosaves(1240, clock - 200, 'b');
        write_file(copy + L"\\0", std::string(1239, 'q'));   // damaged
        check(ignore_this_run(s4, started, log) == kIgnoredNextStart && read_story_save(autosave).version == 1240 && versions() == Names{L"v1240"} &&
                  log.find("tried again when the game starts next: it isn't as it was when the game started") != std::string::npos,
              "3.7.0: the copy from before the run isn't as it was: it isn't put in");
        finished = finish_quit(folders, failed);
        Names kept = in_folder(not_back);
        check(failed && read_story_save(autosave).version == 1240 && versions() == Names{L"v1240"} && kept.size() == 1 &&
                  kept[0].substr(19) == L" A Quiet Beginning" &&
                  file_text(not_back + L"\\" + kept[0] + L"\\SARC0015~f3ad35e1a05a7da0\\v1239\\0") == std::string(1239, 'q') &&
                  finished == "Quit without saving, last time: that run's autosaves couldn't be ignored: it isn't as it was when the "
                              "game started; the autosave from before that run is kept in " + utf8(not_back + L"\\" + kept[0]) &&
                  !path_exists(note),
              "3.7.0: ... nor at the next start: it is kept in a folder of its own, and the log says where");
        s4 = look_at_start(folders, clock);
        check(s4.why.empty() && s4.autosave.version == 1240 && in_folder(not_back) == kept, "3.7.0: ... and the run starts as any");
        // It can't even be moved there: it stays, and this run's start leaves it alone.
        fresh();
        s4 = look_at_start(folders, started);
        game_autosaves(1240, clock - 200, 'b');
        open = CreateFileW((copy + L"\\0").c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
        check(ignore_this_run(s4, started, log) == kIgnoredNextStart, "3.7.0: the copy can't be read as the player quits");
        finished = finish_quit(folders, failed);
        const RunStart waiting = look_at_start(folders, clock);
        run = look_now(waiting, clock);
        drop_quit_note(waiting);   // Save & Quit, or Quit anyway, in that run
        check(failed && finished.find("the autosave from before that run is kept in " + utf8(at_start)) != std::string::npos &&
                  path_exists(note) && in_folder(not_back).empty() && list_folder(copy).size() == 5 &&
                  waiting.why == "the autosave from before an earlier run is still waiting in " + utf8(at_start) &&
                  ignore_this_run(waiting, clock, log) == kNotIgnored && run.why == waiting.why && path_exists(note),
              "3.7.0: ... nor at the next start, nor moved: it stays where it is, and nothing drops it");
        QuitPopup plain;
        say_saves(plain, run, clock);
        check(!run.known && !plain.ignore && plain.unsaved_does == QuitPopup{}.unsaved_does,
              "3.7.0: ... which save comes next isn't told in that run: 3.6.0's words");
        CloseHandle(open);
        game_autosaves(1241, unix_now() + 600, 'c');
        finished = finish_quit(folders, failed);
        kept = in_folder(not_back);
        check(failed && kept.size() == 1 && read_story_save(autosave).version == 1241 && !path_exists(note) &&
                  file_text(not_back + L"\\" + kept[0] + L"\\SARC0015~f3ad35e1a05a7da0\\v1239\\0") == std::string(1239, 'a') &&
                  finished == "Quit without saving, last time: the autosave from before that run wasn't put back: the game has "
                              "autosaved since; it is kept in " + utf8(not_back + L"\\" + kept[0]),
              "3.7.0: ... the start after that keeps it in a folder of its own; the player's newer autosave stays");
        // A note that says nothing (the PC went off as it was written): the copy is kept too.
        fresh();
        s4 = look_at_start(folders, started);
        write_file(note, "");
        finished = finish_quit(folders, failed);
        check(failed && in_folder(not_back).size() == 1 && !path_exists(note) && is_back(1239) &&
                  finished.find("wasn't put back: it can't be told which save it belongs to; it is kept in ") != std::string::npos,
              "3.7.0: a note that can't be read: the copy is kept, the autosave stays");

        // Cut short (the PC went off): while the one from before was being written ...
        fresh();
        s4 = look_at_start(folders, started);
        game_autosaves(1240, clock - 200, 'b');
        write_quit_note(s4, read_story_save(autosave), false, false);
        make_folders(autosave + L"\\ManageMods\\coming");
        write_file(autosave + L"\\ManageMods\\coming\\0", "half of i");
        check(read_story_save(autosave).version == 1240, "3.7.0: (cut short: half of the one from before written)");
        finished = finish_quit(folders, failed);
        check(!failed && finished.find("Quit without saving, last time: finished now; ") == 0 && is_back(1241) && !path_exists(note),
              "3.7.0: cut short while it was written: the next start does it");
        // ... and right after it was in its place.
        fresh();
        s4 = look_at_start(folders, started);
        game_autosaves(1240, clock - 200, 'b');
        const StorySave seen = read_story_save(autosave);
        check(ignore_this_run(s4, started, log) == kIgnoredNow && is_back(1241), "3.7.0: another run, quit without saving");
        write_quit_note(s4, seen, false, false);
        check(finish_quit(folders, failed).empty() && !failed && is_back(1241) && ignored_now().size() == 1 && !path_exists(note),
              "3.7.0: cut short right after it was in its place: nothing more to do");
        write_quit_note(s4, seen, false, false);
        more();
        check(finish_quit(folders, failed) == "Quit without saving, last time: Start Menu's % is as it was too now" && !failed &&
                  half() && is_back(1241) && !path_exists(note),
              "3.7.0: ... but Start Menu's % before it was put back: the next start does that");
        write_quit_note(s4, seen, true, false);
        more();
        check(finish_quit(folders, failed).empty() && !failed && !half() && !path_exists(note),
              "3.7.0: ... not when the next start goes on from a save made by hand in the run");
        // ... and while the run's last one was being kept: no half one under a real one's name.
        fresh();
        s4 = look_at_start(folders, started);
        game_autosaves(1240, clock - 200, 'b');
        write_quit_note(s4, read_story_save(autosave), false, false);
        make_folders(ignored + L"\\coming\\SARC0015~f3ad35e1a05a7da0\\v1240");
        write_file(ignored + L"\\coming\\SARC0015~f3ad35e1a05a7da0\\v1240\\0", "ha");
        finished = finish_quit(folders, failed);
        kept = ignored_now();
        check(!failed && is_back(1241) && kept.size() == 1 && kept[0].substr(19) == L" Side Door" &&
                  file_text(ignored + L"\\" + kept[0] + L"\\SARC0015~f3ad35e1a05a7da0\\v1240\\0") == std::string(1240, 'b'),
              "3.7.0: cut short while the run's last one was kept: no half one there, the next start keeps it whole");
        // Windows refuses to put it in its place (something opens the copy coming back).
        fresh();
        put_save(autosave, 1239, before_run, L"(Autosave) A Quiet Beginning", 'a', 32u << 20);
        s4 = look_at_start(folders, started);
        game_autosaves(1240, clock - 200, 'b');
        {
            std::atomic<bool> stop{false};
            std::atomic<HANDLE> held{INVALID_HANDLE_VALUE};
            std::string note_then;
            std::thread opener([&] {
                const std::wstring file = autosave + L"\\ManageMods\\coming\\1";
                while (!stop && held == INVALID_HANDLE_VALUE)
                    held = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
                note_then = file_text(note);
            });
            const Ignored what = ignore_this_run(s4, started, log);
            stop = true;
            opener.join();
            check(held != INVALID_HANDLE_VALUE && what == kIgnoredNextStart && read_story_save(autosave).version == 1240 &&
                      file_text(autosave + L"\\v1240\\0") == std::string(1240, 'b') && ignored_now().empty() &&
                      log.find("tried again when the game starts next: Windows refused it (error ") != std::string::npos,
                  "3.7.0: it can't be put in its place: the run's autosave is the save as it was");
            check(ini_value(note_then, "done") == "0" && ini_value(note_then, "last_time") == std::to_string(clock - 200),
                  "3.7.0: ... the note for the next start was there before the saves changed");
            if (held != INVALID_HANDLE_VALUE)
                CloseHandle(held);
        }
        check(finish_quit(folders, failed).find("finished now") != std::string::npos && !failed &&
                  read_story_save(autosave).version == 1241 && read_story_save(autosave).when == before_run &&
                  versions() == Names{L"v1240", L"v1241"},
              "3.7.0: ... and the next start does it");
        // It is let go of after a while, and the game has saved once more in between: the next number is counted anew.
        fresh();
        put_save(autosave, 1239, before_run, L"(Autosave) A Quiet Beginning", 'a', 32u << 20);
        s4 = look_at_start(folders, started);
        game_autosaves(1240, clock - 200, 'b');
        write_quit_note(s4, read_story_save(autosave), false, false);
        {
            std::atomic<bool> stop{false};
            bool was_held = false;
            std::thread opener([&] {
                const std::wstring file = autosave + L"\\ManageMods\\coming\\1";
                HANDLE open_now = INVALID_HANDLE_VALUE;
                while (!stop && open_now == INVALID_HANDLE_VALUE)
                    open_now = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0,
                                           nullptr);
                if (open_now == INVALID_HANDLE_VALUE)
                    return;
                Sleep(600);
                put_save(autosave, 1241, clock, L"(Autosave) Side Door", 'c');
                CloseHandle(open_now);
                was_held = true;
            });
            finished = finish_quit(folders, failed);
            stop = true;
            opener.join();
            check(was_held && !failed && finished.find("finished now; ") != std::string::npos &&
                      read_story_save(autosave).version == 1242 && read_story_save(autosave).when == before_run &&
                      versions() == Names{L"v1240", L"v1241", L"v1242"},
                  "3.7.0: refused at first, tried until it works, above a version that came meanwhile");
        }
        // Neither can it be put in, nor can the next start be told: the copy is safe at once, and the popup promises nothing.
        fresh();
        s4 = look_at_start(folders, started);
        check(ignore_this_run(s4, started, log) == kIgnoredNow && path_exists(note), "3.7.0: a note of an earlier press is there");
        game_autosaves(1240, clock - 200, 'b');
        write_file(copy + L"\\0", std::string(1239, 'q'));   // damaged
        open = CreateFileW(note.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
        const Ignored neither = ignore_this_run(s4, started, log);
        kept = in_folder(not_back);
        check(neither == kNotIgnored && read_story_save(autosave).version == 1240 && kept.size() == 1 && !path_exists(copy) &&
                  file_text(not_back + L"\\" + kept[0] + L"\\SARC0015~f3ad35e1a05a7da0\\v1239\\0") == std::string(1239, 'q') &&
                  log == "this run's autosaves couldn't be ignored: it isn't as it was when the game started; no note for the next "
                         "start could be written; the autosave from before this run is kept in " + utf8(not_back + L"\\" + kept[0]),
              "3.7.0: it can't be put back, nor the next start told: the copy gets a folder of its own at once");
        CloseHandle(open);
        finish_quit(folders, failed);
        s4 = look_at_start(folders, clock);
        check(s4.why.empty() && s4.autosave.version == 1240 && in_folder(not_back) == kept && versions() == Names{L"v1240"},
              "3.7.0: ... the next start leaves it there, and the player goes on from the last autosave");

        // The last 5 are kept; what isn't ours there stays.
        fresh();
        for (const wchar_t* f : {L"2026-01-01 10.00.00 A", L"2026-01-02 10.00.00 B", L"2026-01-03 10.00.00", L"2026-01-04 10.00.00 D",
                                 L"2026-01-05 10.00.00 E", L"2026-01-06 10.00.00 F", L"my own", L"2026 notes"}) {
            make_folders(ignored + L"\\" + f + L"\\SARC0015~x\\v1");
            write_file(ignored + L"\\" + f + L"\\SARC0015~x\\v1\\0", "x");
        }
        s4 = look_at_start(folders, started);
        game_autosaves(1240, clock - 200, 'b');
        check(ignore_this_run(s4, started, log) == kIgnoredNow && is_back(1241), "3.7.0: one more ignored");
        kept = ignored_now();
        check(kept.size() == 7 && kept[0] == L"2026 notes" && kept[1] == L"2026-01-03 10.00.00" && kept[4] == L"2026-01-06 10.00.00 F" &&
                  kept[5].size() == 29 && kept[6] == L"my own",
              "3.7.0: the last 5 ignored are kept, the older ones go; other folders there stay");
        StorySave odd;
        odd.when = before_run;
        odd.title = "(Autosave) A: \"B\"/C? .. ";
        check(dated_name(odd).substr(19) == L" A BC", "3.7.0: a mission's name as a folder's: only what Windows allows");
        odd.title.clear();
        check(dated_name(odd).size() == 19, "3.7.0: ... no title: its time alone");
        // Our folder only: nothing else is ever deleted.
        remove_tree(game);
        remove_tree(autosave);
        remove_tree(home);
        check(path_exists(by_hand + L"\\v8\\0") && path_exists(autosave + L"\\v1241\\0") && path_exists(note),
              "3.7.0: what deletes our copies deletes nothing outside our folder");
        // None of our folder allowed: the copy can't be made.
        fresh();
        write_file(home, "a file where our folder goes");
        s4 = look_at_start(folders, started);
        game_autosaves(1240, clock - 200, 'b');
        check(s4.why.find("the autosave from before it couldn't be copied: ") == 0 && ignore_this_run(s4, started, log) == kNotIgnored &&
                  read_story_save(autosave).version == 1240,
              "3.7.0: no room for our folder: the run's autosaves stay, and nothing else changes");
        remove_folder(data);

        // VODKA's data folder: beside vodka.exe when it is portable.
        wchar_t exe[MAX_PATH] = {};
        GetModuleFileNameW(nullptr, exe, MAX_PATH);
        const std::wstring beside = parent(exe) + L"\\data";
        const std::wstring was_data = env_var(L"LARP_DATA_DIR"), was_local = env_var(L"LOCALAPPDATA");
        if (!path_exists(beside) && !path_exists(parent(exe) + L"\\.larp-root")) {
            SetEnvironmentVariableW(L"LARP_DATA_DIR", nullptr);
            SetEnvironmentVariableW(L"LOCALAPPDATA", (root + L"\\local").c_str());
            make_folders(beside + L"\\7952987A\\saves");
            make_folders(root + L"\\local\\larp\\data\\7952987A\\saves");
            const std::vector<std::wstring> portable = saves_folders();
            write_file(parent(exe) + L"\\.larp-root", "");
            const std::vector<std::wstring> checkout = saves_folders();
            DeleteFileW((parent(exe) + L"\\.larp-root").c_str());
            check(portable == std::vector<std::wstring>{beside + L"\\7952987A\\saves"} &&
                      checkout == std::vector<std::wstring>{root + L"\\local\\larp\\data\\7952987A\\saves"},
                  "3.7.0: the saves of a portable VODKA (a data folder beside it); inside VODKA's sources that isn't one");
            remove_folder(beside);
            remove_folder(root + L"\\local");
            SetEnvironmentVariableW(L"LOCALAPPDATA", was_local.empty() ? nullptr : was_local.c_str());
            SetEnvironmentVariableW(L"LARP_DATA_DIR", was_data.empty() ? nullptr : was_data.c_str());
        }
    }

    // --- 3.3.0: the key hints, VODKA's settings' box, Call for a Race's icon ---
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
                           ? std::string("[12:00:00.000] VarIable Weather Everywhere 0.1.1 loaded from C:\\mods\n")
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
        // The hints name the keyboard's keys (3.8.0: never a controller's buttons).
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
        PageLayout L = draw_page(rec, 1920, 1080, dp, now);
        check(has("Space") && has("Backspace") && !has("X") && !has("Y") && !has("B") && !has("GitHub") && !has_alt(L) &&
                  L.link.w > 0,
              "the keyboard and the mouse: Space and Backspace named, no GitHub button (its link is a click)");
        drawn.clear();
        dp.mod = mod_index(dp, "Toasts");
        L = draw_page(rec, 1920, 1080, dp, now);
        check(has("Enter") && !has("A") && has("Enter or a click opens its settings."),
              "the keyboard on a mod with settings: Enter or a click opens them");
        QuitPopup q;
        q.stage = kQuitAsk;
        q.since = 90.0;
        q.back_key = "Backspace";
        q.menu_key = "Esc";
        drawn.clear();
        draw_quit(rec, 1920, 1080, q, 100.0);
        check(has("Save & Quit") && !has("Enter") && !has("Backspace") && !has("Choose"), "3.10.0: Quit's question names no keys");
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
                bool apart = true;
                for (std::size_t i = 1; i < L.buttons.size(); ++i)
                    apart = apart && L.buttons[i - 1].x + L.buttons[i - 1].w < L.buttons[i].x;
                check(in, ("Save & Quit: the parts of " + utf8(name) + " where they belong").c_str());
                const std::vector<QuitButton> named = quit_buttons(q);
                bool fit = named.size() == L.buttons.size();
                double least = 1e9;   // the room at either side of the widest label, in the popup's units
                for (std::size_t i = 0; fit && i < named.size(); ++i) {
                    float lw = 0.0f, lh = 0.0f;
                    test_painter(canvas, gdi, false)
                        .measure(quit_button_label(named[i]), static_cast<float>(kAskLabel * L.scale), VISE_TEXT_WEIGHT_SEMIBOLD, lw, lh);
                    least = std::min(least, (L.buttons[i].w - lw) / 2 / L.scale);
                    fit = lw > 0.0f && least >= 4;   // (Windows' own text is wider than the overlay's, by far at small sizes)
                }
                if (!fit)
                    std::printf("  (%.1f at either side)\n", least);
                check(fit, ("3.6.0: Save & Quit: the words of the buttons of " + utf8(name) + " fit them").c_str());
                check(apart, ("Save & Quit: the buttons of " + utf8(name) + " apart").c_str());
                check(save_png(factory.Get(), pictures + L"\\" + name + L".png", canvas.rgba, static_cast<UINT>(w),
                               static_cast<UINT>(h)),
                      ("Save & Quit: " + utf8(name) + " painted").c_str());
                return L;
            };
            QuitPopup ask;
            ask.stage = kQuitAsk;
            ask.since = 90.0;
            const QuitLayout al = paint_quit(ask, 1920, 1080, L"quit_ask", 100.0);
            check(al.buttons.size() == 3, "Save & Quit: the question has three buttons");
            ask.button = 1;
            const QuitLayout al2 = paint_quit(ask, 1920, 1080, L"quit_ask_without_saving", 100.0);
            // 3.10.0: small (the one before: 900 x 500), clear of the pause menu's panel (544 wide), still while the highlight moves.
            check(al.window.w <= 560 && al.window.h <= 200 && al.window.x > 544 + 80 &&
                      std::abs(al.window.x + al.window.w / 2 - 960) < 2 && std::abs(al.window.y + al.window.h / 2 - 540) < 2,
                  "3.10.0: Quit's question is small, in the middle, clear of the pause menu's panel");
            ask.button = 2;
            const QuitLayout al3 = paint_quit(ask, 1920, 1080, L"quit_ask_cancel", 100.0);
            check(al2.window.h == al.window.h && al3.window.h == al.window.h && al3.window.y == al.window.y &&
                      al2.buttons.size() == 3 && al2.buttons[2].x == al.buttons[2].x,
                  "3.10.0: ... and stays as it is while the highlight goes from button to button");
            ask.button = 1;
            for (const auto& [w, h] : {std::make_pair(1024, 768), std::make_pair(640, 480), std::make_pair(3440, 1440),
                                       std::make_pair(3840, 2160)}) {
                const QuitLayout o = paint_quit(ask, w, h, L"quit_size_" + std::to_wstring(w), 100.0);
                check(o.window.x >= 8 && o.window.y >= 8 && o.window.w <= w - 16.0 && o.scale >= 0.79,
                      "3.10.0: ... in any window, its words no smaller than in one 864 high");
            }
            // It names no keys: what it says, all of it.
            const auto said_by = [&](const QuitPopup& q, double now) {
                TestCanvas canvas(1920, 1080);
                Painter paint = test_painter(canvas, gdi, false);
                std::string all;
                paint.text = [&all](double, double, const std::string& t, float, int32_t, Rgba) { all += t + "|"; };
                draw_quit(paint, 1920.0f, 1080.0f, q, now);
                return all;
            };
            ask.button = 0;
            ask.back_key = "R";
            const std::string first = said_by(ask, 100.0);
            check(first == "QUIT THE GAME?|Save & Quit|Quit without saving|Cancel|Saves where you are, then closes the game.|",
                  ("3.10.0: ... and says this, no keys: " + first).c_str());
            QuitPopup still = ask;
            still.stage = kQuitResuming;
            still.since = 90.0;
            const std::string open = said_by(still, 100.0);
            check(open.find("(Esc)") != std::string::npos && open.find(" R.") != std::string::npos,
                  ("3.10.0: ... but where the pause menu stays open, its words do: " + open).c_str());
            ask.back_key = "Backspace";
            ask.button = 1;
            paint_quit(ask, 1280, 720, L"quit_ask_without_saving_720p", 100.0);
            ask.button = 2;
            paint_quit(ask, 2560, 1080, L"quit_ask_cancel_ultrawide", 100.0);
            ask.button = 0;
            // The mouse on it: over Quit without saving and Cancel, a click on each, the right button.
            if (al.buttons.size() == 3) {
                QuitPopup m = ask;
                quit_hover(m, al, al.buttons[1].x + 10, al.buttons[1].y + 10);
                check(m.button == 1, "3.6.0: Save & Quit: the mouse over Quit without saving highlights it");
                m.button = 0;
                check(quit_click(m, al, al.buttons[1].x + 10, al.buttons[1].y + 10, false) == kQuitGoUnsaved && m.button == 1,
                      "3.6.0: Save & Quit: a click on Quit without saving quits without saving");
                quit_hover(m, al, al.buttons[2].x + 10, al.buttons[2].y + 10);
                check(m.button == 2, "Save & Quit: the mouse over Cancel highlights it");
                check(quit_click(m, al, al.buttons[2].x + 10, al.buttons[2].y + 10, false) == kQuitGoBack,
                      "3.6.0: Save & Quit: a click on Cancel goes back");
                check(quit_click(m, al, al.buttons[0].x + 10, al.buttons[0].y + 10, false) == kQuitGoSave && m.button == 0,
                      "Save & Quit: a click on Save & Quit saves and quits");
                check(quit_click(m, al, 5, 5, true) == kQuitGoBack, "Save & Quit: the right button is B");
                check(quit_click(m, al, 5, 5, false) == kQuitStay, "Save & Quit: a click beside it does nothing");
            }
            SaveCheck fight;
            fight.have = fight.player = true;
            fight.fighting = 2;
            QuitPopup no = ask;
            no.stage = kQuitRefused;
            no.refusal = *save_refusal(fight);
            const QuitLayout nl2 = paint_quit(no, 1920, 1080, L"quit_cant_save_fight", 100.0);
            check(nl2.buttons.size() == 2, "Save & Quit: can't save: Ok and Quit anyway");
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
            check(tl.buttons.size() == 3 && tl.window.h > al.window.h, "Save & Quit: after a try that didn't save: three buttons");
            paint_quit(again, 1280, 720, L"quit_ask_after_a_failed_try_720p", 100.0);
            paint_quit(again, 2560, 1080, L"quit_ask_after_a_failed_try_ultrawide", 100.0);
            QuitPopup quitting = ask;
            quitting.stage = kQuitQuitting;
            quitting.since = 99.0;
            const QuitLayout ql = paint_quit(quitting, 1920, 1080, L"quit_anyway_closing", 100.0);
            check(ql.buttons.empty(), "Save & Quit: closing the game: no buttons");
            quitting.close_failed = true;
            const QuitLayout qf = paint_quit(quitting, 2560, 1440, L"quit_anyway_didnt_close_1440p", 100.0);
            check(qf.buttons.size() == 1, "Save & Quit: the game didn't close: Ok");

            // 3.7.0: with autosaves of this run to ignore.
            QuitPopup ig = ask;
            RunNow run;
            const unsigned long long clock = unix_now();
            run.why.clear();
            run.known = run.made = true;
            run.last.version = 1241;
            run.last.when = clock - 60;
            run.back.version = 1239;
            // The widest times there are: "yesterday, 20:00" takes more room than today's or a day's.
            SYSTEMTIME day = local_time(clock - 86400), utc{};
            day.wHour = 20;
            day.wMinute = 0;
            FILETIME ft{};
            TzSpecificLocalTimeToSystemTime(nullptr, &day, &utc);
            SystemTimeToFileTime(&utc, &ft);
            run.back.when = unix_seconds(ft);
            run.back.path = L"SARC0015~f3ad35e1a05a7da0";
            run.last.when = run.back.when;   // (as wide)
            ig.button = 1;
            say_saves(ig, run, clock);
            // The words in full: none of the popups cuts them with an ellipsis.
            const auto in_full = [&](const QuitPopup& q) {
                TestCanvas canvas(1920, 1080);
                bool full = true;
                Painter paint = test_painter(canvas, gdi, false);
                const auto write = paint.text;
                paint.text = [&](double x, double y, const std::string& t, float size, int32_t weight, Rgba c) {
                    full = full && (t.find("\xE2\x80\xA6") == std::string::npos || t == "Closing the game\xE2\x80\xA6");
                    write(x, y, t, size, weight, c);
                };
                draw_quit(paint, 1920.0f, 1080.0f, q, 100.0);
                return full;
            };
            const QuitLayout il = paint_quit(ig, 1920, 1080, L"quit370_ask", 100.0);
            check(il.buttons.size() == 3 && in_full(ig), "3.7.0: Quit: the question's words on this run's autosaves, in full");
            paint_quit(ig, 3840, 2160, L"quit370_ask_2160p", 100.0);   // (docs\\quit.png on the page is its popup)
            paint_quit(ig, 1280, 720, L"quit370_ask_720p", 100.0);
            run.by_hand = true;
            say_saves(ig, run, clock);
            paint_quit(ig, 1920, 1080, L"quit370_ask_saved_by_hand", 100.0);
            check(in_full(ig), "3.7.0: Quit: ... with a save made by hand in the run, in full");
            run.by_hand = false;
            QuitPopup gone = ig;
            RunNow anew = run;
            anew.back = {};
            say_saves(gone, anew, clock);
            paint_quit(gone, 1920, 1080, L"quit370_ask_new_story", 100.0);
            check(in_full(gone), "3.7.0: Quit: ... with no older save, in full");
            say_saves(ig, run, clock);
            ig.tried = true;
            ig.tried_why = "The save didn't reach the disk in time.";
            for (int b = 0; b < 3; ++b) {
                ig.button = b;
                check(in_full(ig), "3.7.0: Quit: after a try that didn't save, in full");
            }
            const QuitLayout tl2 = paint_quit(ig, 1920, 1080, L"quit370_ask_after_a_failed_try", 100.0);
            if (tl2.buttons.size() == 3) {
                QuitPopup m = ig;
                check(quit_click(m, tl2, tl2.buttons[1].x + 5, tl2.buttons[1].y + 5, false) == kQuitGoQuit &&
                          quit_click(m, tl2, tl2.buttons[2].x + 5, tl2.buttons[2].y + 5, false) == kQuitGoUnsaved,
                      "3.7.0: Quit: ... a click on Quit anyway, and on Quit without saving");
            }
            QuitPopup busy = ask;
            busy.stage = kQuitRefused;
            for (const auto& set : {std::make_pair(3, 0), std::make_pair(0, 2)}) {
                SaveCheck c = fight;
                c.fighting = set.second;
                c.wanted = set.first;
                busy.refusal = *save_refusal(c);
                for (const bool made_by_hand : {false, true}) {
                    run.by_hand = made_by_hand;
                    say_saves(busy, run, clock);
                    for (int b = 0; b < 3; ++b) {
                        busy.button = b;
                        check(in_full(busy), "3.7.0: Quit: where the game can't save, in full");
                    }
                }
                anew.by_hand = false;
                say_saves(busy, anew, clock);
                check(in_full(busy), "3.7.0: Quit: where the game can't save, with no older save, in full");
            }
            run.by_hand = false;
            say_saves(busy, run, clock);
            busy.button = 0;
            const QuitLayout bl = paint_quit(busy, 1920, 1080, L"quit370_cant_save", 100.0);
            check(bl.buttons.size() == 3 && bl.window.h >= nl2.window.h,
                  "3.7.0: Quit: can't save, autosaves to ignore: three buttons");
            busy.button = 1;
            paint_quit(busy, 1920, 1080, L"quit370_cant_save_quit_anyway", 100.0);
            busy.button = 2;
            paint_quit(busy, 1920, 1080, L"quit370_cant_save_without_saving", 100.0);
            paint_quit(busy, 1280, 720, L"quit370_cant_save_without_saving_720p", 100.0);
            paint_quit(busy, 3440, 1440, L"quit370_cant_save_without_saving_ultrawide", 100.0);
            QuitPopup leaving = ig;
            leaving.stage = kQuitQuitting;
            leaving.since = 99.0;
            for (const char* words : {kClosingKept, kClosingNextStart, kClosingNotIgnored, kClosingIgnored}) {
                leaving.closing = words;
                check(in_full(leaving), "3.7.0: Quit: while the game closes: what becomes of the autosaves, in full");
            }
            paint_quit(leaving, 1920, 1080, L"quit370_closing", 100.0);
            QuitPopup saving = ask;
            saving.stage = kQuitSaving;
            saving.since = 99.0;
            const QuitLayout sl = paint_quit(saving, 1920, 1080, L"quit_note_saving", 100.0);
            check(sl.buttons.empty() && sl.window.y < 1080 * 0.25, "Save & Quit: the saving note, at the top, no buttons");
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
        {
            // R stands for B under VODKA, beside Backspace: a mod's key can be R all the same (3.8.0).
            StartMenuPage s;
            Env as_vodka = se;
            as_vodka.controls = read_controls("[Controller]\r\nB = R, Backspace\r\nMenu = Esc\r\n");
            start_page_open(s, find_mods(at, as_vodka), user, as_vodka, false);
            s.page.mod = mod_index(s.page, "Phone Wallpaper");
            key(s, VK_RETURN);
            key_up(s, VK_RETURN);
            const auto key_row = [&]() -> const Row& {
                const auto& rows = s.page.mods[static_cast<std::size_t>(s.page.mod)].rows;
                return *std::find_if(rows.begin(), rows.end(), [](const Row& r) { return r.kind == Row::kKey; });
            };
            s.page.row = static_cast<int>(&key_row() - s.page.mods[static_cast<std::size_t>(s.page.mod)].rows.data());
            const std::string before = shown(key_row(), s.page.layouts);
            const bool waits = key(s, VK_RETURN) == 1 && s.page.capture && key(s, VK_BACK) == 1 && !s.page.capture;
            key_up(s, VK_RETURN);
            key_up(s, VK_BACK);
            check(waits && shown(key_row(), s.page.layouts) == before && key(s, VK_RETURN) == 1 && s.page.capture &&
                      key(s, 'R') == 1 && !s.page.capture && shown(key_row(), s.page.layouts) == "R",
                  "3.8.0: Backspace ends the wait for a key, R is the new key");
            key_up(s, VK_RETURN);
            key_up(s, 'R');
            check(key(s, 'R') == 1 && s.page.on_buttons, "3.8.0: elsewhere on the page R is Back");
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
        // A controller, as Start Menu up to 1.5.1 hands it over: not taken (3.8.0).
        {
            StartMenuPage s;
            open_start(s);
            bool still = true;
            for (const int buttons : {0, 0x1000, 0, 0x0002, 0, 0x2000, 0, 0x0010, 0, 0x4000, 0x8000, 0})
                still = still && start_input(s, kStartPad, buttons, 0, -30000, now) == 0;
            check(still && s.page.mod == 0 && s.page.mode == kList && start_state(s) == 0 && !any_changes(s.page),
                  "3.8.0: a controller's buttons and stick do nothing on the page");
            key(s, VK_DOWN);
            check(s.page.mod == 1, "3.8.0: the keyboard does, as before");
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
                      "3.5.0: the start menu's look: the title on the picture; plum "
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
            check(start_input(s, kStartMove, x1 + 4, y1, 0, now) == 1 && s.page.mod == 1,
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
