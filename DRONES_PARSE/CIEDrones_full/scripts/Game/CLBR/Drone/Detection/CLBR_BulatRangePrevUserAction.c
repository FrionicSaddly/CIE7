class CLBR_BulatRangePrevUserAction : SCR_InventoryAction
{
	protected CLBR_DroneTrackerDetectorComponent m_Detector;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Detector = null;

		if (!pOwnerEntity)
			return;

		m_Detector = CLBR_DroneTrackerDetectorComponent.Cast(pOwnerEntity.FindComponent(CLBR_DroneTrackerDetectorComponent));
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

		m_Detector.CLBR_SelectPreviousRangePreset();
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

		outName = "#CLBR_Range_Prev: " + m_Detector.GetCurrentRangeLabel();
		return true;
	}
}
