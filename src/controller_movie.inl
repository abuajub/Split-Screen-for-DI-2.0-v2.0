// The PC movies already have TextFields for these hints. Keep their positions
// and update the fields on the owning player's live movie.
static bool GfxFindPath(const GfxValue& object, const char* path, GfxValue* out) {
    const char* dot = strchr(path, '.');
    if (!dot) return GfxGet(object, path, out);
    char name[64];
    const size_t count = dot - path;
    if (count >= sizeof name) return false;
    memcpy(name, path, count);
    name[count] = 0;
    GfxValue member{};
    const bool found = GfxGet(object, name, &member) && GfxFindPath(member, dot + 1, out);
    GfxFree(&member);
    return found;
}

static void* GfxMovieRoot(const uint8_t* movie) {
    // The movie wrapper is the same one used by the stock CallFlashFunction.
    if (!Readable(movie, 0x30)) return nullptr;
    auto* bridge = *reinterpret_cast<uint8_t* const*>(movie + 0x2c);
    if (!Readable(bridge, 0x10)) return nullptr;
    auto* root = *reinterpret_cast<void**>(bridge + 0xc);
    if (!Readable(root, 4) || *reinterpret_cast<uint32_t*>(root) != 0x160308c + g_delta) return nullptr;
    return root;
}

static bool GfxMovieField(void* screen, const char* path, GfxValue* out) {
    auto* fields = static_cast<uint8_t*>(screen) + game::kScreenMovie;
    if (!Readable(fields, 8)) return false;
    const auto* movie = *reinterpret_cast<uint8_t**>(fields);
    if (!movie) {
        const auto* clip = *reinterpret_cast<GfxValue**>(fields + 4);
        return Readable(clip, sizeof *clip) && GfxFindPath(*clip, path, out);
    }
    auto* root = GfxMovieRoot(movie);
    if (!root) return false;
    auto getVariable = At<bool(__thiscall*)(void*, GfxValue*, const char*)>(0x9c4930);
    char full[144];
    for (const char* prefix : {"_root.", "_root.xxx.", "root."}) {
        snprintf(full, sizeof full, "%s%s", prefix, path);
        if (getVariable(root, out, full) && (out->type & 0x8f) >= 8) return true;
        GfxFree(out);
    }
    return false;
}

static const char* GfxString(const GfxValue& value) {
    if ((value.type & 0x8f) != 6 || !value.data) return nullptr;
    if (!(value.type & 0x40)) return static_cast<const char*>(value.data);
    if (!Readable(value.data, sizeof(const char*))) return nullptr;
    return *static_cast<const char* const*>(value.data);
}

static void SetFlashValue(const GfxValue& field, const char* property, const GfxValue& value) {
    if (!field.iface || !GfxIsDisplay(field)) return;
    At<bool(__fastcall*)(void*, void*, void*, const char*, const GfxValue*, int)>(game::kGfxSetMember)
        (field.iface, nullptr, field.data, property, &value, 1);
}

static void SetFlashField(const GfxValue& field, const char* property, const char* valueText) {
    if (!field.iface || !GfxIsDisplay(field)) return;
    GfxValue current{};
    bool same = false;
    if (GfxGet(field, property, &current)) {
        const auto* old = GfxString(current);
        same = old && !strcmp(old, valueText);
    }
    GfxFree(&current);
    if (same) return;
    GfxValue value{};
    value.type = 6;
    value.data = const_cast<char*>(valueText);
    SetFlashValue(field, property, value);
}

struct ControllerBadge {
    const char* key;
    const char* text;
    unsigned color;
};

static const ControllerBadge* FindControllerBadge(const char* key) {
    static const ControllerBadge badges[] = {
        {"buttonX", "X", 0x1265b5}, {"buttonY", "Y", 0x8e6200}, {"buttonB", "B", 0xa92e37},
        {"buttonLT", "LT", 0x263e59}, {"buttonRT", "RT", 0x263e59},
        {"buttonLB", "LB", 0x263e59}, {"buttonRB", "RB", 0x263e59},
        {"buttonStart", "START", 0x263e59},
        {"LStick_Left", "L<", 0x263e59}, {"LStick_Right", "L>", 0x263e59},
    };
    if (!key) return nullptr;
    for (const auto& badge : badges) if (!strcmp(badge.key, key)) return &badge;
    return nullptr;
}

static void SetFlashFlag(const GfxValue& field, const char* property, bool enabled) {
    GfxValue value{};
    value.type = 2;
    value.i = enabled;
    SetFlashValue(field, property, value);
}

static void SetFlashNumber(const GfxValue& field, const char* property, double number) {
    GfxValue value{};
    value.type = 5;
    value.num = number;
    SetFlashValue(field, property, value);
}

