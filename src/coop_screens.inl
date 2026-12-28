// Applied after the game loads its Lua classes and before it reads ScreenDefinition.
static const char kLuaCoopScreens[] = R"lua(
local function localPair()
  return tonumber(Players_NumLocalPlayers()) == 2 and tonumber(Players_NumPlayers()) == 2
end

local function enableCoopChallenges(class)
  if not class or rawget(class, "__ssmod_multiplayer") then return end
  local multiplayer = class.IsMultiplayerEnabled
  if type(multiplayer) ~= "function" then return end
  class.IsMultiplayerEnabled = function(self, ...)
    return localPair() or multiplayer(self, ...)
  end
  class.__ssmod_multiplayer = true
end

enableCoopChallenges(ChallengeAdvertisement)
enableCoopChallenges(ChallengeInfo)

local info = ChallengeInfo
if info and info.ScreenDefinition and not info.AcceptInvitation and not rawget(info, "__ssmod_invite") then
  info.ScreenDefinition.playerBasedInput = true
  local keyDown, exitScreen = info.onKeyDown, info.ExitScreen
  function info:onKeyDown(key)
    if localPair() and key == KeyMap.GN_LST_SELECT and self.DataTable and not self.DataTable.IsHost then
      if not self:IsExitRequested() then
        self.closeOption = "acceptInvite"
        self:RequestExit()
      end
    else
      return keyDown(self, key)
    end
  end
  function info:ExitScreen()
    if localPair() and self.closeOption == "acceptInvite" then
      -- Keyboard, gamepad and mouse commit the same reply exactly once.
      self.closeOption = nil
      local player = self.InstanceData.playerNum
      local data = self.DataTable
      Activity_AcceptInvite(player, data.InviteID)
      Activity_StartActivityInvite(player, data.Description, data.Name, data.RouteType, data.IsHost)
    else
      return exitScreen(self)
    end
  end
  info.__ssmod_invite = true
end

local revive = Revive
if revive and revive.ScreenDefinition and not rawget(revive, "__ssmod_pause") then
  revive.ScreenDefinition.playerBasedInput = true
  local quitDelay = revive.SetQuitDelay
  function revive:SetQuitDelay(delay)
    local count = tonumber(Players_NumLocalPlayers())
    if (count == 1 or count == 2) and count == tonumber(Players_NumPlayers()) then
      self:ScheduleTimer("OS_ONE_SHOT", delay, "ShowQuitButton")
    else
      return quitDelay(self, delay)
    end
  end
  revive.__ssmod_pause = true
end

local function routeHudPrompts(hud)
  if not hud or rawget(hud, "__ssmod_gamepad") then return end
  local updatePrompt, update = hud.UpdateActionPrompt, hud.Update
  if type(updatePrompt) ~= "function" or type(update) ~= "function" then return end
  local buttons = {
    button_rtrigger = "buttonRT", button_rt = "buttonRT", button_ltrigger = "buttonLT",
    button_right = "buttonRB", button_left = "buttonLB",
    button_start = "buttonStart", button_west = "buttonX", hold_button_west = "buttonX"
  }
  local actions = {
    Scn_LittlePeople_Drop = "buttonB", Scn_Drop = "buttonB", Scn_LittlePeople_Throw = "buttonRT",
    Scn_Pickup = "buttonX", Scn_Talk = "buttonX", Scn_DriveCar = "buttonX", Scn_EnterTurret = "buttonX"
  }
  local original = hud.GetControllerBeingUsed
  function hud:GetControllerBeingUsed()
    local player = self.InstanceData.playerNum
    return (SSMod_CollectionButtons(player) >= 0 and
      (player ~= 0 or not UI_KeyboardUsedLast())) or (original and original(self)) or false
  end
  function hud:UpdateActionPrompt(prompt)
    if SSMod_SharedView() == 1 then return end
    if self:GetControllerBeingUsed() and
        (prompt:match("^Scn_ToggleMouse:") or prompt:match("^Scn_Shoot")) then return end
    return updatePrompt(self, prompt)
  end
  function hud:Update(...)
    if self.movieIsLoaded then
      if SSMod_SharedView() == 1 then
        if not self.__ssmod_hidden then
          self.__ssmod_hidden = true
          self:CallFlashFunction("_root.Off")
          for _, prompt in ipairs(self.DisplayedActionPrompts or {}) do
            self:CallFlashFunction("_root.FadeCallout", prompt.button_text)
          end
          self.DisplayedActionPrompts, self.RequestedActionPrompts, self.displayedPromptCount = {}, {}, 0
        end
        return
      elseif self.__ssmod_hidden then
        self.__ssmod_hidden = nil
        self:CallFlashFunction("_root.On")
      end
    end
    local result = update(self, ...)
    if self.movieIsLoaded and self:GetControllerBeingUsed() and self.DisplayedActionPrompts then
      for _, prompt in ipairs(self.DisplayedActionPrompts) do
        local glyph = actions[prompt.text] or buttons[prompt.button_text]
        if not glyph and prompt.text and prompt.text:match("^Scn_Throw") then glyph = "buttonRT" end
        if glyph then
          local caption = Translator_TranslateString(prompt.text, true, self.InstanceData.playerNum)
          if type(caption) == "string" then
            self:CallFlashFunction("_root.SSModSetHudHint", prompt.button_text, glyph, caption)
          end
        end
      end
    end
    return result
  end
  hud.__ssmod_gamepad = true
