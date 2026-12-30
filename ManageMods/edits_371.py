# Manage Mods 3.7.1: the plugin's (J) edits, run by splice.py after edits_370.py.
# The Manage Mods row is given to VISE for the pause menu itself (give_row, frag
# S, as Quit's is), not for the VISE Plugins page VISE has since 0.9.8.
J = edit(J, '''    vise_pause_entry_desc_v1 desc{};
    desc.size = sizeof desc;
    desc.flags = 0;
''', '''    vise_pause_entry_desc_v1 desc{};
    desc.size = sizeof desc;
''')
J = edit(J, '''    const vise_status_t status = p.host->register_pause_entry(p.host->ctx, &desc, &entry);
''', '''    const vise_status_t status = give_row(p, desc, entry);
''')