// Use the original Flash field as a badge. This also works for movies
// whose image loader does not resolve controller textures in HTML text.
static void SetFlashGlyph(const GfxValue& field, const char* glyph) {
    const auto* badge = FindControllerBadge(glyph);
    if (!badge) {
        SetFlashFlag(field, "background", false);
        SetFlashFlag(field, "border", false);
        SetFlashField(field, "text", "");
        return;
    }
    char text[24];
    snprintf(text, sizeof text, " %s ", badge->text);
    SetFlashNumber(field, "backgroundColor", badge->color);
    SetFlashNumber(field, "borderColor", 0x8aabc8);
    SetFlashNumber(field, "textColor", 0xffffff);
    SetFlashFlag(field, "background", true);
    SetFlashFlag(field, "border", true);
    SetFlashField(field, "text", text);
}

static bool SetCollectionBadge(void* screen, const char* path, const char* glyph, const char* anchor = "center") {
    GfxValue field{};
    const bool found = GfxMovieField(screen, path, &field);
    if (found) {
        if (glyph) {
            // Word wrapping keeps the original field width even with autoSize enabled.
            SetFlashFlag(field, "wordWrap", false);
            SetFlashField(field, "autoSize", anchor);
        }
        SetFlashGlyph(field, glyph);
    }
    GfxFree(&field);
    return found;
}

static bool SetMovieText(void* screen, const char* path, const char* text) {
    GfxValue field{};
    const bool found = GfxMovieField(screen, path, &field);
    if (found) SetFlashField(field, "text", text);
    GfxFree(&field);
    return found;
}

static void SetCollectionMovieHints(void* screen, unsigned flags, unsigned discSlot, const char* filterTitle) {
    const bool gamepad = (flags & 16) != 0;
    SetCollectionBadge(screen, "characterInfoBar.characterCostume.toggleCostumeHint", gamepad && (flags & 4) ? "buttonX" : nullptr);
    SetCollectionBadge(screen, "characterInfoBar.characterLevel.levelUpHint", gamepad && (flags & 2) ? "buttonY" : nullptr);
    const bool left = SetCollectionBadge(screen, "mc_ribbon.button_left_label", gamepad ? "buttonLT" : nullptr, "left");
    const bool right = SetCollectionBadge(screen, "mc_ribbon.button_right_label", gamepad ? "buttonRT" : nullptr, "right");
    SetCollectionBadge(screen, "mc_ribbon.stick_left_l_label", gamepad ? "LStick_Left" : nullptr, "left");
    SetCollectionBadge(screen, "mc_ribbon.stick_left_r_label", gamepad ? "LStick_Right" : nullptr, "right");
    static bool logged = false;
    if (gamepad && left && right && !logged) { Log("Collection: compact gamepad badges updated"); logged = true; }
    if (gamepad && (flags & 1) && filterTitle) {
        char title[768];
        snprintf(title, sizeof title, "LB %s", filterTitle);
        SetMovieText(screen, "filterClip.filterTitle", title);
    }
    for (unsigned index = 0; index != 3; ++index) {
        char path[64];
        snprintf(path, sizeof path, "coinTabs.Tab%u.moreInfoHint", index);
        SetCollectionBadge(screen, path, gamepad && (flags & 32) && discSlot == index + 1 ? "buttonY" : nullptr);
        snprintf(path, sizeof path, "coinTabs.Tab%u.removeHint", index);
        SetCollectionBadge(screen, path, gamepad && discSlot == index + 1 ? "buttonX" : nullptr);
    }
}

static bool InvokeFlashField(const GfxValue& object, const char* method, GfxValue* result, const GfxValue& argument) {
    if (!object.iface || !GfxIsDisplay(object)) return false;
    return At<bool(__fastcall*)(void*, void*, void*, GfxValue*, const char*, const GfxValue*, unsigned, int)>(0x9c8c60)
        (object.iface, nullptr, object.data, result, method, &argument, 1, 1);
}

static bool InvokeFlashField(const GfxValue& object, const char* method, GfxValue* result, const char* text) {
    GfxValue argument{};
    argument.type = 6;
    argument.data = const_cast<char*>(text);
    return InvokeFlashField(object, method, result, argument);
}