end
routeHudPrompts(hud_controller_prompts)
routeHudPrompts(hud_controller_prompts_avatar)

for _, screen in pairs({reader = VirtualReader, filter = VirtualReaderFilterChooser, level = UpSell}) do
  if screen.ScreenDefinition then screen.ScreenDefinition.playerBasedInput = true end
end
local skillTree = SkillTreeGrid
if skillTree and skillTree.ScreenDefinition and not rawget(skillTree, "__ssmod_respec") and platform == "TARGET_WIN32" then
  skillTree.ScreenDefinition.playerBasedInput = true
  local keyDown, buttonPressed = skillTree.onKeyDown, skillTree.ButtonPressed
  local movieLoaded, shown = skillTree.MovieLoaded, skillTree.onShown
  local function updateRespecHint(self)
    local player = self.InstanceData.playerNum
    self:CallFlashFunction("_root.SSModSetRespecHint", SSMod_CollectionButtons(player) >= 0 and 1 or 0)
  end
  function skillTree:MovieLoaded(...)
    local result = movieLoaded(self, ...)
    updateRespecHint(self)
    return result
  end
  function skillTree:onShown(...)
    local result = shown(self, ...)
    updateRespecHint(self)
    return result
  end
  function skillTree:ButtonPressed(option)
    if option ~= "Respec" then return buttonPressed(self, option) end
    local player = self.InstanceData.playerNum
    if not self.DataTable or self:GetHeaderData(nil, "respecState") ~= "active" or
        UI.GetHandleFromName("UpSell", player) ~= UI.INVALID_UI_HANDLE then return end
    local handle = self:AddScreen({screenName = "UpSell", playerNum = player})
    if not handle or handle == UI.INVALID_UI_HANDLE then return end
    self:CallScreenFunction(handle, "SetCharacterBySKU", self.DataTable.avatarId or VirtualReader_GetCurrentAvatarSku())
    self:CallScreenFunction(handle, "SetIsRespec")
    self:CallScreenFunction(handle, "SetUpSellItem", "Respec")
  end
  function skillTree:onKeyDown(key)
    updateRespecHint(self)
    if key == KeyMap.GN_LST_NORTH and SSMod_CollectionButtons(self.InstanceData.playerNum) >= 0 then
      if self.DataTable and not self.infoPopEnabled and not self:ShouldAbortSkilltree() then
        self:ButtonPressed("Respec")
      end
      return
    end
    return keyDown(self, key)
  end
  skillTree.__ssmod_respec = true
end

local upsell = UpSell
if upsell and not rawget(upsell, "__ssmod_levelup") and upsell.PurchaseWithSparks then
  local setItem, purchase = upsell.SetUpSellItem, upsell.PurchaseWithSparks
  function upsell:SetUpSellItem(item)
    if item == "LevelUp" and self.isLevelUp and platform == "TARGET_WIN32" and not UI_IsPlalaGame() then
      self.curItem = item
      self:CallFlashFunction("_root.InitUpSell", item)
    else
      return setItem(self, item)
    end
  end
  function upsell:PurchaseWithSparks(...)
    local player = self.InstanceData.playerNum
    local levelUp = player == 1 and self:IsUpSellItemLevelUp()
    local result = purchase(self, ...)
    if levelUp then
      local handle = UI.GetHandleFromName("VirtualReader", player)
      if handle ~= UI.INVALID_UI_HANDLE then self:CallScreenFunction(handle, "RebuildBuildMenuOptions") end
    end
    return result
  end
  upsell.__ssmod_levelup = true
end
)lua";

static void* __cdecl CoopScreenDefinition(void* out, void** classRef, const char* field, int raw) {
    void* L = classRef ? *classRef : nullptr;
    if (L) {
        auto getTop = At<int(__cdecl*)(void*)>(game::kLuaGetTop);
        auto setTop = At<void(__cdecl*)(void*, int)>(game::kLuaSetTop);
        auto load = At<int(__cdecl*)(void*, const char*, size_t, const char*)>(game::kLuaLoadBuffer);
        auto call = At<int(__cdecl*)(void*, int, int, int)>(game::kLuaPCall);
        int top = getTop(L);
        RegisterControllerUI(L);
        int status = load(L, kLuaCoopScreens, sizeof kLuaCoopScreens - 1, "=splitscreen_mod_screens");
        if (!status) status = call(L, 0, 0, 0);
        if (status) {
            const char* error = At<const char*(__cdecl*)(void*, int, size_t*)>(game::kLuaToLString)(L, -1, nullptr);
            Log("Co-op screens Lua error: %s", error ? error : "?");
        }
        setTop(L, top);
    }
    return At<void*(__cdecl*)(void*, void**, const char*, int)>(0x730470)(out, classRef, field, raw);
}

