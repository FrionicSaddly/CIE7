class CIE_DroneArsenalSlotUI
{
	protected Widget m_Root;
	protected ItemPreviewWidget m_wPreview;
	protected TextWidget m_QuantityText;
	protected TextWidget m_NameText;
	protected TextWidget m_CooldownText;
	protected CIE_DroneItemConfig m_Config;
	protected IEntity m_PreviewEntity;

	//------------------------------------------------------------------------------------------------
	void Init(Widget root, CIE_DroneItemConfig config)
	{
		m_Root = root;
		m_Config = config;

		m_wPreview = ItemPreviewWidget.Cast(root.FindAnyWidget("Icon"));
		m_QuantityText = TextWidget.Cast(root.FindAnyWidget("QuantityText"));
		m_NameText = TextWidget.Cast(root.FindAnyWidget("NameText"));
		m_CooldownText = TextWidget.Cast(root.FindAnyWidget("CooldownText"));

		SetName();
		SetQuantity();
		SetPreview();
	}

	//------------------------------------------------------------------------------------------------
	protected void SetName()
	{
		if (!m_NameText || m_Config.m_sPrefab.IsEmpty())
			return;

		Resource res = Resource.Load(m_Config.m_sPrefab);
		if (!res || !res.IsValid())
			return;

		IEntitySource entitySource = SCR_BaseContainerTools.FindEntitySource(res);
		if (!entitySource)
			return;

		IEntityComponentSource inventorySource = SCR_ComponentHelper.GetInventoryItemComponentSource(entitySource);
		if (inventorySource)
		{
			SCR_ItemAttributeCollection attrs = SCR_ComponentHelper.GetInventoryItemInfo(inventorySource);
			if (attrs)
			{
				UIInfo uiInfo = attrs.GetUIInfo();
				if (uiInfo)
				{
					m_NameText.SetText(uiInfo.GetName());
					return;
				}
			}
		}

		m_NameText.SetText(FilePath.StripExtension(FilePath.StripPath(m_Config.m_sPrefab.GetPath())));
	}

	//------------------------------------------------------------------------------------------------
	protected void SetQuantity()
	{
		if (!m_QuantityText)
			return;

		m_QuantityText.SetText(m_Config.m_iQuantity.ToString());
	}

	//------------------------------------------------------------------------------------------------
	protected void SetPreview()
	{
		if (!m_wPreview || m_Config.m_sPrefab.IsEmpty())
			return;

		ChimeraWorld world = ChimeraWorld.CastFrom(GetGame().GetWorld());
		if (!world)
			return;

		ItemPreviewManagerEntity manager = world.GetItemPreviewManager();
		if (!manager)
			return;

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		Math3D.MatrixIdentity4(params.Transform);
		params.Transform[3] = Vector(0, -10000, 0);

		m_PreviewEntity = GetGame().SpawnEntityPrefab(Resource.Load(m_Config.m_sPrefab), world, params);
		if (!m_PreviewEntity)
			return;

		manager.SetPreviewItem(m_wPreview, m_PreviewEntity, null, true);
	}

	//------------------------------------------------------------------------------------------------
	void Destroy()
	{
		if (m_wPreview)
		{
			ChimeraWorld world = ChimeraWorld.CastFrom(GetGame().GetWorld());
			if (world)
			{
				ItemPreviewManagerEntity manager = world.GetItemPreviewManager();
				if (manager)
					manager.SetPreviewItem(m_wPreview, null);
			}
		}

		if (m_PreviewEntity)
		{
			RplComponent rpl = RplComponent.Cast(m_PreviewEntity.FindComponent(RplComponent));
			if (!rpl || rpl.IsOwner())
				delete m_PreviewEntity;
			m_PreviewEntity = null;
		}
	}

	//------------------------------------------------------------------------------------------------
	Widget GetRoot()
	{
		return m_Root;
	}

	//------------------------------------------------------------------------------------------------
	CIE_DroneItemConfig GetConfig()
	{
		return m_Config;
	}
}
