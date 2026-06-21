// CLBR_DroneInfoComponent.c
// Hangs on the drone and describes how the detector should see it.

enum CLBR_EDroneSignalType
{
	ANY = 0,
	ANALOG = 1,
	DIGITAL = 2
}

class CLBR_DroneInfoComponentClass : ScriptComponentClass
{
	[Attribute("600", UIWidgets.Slider, category: "CLBR Drone", desc: "Detection radius in meters.", params: "0 5000 50")]
	float m_fDetectRadiusMeters;

	[Attribute("1", category: "CLBR Drone", desc: "Master enable switch for detector visibility.")]
	bool m_bActive;

	[Attribute("1", category: "CLBR Drone", desc: "Only detect this drone while someone is connected to it.")]
	bool m_bRequireConnected;

	[Attribute("0", category: "CLBR Drone", desc: "Ignore this drone if the local player is the connected owner.")]
	bool m_bIgnoreIfLocalOwner;

	[Attribute("2", UIWidgets.ComboBox, "Signal family used by detector interception.", enums: ParamEnumArray.FromEnum(CLBR_EDroneSignalType), category: "CLBR Drone")]
	int m_iSignalType;

	[Attribute("UNKNOWN", UIWidgets.EditBox, category: "CLBR Drone", desc: "Label shown on tracker-style detector screens.")]
	string m_sDetectorDisplayModelLabel;
}

class CLBR_DroneInfoComponent : ScriptComponent
{
	static const ref array<CLBR_DroneInfoComponent> DRONE_EMITTERS = {};
	protected static const float CLBR_TELEMETRY_SEND_INTERVAL_SEC = 0.25;
	protected static const float CLBR_TELEMETRY_FORCE_SYNC_SEC = 1.5;
	protected static const float CLBR_TELEMETRY_CAMERA_DELTA_SQ = 1.0;
	protected static const float CLBR_TELEMETRY_SIGNAL_DELTA = 0.03;

	protected SAL_DroneControllerComponent m_Controller;
	protected SAL_DroneBatteryComponent m_Battery;
	protected SAL_DroneExplosionComponent m_Explosion;
	protected SAL_DroneSignalComponent m_Signal;
	protected float m_fTelemetrySyncTimer;
	protected float m_fTelemetryForceSyncTimer;
	protected bool m_bRepTelemetryReceived;
	protected bool m_bRepWarheadArmed;
	protected bool m_bRepCameraTelemetryValid;
	protected vector m_vRepCameraLocalAngles = "0 0 0";
	protected bool m_bRepSignalTelemetryValid;
	protected float m_fRepSignalLoss = -1.0;
	protected float m_fRepRssiLoss = -1.0;
	protected bool m_bLastSentWarheadArmed;
	protected bool m_bLastSentCameraTelemetryValid;
	protected vector m_vLastSentCameraLocalAngles = "999 999 999";
	protected bool m_bLastSentSignalTelemetryValid;
	protected float m_fLastSentSignalLoss = -1.0;
	protected float m_fLastSentRssiLoss = -1.0;
	protected bool m_bTelemetryDemandActive;
	protected bool m_bLastTelemetryDemandState;
	protected ref array<int> m_aTelemetrySubscriberPlayerIds = {};

	float GetDetectRadiusMeters()
	{
		IEntity owner = GetOwner();
		if (!owner)
			return 0.0;

		CLBR_DroneInfoComponentClass data = CLBR_DroneInfoComponentClass.Cast(GetComponentData(owner));
		if (!data)
			return 0.0;

		return data.m_fDetectRadiusMeters;
	}

	int GetSignalType()
	{
		IEntity owner = GetOwner();
		if (!owner)
			return CLBR_EDroneSignalType.ANY;

		CLBR_DroneInfoComponentClass data = CLBR_DroneInfoComponentClass.Cast(GetComponentData(owner));
		if (!data)
			return CLBR_EDroneSignalType.ANY;

		return data.m_iSignalType;
	}

