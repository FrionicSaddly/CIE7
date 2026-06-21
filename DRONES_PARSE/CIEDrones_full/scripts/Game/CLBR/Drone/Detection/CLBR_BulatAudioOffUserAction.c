class CLBR_BulatAudioOffUserAction : SCR_InventoryAction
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
		if (!user || !m_Detector || !m_Detector.IsPowered() || m_Detector.IsSilentMode())
			return false;

		CharacterControllerComponent charComp = CharacterControllerComponent.Cast(user.FindComponent(CharacterControllerComponent));
		return (charComp && charComp.GetInspect());
	}

	protected override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!m_Detector)
			return;

		if (pOwnerEntity)
			SCR_SoundManagerModule.CreateAndPlayAudioSource(pOwnerEntity, SCR_SoundEvent.SOUND_ITEM_RADIO_TOGGLE_OFF);
		m_Detector.CLBR_SetSilentMode(true);
	}

	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "#CLBR_Audio_OFF";
		return true;
	}
}
