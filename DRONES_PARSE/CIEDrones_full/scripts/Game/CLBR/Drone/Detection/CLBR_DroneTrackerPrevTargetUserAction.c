class CLBR_DroneTrackerPrevTargetUserAction : SCR_InventoryAction
{
	protected CLBR_DroneTrackerScreenComponent m_Screen;
	protected CLBR_DroneDetectorComponent m_Detector;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Screen = null;
		m_Detector = null;

		if (!pOwnerEntity)
			return;

		m_Screen = CLBR_DroneTrackerScreenComponent.Cast(pOwnerEntity.FindComponent(CLBR_DroneTrackerScreenComponent));
		m_Detector = CLBR_DroneDetectorComponent.Cast(pOwnerEntity.FindComponent(CLBR_DroneDetectorComponent));
		if (!m_Detector)
			m_Detector = CLBR_DroneDetectorComponent.Cast(pOwnerEntity.FindComponent(CLBR_DroneTrackerDetectorComponent));
	}

	override bool CanBeShownScript(IEntity user)
	{
		if (!user || !m_Screen || !m_Detector || !m_Detector.IsPowered())
			return false;

		CharacterControllerComponent charComp = CharacterControllerComponent.Cast(user.FindComponent(CharacterControllerComponent));
		if (!charComp || !charComp.GetInspect())
			return false;

		return m_Screen.CanCycleTargets();
	}

	protected override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!m_Screen)
			return;

		m_Screen.CycleTarget(-1);
		if (pOwnerEntity && (!m_Detector || !m_Detector.IsSilentMode()))
			SCR_SoundManagerModule.CreateAndPlayAudioSource(pOwnerEntity, SCR_SoundEvent.SOUND_ITEM_RADIO_TOGGLE_ON);
	}

	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}

	override bool GetActionNameScript(out string outName)
	{
		if (!m_Screen)
			return false;

		outName = "#CLBR_Prev_Drone: " + m_Screen.GetTargetCycleLabel();
		return true;
	}
}