	string CLBR_GetDetectorDisplayModelLabel()
	{
		IEntity owner = GetOwner();
		if (!owner)
			return "UNKNOWN";

		CLBR_DroneInfoComponentClass data = CLBR_DroneInfoComponentClass.Cast(GetComponentData(owner));
		if (!data || data.m_sDetectorDisplayModelLabel.IsEmpty())
			return "UNKNOWN";

		return data.m_sDetectorDisplayModelLabel;
	}

	protected SAL_DroneControllerComponent CLBR_GetController()
	{
		IEntity owner = GetOwner();
		if (!owner)
			return null;

		if (!m_Controller)
			m_Controller = SAL_DroneControllerComponent.Cast(owner.FindComponent(SAL_DroneControllerComponent));

		return m_Controller;
	}

	protected SAL_DroneBatteryComponent CLBR_GetBattery()
	{
		IEntity owner = GetOwner();
		if (!owner)
			return null;

		if (!m_Battery)
			m_Battery = SAL_DroneBatteryComponent.Cast(owner.FindComponent(SAL_DroneBatteryComponent));

		return m_Battery;
	}

	protected SAL_DroneExplosionComponent CLBR_GetExplosion()
	{
		IEntity owner = GetOwner();
		if (!owner)
			return null;

		if (!m_Explosion)
			m_Explosion = SAL_DroneExplosionComponent.Cast(owner.FindComponent(SAL_DroneExplosionComponent));

		return m_Explosion;
	}

	protected SAL_DroneSignalComponent CLBR_GetSignal()
	{
		IEntity owner = GetOwner();
		if (!owner)
			return null;

		if (!m_Signal)
			m_Signal = SAL_DroneSignalComponent.Cast(owner.FindComponent(SAL_DroneSignalComponent));

		return m_Signal;
	}

	protected bool CLBR_HasAttachedEntityInSlot(string slotName)
	{
		IEntity owner = GetOwner();
		if (!owner || slotName.IsEmpty())
			return false;

		SlotManagerComponent slotManager = SlotManagerComponent.Cast(owner.FindComponent(SlotManagerComponent));
		if (!slotManager)
			return false;

		EntitySlotInfo slot = slotManager.GetSlotByName(slotName);
		if (!slot)
			return false;

		return slot.GetAttachedEntity() != null;
	}

	bool CLBR_HasController()
	{
		return CLBR_GetController() != null;
	}

	bool CLBR_HasBattery()
	{
		return CLBR_GetBattery() != null;
	}

	bool CLBR_IsConnected()
	{
		SAL_DroneControllerComponent controller = CLBR_GetController();
		if (!controller)
			return false;

		return controller.CLBR_IsConnected();
	}

	bool CLBR_IsArmed()
	{
		SAL_DroneControllerComponent controller = CLBR_GetController();
		if (!controller)
			return false;

		return controller.CLBR_IsArmed();
	}

	bool CLBR_IsWarheadArmed()
	{
		if (m_bRepTelemetryReceived)
			return m_bRepWarheadArmed;

		SAL_DroneExplosionComponent explosion = CLBR_GetExplosion();
		if (!explosion)
			return false;

		return explosion.m_bIsWarheadArmed;
	}

	bool CLBR_TryGetReplicatedCameraWorldTransform(IEntity cameraAnchor, out vector outTransform[4])
	{
		if (!m_bRepCameraTelemetryValid || !cameraAnchor)
			return false;

		vector cameraRotation[3];
		Math3D.AnglesToMatrix(m_vRepCameraLocalAngles, cameraRotation);
		outTransform[0] = cameraRotation[0];
		outTransform[1] = cameraRotation[1];
		outTransform[2] = cameraRotation[2];
		outTransform[3] = cameraAnchor.GetOrigin();
		return true;
	}

	bool CLBR_CanUseLocalSignalTelemetry()
	{
		SAL_DroneControllerComponent controller = CLBR_GetController();
		if (!controller)
			return false;

		if (!controller.CLBR_IsConnected())
			return false;

		int localPlayerId = SCR_PlayerController.GetLocalPlayerId();
		if (localPlayerId < 0)
			return false;

		return controller.CLBR_GetConnectedOwnerId() == localPlayerId;
	}