static int __cdecl PurchaseRespecForPlayer(int player, void* L) {
    if (player == 0 && g_p2Wanted && CallerPlayer(L) == 1) player = 1;
    return At<int(__cdecl*)(int)>(0xe75020)(player);
}

template<uint32_t Original>
static int __stdcall CursorForScreen(void* L) {
    if (g_p2Wanted && CallerPlayer(L, false, true) == 1) return 0;
    return At<int(__stdcall*)(void*)>(Original)(L);
}

static int __stdcall KeyboardUsedForScreen(void* L) {
    const int player = g_p2Wanted ? CallerPlayer(L, false, true) : -1;
    if (player == 1 || (player == 0 && g_shareSingleGamepad)) {
        At<void(__cdecl*)(void*, int)>(0x469ca0)(L, player == 0);
        return 1;
    }
    return At<int(__stdcall*)(void*)>(0xb2df70)(L);
}

static void InstallPlayerScreenInput() {
    const struct Binding { uint32_t address, original; void* replacement; } bindings[] = {
        {0xb6add0, 0xb2df30, (void*)&CursorForScreen<0xb2df30>},
        {0xb6ade9, 0xb2df50, (void*)&CursorForScreen<0xb2df50>},
        {0xb6ae02, 0xb2df70, (void*)&KeyboardUsedForScreen},
    };
    for (const auto& binding : bindings) {
        auto* op = At<uint8_t*>(binding.address);
        uint32_t original = binding.original + g_delta;
        if (!Readable(op, 6) || op[0] != 0xb8 || op[5] != 0x50 || memcmp(op + 1, &original, 4)) {
            Log("SKIP per-player cursor: incompatible Lua binding");
            return;
        }
    }
    for (const auto& binding : bindings) {
        auto* operand = At<uint8_t*>(binding.address + 1);
        DWORD protection;
        if (!VirtualProtect(operand, 4, PAGE_EXECUTE_READWRITE, &protection)) {
            Log("SKIP per-player cursor: cannot write Lua binding");
            return;
        }
        memcpy(operand, &binding.replacement, 4);
        DWORD previous;
        VirtualProtect(operand, 4, protection, &previous);
        FlushInstructionCache(GetCurrentProcess(), operand, 4);
    }
    Log("Per-player cursor hooks installed");
}

static void InstallPlayerLabels() {
    constexpr uint32_t translate = 0x8225a0;
    constexpr uint32_t sites[] = {0x827dc9, 0x829388, 0x82953c};
    for (auto site : sites) {
        if (!coop::MatchesCall({site, translate, (void*)&TranslatePlayerLabel})) {
            Log("SKIP per-player labels: incompatible translation call");
            return;
        }
    }
    for (auto site : sites) {
        if (!HookInputCall(site, translate, (void*)&TranslatePlayerLabel)) return;
    }
    g_playerLabelHooks = true;
    Log("Per-player controller labels installed");
}

static void InstallCoopScreens() {
    InstallPlayerScreenInput();
    InstallPlayerLabels();
    // The Lua wrapper leaves its state pointer on the stack after reading the player argument.
    constexpr uint8_t respecArgs[] = {0x8b, 0x44, 0x24, 0x04, 0x6a, 0x01, 0x50, 0xe8, 0xe4, 0x66, 0x93, 0xff, 0x50};
    const auto* respec = At<const uint8_t*>(0xb34db0);
    if (!Readable(respec, sizeof respecArgs) || memcmp(respec, respecArgs, sizeof respecArgs) ||
        !HookInputCall(0xb34dbd, 0xe75020, (void*)&PurchaseRespecForPlayer))
        Log("SKIP P2 respec: incompatible Lua wrapper");
    if (HookInputCall(0x124bbb1, 0x730470, (void*)&CoopScreenDefinition)) Log("Co-op screen hooks installed");
    else Log("SKIP co-op screens: incompatible definition loader");
}

constexpr uint32_t kSelectFigureProgress = 0xda9460;

