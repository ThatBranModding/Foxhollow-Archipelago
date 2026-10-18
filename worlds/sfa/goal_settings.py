def resolve_goal_modes(options):
    legacy = options.get("goal_completion", "collect")
    if legacy == "independent":
        legacy = "collect"
    modes = tuple(options.get(name, legacy) for name in ("spellstone_goal", "spirit_goal"))
    if any(mode not in ("collect", "place") for mode in modes):
        raise ValueError("Unknown SFA endgame requirement mode")
    return modes
