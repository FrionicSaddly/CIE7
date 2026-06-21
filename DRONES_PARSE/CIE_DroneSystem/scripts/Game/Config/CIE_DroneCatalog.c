class CIE_BaseContainerDroneItemTitle : BaseContainerCustomTitle
{
	protected string m_sPrefabField;

	void CIE_BaseContainerDroneItemTitle(string prefabField)
	{
		m_sPrefabField = prefabField;
	}

	override bool _WB_GetCustomTitle(BaseContainer source, out string title)
	{
		ResourceName path;
		if (!source.Get(m_sPrefabField, path))
			return false;

		if (path.IsEmpty())
			title = "NO PREFAB";
		else
			title = FilePath.StripPath(path.GetPath());

		return true;
	}
}

[BaseContainerProps(), CIE_BaseContainerDroneItemTitle("m_sPrefab")]
class CIE_DroneItemConfig
{
	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Item prefab", "et")]
	ResourceName m_sPrefab;

	[Attribute("1", UIWidgets.Slider, "Max available quantity", "1 100 1")]
	int m_iQuantity;

	[Attribute("0", UIWidgets.ComboBox, "Minimum required rank", "", ParamEnumArray.FromEnum(SCR_ECharacterRank))]
	SCR_ECharacterRank m_eRequiredRank;

	[Attribute("", UIWidgets.EditBox, "Unique cooldown ID")]
	string m_sCooldownId;

	[Attribute("60", UIWidgets.EditBox, "Cooldown duration (seconds)")]
	float m_fCooldownTime;

	[Attribute("0", UIWidgets.CheckBox, "Use custom icon image")]
	bool m_bUseIcon;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Icon image (used when Use Custom Icon is enabled)", "edds")]
	ResourceName m_sIcon;
}

[BaseContainerProps(configRoot: true)]
class CIE_DroneCatalogConfig
{
	[Attribute("", UIWidgets.Object, "List of drone/item entries")]
	ref array<ref CIE_DroneItemConfig> m_aItems;
}
