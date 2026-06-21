modded class SAL_DroneBatteryComponent
{
	[Attribute("0", UIWidgets.CheckBox, "Battery Big")]
	protected bool m_bBatteryBig;

	[Attribute("5000", UIWidgets.EditBox, "Big Max Battery")]
	protected float m_fBigMaxBattery;

	[Attribute("0.35", UIWidgets.EditBox, "Big Drain Multiplier")]
	protected float m_fBigDrainMultiplier;

	bool IsBigBattery()
	{
		return m_bBatteryBig;
	}

	override void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);

		if (m_bBatteryBig)
		{
			m_fMaxBattery = m_fBigMaxBattery;
			m_fCurrentBatteryMax = m_fMaxBattery;
			m_fCurrentBattery = m_fMaxBattery;
		}
	}

	override void EOnFixedFrame(IEntity owner, float timeSlice)
	{
		// Оригинальная логика + BIG расход
		if (m_DroneControllernManager.m_iOwner != SCR_PlayerController.GetLocalPlayerId())
			return;

		if (!m_DroneControllernManager.m_bIsArmed)
			return;

		if (m_fBatteryCheck < 1)
		{
			m_fBatteryCheck += timeSlice;
			return;
		}

		m_fBatteryCheck = 0;

		float drain = m_DroneControllernManager.m_iThrottle
			+ Math.AbsFloat(m_DroneControllernManager.m_iPitch)
			+ Math.AbsFloat(m_DroneControllernManager.m_iRoll);

		if (m_bBatteryBig)
			drain *= m_fBigDrainMultiplier;

		m_fCurrentBattery -= drain;

		if (m_fCurrentBattery <= 0)
			SCR_PlayerController.Cast(GetGame().GetPlayerController()).DisconnectDrone();
	}
}
