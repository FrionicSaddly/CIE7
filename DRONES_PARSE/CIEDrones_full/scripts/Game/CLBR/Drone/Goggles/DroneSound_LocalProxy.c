modded class SAL_DroneSoundComponent
{
	static const string CLBR_DRONE_CAMERA_PREFAB = "{D10C3C304FC29655}Prefabs/Editor/Camera/DroneCamera.et";

	protected bool CLBR_ShouldProxyRotorAudioToOperator()
	{
		if (System.IsConsoleApp())
			return false;

		if (!m_DroneController)
			return false;

		int localPlayerId = SCR_PlayerController.GetLocalPlayerId();
		if (localPlayerId < 0)
			return false;

		if (m_DroneController.m_iOwner != localPlayerId)
			return false;

		CameraManager cameraManager = GetGame().GetCameraManager();
		if (!cameraManager)
			return false;

		CameraBase camera = cameraManager.CurrentCamera();
		if (!camera || !camera.GetPrefabData())
			return false;

		return camera.GetPrefabData().GetPrefabName() == CLBR_DRONE_CAMERA_PREFAB;
	}

	protected void CLBR_UpdateRotorAudioTransform(IEntity owner)
	{
		vector transform[4];

		if (CLBR_ShouldProxyRotorAudioToOperator())
		{
			IEntity operatorEntity = SCR_PlayerController.GetLocalControlledEntity();
			if (operatorEntity)
			{
				operatorEntity.GetTransform(transform);
				SetTransformation(transform);
				return;
			}
		}

		if (owner)
			owner.GetTransform(transform);
		else
			Math3D.MatrixIdentity4(transform);

		SetTransformation(transform);
	}

	override void UpdateSoundJob(IEntity owner, float timeSlice)
	{
		CLBR_UpdateRotorAudioTransform(owner);
		super.UpdateSoundJob(owner, timeSlice);
	}
}
