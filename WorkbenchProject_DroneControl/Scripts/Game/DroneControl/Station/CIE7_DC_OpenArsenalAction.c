class CIE7_DC_OpenArsenalAction : ScriptedUserAction
{
	protected ref CIE7_DC_ArsenalMenuUI m_Menu;

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!pOwnerEntity || !pUserEntity)
			return;
		if (m_Menu)
		{
			m_Menu.Close();
			m_Menu = null;
			return;
		}
		CIE7_DC_DroneArsenalComponent station = CIE7_DC_DroneArsenalComponent.Cast(pOwnerEntity.FindComponent(CIE7_DC_DroneArsenalComponent));
		if (!station || !station.GetCatalog())
			return;
		m_Menu = CIE7_DC_ArsenalMenuUI.Open(station, pUserEntity);
	}

	override bool CanBePerformedScript(IEntity user)
	{
		CIE7_DC_DroneArsenalComponent station = CIE7_DC_DroneArsenalComponent.Cast(GetOwner().FindComponent(CIE7_DC_DroneArsenalComponent));
		return station && station.GetCatalog() && station.GetCatalog().m_aItems && !station.GetCatalog().m_aItems.IsEmpty();
	}

	override bool CanBeShownScript(IEntity user)
	{
		return GetOwner() && GetOwner().FindComponent(CIE7_DC_DroneArsenalComponent) != null;
	}
}
