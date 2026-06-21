// ACTIONCHUIKA.c

class CLBR_DroneDetectorToggleUserAction : SCR_InventoryAction
{
	protected CLBR_DroneDetectorComponent m_Detector;

	//------------------------------------------------------------------------------------------------
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Detector = null;

		if (!pOwnerEntity)
			return;

		m_Detector = CLBR_DroneDetectorComponent.Cast(pOwnerEntity.FindComponent(CLBR_DroneDetectorComponent));
		if (!m_Detector)
			m_Detector = CLBR_DroneDetectorComponent.Cast(pOwnerEntity.FindComponent(CLBR_DroneTrackerDetectorComponent));
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		if (!user || !m_Detector)
			return false;

		CharacterControllerComponent charComp = CharacterControllerComponent.Cast(user.FindComponent(CharacterControllerComponent));
		return (charComp && charComp.GetInspect());
	}

	//------------------------------------------------------------------------------------------------
	protected override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!m_Detector)
			return;

		m_Detector.TogglePower();

		if (!System.IsConsoleApp() && pOwnerEntity && !m_Detector.IsSilentMode())
		{
			if (m_Detector.IsPowered())
				SCR_SoundManagerModule.CreateAndPlayAudioSource(pOwnerEntity, SCR_SoundEvent.SOUND_ITEM_RADIO_TOGGLE_ON);
			else
				SCR_SoundManagerModule.CreateAndPlayAudioSource(pOwnerEntity, SCR_SoundEvent.SOUND_ITEM_RADIO_TOGGLE_OFF);
		}
	}

	//------------------------------------------------------------------------------------------------
	override bool HasLocalEffectOnlyScript()
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		if (!m_Detector)
			return false;

		if (m_Detector.IsPowered())
			outName = "#AR-UserAction_TurnOff";
		else
			outName = "#AR-UserAction_TurnOn";

		return true;
	}
};
