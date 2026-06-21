modded class SAL_DroneBatteryComponent
{
	float CLBR_GetCurrentBattery()
	{
		return m_fCurrentBattery;
	}

	float CLBR_GetMaxBattery()
	{
		return m_fCurrentBatteryMax;
	}

	float CLBR_GetBatteryPercent()
	{
		if (m_fCurrentBatteryMax <= 0.0)
			return 0.0;

		return Math.Clamp((m_fCurrentBattery / m_fCurrentBatteryMax) * 100.0, 0.0, 100.0);
	}
}