	float CLBR_GetOperatorHudSignalLoss()
	{
		float signalLoss;
		float rssiLoss;
		if (!CLBR_TryGetOperatorHudSignal(signalLoss, rssiLoss))
			return -1.0;

		return signalLoss;
	}

	float CLBR_GetOperatorHudRssiLoss()
	{
		float signalLoss;
		float rssiLoss;
		if (!CLBR_TryGetOperatorHudSignal(signalLoss, rssiLoss))
			return -1.0;

		return rssiLoss;
	}

	bool CLBR_TryGetOperatorHudSignal(out float signalLoss, out float rssiLoss)
	{
		signalLoss = -1.0;
		rssiLoss = -1.0;

		if (m_bRepSignalTelemetryValid)
		{
			signalLoss = m_fRepSignalLoss;
			rssiLoss = m_fRepRssiLoss;
			return true;
		}

		if (!CLBR_CanUseLocalSignalTelemetry())
			return false;

		return CLBR_TryReadLocalOperatorSignal(signalLoss, rssiLoss);
	}

	bool CLBR_IsStabilized()
	{
		SAL_DroneControllerComponent controller = CLBR_GetController();
		if (!controller)
			return false;

		return controller.CLBR_IsStabilized();
	}

	string CLBR_GetModeLabel()
	{
		if (!CLBR_HasController())
			return "---";

		if (CLBR_IsStabilized())
			return "STAB";

		return "PRO";
	}

	float CLBR_GetThrottleInput()
	{
		SAL_DroneControllerComponent controller = CLBR_GetController();
		if (!controller)
			return 0.0;

		return controller.CLBR_GetThrottleInput();
	}

	bool CLBR_IsAutopilotEnabled()
	{
		SAL_DroneControllerComponent controller = CLBR_GetController();
		if (!controller)
			return false;

		return controller.AP_IsEnabled();
	}

	bool CLBR_HasAutopilotHome()
	{
		SAL_DroneControllerComponent controller = CLBR_GetController();
		if (!controller)
			return false;

		return controller.AP_HasHome();
	}

	bool CLBR_HasAutopilotCombat()
	{
		SAL_DroneControllerComponent controller = CLBR_GetController();
		if (!controller)
			return false;

		return controller.AP_HasCombat();
	}

	int CLBR_GetAutopilotTargetSlot()
	{
		SAL_DroneControllerComponent controller = CLBR_GetController();
		if (!controller)
			return 0;

		return controller.AP_GetTargetSlot();
	}

	float CLBR_GetBatteryPercent()
	{
		SAL_DroneBatteryComponent battery = CLBR_GetBattery();
		if (!battery)
			return 0.0;

		return battery.CLBR_GetBatteryPercent();
	}

	float CLBR_GetCurrentBatteryMah()
	{
		SAL_DroneBatteryComponent battery = CLBR_GetBattery();
		if (!battery)
			return 0.0;

		return battery.CLBR_GetCurrentBattery();
	}

	float CLBR_GetMaxBatteryMah()
	{
		SAL_DroneBatteryComponent battery = CLBR_GetBattery();
		if (!battery)
			return 0.0;

		return battery.CLBR_GetMaxBattery();
	}

	float CLBR_GetUsedBatteryMah()
	{
		float usedBattery = CLBR_GetMaxBatteryMah() - CLBR_GetCurrentBatteryMah();
		if (usedBattery < 0.0)
			usedBattery = 0.0;

		return usedBattery;
	}

	float CLBR_GetEstimatedCellVoltage()
	{
		float batteryPct = Math.Clamp(CLBR_GetBatteryPercent() / 100.0, 0.0, 1.0);
		return 3.3 + batteryPct * 0.9;
	}

	float CLBR_GetEstimatedPackVoltage()
	{
		return CLBR_GetEstimatedCellVoltage() * 4.0;
	}

	float CLBR_GetAltitudeMeters()
	{
		IEntity owner = GetOwner();
		if (!owner)
			return 0.0;

		if (!GetGame())
			return 0.0;

		BaseWorld world = GetGame().GetWorld();
		if (!world)
			return 0.0;

		vector origin = owner.GetOrigin();
		vector end = origin + Vector(0, -1, 0) * 1000.0;

		autoptr TraceParam trace = new TraceParam();
		trace.Start = origin;
		trace.End = end;
		trace.Exclude = owner;
		trace.Flags = TraceFlags.WORLD;

		return world.TraceMove(trace, null) * 1000.0;
	}