static void SetRespecButtonBadge(void* screen, const GfxValue& button, bool enabled) {
    constexpr char badgeName[] = "ssModRespecHint";
    GfxValue label{}, badge{}, child{};
    GfxGet(button, "currentLabel", &label);
    const char* state = GfxString(label);
    const bool show = enabled && state && !strcmp(state, "active");
    InvokeFlashField(button, "getChildByName", &badge, badgeName);
    if (show && !GfxIsDisplay(badge)) {
        GfxFree(&badge);
        auto* fields = static_cast<uint8_t*>(screen) + game::kScreenMovie;
        auto* root = GfxMovieRoot(*reinterpret_cast<uint8_t**>(fields));
        if (root) {
            // GFx::Movie::CreateObject in the checked AS3 movie vtable.
            At<void(__thiscall*)(void*, GfxValue*, const char*, const GfxValue*, unsigned)>(0x9c3bb0)
                (root, &badge, "flash.text.TextField", nullptr, 0);
        }
        if (GfxIsDisplay(badge)) {
            SetFlashField(badge, "name", badgeName);
            SetFlashField(badge, "autoSize", "left");
            SetFlashFlag(badge, "mouseEnabled", false);
            SetFlashFlag(badge, "selectable", false);
            SetFlashFlag(badge, "embedFonts", true);
            SetFlashNumber(badge, "x", 88);
            SetFlashNumber(badge, "y", 8);
            SetFlashGlyph(badge, "buttonY");
            SetFlashField(badge, "htmlText", "<font face=\"$Header\" size=\"28\" color=\"#ffffff\"><b> Y </b></font>");
            InvokeFlashField(button, "addChild", &child, badge);
        }
    }
    SetFlashFlag(badge, "visible", show);
    GfxFree(&child);
    GfxFree(&badge);
    GfxFree(&label);
}

static void SetRespecMovieHint(void* screen, bool enabled) {
    GfxValue stub{}, count{}, header{}, button{}, first{};
    first.type = 5;
    const bool hasStub = GfxMovieField(screen, "headerStub", &stub);
    if (hasStub && GfxGet(stub, "numChildren", &count)) {
        const auto type = count.type & 0x8f;
        const bool hasHeader = type == 5 ? count.num > 0 : (type == 3 || type == 4) && count.i > 0;
        if (hasHeader && InvokeFlashField(stub, "getChildAt", &header, first) && GfxGet(header, "mc_respec", &button))
            SetRespecButtonBadge(screen, button, enabled);
    }
    GfxFree(&button);
    GfxFree(&header);
    GfxFree(&count);
    GfxFree(&stub);
}

static void SetRoundDiscMovieLock(void* screen, const char* name) {
    if (!name || !*name) return;
    GfxValue list{}, disc{}, label{}, result{};
    if (GfxMovieField(screen, "mc_ribbon.avaList", &list) &&
        InvokeFlashField(list, "GetElementWithID", &disc, name) && GfxIsDisplay(disc)) {
        GfxGet(disc, "currentLabel", &label);
        const char* current = GfxString(label);
        if (!current || strcmp(current, "locked")) InvokeFlashField(disc, "gotoAndPlay", &result, "locked");
    }
    GfxFree(&result);
    GfxFree(&label);
    GfxFree(&disc);
    GfxFree(&list);
}

static void SetP2DiscMeterGlyphs(void* screen) {
    const char* paths[] = {"d0.buttonPrompt", "d1.buttonPrompt"};
    const char* labels[] = {"Scn_PowerDiskTopReady", "Scn_PowerDiskBottomReady"};
    for (unsigned i = 0; i != 2; ++i) {
        GfxValue prompt{}, visible{}, field{}, current{};
        if (GfxMovieField(screen, paths[i], &prompt) && GfxGet(prompt, "visible", &visible) &&
            (visible.type & 0x8f) == 2 && visible.i && GfxGet(prompt, "textField", &field) &&
            GfxGet(field, "text", &current)) {
            const char* text = GfxString(current);
            if (text && *text) {
                const char* translated = LookupPcLabel(labels[i], 1);
                if (translated && strstr(translated, "<img")) SetFlashField(field, "htmlText", translated);
            }
        }
        GfxFree(&current);
        GfxFree(&field);
        GfxFree(&visible);
        GfxFree(&prompt);
    }
}

static void SetHudMovieHint(void* screen, const char* key, const char* glyph, const char* label) {
    const auto* badge = FindControllerBadge(glyph);
    if (!key || !badge || !label) return;
    char caption[768];
    snprintf(caption, sizeof caption, "<img src=\"img://cbi_%s\" width=\"20\" height=\"20\" align=\"baseline\"/> %s", badge->key, label);
    GfxValue callouts{};
    if (GfxMovieField(screen, "calloutName", &callouts)) {
        for (char index = '0'; index <= '4'; ++index) {
            const char name[] = {index, 0};
            GfxValue callout{}, identifier{}, field{};
            if (GfxGet(callouts, name, &callout) && GfxGet(callout, "name", &identifier)) {
                const char* current = GfxString(identifier);
                if (current && !strcmp(current, key) && GfxGet(callout, "calloutText", &field))
                    SetFlashField(field, "text", caption);
            }
            GfxFree(&field);
            GfxFree(&identifier);
            GfxFree(&callout);
        }
    }
    GfxFree(&callouts);
}
