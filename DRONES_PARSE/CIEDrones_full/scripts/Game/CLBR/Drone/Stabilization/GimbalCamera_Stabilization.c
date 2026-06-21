modded class SAL_GimbalCameraComponent
{
	[Attribute("1", UIWidgets.CheckBox, "Mod: Enable logic")]
	protected bool m_bModEnabled = true;

	[Attribute("1", UIWidgets.CheckBox, "Auto switch by drone stabilization")]
	protected bool m_bAutoByDroneStab = true;

	[Attribute("1", UIWidgets.CheckBox, "Run gimbal when drone stabilized (DJI mode)")]
	protected bool m_bRunWhenDroneStabilized = true;

	// --- ДОБАВЬ ВОТ ЭТО ---
	void SetEnabled(bool enabled)
	{
		m_bModEnabled = enabled;
	}

	bool IsEnabled()
	{
		return m_bModEnabled;
	}
	// ----------------------

	protected bool ShouldRunGimbal()
	{
		if (!m_bModEnabled)
			return false;

		if (!m_bAutoByDroneStab)
			return true;

		if (!m_DroneController)
			return true;

		bool stab = m_DroneController.m_bStabilized;

		if (m_bRunWhenDroneStabilized)
			return stab;
		else
			return !stab;
	}

	override void EOnPostFrame(IEntity owner, float timeSlice)
	{
		if (!ShouldRunGimbal())
			return;

		super.EOnPostFrame(owner, timeSlice);
	}
}
