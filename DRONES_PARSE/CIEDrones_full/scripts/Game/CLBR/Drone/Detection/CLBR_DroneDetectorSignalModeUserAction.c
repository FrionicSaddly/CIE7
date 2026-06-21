class CLBR_DroneDetectorSignalModeUserAction : SCR_InventoryAction
{
	protected CLBR_DroneDetectorComponent m_Detector;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Detector = null;

		if (!pOwnerEntity)
			return;

		m_Detector = CLBR_DroneDetectorComponent.Cast(pOwnerEntity.FindComponent(CLBR_DroneDetectorComponent));
		if (!m_Detector)
			m_Detector = CLBR_DroneDetectorComponent.Cast(pOwnerEntity.FindComponent(CLBR_DroneTrackerDetectorComponent));
	}

	override bool CanBeShownScript(IEntity user)
	{
		if (!user || !m_Detector || !m_Detector.IsPowered())
			return false;

		CharacterControllerComponent charComp = CharacterControllerComponent.Cast(user.FindComponent(CharacterControllerComponent));
		return (charComp && charComp.GetInspect());
	}

	protected override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!m_Detector)
			return;

		m_Detector.CycleSignalFilterMode();
		if (pOwnerEntity && !m_Detector.IsSilentMode())
			SCR_SoundManagerModule.CreateAndPlayAudioSource(pOwnerEntity, SCR_SoundEvent.SOUND_ITEM_RADIO_TOGGLE_ON);
	}

	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}

	override bool GetActionNameScript(out string outName)
	{
		if (!m_Detector)
			return false;

		outName = "#CLBR_Signal: " + m_Detector.GetSignalFilterModeLabel();
		return true;
	}
}
