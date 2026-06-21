modded class SAL_BatteryComponent
{
	// Делаем именно флаг BIG, как у тебя уже в UI
	[Attribute("0", UIWidgets.CheckBox, "Battery Big")]
	protected bool m_bBatteryBig;

	[Attribute("5000", UIWidgets.EditBox, "Big Battery Storage")]
	protected int m_iBigBatteryStorage;

	// Публичный доступ (чтобы другие классы читали без protected)
	bool IsBigBattery()
	{
		return m_bBatteryBig;
	}

	int GetBatteryStorage()
	{
		if (m_bBatteryBig)
			return m_iBigBatteryStorage;

		return m_fBatteryStorage;
	}
}
