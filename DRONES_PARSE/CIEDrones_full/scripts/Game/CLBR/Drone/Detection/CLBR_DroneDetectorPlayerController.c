modded class SCR_PlayerController
{
	protected static ref array<SCR_PlayerController> s_CLBR_DetectorControllers = {};
	protected static ref array<int> s_CLBR_DetectorControllerPlayerIds = {};
	protected bool m_bCLBRDetectorControllerRegisteredRemote;

	override protected void UpdateLocalPlayerController()
	{
		super.UpdateLocalPlayerController();
		CLBR_RegisterDetectorController();

		if (this != GetGame().GetPlayerController() || m_bCLBRDetectorControllerRegisteredRemote || GetPlayerId() < 0)
			return;

		Rpc(CLBR_Rpc_RegisterDetectorController_S);
		m_bCLBRDetectorControllerRegisteredRemote = true;
	}

	protected void CLBR_RegisterDetectorController()
	{
		int playerId = GetPlayerId();
		if (playerId < 0)
			return;

		CLBR_CleanupDetectorControllerRegistry();

		for (int i = 0; i < s_CLBR_DetectorControllerPlayerIds.Count(); i++)
		{
			if (s_CLBR_DetectorControllerPlayerIds[i] != playerId)
				continue;

			s_CLBR_DetectorControllers[i] = this;
			return;
		}

		s_CLBR_DetectorControllerPlayerIds.Insert(playerId);
		s_CLBR_DetectorControllers.Insert(this);
	}

	protected static void CLBR_CleanupDetectorControllerRegistry()
	{
		for (int i = s_CLBR_DetectorControllers.Count() - 1; i >= 0; i--)
		{
			SCR_PlayerController controller = s_CLBR_DetectorControllers[i];
			int storedPlayerId = -1;
			if (i < s_CLBR_DetectorControllerPlayerIds.Count())
				storedPlayerId = s_CLBR_DetectorControllerPlayerIds[i];

			if (!controller || i >= s_CLBR_DetectorControllerPlayerIds.Count() || storedPlayerId < 0 || controller.GetPlayerId() != storedPlayerId)
			{
				s_CLBR_DetectorControllers.Remove(i);
				if (i < s_CLBR_DetectorControllerPlayerIds.Count())
					s_CLBR_DetectorControllerPlayerIds.Remove(i);
			}
		}
	}

	static SCR_PlayerController CLBR_FindRegisteredDetectorController(int playerId)
	{
		CLBR_CleanupDetectorControllerRegistry();

		for (int i = 0; i < s_CLBR_DetectorControllerPlayerIds.Count(); i++)
		{
			if (s_CLBR_DetectorControllerPlayerIds[i] != playerId)
				continue;

			if (i >= s_CLBR_DetectorControllers.Count())
				return null;

			return s_CLBR_DetectorControllers[i];
		}

		return null;
	}

	void CLBR_RequestDetectorPulse(RplId detectorId, bool playSound)
	{
		if (detectorId == -1)
			return;

		Rpc(CLBR_Rpc_RequestDetectorPulse_S, detectorId, playSound);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void CLBR_Rpc_RegisterDetectorController_S()
	{
		CLBR_RegisterDetectorController();
		CLBR_SyncDetectorDemandForOwnedDrones();
	}

	[RplRpc(RplChannel.Unreliable, RplRcver.Server)]
	void CLBR_Rpc_RequestDetectorPulse_S(RplId detectorId, bool playSound)
	{
		CLBR_RegisterDetectorController();

		CLBR_DroneDetectorComponent detector = CLBR_GetDetectorByRplId(detectorId);
		if (!detector)
			return;

		int playerId = GetPlayerId();
		if (!detector.CLBR_CanPlayerDrivePulse(playerId))
			return;

		if (!detector.CLBR_ConsumeDetectorPulseRequest(playerId))
			return;

		detector.CLBR_BroadcastDetectorPulseFromServer(playSound, playerId);
	}

	void CLBR_SendDetectorPulseToOwner(RplId detectorId, bool playSound)
	{
		if (detectorId == -1)
			return;

		Rpc(CLBR_Rpc_PlayDetectorPulse_O, detectorId, playSound);
	}

	[RplRpc(RplChannel.Unreliable, RplRcver.Owner)]
	protected void CLBR_Rpc_PlayDetectorPulse_O(RplId detectorId, bool playSound)
	{
		CLBR_DroneDetectorComponent detector = CLBR_GetDetectorByRplId(detectorId);
		if (!detector)
			return;

		detector.CLBR_PlayDetectorPulseFromNetwork(playSound);
	}

	void CLBR_SubmitDroneDetectorTelemetry(RplId droneId, bool warheadArmed, bool hasCameraTelemetry, vector cameraAngles, bool hasSignalTelemetry, float signalLoss, float rssiLoss)
	{
		if (droneId == -1)
			return;

		Rpc(CLBR_Rpc_SubmitDroneDetectorTelemetry_S, droneId, warheadArmed, hasCameraTelemetry, cameraAngles, hasSignalTelemetry, signalLoss, rssiLoss);
	}

	[RplRpc(RplChannel.Unreliable, RplRcver.Server)]
	void CLBR_Rpc_SubmitDroneDetectorTelemetry_S(RplId droneId, bool warheadArmed, bool hasCameraTelemetry, vector cameraAngles, bool hasSignalTelemetry, float signalLoss, float rssiLoss)
	{
		CLBR_RegisterDetectorController();

		CLBR_DroneInfoComponent droneInfo = CLBR_GetDroneInfoByRplId(droneId);
		if (!droneInfo || !droneInfo.CLBR_HasTelemetrySubscribers())
			return;

		IEntity drone = droneInfo.GetOwner();
		if (!drone)
			return;

		SAL_DroneControllerComponent controller = SAL_DroneControllerComponent.Cast(drone.FindComponent(SAL_DroneControllerComponent));
		int playerId = GetPlayerId();
		if (controller && controller.CLBR_GetConnectedOwnerId() != playerId)
			return;

		droneInfo.CLBR_BroadcastNetworkTelemetryToSubscribersFromServer(warheadArmed, hasCameraTelemetry, cameraAngles, hasSignalTelemetry, signalLoss, rssiLoss);
	}

	void CLBR_RequestDroneTelemetrySubscription(RplId droneId, bool subscribe)
	{
		if (droneId == -1)
			return;

		Rpc(CLBR_Rpc_RequestDroneTelemetrySubscription_S, droneId, subscribe);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void CLBR_Rpc_RequestDroneTelemetrySubscription_S(RplId droneId, bool subscribe)
	{
		CLBR_RegisterDetectorController();

		CLBR_DroneInfoComponent droneInfo = CLBR_GetDroneInfoByRplId(droneId);
		if (!droneInfo)
			return;

		droneInfo.CLBR_SetTelemetrySubscriber(GetPlayerId(), subscribe);
	}

	void CLBR_SendDroneDetectorTelemetryToOwner(RplId droneId, bool warheadArmed, bool hasCameraTelemetry, vector cameraAngles, bool hasSignalTelemetry, float signalLoss, float rssiLoss)
	{
		if (droneId == -1)
			return;

		Rpc(CLBR_Rpc_ReceiveDroneDetectorTelemetry_O, droneId, warheadArmed, hasCameraTelemetry, cameraAngles, hasSignalTelemetry, signalLoss, rssiLoss);
	}

	[RplRpc(RplChannel.Unreliable, RplRcver.Owner)]
	protected void CLBR_Rpc_ReceiveDroneDetectorTelemetry_O(RplId droneId, bool warheadArmed, bool hasCameraTelemetry, vector cameraAngles, bool hasSignalTelemetry, float signalLoss, float rssiLoss)
	{
		CLBR_DroneInfoComponent droneInfo = CLBR_GetDroneInfoByRplId(droneId);
		if (!droneInfo)
			return;

		droneInfo.CLBR_ApplyNetworkTelemetry(warheadArmed, hasCameraTelemetry, cameraAngles, hasSignalTelemetry, signalLoss, rssiLoss);
	}

	void CLBR_SendDroneTelemetryDemandToOwner(RplId droneId, bool active)
	{
		if (droneId == -1)
			return;

		Rpc(CLBR_Rpc_SetDroneTelemetryDemand_O, droneId, active);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void CLBR_Rpc_SetDroneTelemetryDemand_O(RplId droneId, bool active)
	{
		CLBR_DroneInfoComponent droneInfo = CLBR_GetDroneInfoByRplId(droneId);
		if (!droneInfo)
			return;

		droneInfo.CLBR_SetTelemetryDemandActive(active);
	}

	protected CLBR_DroneDetectorComponent CLBR_GetDetectorByRplId(RplId detectorId)
	{
		RplComponent rpl = RplComponent.Cast(Replication.FindItem(detectorId));
		if (!rpl)
			return null;

		IEntity entity = rpl.GetEntity();
		if (!entity)
			return null;

		CLBR_DroneDetectorComponent detector = CLBR_DroneDetectorComponent.Cast(entity.FindComponent(CLBR_DroneDetectorComponent));
		if (!detector)
			detector = CLBR_DroneDetectorComponent.Cast(entity.FindComponent(CLBR_DroneTrackerDetectorComponent));

		return detector;
	}

	protected CLBR_DroneInfoComponent CLBR_GetDroneInfoByRplId(RplId droneId)
	{
		RplComponent rpl = RplComponent.Cast(Replication.FindItem(droneId));
		if (!rpl)
			return null;

		IEntity entity = rpl.GetEntity();
		if (!entity)
			return null;

		return CLBR_DroneInfoComponent.Cast(entity.FindComponent(CLBR_DroneInfoComponent));
	}

	protected void CLBR_SyncDetectorDemandForOwnedDrones()
	{
		if (!System.IsConsoleApp())
			return;

		int playerId = GetPlayerId();
		if (playerId < 0)
			return;

		foreach (CLBR_DroneInfoComponent droneInfo : CLBR_DroneInfoComponent.DRONE_EMITTERS)
		{
			if (!droneInfo)
				continue;

			IEntity drone = droneInfo.GetOwner();
			if (!drone)
				continue;

			SAL_DroneControllerComponent controller = SAL_DroneControllerComponent.Cast(drone.FindComponent(SAL_DroneControllerComponent));
			if (!controller || !controller.CLBR_IsConnected() || controller.CLBR_GetConnectedOwnerId() != playerId)
				continue;

			RplId droneId = SCR_PlayerController.GetRplId(drone);
			if (droneId == -1)
				continue;

			CLBR_SendDroneTelemetryDemandToOwner(droneId, droneInfo.CLBR_HasTelemetrySubscribers());
		}
	}
}
