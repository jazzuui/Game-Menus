# Manage Mods 3.7.0: the plugin's (J) edits, run by splice.py after edits_353.py.
# The pause menu's row is named Quit, and Quit without saving ignores this
# run's autosaves (frag N): the autosave from before the run is looked at and
# copied at the first script tick, and what the last Quit without saving left
# to do is done as the plugin starts, before the game reads its saves.
J = edit(J, '''    // Save & Quit (3.2.0): its row, its popup and the save it waits for.
''', '''    // Quit (3.2.0; Save & Quit): its row, its popup and the save it waits for.
''')
J = edit(J, '''    std::string quit_tried_why;         // why it didn't
''', '''    std::string quit_tried_why;         // why it didn't
    RunStart run_start;                 // the autosave from before this run, for Quit without saving
''')
J = edit(J, '''        // Save & Quit, right below it (3.2.0).
''', '''        // Quit, right below it (3.2.0).
''')
J = edit(J, '''std::string("VISE refused the Save & Quit row (") + status_name(quit) +
                                         "); Save & Quit is not in the pause menu");
    }
''', '''std::string("VISE refused the Quit row (") + status_name(quit) +
                                         "); Quit is not in the pause menu");
        run_started(*p);
    }
''')
J = edit(J, '''        return;   // Save & Quit's popup or note is up (the page can't be: one pause row at a time)
''', '''        return;   // Quit's popup or note is up (the page can't be: one pause row at a time)
''')
J = edit(J, '''    const std::string prefix = std::string("v") + kVersion + ": ";
''', '''    const std::string prefix = std::string("v") + kVersion + ": ";
    // The last Quit without saving's leftovers, before the game reads its saves (3.7.0).
    bool unfinished = false;
    if (const std::string finished = finish_quit(saves_folders(), unfinished); !finished.empty())
        write_log(unfinished ? VISE_LOG_WARN : VISE_LOG_INFO, prefix + finished);
''')
J = edit(J, '''"; no script tick (the page can't see the game go on, and Save & Quit "
                                                       "isn't added: it saves on the tick)"''',
         '''"; no script tick (the page can't see the game go on, and Quit isn't "
                                                       "added: it saves on the tick)"''')
