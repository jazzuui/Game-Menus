# Manage Mods 3.5.3: the plugin's (J) edits, run by splice.py after edits_352.py.
# The files of the mods the page turned off (Env::off), for the script tick:
# a mod still running may put one back, and the tick turns it off again
# (keep_off, frag G).
J = edit(J, '''    std::shared_ptr<std::vector<std::wstring>> turned = std::make_shared<std::vector<std::wstring>>();
    UiBridge bridge;''', '''    std::shared_ptr<std::vector<std::wstring>> turned = std::make_shared<std::vector<std::wstring>>();
    // The other files of the mods it turned off (Env::off), over every
    // opening, and when the script tick next looks whether one is back.
    std::shared_ptr<OffFiles> off = std::make_shared<OffFiles>();
    double off_check = 0.0;
    UiBridge bridge;''')
J = edit(J, '''    env.turned = p->turned;
''', '''    env.turned = p->turned;
    env.off = p->off;
''')
J = edit(J, '''    race_tile(*p);
    vise_native_ctx_v1 call{};
''', '''    race_tile(*p);
    if (const double now = seconds(); now >= p->off_check) {
        p->off_check = now + 2.0;
        keep_off(*p->off, [](const std::string& text) { write_log(VISE_LOG_INFO, text); });
    }
    vise_native_ctx_v1 call{};
''')
