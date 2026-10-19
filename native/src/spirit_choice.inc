typedef int (*SfaSpiritChoiceCondition)(void *, unsigned char *, int);
typedef struct SfaSpiritChoiceSequence {
    void *target;
    float positionSteps[4];
    int16_t rotationSteps[4];
    unsigned char padding20[4];
    float fade, decay;
    int32_t curveId;
    void *curve;
    int16_t soundTimers[4], soundIds[4];
    float positionOffsets[4];
    int16_t rotationOffsets[3];
    signed char movement, slot;
    int16_t sequenceCounters[13];
    unsigned char padding7A[2];
    int32_t savedFrame;
    unsigned char sequenceFlags[28];
    void *commands, *animations;
    int16_t trackStarts[19], trackLengths[19];
    void (*freeCallback)(void);
    SfaSpiritChoiceCondition condition;
} SfaSpiritChoiceSequence;
_Static_assert(offsetof(SfaSpiritChoiceSequence, condition) == 0x108,
               "64-bit sequence condition layout");
static int (*g_choiceOriginalSequenceCallback)(GameObject *, GameObject *, void *, int);
static int (*g_orig_choiceSeqUpdate)(GameObject *, float);
static void (*g_orig_choiceDraw)(int);
static int (*g_choiceSequenceId)(void *);
static void (*g_choiceAnalog)(int, signed char *, signed char *);
static unsigned (*g_choiceButtons)(int);
static int (*g_choicePresent)(unsigned, unsigned, int) = ap_spirit_menu_present;
static void (*g_choiceHide)(void) = ap_spirit_menu_hide;
static SfaSpiritChoiceSequence *g_choiceUpdatingSequence;
static SfaSpiritChoiceCondition g_choiceOriginalCondition;
static int g_choiceActive, g_choiceCursor, g_choiceConfirmed;
static int g_choiceWaitNeutral, g_choiceAnalogLatched, g_choiceIgnoreInput;
static unsigned g_choiceMenuMask;
static int g_choiceHooksReady;
static int spirit_choice_context(void) {
    int map = runtime_map();
    return g_choiceHooksReady && (map == 7 || map == 0x42) && g_routingEnabled &&
           g_spiritPolicyKnown && ap_player_is_fox() && warpstone_menu_active();
}
static void spirit_choice_reset(void) {
    g_choiceActive = g_choiceCursor = g_choiceConfirmed = 0;
    g_choiceWaitNeutral = g_choiceAnalogLatched = g_choiceIgnoreInput = 0;
    g_choiceMenuMask = 0;
    g_kpChosenSpirit = 0;
    g_choiceHide();
}
static int spirit_choice_at(unsigned mask, int row) {
    for (int spirit = 2; spirit <= 5; ++spirit)
        if ((mask & (1u << spirit)) && row-- == 0)
            return spirit;
    return 0;
}
static int spirit_choice_count(unsigned mask) {
    int count = 0;
    for (int spirit = 2; spirit <= 5; ++spirit)
        count += !!(mask & (1u << spirit));
    return count;
}
static int spirit_choice_condition(void *context, unsigned char *obj, int option) {
    if (!spirit_choice_context())
        return g_choiceOriginalCondition(context, obj, option);
    signed char horizontal = 0, vertical = 0;
    g_choiceAnalog(0, &horizontal, &vertical);
    if (g_choiceWaitNeutral && horizontal <= 0)
        g_choiceWaitNeutral = 0;
    if (g_choiceActive && option >= 0x14 && option <= 0x19)
        return 0;
    unsigned choices = kp_spirit_choices();
    if (option == 0x16 && g_choiceConfirmed) {
        g_choiceConfirmed = 0;
        if (g_kpChosenSpirit < 2 || g_kpChosenSpirit > 5 || !(choices & (1u << g_kpChosenSpirit))) {
            g_kpChosenSpirit = 0;
            return 0;
        }
        preload_map(0x42);
        g_lockLevel(g_mapGetDirIdx(0x42), 0);
        g_lockLevel(g_mapGetDirIdx(7), 1);
        set_map_act(0x42, 2);
        return 1;
    }
    if (g_choiceConfirmed && option >= 0x14 && option <= 0x19)
        return 0;
    if (option == 0x17 && choices)
        return 0;
    if (option == 0x16 && choices) {
        if (horizontal > 0 && !g_choiceWaitNeutral) {
            if (!g_choicePresent(choices, g_releasedSpirits, 0))
                return 0;
            g_choiceMenuMask = choices;
            g_choiceActive = 1;
            g_choiceCursor = g_choiceAnalogLatched = 0;
            g_choiceIgnoreInput = 1;
            g_kpChosenSpirit = 0;
        }
        return 0;
    }
    return g_choiceOriginalCondition(context, obj, option);
}
static int spirit_choice_target(GameObject *obj, void *sequence) {
    if (!obj || !sequence || sequence != g_choiceUpdatingSequence || !spirit_choice_context() ||
        g_choiceSequenceId(sequence) != 0x35F)
        return 0;
    void *placement = 0;
    uint32_t ident = 0;
    memcpy(&placement, (unsigned char *)obj + 0x58, sizeof(placement));
    if (placement)
        memcpy(&ident, (unsigned char *)placement + 0x14, sizeof(ident));
    return ident == 0x189E || ident == 0x9E180000;
}
static void wrap_spirit_choice_condition(GameObject *obj, void *sequence) {
    if (!spirit_choice_target(obj, sequence))
        return;
    SfaSpiritChoiceSequence *state = sequence;
    if (state->condition && state->condition != spirit_choice_condition) {
        g_choiceOriginalCondition = state->condition;
        state->condition = spirit_choice_condition;
    }
}
static int spirit_choice_sequence_callback(GameObject *obj, GameObject *source, void *sequence,
                                           int action) {
    int result = g_choiceOriginalSequenceCallback(obj, source, sequence, action);
    wrap_spirit_choice_condition(obj, sequence);
    return result;
}
static int hook_spiritChoiceSeqUpdate(GameObject *obj, float delta) {
    SfaSpiritChoiceSequence *state = 0;
    if (obj && g_choiceHooksReady && g_routingEnabled && g_spiritPolicyKnown &&
        ap_player_is_fox() && (runtime_map() == 7 || runtime_map() == 0x42))
        memcpy(&state, (unsigned char *)obj + 0x100, sizeof(state));
    SfaSpiritChoiceSequence *previous = g_choiceUpdatingSequence;
    SfaSpiritChoiceCondition previousCondition = g_choiceOriginalCondition;
    int (*previousCallback)(GameObject *, GameObject *, void *, int) =
        g_choiceOriginalSequenceCallback;
    GameObject *target = state ? state->target : 0;
    g_choiceUpdatingSequence = state;
    int wrapped = 0;
    if (state) {
        wrap_spirit_choice_condition(target, state);
        if (spirit_choice_target(target, state)) {
            memcpy(&g_choiceOriginalSequenceCallback, (unsigned char *)target + 0x108,
                   sizeof(g_choiceOriginalSequenceCallback));
            if (g_choiceOriginalSequenceCallback &&
                g_choiceOriginalSequenceCallback != spirit_choice_sequence_callback) {
                void *replacement = (void *)spirit_choice_sequence_callback;
                memcpy((unsigned char *)target + 0x108, &replacement, sizeof(replacement));
                wrapped = 1;
            }
        }
    }
    int result = g_orig_choiceSeqUpdate(obj, delta);
    if (wrapped) {
        void *callback = 0;
        memcpy(&callback, (unsigned char *)target + 0x108, sizeof(callback));
        if (callback == (void *)spirit_choice_sequence_callback)
            memcpy((unsigned char *)target + 0x108, &g_choiceOriginalSequenceCallback,
                   sizeof(g_choiceOriginalSequenceCallback));
    }
    if (state && state->condition == spirit_choice_condition)
        state->condition = g_choiceOriginalCondition;
    g_choiceOriginalSequenceCallback = previousCallback;
    g_choiceUpdatingSequence = previous;
    g_choiceOriginalCondition = previousCondition;
    return result;
}
static void update_spirit_choice_input(void);
static void process_spirit_choice(void) {
    if (g_choiceActive && !spirit_choice_context()) {
        spirit_choice_reset();
        return;
    }
    if (runtime_map() != 7 && runtime_map() != 0x42 && !navigation_busy())
        spirit_choice_reset();
    if (g_choiceActive)
        update_spirit_choice_input();
}
static void hook_spiritChoiceDraw(int arg) {
    if (!g_choiceActive || !spirit_choice_context())
        g_orig_choiceDraw(arg);
}
static void update_spirit_choice_input(void) {
    unsigned choices = kp_spirit_choices();
    int count = spirit_choice_count(choices);
    if (!count) {
        spirit_choice_reset();
        return;
    }
    if (choices != g_choiceMenuMask) {
        g_choiceMenuMask = choices;
        g_choiceCursor = 0;
    }
    signed char horizontal = 0, vertical = 0;
    g_choiceAnalog(0, &horizontal, &vertical);
    unsigned buttons = g_choiceButtons(0);
    if (g_choiceIgnoreInput) {
        g_choiceIgnoreInput = 0;
    } else {
        int direction = 0;
        if (buttons & 0x8u)
            direction = -1;
        else if (buttons & 0x4u)
            direction = 1;
        else if (!g_choiceAnalogLatched && (vertical > 40 || vertical < -40))
            direction = vertical > 0 ? -1 : 1;
        g_choiceAnalogLatched = vertical > 40 || vertical < -40;
        if (direction)
            g_choiceCursor = (g_choiceCursor + direction + count + 1) % (count + 1);
        if ((buttons & 0x200u) || ((buttons & 0x100u) && g_choiceCursor == count)) {
            spirit_choice_reset();
            g_choiceWaitNeutral = 1;
            return;
        }
        if (buttons & 0x100u) {
            g_kpChosenSpirit = spirit_choice_at(choices, g_choiceCursor);
            g_choiceConfirmed = 1;
            g_choiceActive = 0;
            g_choiceHide();
            return;
        }
    }
    if (!g_choicePresent(choices, g_releasedSpirits, g_choiceCursor))
        spirit_choice_reset();
}
static void spirit_choice_install(FhMod *mod, const FhModHost *host) {
    g_choiceAnalog =
        (void (*)(int, signed char *, signed char *))host->symbolAddress(mod, "padGetAnalogInput");
    g_choiceButtons = (unsigned (*)(int))host->symbolAddress(mod, "getButtonsJustPressed");
    g_choiceSequenceId = (int (*)(void *))host->symbolAddress(mod, "animatedObjGetSeqId");
    if (!g_choiceAnalog || !g_choiceButtons || !g_choiceSequenceId || !g_lockLevel ||
        !g_mapGetDirIdx || !g_setMapAct || !g_orig_loadMapAndParent ||
        !host->symbolAddress(mod, "ObjSeq_update") ||
        !host->symbolAddress(mod, "WarpstoneUI_showUI")) {
        logi("WarpStone spirit chooser unavailable: required game UI APIs are missing.");
        return;
    }
    install_trace_hook("ObjSeq_update", (void *)hook_spiritChoiceSeqUpdate,
                       (void **)&g_orig_choiceSeqUpdate);
    install_trace_hook("WarpstoneUI_showUI", (void *)hook_spiritChoiceDraw,
                       (void **)&g_orig_choiceDraw);
    g_choiceHooksReady = g_orig_choiceSeqUpdate && g_orig_choiceDraw;
    if (!g_choiceHooksReady)
        logi("WarpStone spirit chooser unavailable: a required hook could not be installed.");
}
