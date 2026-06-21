class CLBR_DroneDetectorRefreshUserAction : SCR_InventoryAction
{
	protected CLBR_DroneDetectorPiPScreenComponent m_Screen;
	protected CLBR_DroneDetectorComponent m_Detector;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Screen = null;
		m_Detector = null;

		if (!pOwnerEntity)
			return;

		m_Screen = CLBR_DroneDetectorPiPScreenComponent.Cast(pOwnerEntity.FindComponent(CLBR_DroneDetectorPiPScreenComponent));
		m_Detector = CLBR_DroneDetectorComponent.Cast(pOwnerEntity.FindComponent(CLBR_DroneDetectorComponent));
	}

	override bool CanBeShownScript(IEntity user)
	{
		if (!user || !m_Screen || !m_Detector || !m_Detector.IsPowered())
			return false;

		CharacterControllerComponent charComp = CharacterControllerComponent.Cast(user.FindComponent(CharacterControllerComponent));
		return (charComp && charComp.GetInspect());
	}

	protected override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!m_Screen)
			return;

		m_Screen.ToggleCameraConnection();
		if (pOwnerEntity && (!m_Detector || !m_Detector.IsSilentMode()))
			SCR_SoundManagerModule.CreateAndPlayAudioSource(pOwnerEntity, SCR_SoundEvent.SOUND_ITEM_RADIO_TOGGLE_ON);
	}

	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}

	override bool GetActionNameScript(out string outName)
	{
		if (m_Screen && m_Screen.IsCameraConnected())
			outName = "#CLBR_Disconnect_Signal";
		else
			outName = "#CLBR_Connect_Signal";

		return true;
	}
}
