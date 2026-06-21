[BaseContainerProps(configRoot: true)]
class CIE7_DC_DroneCatalogConfig
{
	[Attribute("DroneCatalog", UIWidgets.EditBox, "Catalog identifier")]
	string m_sCatalogId;

	[Attribute("CIE7 Drone Arsenal", UIWidgets.EditBox, "Catalog display name")]
	string m_sDisplayName;

	[Attribute("", UIWidgets.Object, "Drone / item entries")]
	ref array<ref CIE7_DC_DroneItemConfig> m_aItems;

	array<ref CIE7_DC_DroneItemConfig> GetSortedItems()
	{
		array<ref CIE7_DC_DroneItemConfig> sorted = {};
		if (!m_aItems)
			return sorted;

		foreach (CIE7_DC_DroneItemConfig item : m_aItems)
		{
			if (item)
				sorted.Insert(item);
		}

		int count = sorted.Count();
		for (int i = 1; i < count; i++)
		{
			CIE7_DC_DroneItemConfig key = sorted[i];
			int j = i - 1;
			while (j >= 0 && sorted[j].m_iSortPriority > key.m_iSortPriority)
			{
				sorted[j + 1] = sorted[j];
				j--;
			}
			sorted[j + 1] = key;
		}

		return sorted;
	}
}