	float CLBR_GetSpeedMetersPerSec()
	{
		IEntity owner = GetOwner();
		if (!owner)
			return 0.0;

		Physics physics = owner.GetPhysics();
		if (!physics)
			return 0.0;

		return physics.GetVelocity().Length();
	}

	float CLBR_GetHeadingDegrees()
	{
		IEntity owner = GetOwner();
		if (!owner)
			return 0.0;

		vector forward = owner.GetTransformAxis(2);
		forward[1] = 0.0;

		if (forward.Length() <= 0.001)
			return 0.0;

		forward.Normalize();

		float heading = Math.Atan2(forward[0], forward[2]) * Math.RAD2DEG;
		if (heading < 0.0)
			heading += 360.0;

		return heading;
	}

	float CLBR_GetPitchDegrees()
	{
		IEntity owner = GetOwner();
		if (!owner)
			return 0.0;

		vector transform[4];
		owner.GetTransform(transform);
		return Math3D.MatrixToAngles(transform)[1];
	}

	float CLBR_GetRollDegrees()
	{
		IEntity owner = GetOwner();
		if (!owner)
			return 0.0;

		vector transform[4];
		owner.GetTransform(transform);
		return -Math3D.MatrixToAngles(transform)[2];
	}

	bool CLBR_HasGrenadeSlot1()
	{
		return CLBR_HasAttachedEntityInSlot("GrenadeDropper");
	}

	bool CLBR_HasGrenadeSlot2()
	{
		return CLBR_HasAttachedEntityInSlot("GrenadeDropper2");
	}

	bool CLBR_HasGrenadeSlot3()
	{
		return CLBR_HasAttachedEntityInSlot("GrenadeDropper3");
	}

	bool CLBR_HasGrenadeSlot4()
	{
		return CLBR_HasAttachedEntityInSlot("GrenadeDropper4");
	}

	bool CLBR_HasGrenadeSlotBig()
	{
		return CLBR_HasAttachedEntityInSlot("GrenadeDropperBig");
	}

	bool GetActive()
	{
		IEntity owner = GetOwner();
		if (!owner)
			return false;

		CLBR_DroneInfoComponentClass data = CLBR_DroneInfoComponentClass.Cast(GetComponentData(owner));
		if (!data)
			return false;

		if (!data.m_bActive)
			return false;

		if (!data.m_bRequireConnected && !data.m_bIgnoreIfLocalOwner)
			return true;

		if (!m_Controller)
			m_Controller = SAL_DroneControllerComponent.Cast(owner.FindComponent(SAL_DroneControllerComponent));

		if (!m_Controller)
			return false;

		if (data.m_bRequireConnected && !m_Controller.CLBR_IsConnected())
			return false;

		if (data.m_bIgnoreIfLocalOwner)
		{
			PlayerController pc;
			if (GetGame())
				pc = GetGame().GetPlayerController();

			int localId = -1;
			if (pc)
				localId = SCR_PlayerController.GetLocalPlayerId();

			if (localId != -1 && m_Controller.CLBR_GetConnectedOwnerId() == localId)
				return false;
		}

		return true;
	}

	override protected void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (!owner)
			return;

