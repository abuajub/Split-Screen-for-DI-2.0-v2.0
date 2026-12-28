-- Gameplay layouts share the ordinary Controls screen and keep its stock settings.
local messages = {
  English = {
    "Keyboard and mouse", "Gamepad", {"Character", "Flight", "Car", "Aircraft"}, "Reset this category",
    "Press the new key or mouse button. Esc cancels.", "Press the new button. Start or Esc cancels.",
    "Connect a gamepad to assign a button.", "The controls could not be saved.",
    "Hold E to clear this slot.", "Hold X on the gamepad or E on the keyboard to clear this slot."
  },
  Russian = {
    "Клавиатура и мышь", "Геймпад", {"Персонаж", "Полёт", "Машина", "Самолёт"}, "Сбросить настройки раздела",
    "Нажмите новую клавишу или кнопку мыши. Esc — отмена.", "Нажмите новую кнопку. Start или Esc — отмена.",
    "Подключите геймпад, чтобы назначить кнопку.", "Не удалось сохранить управление.",
    "Удерживайте E, чтобы снять привязку.", "Чтобы снять привязку, удерживайте X на геймпаде или E на клавиатуре."
  },
  French = {
    "Clavier et souris", "Manette", {"Personnage", "Vol", "Voiture", "Avion"}, "Réinitialiser cette catégorie",
    "Appuyez sur une touche ou un bouton de la souris. Échap annule.", "Appuyez sur un bouton. Start ou Échap annule.",
    "Connectez une manette pour attribuer un bouton.", "Impossible d’enregistrer les commandes.",
    "Maintenez E pour effacer cette attribution.", "Maintenez X sur la manette ou E sur le clavier pour effacer cette attribution."
  },
  German = {
    "Tastatur und Maus", "Controller", {"Figur", "Flug", "Auto", "Flugzeug"}, "Kategorie zurücksetzen",
    "Drücke die neue Taste oder Maustaste. Esc bricht ab.", "Drücke die neue Taste. Start oder Esc bricht ab.",
    "Schließe einen Controller an, um eine Taste zu belegen.", "Die Steuerung konnte nicht gespeichert werden.",
    "Halte E gedrückt, um die Belegung zu löschen.", "Halte X am Controller oder E auf der Tastatur gedrückt, um die Belegung zu löschen."
  },
  Spanish = {
    "Teclado y ratón", "Mando", {"Personaje", "Vuelo", "Coche", "Avión"}, "Restablecer esta categoría",
    "Pulsa la nueva tecla o botón del ratón. Esc cancela.", "Pulsa el nuevo botón. Start o Esc cancela.",
    "Conecta un mando para asignar un botón.", "No se pudieron guardar los controles.",
    "Mantén E pulsada para borrar esta asignación.", "Mantén X en el mando o E en el teclado para borrar esta asignación."
  },
  Portuguese = {
    "Teclado e mouse", "Controle", {"Personagem", "Voo", "Carro", "Avião"}, "Restaurar esta categoria",
    "Pressione a nova tecla ou botão do mouse. Esc cancela.", "Pressione o novo botão. Start ou Esc cancela.",
    "Conecte um controle para atribuir um botão.", "Não foi possível salvar os controles.",
    "Segure E para limpar esta atribuição.", "Segure X no controle ou E no teclado para limpar esta atribuição."
  }
}

local function controlsMessages()
  local current = UI_GetCurrentLanguage()
  for index = 0, UI_GetNumSupportedLanguages() - 1 do
    local name, id = UI_GetSupportedLanguage(index)
    if name == current then
      if id == "Russian" or id == "German" then
        return messages[id]
      end
      local locale = ({FrenchPAL = "French", SpanishNTSC = "Spanish", BrazilianPortuguese = "Portuguese"})[id]
      return messages[locale] or messages.English
    end
  end
  return messages.English
end

local stockList = SettingsControls.listData
local stockEnter = SettingsControls.onEnter
local stockKeyDown = SettingsControls.onKeyDown
local stockGoBack = SettingsControls.GoBack
local stockSelectItem = SettingsControls.SelectItem
local stockRestore = SettingsControls.onRestore
local noInput, cancel, disconnected, clearKey, clearPadButton = -1, -2, -3, -4, -5
local unbound = -1
local pollInterval, clearHoldPolls = 0.1, 11

