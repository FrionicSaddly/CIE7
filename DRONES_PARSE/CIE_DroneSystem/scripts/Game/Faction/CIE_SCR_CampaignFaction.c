modded class SCR_CampaignFaction
{
	[Attribute("", UIWidgets.Object, "Drone catalog for this faction")]
	protected ref CIE_DroneCatalogConfig m_DroneCatalog;

	CIE_DroneCatalogConfig GetDroneCatalog()
	{
		return m_DroneCatalog;
	}
}