struct FigureProgressRecord {
    uint32_t sku, lastUsed;
    float experience;
    uint32_t upgrades[2];
    uint32_t reserved14, tagLow, tagHigh;
    uint8_t level;
    uint8_t reserved21[0x18];
    uint8_t flags;
    uint8_t reserved3a[6];
};
static_assert(sizeof(FigureProgressRecord) == 0x40);
static_assert(offsetof(FigureProgressRecord, upgrades) == 0x0c);
static_assert(offsetof(FigureProgressRecord, level) == 0x20);
static_assert(offsetof(FigureProgressRecord, flags) == 0x39);

static int __fastcall SelectGuestFigureProgress(void* storage, void*, int player, uint32_t sku,
                                                 uint32_t tagLow, uint32_t tagHigh, int assign, int update) {
    const int index = coop::Method<int>(kSelectFigureProgress, storage, player, sku, tagLow, tagHigh, assign, update);
    if (!g_p2Wanted || player != 1 || !sku || sku != g_p2Tag || tagLow != sku || tagHigh != 1 ||
        !Readable(storage, 0x20)) return index;

    auto* records = coop::Field<FigureProgressRecord*>(storage, 0x14);
    const auto count = coop::Field<uint32_t>(storage, 0x18);
    if (unsigned(index) >= count || count > SIZE_MAX / sizeof(*records) ||
        !Readable(records, count * sizeof(*records))) return index;

    auto& current = records[index];
    if (current.sku != sku || current.tagLow != tagLow || current.tagHigh != tagHigh) return index;
    const bool emptyProgress = current.experience == 0 && !(current.upgrades[0] | current.upgrades[1]);
    if (current.level >= 20 && !emptyProgress) return index;

    // My Collection selects the highest saved level for a SKU. Restore its
    // experience and purchased upgrades together before the game applies them.
    const FigureProgressRecord* saved = nullptr;
    for (uint32_t i = 0; i < count; ++i) {
        const auto& candidate = records[i];
        if (&candidate == &current || candidate.sku != sku || (candidate.flags & 2) ||
            candidate.level == 0 || candidate.level > 20) continue;
        if (!saved || candidate.level > saved->level ||
            (candidate.level == saved->level && candidate.experience > saved->experience)) saved = &candidate;
    }
    if (!saved) return index;
    const bool savedProgress = saved->experience > 0 || (saved->upgrades[0] | saved->upgrades[1]);
    if (saved->level > current.level || (saved->level == current.level && emptyProgress && savedProgress)) {
        current.level = saved->level;
        current.experience = saved->experience;
        memcpy(current.upgrades, saved->upgrades, sizeof(current.upgrades));
        Log("P2: restored figure %08x progression (level %u, upgrades %08x:%08x)",
            sku, unsigned(current.level), current.upgrades[0], current.upgrades[1]);
    }
    return index;
}

static void InstallGuestFigureProgress() {
    // Figure placement, profile restore and world transitions select records here.
    const uint32_t sites[] = {0xdbc440, 0xdbc6ae, 0xdc60ab, 0xdc6258, 0xdc6456};
    for (uint32_t site : sites) {
        if (!coop::MatchesCall({site, kSelectFigureProgress, (void*)&SelectGuestFigureProgress})) {
            Log("SKIP P2 figure progression: incompatible call %08x", site);
            return;
        }
    }
    for (uint32_t site : sites) {
        if (!HookInputCall(site, kSelectFigureProgress, (void*)&SelectGuestFigureProgress)) return;
    }
    Log("P2 figure progression hooks installed");
}

// The signed-in profile belongs to the host even when its controller is
// temporarily routed to the guest. Same two progression sites as in the Lab.
static int __cdecl ProgressionPlayerForProfile(int profile) {
    constexpr uint32_t stock = 0x10cca90;
    if (profile == 0 && g_shareSingleGamepad && g_p2Wanted) {
        void* players = GamePlayers();
        auto* service = coop::Global<uint8_t*>(0x19a2944);
        if (coop::LocalPair(players) && Readable(service, 0x2c) && coop::Field<int>(service, 0x28) != -1 &&
            !At<bool(__cdecl*)()>(coop::kInFrontEnd)()) {
            const int host = coop::Method<int>(coop::kPrimaryPlayer, players);
            if (unsigned(host) < 4) return host;
        }
    }
    return At<int(__cdecl*)(int)>(stock)(profile);
}

static void InstallProgressionHooks() {
    constexpr uint32_t stock = 0x10cca90;
    const coop::CameraCall save = {0x10fad1a, stock, (void*)&ProgressionPlayerForProfile};
    const coop::CameraCall restore = {0x12d8b8a, stock, (void*)&ProgressionPlayerForProfile};
    if (!coop::MatchesCall(save) || !coop::MatchesCall(restore)) {
        Log("SKIP co-op progression: incompatible profile lookup");
        return;
    }
    if (HookInputCall(save.site, save.target, save.hook) &&
        HookInputCall(restore.site, restore.target, restore.hook))
        Log("Co-op profile progression hooks installed");
}