local function addLabel(screen, id, text, select)
  screen:AddListButton(id, function(s)
    s:QueueBindingInput(select)
  end)
  screen.listData[#screen.listData].text = text
end

function SettingsControls:QueueBindingInput(callback)
  if self.bindingCapture or self.bindingInput then
    return
  end
  -- Finish dispatching the current input before the Flash list is rebuilt.
  self.bindingInput = callback
  self.bindingInputTimer = self:ScheduleTimer("ONE_SHOT", 0.03, "ApplyBindingInput")
end

function SettingsControls:ApplyBindingInput()
  local callback = self.bindingInput
  if not callback then
    return
  end
  self.bindingInputTimer = self:ScheduleTimer("ONE_SHOT", 0.12, "ReleaseBindingInput")
  callback(self)
end

function SettingsControls:ReleaseBindingInput()
  self.bindingInputTimer = nil
  self.bindingInput = nil
end

function SettingsControls:SelectItem(id)
  if not self.bindingInput and not self.bindingCapture and self.listData and self.listData[tonumber(id)] then
    return stockSelectItem(self, id)
  end
end

function SettingsControls:onEnter()
  self.bindingMessages = controlsMessages()
  self.listData = {}
  for group = 0, 1 do
    if SSMod_HasActionBindings(group) then
      local selectedGroup = group
      local index = #self.listData + 1
      addLabel(self, "ssmod_bindings_" .. group, self.bindingMessages[group + 1], function(screen)
        screen.bindingMenuIndex = index
        screen:ShowBindingCategories(selectedGroup, 1)
      end)
    end
  end
  for _, item in ipairs(stockList) do
    self.listData[#self.listData + 1] = item
  end
  self.originalControls = self.listData
  stockEnter(self)
end

function SettingsControls:ShowBindingCategories(group, startId)
  self.bindingGroup = group
  self.bindingCategory = nil
  self.listData = {}
  for index, label in ipairs(self.bindingMessages[3]) do
    local category = index - 1
    addLabel(self, "ssmod_category_" .. category, label, function(screen)
      screen:ShowBindings(category, 1)
    end)
  end
  self.startId = startId
  self:Rebuild()
end

function SettingsControls:ShowBindings(category, startId)
  self.bindingCategory = category
  self.listData = {}
  local group = self.bindingGroup
  local russian = self.bindingMessages == messages.Russian and 1 or 0
  for action = 0, SSMod_ActionCount() - 1 do
    local current, title, primary, secondary = SSMod_ActionInfo(action, group, russian)
    if current == category then
      local selectedAction = action
      local keys = {primary, secondary}
      for slot = 1, #keys do
        local selectedSlot = slot - 1
        local row = #self.listData + 1
        local number = secondary and " [" .. slot .. "]" or ""
        local key = keys[slot] == "" and "—" or keys[slot]
        addLabel(self, "ssmod_action_" .. action .. "_" .. slot, title .. number .. "  ·  " .. key, function(screen)
          screen:BeginBinding(selectedAction, selectedSlot, row)
        end)
      end
    end
  end
  addLabel(self, "ssmod_reset", self.bindingMessages[4], function(screen)
    if SSMod_ResetActions(group, category) then
      screen:ShowBindings(category, 1)
    else
      screen:BindingNotice(screen.bindingMessages[8])
    end
  end)
  self.startId = startId
  self:Rebuild()
end

function SettingsControls:CloseBindings()
  if self.bindingCategory then
    self:ShowBindingCategories(self.bindingGroup, self.bindingCategory + 1)
    return
  end
  self.bindingGroup = nil
  self.listData = self.originalControls
  self.startId = self.bindingMenuIndex
  self:Rebuild()
end

function SettingsControls:GoBack()
  if self.bindingInput or self.bindingCapture then
    return
  end
  if self.bindingGroup then
    self:QueueBindingInput(function(screen) screen:CloseBindings() end)
  else
    return stockGoBack(self)
  end
end

function SettingsControls:BindingNotice(text)
  local popup = self:AddScreen({screenName = "Popup", playerNum = self.InstanceData.playerNum})
  self:CallScreen(popup, "SetUsingTable", {
    title = "@Scn_Controls_Options",
    body = text,
    list = "SharedText_Ok",
    buttonPrompts = "Btn_Legend_Select",
    hideArrow = true
  }, true)
end

function SettingsControls:BeginBinding(action, slot, row)
  if self.bindingCapture then
    return
  end
  local group = self.bindingGroup
  if not SSMod_StartBindingCapture(group) then
    self:BindingNotice(self.bindingMessages[7])
    return
  end

  local popup = self:AddScreen({screenName = "Popup", playerNum = self.InstanceData.playerNum})
  self:CallScreen(popup, "SetUsingTable", {
    title = "@Scn_Controls_Options",
    body = self.bindingMessages[group == 0 and 5 or 6] .. "\n" .. self.bindingMessages[group == 0 and 9 or 10],
    list = "",
    buttonPrompts = "",
    modal = true,
    allowCancel = false,
    canBeCanceled = false,
    hideArrow = true
  }, true)
  self.bindingCapture = {
    action = action, slot = slot, popup = popup, remaining = 150, waitingForRelease = true,
    row = row, clearPolls = 0
  }
  self.bindingCapture.timer = self:ScheduleTimer("REPEAT", pollInterval, "PollBinding")
end

function SettingsControls:PollBinding()
  local capture = self.bindingCapture
  if not capture then
    return
  end

  local input = SSMod_ReadBindingInput()
  capture.remaining = capture.remaining - 1
  if input == disconnected or capture.remaining <= 0 then
    self:FinishBinding()
  elseif input == cancel then
    capture.input = cancel
  elseif input == clearKey or input == clearPadButton then
    if not capture.waitingForRelease and
       (capture.input == nil or capture.input == clearKey or capture.input == clearPadButton) then
      capture.clearPolls = capture.input == input and capture.clearPolls + 1 or 1
      capture.input = capture.clearPolls >= clearHoldPolls and unbound or input
    end
  elseif input == noInput then
    if capture.input ~= nil then
      self:FinishBinding(capture.input)
    else
      capture.waitingForRelease = false
    end
  elseif not capture.waitingForRelease and capture.input == nil then
    capture.input = input
  elseif capture.input == clearKey or capture.input == clearPadButton then
    capture.clearPolls = 0
  end
end

function SettingsControls:FinishBinding(input)
  local capture = self.bindingCapture
  if not capture then
    return
  end
  self:EndBindingCapture()
  self:RemoveScreen({handle = capture.popup})
  local saved = input == nil or input == cancel or (input == clearKey and self.bindingGroup ~= 0)
  if not saved then
    saved = SSMod_SetAction(capture.action, self.bindingGroup, capture.slot, input)
  end
  self:SetFocus(true)
  self:ShowBindings(self.bindingCategory, capture.row)
  if not saved then
    self:BindingNotice(self.bindingMessages[8])
  end
end

function SettingsControls:onKeyDown(key)
  if self.bindingCapture or self.bindingInput then
    return
  end
  if self.bindingGroup and (key == KeyMap.GN_LST_UNPAUSE or key == KeyMap.GN_LST_CANCEL) then
    Sfx_Play2D("GenericList_Cancel")
    self:GoBack()
  else
    stockKeyDown(self, key)
  end
end

function SettingsControls:EndBindingCapture()
  if self.bindingCapture then
    self:RemoveTimer(self.bindingCapture.timer)
    self.bindingCapture = nil
    SSMod_EndBindingCapture()
  end
end

function SettingsControls:onRestore()
  -- The stock popup's footer can close it directly from Flash.
  self:EndBindingCapture()
  stockRestore(self)
end

function SettingsControls:onExit()
  if self.bindingInputTimer then
    self:RemoveTimer(self.bindingInputTimer)
    self:ReleaseBindingInput()
  end
  self:EndBindingCapture()
  SettingsControls.superClass().onExit(self)
end
