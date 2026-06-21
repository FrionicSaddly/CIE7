// DroneHUD_AutopilotIndicators.c
// Adds AP1/AP2 + HOME + COMBAT indicators to DJI HUD only (no logic changes to original HUD)

modded class SAL_DroneHUDComponent
{
	protected bool   m_bAPWidgetsCached = false;

	// AP variants (NEW)
	protected Widget m_wAP1Indicator;
	protected Widget m_wAP2Indicator;

	// Position saved indicators
	protected Widget m_wHomeIndicator;
	protected Widget m_wCombatIndicator;

	protected void AP_ResetIndicatorCacheIfNeeded()
	{
		if (!m_wOverlayWidget)
		{
			m_bAPWidgetsCached = false;

			m_wAP1Indicator = null;
			m_wAP2Indicator = null;

			m_wHomeIndicator = null;
			m_wCombatIndicator = null;
			return;
		}
	}

	protected void AP_CacheIndicators()
	{
		if (m_bAPWidgetsCached)
			return;

		m_wAP1Indicator = null;
		m_wAP2Indicator = null;

		m_wHomeIndicator = null;
		m_wCombatIndicator = null;

		// Имена виджетов в layout (добавь их в DJI overlay)
		m_wAP1Indicator    = m_wOverlayWidget.FindAnyWidget("AP1_Indicator");
		m_wAP2Indicator    = m_wOverlayWidget.FindAnyWidget("AP2_Indicator");

		m_wHomeIndicator   = m_wOverlayWidget.FindAnyWidget("HOME_Indicator");
		m_wCombatIndicator = m_wOverlayWidget.FindAnyWidget("COMBAT_Indicator");

		m_bAPWidgetsCached = true;
	}

	protected void AP_SetIndicatorState(bool apOn, int apSlot, bool homeSet, bool combatSet)
	{
		// AP1/AP2: горит только один, в зависимости от цели
		if (m_wAP1Indicator)
			m_wAP1Indicator.SetVisible(apOn && apSlot == 0);

		if (m_wAP2Indicator)
			m_wAP2Indicator.SetVisible(apOn && apSlot == 1);

		// Позиции сохранены
		if (m_wHomeIndicator)
			m_wHomeIndicator.SetVisible(homeSet);

		if (m_wCombatIndicator)
			m_wCombatIndicator.SetVisible(combatSet);
	}

	override void EOnFrame(IEntity owner, float timeSlice)
	{
		super.EOnFrame(owner, timeSlice);

		if (System.IsConsoleApp())
			return;

		if (m_eHudType != SAL_HUDType.DJI)
			return;

		AP_ResetIndicatorCacheIfNeeded();
		if (!m_wOverlayWidget)
			return;

		AP_CacheIndicators();

		if (!m_DroneController)
		{
			AP_SetIndicatorState(false, 0, false, false);
			return;
		}

		bool apOn = m_DroneController.AP_IsEnabled();
		int apSlot = m_DroneController.AP_GetTargetSlot(); // 0=HOME, 1=COMBAT

		bool homeSet = m_DroneController.AP_HasHome();
		bool combatSet = m_DroneController.AP_HasCombat();

		AP_SetIndicatorState(apOn, apSlot, homeSet, combatSet);
	}
};