		if (System.IsConsoleApp())
		{
			SetEventMask(owner, EntityEvent.INIT);
		}
		else if (GetSignalType() == CLBR_EDroneSignalType.ANALOG)
		{
			SetEventMask(owner, EntityEvent.INIT | EntityEvent.FRAME);
		}
		else
		{
			SetEventMask(owner, EntityEvent.INIT);
		}
	}

	override protected void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);
		if (!owner)
			return;

		bool shouldRegisterEmitter = true;
		if (System.IsConsoleApp())
			shouldRegisterEmitter = GetSignalType() == CLBR_EDroneSignalType.ANALOG;

		if (shouldRegisterEmitter)
		{
			CLBR_CleanupEmitterRegistry();
			if (!CLBR_IsRegisteredEmitter())
				DRONE_EMITTERS.Insert(this);
		}

		m_Controller = SAL_DroneControllerComponent.Cast(owner.FindComponent(SAL_DroneControllerComponent));
	}

	protected bool CLBR_IsRegisteredEmitter()
	{
		for (int i = 0; i < DRONE_EMITTERS.Count(); i++)
		{
			if (DRONE_EMITTERS[i] == this)
				return true;
		}

		return false;
	}

	protected void CLBR_CleanupEmitterRegistry()
	{
		for (int i = DRONE_EMITTERS.Count() - 1; i >= 0; i--)
		{
			CLBR_DroneInfoComponent emitter = DRONE_EMITTERS[i];
			if (!emitter || emitter == this || !emitter.GetOwner())
				DRONE_EMITTERS.Remove(i);
		}
	}

	override protected void EOnFrame(IEntity owner, float timeSlice)
	{
		super.EOnFrame(owner, timeSlice);

		if (System.IsConsoleApp() || !owner)
			return;

		if (!CLBR_IsLocalControlledDrone())
			return;

		bool shouldTransmitTelemetry = m_bTelemetryDemandActive;
		if (shouldTransmitTelemetry != m_bLastTelemetryDemandState)
		{
			m_bLastTelemetryDemandState = shouldTransmitTelemetry;
			m_fTelemetrySyncTimer = CLBR_TELEMETRY_SEND_INTERVAL_SEC;
			m_fTelemetryForceSyncTimer = CLBR_TELEMETRY_FORCE_SYNC_SEC;
			m_vLastSentCameraLocalAngles = "999 999 999";
			m_fLastSentSignalLoss = -1.0;
			m_fLastSentRssiLoss = -1.0;
		}

		if (!shouldTransmitTelemetry)
			return;

		m_fTelemetrySyncTimer += timeSlice;
		m_fTelemetryForceSyncTimer += timeSlice;
		if (m_fTelemetrySyncTimer < CLBR_TELEMETRY_SEND_INTERVAL_SEC)
			return;

		m_fTelemetrySyncTimer = 0.0;

		bool warheadArmed = CLBR_ReadLocalWarheadArmed();
		vector cameraLocalAngles;
		bool hasCameraTelemetry = CLBR_TryReadCameraLocalAngles(cameraLocalAngles);
		float signalLoss;
		float rssiLoss;
		bool hasSignalTelemetry = CLBR_TryReadLocalOperatorSignal(signalLoss, rssiLoss);

		bool forceSync = m_fTelemetryForceSyncTimer >= CLBR_TELEMETRY_FORCE_SYNC_SEC;
		if (!forceSync && warheadArmed == m_bLastSentWarheadArmed && hasCameraTelemetry == m_bLastSentCameraTelemetryValid && hasSignalTelemetry == m_bLastSentSignalTelemetryValid)
		{
			bool cameraUnchanged = !hasCameraTelemetry || vector.DistanceSq(cameraLocalAngles, m_vLastSentCameraLocalAngles) < CLBR_TELEMETRY_CAMERA_DELTA_SQ;
			bool signalUnchanged = !hasSignalTelemetry || (Math.AbsFloat(signalLoss - m_fLastSentSignalLoss) < CLBR_TELEMETRY_SIGNAL_DELTA && Math.AbsFloat(rssiLoss - m_fLastSentRssiLoss) < CLBR_TELEMETRY_SIGNAL_DELTA);
			if (cameraUnchanged && signalUnchanged)
				return;
		}

		m_fTelemetryForceSyncTimer = 0.0;
		m_bLastSentWarheadArmed = warheadArmed;
		m_bLastSentCameraTelemetryValid = hasCameraTelemetry;
		m_vLastSentCameraLocalAngles = cameraLocalAngles;
		m_bLastSentSignalTelemetryValid = hasSignalTelemetry;
		m_fLastSentSignalLoss = signalLoss;
		m_fLastSentRssiLoss = rssiLoss;

		CLBR_ApplyReplicatedTelemetry(warheadArmed, hasCameraTelemetry, cameraLocalAngles, hasSignalTelemetry, signalLoss, rssiLoss);

		if (!GetGame())
			return;

		SCR_PlayerController playerController = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (playerController)
		{
			RplId droneId = SCR_PlayerController.GetRplId(owner);
			if (droneId != -1)
				playerController.CLBR_SubmitDroneDetectorTelemetry(droneId, warheadArmed, hasCameraTelemetry, cameraLocalAngles, hasSignalTelemetry, signalLoss, rssiLoss);
		}
	}

	void CLBR_SetTelemetryDemandActive(bool active)
	{
		m_bTelemetryDemandActive = active;
	}

	bool CLBR_HasTelemetrySubscribers()
	{
		CLBR_CleanupTelemetrySubscribers();
		return !m_aTelemetrySubscriberPlayerIds.IsEmpty();
	}

	void CLBR_SetTelemetrySubscriber(int playerId, bool subscribe)
	{
		if (playerId < 0)
			return;

		int existingIndex = -1;
		for (int i = 0; i < m_aTelemetrySubscriberPlayerIds.Count(); i++)
		{
			if (m_aTelemetrySubscriberPlayerIds[i] == playerId)
			{
				existingIndex = i;
				break;
			}
		}

		bool changed = false;
		if (subscribe)
		{
			if (existingIndex < 0)
			{
				m_aTelemetrySubscriberPlayerIds.Insert(playerId);
				changed = true;
			}
		}
		else if (existingIndex >= 0)
		{
			m_aTelemetrySubscriberPlayerIds.Remove(existingIndex);
			changed = true;
		}

		if (changed)
			CLBR_UpdateTelemetryDemandForOperator();
	}

	protected void CLBR_CleanupTelemetrySubscribers()
	{
		for (int i = m_aTelemetrySubscriberPlayerIds.Count() - 1; i >= 0; i--)
		{
			int playerId = m_aTelemetrySubscriberPlayerIds[i];
			if (playerId < 0)
				m_aTelemetrySubscriberPlayerIds.Remove(i);
		}
	}

	protected bool CLBR_IsLocalControlledDrone()
	{
		SAL_DroneControllerComponent controller = CLBR_GetController();
		if (!controller || !controller.CLBR_IsConnected())
			return false;

		int localPlayerId = SCR_PlayerController.GetLocalPlayerId();
		if (localPlayerId < 0)
			return false;

		return controller.CLBR_GetConnectedOwnerId() == localPlayerId;
	}

	protected bool CLBR_ReadLocalWarheadArmed()
	{
		SAL_DroneExplosionComponent explosion = CLBR_GetExplosion();
		if (!explosion)
			return false;

		return explosion.m_bIsWarheadArmed;
	}

	protected bool CLBR_TryReadLocalOperatorSignal(out float signalLoss, out float rssiLoss)
	{
		signalLoss = -1.0;
		rssiLoss = -1.0;

		SAL_DroneSignalComponent signal = CLBR_GetSignal();
		if (!signal)
			return false;

		signalLoss = Math.Clamp(signal.m_fLQ, 0.0, 1.0);
		rssiLoss = Math.Clamp(signal.m_fRSSI, 0.0, 1.0);
		return true;
	}

	protected IEntity CLBR_GetCameraTelemetryEntity()
	{
		IEntity owner = GetOwner();
		if (!owner)
			return null;

		SlotManagerComponent slotManager = SlotManagerComponent.Cast(owner.FindComponent(SlotManagerComponent));
		if (!slotManager)
			return null;

		EntitySlotInfo slot = slotManager.GetSlotByName("DetectorCamera");
		if (slot && slot.GetAttachedEntity())
			return slot.GetAttachedEntity();

		slot = slotManager.GetSlotByName("Camera");
		if (slot && slot.GetAttachedEntity())
			return slot.GetAttachedEntity();

		slot = slotManager.GetSlotByName("CameraBody");
		if (slot && slot.GetAttachedEntity())
			return slot.GetAttachedEntity();

		slot = slotManager.GetSlotByName("CameraRotator");
		if (slot && slot.GetAttachedEntity())
			return slot.GetAttachedEntity();

		return null;
	}

	protected bool CLBR_TryReadCameraLocalAngles(out vector cameraLocalAngles)
	{
		cameraLocalAngles = "0 0 0";

		IEntity cameraEntity = CLBR_GetCameraTelemetryEntity();
		if (!cameraEntity)
			return false;

		vector cameraTransform[4];
		cameraEntity.GetTransform(cameraTransform);
		cameraLocalAngles = Math3D.MatrixToAngles(cameraTransform);
		return true;
	}

	protected void CLBR_ApplyReplicatedTelemetry(bool warheadArmed, bool hasCameraTelemetry, vector cameraLocalAngles, bool hasSignalTelemetry, float signalLoss, float rssiLoss)
	{
		m_bRepTelemetryReceived = true;
		m_bRepWarheadArmed = warheadArmed;
		m_bRepCameraTelemetryValid = hasCameraTelemetry;
		m_bRepSignalTelemetryValid = hasSignalTelemetry;

		if (hasCameraTelemetry)
			m_vRepCameraLocalAngles = cameraLocalAngles;

		if (hasSignalTelemetry)
		{
			m_fRepSignalLoss = Math.Clamp(signalLoss, 0.0, 1.0);
			m_fRepRssiLoss = Math.Clamp(rssiLoss, 0.0, 1.0);
		}
	}

	void CLBR_ApplyNetworkTelemetry(bool warheadArmed, bool hasCameraTelemetry, vector cameraLocalAngles, bool hasSignalTelemetry, float signalLoss, float rssiLoss)
	{
		CLBR_ApplyReplicatedTelemetry(warheadArmed, hasCameraTelemetry, cameraLocalAngles, hasSignalTelemetry, signalLoss, rssiLoss);
	}

	protected void CLBR_UpdateTelemetryDemandForOperator()
	{
		if (!System.IsConsoleApp())
			return;

		SAL_DroneControllerComponent controller = CLBR_GetController();
		if (!controller || !controller.CLBR_IsConnected())
			return;

		IEntity owner = GetOwner();
		if (!owner)
			return;

		RplId droneId = SCR_PlayerController.GetRplId(owner);
		if (droneId == -1)
			return;

		SCR_PlayerController playerController = SCR_PlayerController.CLBR_FindRegisteredDetectorController(controller.CLBR_GetConnectedOwnerId());
		if (!playerController)
			return;

		playerController.CLBR_SendDroneTelemetryDemandToOwner(droneId, CLBR_HasTelemetrySubscribers());
	}

	void CLBR_BroadcastNetworkTelemetryToSubscribersFromServer(bool warheadArmed, bool hasCameraTelemetry, vector cameraLocalAngles, bool hasSignalTelemetry, float signalLoss, float rssiLoss)
	{
		CLBR_CleanupTelemetrySubscribers();
		if (m_aTelemetrySubscriberPlayerIds.IsEmpty())
			return;

		IEntity owner = GetOwner();
		if (!owner)
			return;

		RplId droneId = SCR_PlayerController.GetRplId(owner);
		if (droneId == -1)
			return;

		bool removedSubscriber = false;
		for (int i = m_aTelemetrySubscriberPlayerIds.Count() - 1; i >= 0; i--)
		{
			int playerId = m_aTelemetrySubscriberPlayerIds[i];
			SCR_PlayerController playerController = SCR_PlayerController.CLBR_FindRegisteredDetectorController(playerId);
			if (!playerController)
			{
				m_aTelemetrySubscriberPlayerIds.Remove(i);
				removedSubscriber = true;
				continue;
			}

			playerController.CLBR_SendDroneDetectorTelemetryToOwner(droneId, warheadArmed, hasCameraTelemetry, cameraLocalAngles, hasSignalTelemetry, signalLoss, rssiLoss);
		}

		if (removedSubscriber)
			CLBR_UpdateTelemetryDemandForOperator();
	}

	override protected void OnDelete(IEntity owner)
	{
		m_aTelemetrySubscriberPlayerIds.Clear();
		CLBR_CleanupEmitterRegistry();
		super.OnDelete(owner);
	}
}
