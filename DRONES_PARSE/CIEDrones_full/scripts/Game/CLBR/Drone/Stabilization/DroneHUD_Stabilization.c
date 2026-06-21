modded class SAL_DroneHUDComponent
{
	// Названия виджетов в .layout (создай их в DJI layout)
	[Attribute("StabOn", UIWidgets.EditBox, "Widget name for STAB ON")]
	protected string m_sStabOnWidget = "StabOn";

	[Attribute("StabOff", UIWidgets.EditBox, "Widget name for STAB OFF (PRO)")]
	protected string m_sStabOffWidget = "StabOff";

	// Если хочешь чтобы работало только в DJI HUD — оставь true
	[Attribute("1", UIWidgets.CheckBox, "Only in DJI HUD")]
	protected bool m_bOnlyInDJI = true;

	override void EOnFrame(IEntity owner, float timeSlice)
	{
		super.EOnFrame(owner, timeSlice);

		// только клиент
		if (System.IsConsoleApp())
			return;

		// HUD должен быть создан
		if (!m_wOverlayWidget)
			return;

		if (m_bOnlyInDJI && m_eHudType != SAL_HUDType.DJI)
			return;

		if (!m_DroneController)
			return;

		// Берём состояние стабы с контроллера:
		// true  = стаб включен (DJI режим)
		// false = стаб выключен (PRO/FPV режим)
		bool stabEnabled = m_DroneController.m_bStabilized;

		Widget wStabOn  = m_wOverlayWidget.FindWidget(m_sStabOnWidget);
		Widget wStabOff = m_wOverlayWidget.FindWidget(m_sStabOffWidget);

		// STAB ON
		if (wStabOn)
			wStabOn.SetVisible(stabEnabled);

		// STAB OFF / PRO
		if (wStabOff)
			wStabOff.SetVisible(!stabEnabled);
	}
}  