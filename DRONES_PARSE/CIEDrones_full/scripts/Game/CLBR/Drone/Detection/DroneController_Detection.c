// CLBR_DroneControllerComponent_Mod.c
// Добавляем безопасные геттеры, не меняя оригинальный класс.

modded class SAL_DroneControllerComponent
{
	bool CLBR_IsConnected()
	{
		return m_bIsConnected;
	}

	int CLBR_GetConnectedOwnerId()
	{
		return m_iOwner;
	}

	bool CLBR_IsArmed()
	{
		return m_bIsArmed;
	}

	bool CLBR_IsStabilized()
	{
		return m_bStabilized;
	}

	float CLBR_GetThrottleInput()
	{
		return m_iThrottle;
	}
}
