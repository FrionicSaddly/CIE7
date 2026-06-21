class CIE7_DC_ArsenalMenuUI
{
	protected CIE7_DC_DroneArsenalComponent m_Station;
	protected IEntity m_User;
	protected static ref map<CIE7_DC_DroneArsenalComponent, CIE7_DC_ArsenalMenuUI> s_mActiveMenus = new map<CIE7_DC_DroneArsenalComponent, CIE7_DC_ArsenalMenuUI>();

	static CIE7_DC_ArsenalMenuUI Open(CIE7_DC_DroneArsenalComponent station, IEntity user)
	{
		if (!station || !user)
			return null;
		CIE7_DC_ArsenalMenuUI menu = new CIE7_DC_ArsenalMenuUI();
		menu.m_Station = station;
		menu.m_User = user;
		s_mActiveMenus.Set(station, menu);
		Print("[CIE7 DC] Arsenal opened");
		return menu;
	}

	static CIE7_DC_ArsenalMenuUI GetActiveFor(CIE7_DC_DroneArsenalComponent station)
	{
		CIE7_DC_ArsenalMenuUI menu;
		if (s_mActiveMenus.Find(station, menu))
			return menu;
		return null;
	}

	void OnTakeResult(int itemIndex, int result)
	{
		Print(string.Format("[CIE7 DC] Take result item=%1 result=%2", itemIndex, result));
	}

	void Close()
	{
		if (m_Station)
			s_mActiveMenus.Remove(m_Station);
	}

	CIE7_DC_DroneArsenalComponent GetStation() { return m_Station; }
	IEntity GetUser() { return m_User; }
}
