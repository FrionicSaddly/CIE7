modded class SCR_CharacterInventoryStorageComponent
{
	protected bool CLBR_IsAllowedFpvGoggles(IEntity item)
	{
		if (!item || !item.GetPrefabData())
			return false;

		string prefabName = item.GetPrefabData().GetPrefabName();

		if (prefabName == "{8951045BFE8BC8E4}Prefabs/Characters/HeadGear/FPV_Goggles.et")
			return true;

		if (prefabName == "{04D40D695AC69784}Prefabs/Characters/HeadGear/FPV_Goggles+.et")
			return true;

		if (prefabName == "{C1E9961FF7AF1CD4}Prefabs/Characters/HeadGear/FPV.et")
			return true;

		return false;
	}

	void CLBR_ValidateFpvState()
	{
		if (!GetGame())
			return;

		PlayerController pcBase = GetGame().GetPlayerController();
		if (!pcBase)
			return;

		SCR_PlayerController pc = SCR_PlayerController.Cast(pcBase);
		if (!pc)
			return;

		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		if (!player)
			return;

		bool hasActiveFpv = CLBR_FPVGogglesHelper.PlayerHasFpvGoggles(player);

		CameraManager cameraManager = GetGame().GetCameraManager();
		CameraBase currentCamera;
		if (cameraManager)
			currentCamera = cameraManager.CurrentCamera();

		if (currentCamera && currentCamera.GetPrefabData())
		{
			if (currentCamera.GetPrefabData().GetPrefabName() == "{D10C3C304FC29655}Prefabs/Editor/Camera/DroneCamera.et")
			{
				if (!hasActiveFpv)
					pc.ExitDrone();

				return;
			}
		}

		if (!hasActiveFpv)
			return;

		SAL_DroneConnectionManager droneManager = SAL_DroneConnectionManager.GetInstance();
		if (!droneManager)
			return;

		RplId droneId = droneManager.GetPlayersDroneRplId(SCR_PlayerController.GetLocalPlayerId());
		if (!droneId.IsValid())
			return;

		pc.EnterDrone(droneId);
	}

	override void HandleOnItemAddedToInventory(IEntity item, BaseInventoryStorageComponent storageOwner)
	{
		super.HandleOnItemAddedToInventory(item, storageOwner);

		if (!item || !GetGame())
			return;

		PlayerController pcBase = GetGame().GetPlayerController();
		if (!pcBase)
			return;

		SCR_PlayerController pc = SCR_PlayerController.Cast(pcBase);
		if (!pc)
			return;

		if (item.FindComponent(SAL_DroneControllerComponent))
		{
			CameraManager cameraManager = GetGame().GetCameraManager();
			CameraBase currentCamera;
			if (cameraManager)
				currentCamera = cameraManager.CurrentCamera();

			if (currentCamera && currentCamera.GetPrefabData())
			{
				if (currentCamera.GetPrefabData().GetPrefabName() == "{D10C3C304FC29655}Prefabs/Editor/Camera/DroneCamera.et")
					pc.ExitDrone();
			}
		}

		if (GetGame().GetCallqueue())
			GetGame().GetCallqueue().CallLater(CLBR_ValidateFpvState, 50, false);
	}

	override void HandleOnItemRemovedFromInventory(IEntity item, BaseInventoryStorageComponent storageOwner)
	{
		super.HandleOnItemRemovedFromInventory(item, storageOwner);

		if (!item || !GetGame() || !GetGame().GetCallqueue())
			return;

		GetGame().GetCallqueue().CallLater(CLBR_GoggleCheck, 100, false, item);
		GetGame().GetCallqueue().CallLater(CLBR_ValidateFpvState, 50, false);
	}

	void CLBR_GoggleCheck(IEntity item)
	{
		CLBR_ValidateFpvState();
	}
}
