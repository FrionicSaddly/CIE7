[ComponentEditorProps(category: "CLBR|FPV", description: "Mute SFX and Dialog while this drone camera is the active local camera")]
class CLBR_DroneCameraAudioMuteComponentClass : ScriptComponentClass
{
}

class CLBR_DroneCameraAudioMuteComponent : ScriptComponent
{
	protected static CLBR_DroneCameraAudioMuteComponent s_ActiveMuter;
	protected static bool s_bMuted;
	protected static float s_fOldSfxVol = -1.0;
	protected static float s_fOldDialogVol = -1.0;

	override protected void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (!owner)
			return;

		SetEventMask(owner, EntityEvent.INIT | EntityEvent.FRAME);
	}

	override void EOnFrame(IEntity owner, float timeSlice)
	{
		if (System.IsConsoleApp())
			return;

		if (CLBR_IsThisCameraActive(owner))
		{
			CLBR_AcquireMute();
			return;
		}

		if (s_ActiveMuter == this)
			CLBR_ReleaseMute();
	}

	override protected void OnDelete(IEntity owner)
	{
		if (s_ActiveMuter == this)
			CLBR_ReleaseMute();

		super.OnDelete(owner);
	}

	protected bool CLBR_IsThisCameraActive(IEntity owner)
	{
		if (!owner || !GetGame())
			return false;

		CameraManager cameraManager = GetGame().GetCameraManager();
		if (!cameraManager)
			return false;

		CameraBase currentCamera = cameraManager.CurrentCamera();
		if (!currentCamera)
			return false;

		CameraBase ownerCamera = CameraBase.Cast(owner);
		if (!ownerCamera)
			return false;

		return currentCamera == ownerCamera;
	}

	protected void CLBR_AcquireMute()
	{
		if (s_ActiveMuter != this)
			s_ActiveMuter = this;

		if (s_bMuted)
		{
			CLBR_ForceMutedVolumes();
			return;
		}

		float currentSfx = AudioSystem.GetMasterVolume(AudioSystem.SFX);
		if (currentSfx <= 0.001)
			currentSfx = CLBR_GetEngineVolumeFallback("VolumeSfx", AudioSystem.SFX);

		float currentDialog = AudioSystem.GetMasterVolume(AudioSystem.Dialog);
		if (currentDialog <= 0.001)
			currentDialog = CLBR_GetEngineVolumeFallback("VolumeDialog", AudioSystem.Dialog);

		s_fOldSfxVol = currentSfx;
		s_fOldDialogVol = currentDialog;

		CLBR_ForceMutedVolumes();
		s_bMuted = true;
	}

	protected void CLBR_ReleaseMute()
	{
		float restoreSfx = s_fOldSfxVol;
		if (restoreSfx < 0.0 || restoreSfx <= 0.001)
			restoreSfx = CLBR_GetEngineVolumeFallback("VolumeSfx", AudioSystem.SFX);

		float restoreDialog = s_fOldDialogVol;
		if (restoreDialog < 0.0 || restoreDialog <= 0.001)
			restoreDialog = CLBR_GetEngineVolumeFallback("VolumeDialog", AudioSystem.Dialog);

		AudioSystem.SetMasterVolume(AudioSystem.SFX, restoreSfx);
		AudioSystem.SetMasterVolume(AudioSystem.Dialog, restoreDialog);

		s_bMuted = false;
		s_fOldSfxVol = -1.0;
		s_fOldDialogVol = -1.0;
		s_ActiveMuter = null;
	}

	protected void CLBR_ForceMutedVolumes()
	{
		if (AudioSystem.GetMasterVolume(AudioSystem.SFX) > 0.001)
			AudioSystem.SetMasterVolume(AudioSystem.SFX, 0.0);

		if (AudioSystem.GetMasterVolume(AudioSystem.Dialog) > 0.001)
			AudioSystem.SetMasterVolume(AudioSystem.Dialog, 0.0);
	}

	protected float CLBR_GetEngineVolumeFallback(string settingName, int channelId)
	{
		float volume = AudioSystem.GetMasterVolume(channelId);

		ArmaReforgerScripted game = GetGame();
		if (!game)
			return volume;

		UserSettings engineUserSettings = game.GetEngineUserSettings();
		if (!engineUserSettings)
			return volume;

		BaseContainer audioSettings = engineUserSettings.GetModule("AudioSettings");
		if (!audioSettings)
			return volume;

		float volumePct = 100.0;
		audioSettings.Get(settingName, volumePct);
		return volumePct * 0.01;
	}
}
