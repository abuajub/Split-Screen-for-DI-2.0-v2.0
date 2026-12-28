local stockBuildList = SettingsMenu.BuildList
function SettingsMenu:BuildList()
  stockBuildList(self)
  if not SSMod_HasLanguageSettings() or platform ~= "TARGET_WIN32" or build ~= "TOYBOX_TOGO" or UI_IsPlalaGame() then
    return
  end
  for _, item in ipairs(self.listData) do
    if item.id == "Scn_SelectLanguage" then
      return
    end
  end
  self:AddListButton("Scn_SelectLanguage")
end
