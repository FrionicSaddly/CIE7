modded class SCR_PlayerController : PlayerController
{
	protected bool m_bDC_FPVControllerLinked;
	protected bool m_bDC_FPVGogglesLinked;
	protected bool m_bDC_FPVModeActive;
	protected RplId m_DC_FPVControllerRplId;
	protected RplId m_DC_FPVDroneRplId;
	protected CameraBase m_DC_FPVOldCamera;
	protected CameraBase m_DC_FPVDroneCamera;
	protected static const ResourceName DC_FPV_CAMERA_PREFAB = "{D10C3C304FC29655}Prefabs/Editor/Camera/DroneCamera.et";
	protected static const int DC_FPV_GOGGLES_CAMERA_CHECK_MS = 200;

	bool DC_FPV_HasControllerLinked()
	{
		return m_bDC_FPVControllerLinked;
	}

	bool DC_FPV_HasGogglesLinked()
	{
		return DC_FPV_HasEquippedGoggles();
	}

	bool DC_FPV_IsModeActive()
	{
		return m_bDC_FPVModeActive;
	}

	protected bool DC_FPV_IsGogglesEntity(IEntity entity)
	{
		return entity && entity.FindComponent(CIE7_DC_FPVGogglesComponent) != null;
	}

	protected bool DC_FPV_IsWornGogglesEntity(IEntity entity)
	{
		if (!DC_FPV_IsGogglesEntity(entity))
			return false;

		InventoryItemComponent inventoryItem = InventoryItemComponent.Cast(entity.FindComponent(InventoryItemComponent));
		if (!inventoryItem)
			return false;

		return LoadoutSlotInfo.Cast(inventoryItem.GetParentSlot()) != null;
	}

	protected bool DC_FPV_HierarchyHasWornGoggles(IEntity root, int depth = 0)
	{
		if (!root || depth > 12)
			return false;
		IEntity child = root.GetChildren();
		while (child)
		{
			if (DC_FPV_IsWornGogglesEntity(child))
				return true;
			if (DC_FPV_HierarchyHasWornGoggles(child, depth + 1))
				return true;
			child = child.GetSibling();
		}
		return false;
	}

	protected bool DC_FPV_InventoryHasWornGoggles(IEntity root, int depth = 0)
	{
		if (!root || depth > 8)
			return false;
		BaseInventoryStorageComponent storage = BaseInventoryStorageComponent.Cast(root.FindComponent(BaseInventoryStorageComponent));
		if (!storage)
			return false;
		array<IEntity> items = {};
		storage.GetAll(items);
		foreach (IEntity item : items)
		{
			if (DC_FPV_IsWornGogglesEntity(item))
				return true;
			if (DC_FPV_HierarchyHasWornGoggles(item, depth + 1))
				return true;
			if (DC_FPV_InventoryHasWornGoggles(item, depth + 1))
				return true;
		}
		return false;
	}

	protected bool DC_FPV_HasEquippedGoggles()
	{
		IEntity controlled = GetControlledEntity();
		if (!controlled)
			return false;

		if (DC_FPV_InventoryHasWornGoggles(controlled))
			return true;

		SCR_CharacterInventoryStorageComponent inventory = SCR_CharacterInventoryStorageComponent.Cast(controlled.FindComponent(SCR_CharacterInventoryStorageComponent));
		if (!inventory)
			return DC_FPV_HierarchyHasWornGoggles(controlled);

		IEntity headItem = inventory.Get(0);
		if (!headItem)
			return DC_FPV_HierarchyHasWornGoggles(controlled);

		if (DC_FPV_IsWornGogglesEntity(headItem))
			return true;
		if (DC_FPV_HierarchyHasWornGoggles(headItem))
			return true;
		return DC_FPV_InventoryHasWornGoggles(headItem);
	}

	void DC_FPV_SetControllerLinked(bool linked, RplId controllerRplId)
	{
		m_bDC_FPVControllerLinked = linked;
		m_DC_FPVControllerRplId = controllerRplId;
		Rpc(DC_FPV_RpcDoSetControllerLinked, linked, controllerRplId);
	}

	void DC_FPV_SetGogglesLinked(bool linked)
	{
		m_bDC_FPVGogglesLinked = linked;
		Rpc(DC_FPV_RpcDoSetGogglesLinked, linked);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void DC_FPV_RpcDoSetControllerLinked(bool linked, RplId controllerRplId)
	{
		m_bDC_FPVControllerLinked = linked;
		m_DC_FPVControllerRplId = controllerRplId;
		if (linked)
			Print("[CIE7 FPV] Controller linked");
		else
			Print("[CIE7 FPV] Controller disconnected");
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void DC_FPV_RpcDoSetGogglesLinked(bool linked)
	{
		m_bDC_FPVGogglesLinked = linked;
		if (linked)
			Print("[CIE7 FPV] Goggles linked");
		else
			Print("[CIE7 FPV] Goggles disconnected");
	}

	void DC_FPV_StartMode(RplId droneRplId, float inputRateHz)
	{
		m_DC_FPVDroneRplId = droneRplId;
		Rpc(DC_FPV_RpcDoStartMode, droneRplId, inputRateHz);
	}

	void DC_FPV_StopMode()
	{
		Rpc(DC_FPV_RpcDoStopMode);
	}

	void DC_FPV_NotifyRecoverable(RplId droneRplId, int expiresAt)
	{
		Rpc(DC_FPV_RpcDoRecoverable, droneRplId, expiresAt);
	}

	void DC_FPV_NotifyConnectResult(CIE7_DC_EFPVConnectResult result)
	{
		Rpc(DC_FPV_RpcDoConnectResult, result);
	}

	void DC_FPV_RequestStartSession(RplId droneRplId)
	{
		Rpc(DC_FPV_RpcAskStartSession, droneRplId);
	}

	void DC_FPV_RequestStopSession(bool autoland)
	{
		Rpc(DC_FPV_RpcAskStopSession, autoland);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void DC_FPV_RpcAskStartSession(RplId droneRplId)
	{
		RplComponent droneRpl = RplComponent.Cast(Replication.FindItem(droneRplId));
		if (!droneRpl)
		{
			DC_FPV_NotifyConnectResult(CIE7_DC_EFPVConnectResult.NO_RPL);
			return;
		}

		IEntity drone = droneRpl.GetEntity();
		if (!drone)
		{
			DC_FPV_NotifyConnectResult(CIE7_DC_EFPVConnectResult.NO_DRONE);
			return;
		}

		IEntity user = GetControlledEntity();
		if (!user)
		{
			PlayerManager pm = GetGame().GetPlayerManager();
			if (pm)
				user = pm.GetPlayerControlledEntity(GetPlayerId());
		}

		CIE7_DC_FPVSessionManager mgr = CIE7_DC_FPVSessionManager.GetInstance();
		if (!mgr)
		{
			DC_FPV_NotifyConnectResult(CIE7_DC_EFPVConnectResult.NO_PLAYER);
			return;
		}

		Print("[CIE7 FPV] Server processing drone session request");
		CIE7_DC_EFPVConnectResult result = mgr.TryStartSession(GetPlayerId(), user, drone);
		DC_FPV_NotifyConnectResult(result);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void DC_FPV_RpcAskStopSession(bool autoland)
	{
		CIE7_DC_FPVSessionManager mgr = CIE7_DC_FPVSessionManager.GetInstance();
		if (!mgr)
			return;
		Print("[CIE7 FPV] Server processing drone session stop");
		mgr.StopSession(GetPlayerId(), autoland);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void DC_FPV_RpcDoStartMode(RplId droneRplId, float inputRateHz)
	{
		m_DC_FPVDroneRplId = droneRplId;
		m_bDC_FPVModeActive = true;
		CIE7_DC_FPVControllerComponent controller = DC_FPV_GetLinkedController();
		if (controller)
			controller.BeginLocalControl(this, droneRplId, inputRateHz);
		else
			Print("[CIE7 FPV] FPV mode requested but linked controller entity is unavailable", LogLevel.WARNING);
		DC_FPV_StartGogglesCameraMonitor();
		DC_FPV_UpdateGogglesCameraState();
		Print("[CIE7 FPV] FPV mode active");
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void DC_FPV_RpcDoStopMode()
	{
		CIE7_DC_FPVControllerComponent controller = DC_FPV_GetLinkedController();
		if (controller)
			controller.EndLocalControl();
		DC_FPV_StopGogglesCameraMonitor();
		DC_FPV_ExitDroneCamera();
		m_bDC_FPVModeActive = false;
		Print("[CIE7 FPV] FPV mode stopped");
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void DC_FPV_RpcDoRecoverable(RplId droneRplId, int expiresAt)
	{
		Print(string.Format("[CIE7 FPV] Recoverable FPV drone session found. Expires at %1", expiresAt));
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void DC_FPV_RpcDoConnectResult(CIE7_DC_EFPVConnectResult result)
	{
		Print("[CIE7 FPV] " + DC_FPV_ResultToText(result));
	}

	protected void DC_FPV_StartGogglesCameraMonitor()
	{
		GetGame().GetCallqueue().Remove(DC_FPV_UpdateGogglesCameraState);
		GetGame().GetCallqueue().CallLater(DC_FPV_UpdateGogglesCameraState, DC_FPV_GOGGLES_CAMERA_CHECK_MS, true);
	}

	protected void DC_FPV_StopGogglesCameraMonitor()
	{
		GetGame().GetCallqueue().Remove(DC_FPV_UpdateGogglesCameraState);
	}

	protected void DC_FPV_UpdateGogglesCameraState()
	{
		if (!m_bDC_FPVModeActive)
		{
			DC_FPV_StopGogglesCameraMonitor();
			return;
		}

		bool gogglesWorn = DC_FPV_HasEquippedGoggles();
		bool cameraActive = m_DC_FPVDroneCamera != null;
		if (gogglesWorn && !cameraActive)
		{
			Print("[CIE7 FPV] Goggles worn: enabling FPV camera");
			DC_FPV_EnterDroneCamera(m_DC_FPVDroneRplId);
		}
		else if (!gogglesWorn && cameraActive)
		{
			Print("[CIE7 FPV] Goggles removed: disabling FPV camera");
			DC_FPV_ExitDroneCamera();
		}
	}

	protected void DC_FPV_EnterDroneCamera(RplId droneRplId)
	{
		Print(string.Format("[CIE7 FPV] FPV camera begin droneRpl=%1", droneRplId));
		InputManager inputManager = GetGame().GetInputManager();
		if (inputManager)
			inputManager.ActivateContext("DroneContext", 999999);

		CameraManager cameraManager = GetGame().GetCameraManager();
		if (!cameraManager)
		{
			Print("[CIE7 FPV] FPV camera failed: no camera manager", LogLevel.WARNING);
			return;
		}

		RplComponent droneRpl = RplComponent.Cast(Replication.FindItem(droneRplId));
		if (!droneRpl)
		{
			Print("[CIE7 FPV] FPV camera failed: drone rpl not found", LogLevel.WARNING);
			return;
		}

		IEntity drone = droneRpl.GetEntity();
		if (!drone)
		{
			Print("[CIE7 FPV] FPV camera failed: drone entity not found", LogLevel.WARNING);
			return;
		}

		SlotManagerComponent droneSlots = SlotManagerComponent.Cast(drone.FindComponent(SlotManagerComponent));
		if (!droneSlots)
		{
			Print("[CIE7 FPV] FPV camera failed: drone has no slot manager", LogLevel.WARNING);
			return;
		}

		EntitySlotInfo cameraBodySlot = droneSlots.GetSlotByName("Camera");
		if (!cameraBodySlot)
		{
			Print("[CIE7 FPV] FPV camera failed: drone has no Camera slot", LogLevel.WARNING);
			return;
		}

		IEntity cameraBody = cameraBodySlot.GetAttachedEntity();
		if (!cameraBody)
		{
			Print("[CIE7 FPV] FPV camera failed: Camera slot has no body entity", LogLevel.WARNING);
			return;
		}

		SlotManagerComponent cameraBodySlots = SlotManagerComponent.Cast(cameraBody.FindComponent(SlotManagerComponent));
		if (!cameraBodySlots)
		{
			Print("[CIE7 FPV] FPV camera failed: camera body has no slot manager", LogLevel.WARNING);
			return;
		}

		EntitySlotInfo cameraSlot = cameraBodySlots.GetSlotByName("Camera");
		if (!cameraSlot)
		{
			Print("[CIE7 FPV] FPV camera failed: camera body has no Camera slot", LogLevel.WARNING);
			return;
		}

		IEntity cameraEntity = cameraSlot.GetAttachedEntity();
		if (!cameraEntity)
		{
			Resource cameraResource = Resource.Load(DC_FPV_CAMERA_PREFAB);
			if (!cameraResource || !cameraResource.IsValid())
			{
				Print("[CIE7 FPV] FPV camera failed: vanilla drone camera prefab did not load", LogLevel.WARNING);
				return;
			}

			vector cameraTransform[4];
			cameraSlot.GetTransform(cameraTransform);
			EntitySpawnParams spawnParams = new EntitySpawnParams();
			spawnParams.Transform = cameraTransform;
			cameraEntity = GetGame().SpawnEntityPrefab(cameraResource, GetWorld(), spawnParams);
			if (!cameraEntity)
			{
				Print("[CIE7 FPV] FPV camera failed: camera entity did not spawn", LogLevel.WARNING);
				return;
			}
			cameraSlot.AttachEntity(cameraEntity);
		}

		CameraBase camera = CameraBase.Cast(cameraEntity);
		if (!camera)
		{
			Print("[CIE7 FPV] FPV camera failed: attached entity is not CameraBase", LogLevel.WARNING);
			return;
		}

		if (cameraManager.CurrentCamera() != camera)
			m_DC_FPVOldCamera = cameraManager.CurrentCamera();
		m_DC_FPVDroneCamera = camera;
		cameraManager.SetCamera(camera);
		Print("[CIE7 FPV] FPV camera active");
	}

	protected void DC_FPV_ExitDroneCamera()
	{
		InputManager inputManager = GetGame().GetInputManager();
		if (inputManager)
			inputManager.ActivateContext("DroneContext");

		CameraManager cameraManager = GetGame().GetCameraManager();
		if (!cameraManager)
			return;

		if (m_DC_FPVOldCamera && cameraManager.CurrentCamera() == m_DC_FPVDroneCamera)
			cameraManager.SetCamera(m_DC_FPVOldCamera);

		if (m_DC_FPVDroneCamera)
			delete m_DC_FPVDroneCamera;

		m_DC_FPVDroneCamera = null;
		m_DC_FPVOldCamera = null;
		Print("[CIE7 FPV] FPV camera stopped");
	}

	CIE7_DC_FPVControllerComponent DC_FPV_GetLinkedController()
	{
		RplComponent rpl = RplComponent.Cast(Replication.FindItem(m_DC_FPVControllerRplId));
		if (!rpl)
			return DC_FPV_GetHeldController();
		IEntity controllerEntity = rpl.GetEntity();
		if (!controllerEntity)
			return DC_FPV_GetHeldController();
		return CIE7_DC_FPVControllerComponent.Cast(controllerEntity.FindComponent(CIE7_DC_FPVControllerComponent));
	}

	CIE7_DC_FPVControllerComponent DC_FPV_GetHeldController()
	{
		IEntity controlled = GetControlledEntity();
		if (!controlled)
			return null;
		CharacterWeaponManagerComponent weaponManager = CharacterWeaponManagerComponent.Cast(controlled.FindComponent(CharacterWeaponManagerComponent));
		if (!weaponManager)
			return null;
		BaseWeaponComponent currentWeapon = weaponManager.GetCurrentWeapon();
		if (!currentWeapon)
			return null;
		IEntity weaponEntity = currentWeapon.GetOwner();
		if (!weaponEntity)
			return null;
		return CIE7_DC_FPVControllerComponent.Cast(weaponEntity.FindComponent(CIE7_DC_FPVControllerComponent));
	}

	void DC_FPV_SendControllerInput(RplId droneRplId, float throttle, float pitch, float roll, float yaw, int sequence)
	{
		if (!m_bDC_FPVModeActive)
			return;
		Rpc(DC_FPV_RpcAskInput, droneRplId, throttle, pitch, roll, yaw, sequence);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void DC_FPV_RpcAskInput(RplId droneRplId, float throttle, float pitch, float roll, float yaw, int sequence)
	{
		CIE7_DC_FPVSessionManager mgr = CIE7_DC_FPVSessionManager.GetInstance();
		if (mgr)
			mgr.ReceiveInput(GetPlayerId(), droneRplId, throttle, pitch, roll, yaw, sequence);
	}

	protected string DC_FPV_ResultToText(CIE7_DC_EFPVConnectResult result)
	{
		switch (result)
		{
			case CIE7_DC_EFPVConnectResult.OK: return "link established";
			case CIE7_DC_EFPVConnectResult.NO_CONTROLLER: return "controller is not linked";
			case CIE7_DC_EFPVConnectResult.CONTROLLER_NOT_IN_HAND: return "controller must be in hands";
			case CIE7_DC_EFPVConnectResult.NO_GOGGLES: return "FPV goggles are not worn";
			case CIE7_DC_EFPVConnectResult.NO_RPL: return "FPV controller or drone needs RplComponent";
			case CIE7_DC_EFPVConnectResult.TOO_FAR: return "drone is out of range";
			case CIE7_DC_EFPVConnectResult.DRONE_BUSY: return "drone is already controlled";
			case CIE7_DC_EFPVConnectResult.DRONE_DESTROYED: return "drone is destroyed";
			case CIE7_DC_EFPVConnectResult.SESSION_LOCKED: return "another FPV session is still active";
			case CIE7_DC_EFPVConnectResult.RECOVERY_EXPIRED: return "recovery window expired";
		}
		return "link failed";
	}
}