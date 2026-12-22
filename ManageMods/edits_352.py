# Manage Mods 3.5.2: the pause page's (J) edits, run by splice.py after edits_350.py.
# VISE's own keys as its settings say (vise_own_keys_in, frag C): no mod's key
# can be F4 (VISE's menu opens with it as with Insert), or the key VISE's menu
# or ViceHook's reload is set to.
J = edit(J, '''        return p->street_rep;
    };
    Places at;
    at.user_mods = p->root;
''', '''        return p->street_rep;
    };
    env.vise_keys = vise_own_keys_in(p->runner, parent(p->self));   // 3.5.2: VISE's own keys (F4 opens its menu too)
    Places at;
    at.user_mods = p->root;
''')
