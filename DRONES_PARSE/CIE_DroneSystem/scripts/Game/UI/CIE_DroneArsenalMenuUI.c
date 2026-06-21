class CIE_DroneArsenalMenuUI
{
	protected Widget m_Root;
	protected Widget m_DroneGrid;

	protected ref array<ref CIE_DroneArsenalSlotUI> m_aSlots = {};

	protected static const ResourceName LAYOUT = "{D46534655E9C9D9D}UI/layouts/Menus/DroneArsenal/CIE_DroneArsenalMenu.layout";
	protected static const ResourceName SLOT_LAYOUT = "{78645C5BD857FB50}UI/layouts/Menus/DroneArsenal/CIE_DroneArsenalSlot.layout";

	//------------------------------------------------------------------------------------------------
	static CIE_DroneArsenalMenuUI Open(CIE_DroneCatalogConfig catalog)
	{
		if (!catalog || catalog.m_aItems.IsEmpty())
			return null;

		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (!workspace)
			return null;

		Widget root = workspace.CreateWidgets(LAYOUT);
		if (!root)
			return null;

		CIE_DroneArsenalMenuUI menu = new CIE_DroneArsenalMenuUI();
		menu.InitWidgets(root);
		menu.PopulateGrid(catalog);
		return menu;
	}

	//------------------------------------------------------------------------------------------------
	protected void InitWidgets(Widget root)
	{
		m_Root = root;
		m_DroneGrid = root.FindAnyWidget("DroneGrid");
	}

	//------------------------------------------------------------------------------------------------
	protected void PopulateGrid(CIE_DroneCatalogConfig catalog)
	{
		if (!m_DroneGrid)
			return;

		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (!workspace)
			return;

		foreach (CIE_DroneItemConfig config : catalog.m_aItems)
		{
			if (!config || config.m_sPrefab.IsEmpty())
				continue;

			Widget slotRoot = workspace.CreateWidgets(SLOT_LAYOUT, m_DroneGrid);
			if (!slotRoot)
				continue;

			CIE_DroneArsenalSlotUI slot = new CIE_DroneArsenalSlotUI();
			slot.Init(slotRoot, config);
			m_aSlots.Insert(slot);
		}
	}

	//------------------------------------------------------------------------------------------------
	void Close()
	{
		foreach (CIE_DroneArsenalSlotUI slot : m_aSlots)
			slot.Destroy();

		m_aSlots.Clear();

		if (m_Root)
			m_Root.RemoveFromHierarchy();
	}
}
