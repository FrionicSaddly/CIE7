class CIE_OpenDroneArsenalAction : ScriptedUserAction
{
	[Attribute("{08E507DC10356DDF}Configs/EntityCatalog/UA/Drones_UA.conf", UIWidgets.ResourcePickerThumbnail, "Fallback catalog (used when player has no faction)", "conf")]
	protected ResourceName m_sFallbackCatalog;

	protected ref CIE_DroneArsenalMenuUI m_Menu;

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!pUserEntity)
			return;

		if (m_Menu)
		{
			m_Menu.Close();
			m_Menu = null;
			return;
		}

		CIE_DroneCatalogConfig catalog = GetCatalog(pUserEntity);
		if (!catalog)
			return;

		m_Menu = CIE_DroneArsenalMenuUI.Open(catalog);
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		CIE_DroneCatalogConfig catalog = GetCatalog(user);
		return catalog && !catalog.m_aItems.IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected CIE_DroneCatalogConfig GetCatalog(IEntity user)
	{
		SCR_CampaignFaction faction = GetPlayerFaction(user);
		if (faction)
		{
			CIE_DroneCatalogConfig factionCatalog = faction.GetDroneCatalog();
			if (factionCatalog)
				return factionCatalog;
		}

		if (!m_sFallbackCatalog.IsEmpty())
		{
			Resource res = Resource.Load(m_sFallbackCatalog);
			if (res && res.IsValid())
				return CIE_DroneCatalogConfig.Cast(BaseContainerTools.CreateInstanceFromContainer(res.GetResource().ToBaseContainer()));
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected SCR_CampaignFaction GetPlayerFaction(IEntity user)
	{
		if (!user)
			return null;

		FactionAffiliationComponent factionComp = FactionAffiliationComponent.Cast(user.FindComponent(FactionAffiliationComponent));
		if (!factionComp)
			return null;

		return SCR_CampaignFaction.Cast(factionComp.GetAffiliatedFaction());
	}
}
