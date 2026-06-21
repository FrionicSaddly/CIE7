class CIE7_DC_BaseContainerItemTitle : BaseContainerCustomTitle
{
	protected string m_sPrefabField;

	void CIE7_DC_BaseContainerItemTitle(string prefabField)
	{
		m_sPrefabField = prefabField;
	}

	override bool _WB_GetCustomTitle(BaseContainer source, out string title)
	{
		ResourceName path;
		if (!source.Get(m_sPrefabField, path))
			return false;

		if (path.IsEmpty())
			title = "[NO PREFAB]";
		else
			title = FilePath.StripPath(path.GetPath());

		return true;
	}
}

[BaseContainerProps(), CIE7_DC_BaseContainerItemTitle("m_sPrefab")]
class CIE7_DC_DroneItemConfig
{
	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Drone / item prefab to spawn", "et")]
	ResourceName m_sPrefab;

	[Attribute("", UIWidgets.EditBox, "Display name key or plain text")]
	string m_sDisplayNameKey;

	[Attribute("", UIWidgets.EditBox, "Description key")]
	string m_sDescriptionKey;

	[Attribute("", UIWidgets.EditBox, "Unique cooldown ID")]
	string m_sCooldownId;

	[Attribute("300", UIWidgets.Slider, "Per-player cooldown seconds", "0 86400 1")]
	int m_iCooldownSeconds;

	[Attribute("-1", UIWidgets.Slider, "Station stock. -1 = unlimited", "-1 1000 1")]
	int m_iStockCount;

	[Attribute("0", UIWidgets.Slider, "Stock replenish seconds", "0 86400 1")]
	int m_iStockReplenishSec;

	[Attribute("0", UIWidgets.ComboBox, "Minimum rank", "", ParamEnumArray.FromEnum(SCR_ECharacterRank))]
	SCR_ECharacterRank m_eMinRank;

	[Attribute("", UIWidgets.Object, "Allowed faction keys")]
	ref array<string> m_aAllowedFactions;

	[Attribute("0", UIWidgets.CheckBox, "Use custom icon")]
	bool m_bUseCustomIcon;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Custom icon", "edds")]
	ResourceName m_sIcon;

	[Attribute("0", UIWidgets.Slider, "Sort priority", "0 1000 1")]
	int m_iSortPriority;

	string GetCooldownId()
	{
		if (!m_sCooldownId.IsEmpty())
			return m_sCooldownId;
		if (!m_sPrefab.IsEmpty())
			return m_sPrefab.GetPath();
		return "unknown";
	}
}
