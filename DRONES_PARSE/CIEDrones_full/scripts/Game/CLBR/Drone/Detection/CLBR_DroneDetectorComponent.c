// CLBR_DroneDetectorComponent.c
// Detector logic:
// - beeps against the closest accepted contact in the selected range
// - keeps a distance-sorted cache of all accepted drones for the PiP screen

void CLBR_OnDroneDetected(vector dronePos, float distanceMeters);
typedef func CLBR_OnDroneDetected;

enum CLBR_EDetectorRangePreset
{
	SHORT = 0,
	MEDIUM = 1,
	LONG = 2
}

class CLBR_DroneDetectorComponentClass : ScriptComponentClass {}

class CLBR_DroneDetectorComponent : ScriptComponent
{
	static const string DRONE_DETECTED_EVENT = "CLBR_DroneDetectedEvent";

	[Attribute("0", category: "CLBR Detector", desc: "Enabled by default")]
	protected bool m_bPowered = false;

	[Attribute("0.2", UIWidgets.Slider, category: "Detection", params: "0.05 5 0.05")]
	protected float m_fUpdateIntervalSec;

	[Attribute("200", UIWidgets.Slider, category: "Detection", params: "0 5000 10")]
	protected float m_fRangePresetShortMeters;

	[Attribute("500", UIWidgets.Slider, category: "Detection", params: "0 5000 10")]
	protected float m_fRangePresetMediumMeters;

	[Attribute("1000", UIWidgets.Slider, category: "Detection", params: "0 5000 10")]
	protected float m_fRangePresetLongMeters;

	[Attribute("1", UIWidgets.ComboBox, category: "Detection", desc: "Currently selected detector range preset.", enums: ParamEnumArray.FromEnum(CLBR_EDetectorRangePreset))]
	protected int m_iRangePresetIndex;

	[Attribute("0.0", UIWidgets.Slider, category: "Detection", params: "0 200 1")]
	protected float m_fIgnoreRange;

	[Attribute("MWS_INCOMING_MISSILE", UIWidgets.EditBox, category: "Audio")]
	protected string m_sDetectedSoundEvent;

	[Attribute("0.9", UIWidgets.Slider, category: "Audio", desc: "Slowest beep interval, used near the edge of the selected range.", params: "0.05 5 0.05")]
	protected float m_fSoundCooldown;

	[Attribute("0.15", UIWidgets.Slider, category: "Audio", desc: "Fastest beep interval, used when a drone is very close.", params: "0.05 2 0.05")]
	protected float m_fMinSoundCooldown;

	[Attribute("25.0", UIWidgets.Slider, category: "Audio", desc: "When the detector is not in local player's hands, the nearest player inside this radius becomes the pulse driver and replicates sound/light for everyone.", params: "0 100 1")]
	protected float m_fGroundPulseDriverRangeMeters;

	[Attribute("0", category: "Audio", desc: "Replicate handheld detector pulses through the server so nearby players hear/see them too. Disabled keeps handheld detectors fully local and removes their server pulse traffic.")]
	protected bool m_bReplicateHeldPulse;

	[Attribute("35.0", UIWidgets.Slider, category: "Audio", desc: "Only players inside this radius receive replicated detector pulses. 0 = send to everyone.", params: "0 250 1")]
	protected float m_fPulseReplicationRangeMeters;

	[Attribute("0.35", UIWidgets.Slider, category: "Audio", desc: "Minimum network pulse interval for handheld detectors. The local holder still hears the full predicted beep cadence.", params: "0.05 2 0.05")]
	protected float m_fHeldPulseReplicationMinIntervalSec;

	[Attribute("0.12", UIWidgets.Slider, category: "Audio", desc: "Minimum network pulse interval for dropped/world detectors.", params: "0.05 2 0.05")]
	protected float m_fWorldPulseReplicationMinIntervalSec;

	[Attribute("0", category: "Audio", desc: "Disables detector beep sound while keeping light pulses, screen, and tracking active.")]
	protected bool m_bSilentMode;

	[Attribute("0", category: "Audio", desc: "Replicate silent-mode pulses through the server. Disabled keeps silent pulses local-only and removes useless server traffic for screen/light-only usage.")]
	protected bool m_bReplicateSilentPulse;

	[Attribute("1", category: "Detector light pulse", desc: "Pulse the detector light/emissive surface together with the beep.")]
	protected bool m_bPulseLightWithBeep;

	[Attribute("90", UIWidgets.Slider, category: "Detector light pulse", desc: "How long the detector light stays on for each beep, in milliseconds.", params: "10 500 10")]
	protected int m_iLightPulseDurationMs;

	[Attribute("0", UIWidgets.ComboBox, category: "Detection", desc: "Which signal family this detector is tuned to.", enums: ParamEnumArray.FromEnum(CLBR_EDroneSignalType))]
	protected int m_iSignalFilterMode;

	[Attribute("0", category: "Debug")]
	protected bool m_bDebugPrint;

	protected float m_fIgnoreRangeSq;

	protected SoundComponent m_SoundComponent;
	protected EventHandlerManagerComponent m_EventHandlerManager;
	protected BaseLightManagerComponent m_LightManager;

	protected int m_iSoundHandle = AudioHandle.Invalid;
	protected float m_fTimeSinceLastBeepSec = 999.0;
	protected int m_iLastPulseBroadcastTick;
	protected int m_iLastPredictedPulseTick;
	protected bool m_bDetectorLightPulseOn;

	protected bool m_bRegistered;
	protected bool m_bHasContact;
	protected IEntity m_TrackedDrone;
	protected vector m_vTrackedDronePos = "0 0 0";
	protected float m_fTrackedDistanceMeters;

	protected ref array<IEntity> m_aTrackedDrones = {};
	protected ref array<float> m_aTrackedDistancesMeters = {};

	protected ref ScriptInvokerBase<CLBR_OnDroneDetected> m_OnDroneDetected;

	protected void CLBR_Log(string msg)
	{
	}

	bool IsPowered()
	{
		return m_bPowered;
	}

	IEntity GetTrackedDrone()
	{
		return m_TrackedDrone;
	}

	vector GetTrackedDronePos()
	{
		return m_vTrackedDronePos;
	}

	float GetTrackedDroneDistanceMeters()
	{
		return m_fTrackedDistanceMeters;
	}

	int GetTrackedDroneCount()
	{
		return m_aTrackedDrones.Count();
	}

	void GetTrackedDrones(notnull out array<IEntity> outDrones)
	{
		outDrones.Clear();

		foreach (IEntity drone : m_aTrackedDrones)
		{
			if (drone)
				outDrones.Insert(drone);
		}
	}

	void GetTrackedDistancesMeters(notnull out array<float> outDistances)
	{
		outDistances.Clear();

		foreach (float distanceMeters : m_aTrackedDistancesMeters)
		{
			outDistances.Insert(distanceMeters);
		}
	}

	int GetSignalFilterMode()
	{
		return m_iSignalFilterMode;
	}

	string GetSignalFilterModeLabel()
	{
		switch (m_iSignalFilterMode)
		{
			case CLBR_EDroneSignalType.ANALOG:
				return "#CLBR_ANALOG";

			case CLBR_EDroneSignalType.DIGITAL:
				return "#CLBR_DIGITAL";
		}

		return "#CLBR_ANY";
	}

	bool IsSilentMode()
	{
		return m_bSilentMode;
	}

	string GetSilentModeLabel()
	{
		if (m_bSilentMode)
			return "#CLBR_OFF";

		return "#CLBR_ON";
	}

	void ToggleSilentMode()
	{
		m_bSilentMode = !m_bSilentMode;

		if (m_bSilentMode)
			StopSound();

		CLBR_Log("Audio mode = " + GetSilentModeLabel());
	}

	float GetCurrentRangeMeters()
	{
		switch (m_iRangePresetIndex)
		{
			case CLBR_EDetectorRangePreset.SHORT:
				return Math.Max(m_fRangePresetShortMeters, 0.0);

			case CLBR_EDetectorRangePreset.LONG:
				return Math.Max(m_fRangePresetLongMeters, 0.0);
		}

		return Math.Max(m_fRangePresetMediumMeters, 0.0);
	}

	string GetCurrentRangeLabel()
	{
		return string.Format("%1#CLBR_m", (int) Math.Round(GetCurrentRangeMeters()));
	}

	void CycleRangePreset()
	{
		m_iRangePresetIndex++;
		if (m_iRangePresetIndex > CLBR_EDetectorRangePreset.LONG)
			m_iRangePresetIndex = CLBR_EDetectorRangePreset.SHORT;

		CLBR_Log("Range preset cycled to " + GetCurrentRangeLabel());
	}

	bool AcceptsDroneSignal(CLBR_DroneInfoComponent droneInfo)
	{
		return CLBR_IsSignalTypeAccepted(droneInfo);
	}

	void SetSignalFilterMode(int mode)
	{
		m_iSignalFilterMode = mode;
		CLBR_Log("Signal filter set to " + GetSignalFilterModeLabel());
	}

	void CycleSignalFilterMode()
	{
		m_iSignalFilterMode++;
		if (m_iSignalFilterMode > CLBR_EDroneSignalType.DIGITAL)
			m_iSignalFilterMode = CLBR_EDroneSignalType.ANY;

		CLBR_Log("Signal filter cycled to " + GetSignalFilterModeLabel());
	}

	void TogglePower()
	{
		SetPowered(!m_bPowered);
	}

	void SetPowered(bool state)
	{
		if (m_bPowered == state)
			return;

		m_bPowered = state;

		if (m_bPowered)
		{
			Register();
			m_fTimeSinceLastBeepSec = 999.0;
		}
		else
		{
			UnRegister();
			StopSound();
			CLBR_StopDetectorLightPulse();
			m_bHasContact = false;
			CLBR_ClearTrackedContacts();
			CLBR_ClearTrackedDrone();
			m_fTimeSinceLastBeepSec = 999.0;
		}

		CLBR_Log(string.Format("Power = %1", m_bPowered));
	}

	override protected void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		SetEventMask(owner, EntityEvent.INIT);
	}

	override protected void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);
		if (!owner)
			return;

		m_fIgnoreRangeSq = m_fIgnoreRange * m_fIgnoreRange;
		m_SoundComponent = SoundComponent.Cast(owner.FindComponent(SoundComponent));
		m_EventHandlerManager = EventHandlerManagerComponent.Cast(owner.FindComponent(EventHandlerManagerComponent));
		m_LightManager = BaseLightManagerComponent.Cast(owner.FindComponent(BaseLightManagerComponent));
		CLBR_StopDetectorLightPulse();

		CLBR_Log(string.Format("Init: range=%1 filter=%2 soundEvent=%3",
			GetCurrentRangeLabel(),
			GetSignalFilterModeLabel(),
			m_sDetectedSoundEvent));

		if (m_bPowered)
			Register();
	}

	void Register()
	{
		if (m_bRegistered)
			return;

		if (System.IsConsoleApp())
			return;

		if (!GetGame() || !GetGame().GetCallqueue())
			return;

		int delayMs = Math.Max(1, (int) (m_fUpdateIntervalSec * 1000));
		GetGame().GetCallqueue().CallLater(UpdateCheck, delayMs, true);
		m_bRegistered = true;
		CLBR_Log(string.Format("Register interval=%1ms", delayMs));
	}

	void UnRegister()
	{
		if (!m_bRegistered)
			return;

		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(UpdateCheck);

		m_bRegistered = false;
		CLBR_Log("UnRegister");
	}

	protected void CLBR_ClearTrackedDrone()
	{
		m_TrackedDrone = null;
		m_vTrackedDronePos = "0 0 0";
		m_fTrackedDistanceMeters = 0.0;
	}

	protected void CLBR_ClearTrackedContacts()
	{
		m_aTrackedDrones.Clear();
		m_aTrackedDistancesMeters.Clear();
	}

	protected bool CLBR_IsSignalTypeAccepted(CLBR_DroneInfoComponent droneInfo)
	{
		if (!droneInfo)
			return false;

		if (m_iSignalFilterMode == CLBR_EDroneSignalType.ANY)
			return true;

		return droneInfo.GetSignalType() == m_iSignalFilterMode;
	}

	protected bool CLBR_TryGetDroneDetectionData(IEntity owner, CLBR_DroneInfoComponent droneInfo, out IEntity droneEnt, out float distSq, out vector dronePos)
	{
		droneEnt = null;
		distSq = 0.0;
		dronePos = "0 0 0";

		if (!owner || !droneInfo || !droneInfo.GetActive())
			return false;

		if (!CLBR_IsSignalTypeAccepted(droneInfo))
			return false;

		droneEnt = droneInfo.GetOwner();
		if (!droneEnt)
			return false;

		dronePos = droneEnt.GetOrigin();
		distSq = vector.DistanceSq(owner.GetOrigin(), dronePos);

		if (distSq < m_fIgnoreRangeSq)
			return false;

		float maxRangeMeters = GetCurrentRangeMeters();
		if (maxRangeMeters > 0.0 && distSq > maxRangeMeters * maxRangeMeters)
			return false;

		return true;
	}

	protected void CLBR_InsertTrackedDroneSorted(IEntity drone, float distanceMeters)
	{
		if (!drone)
			return;

		for (int i = 0; i < m_aTrackedDrones.Count(); i++)
		{
			if (m_aTrackedDrones[i] == drone)
				return;
		}

		int insertIndex = m_aTrackedDistancesMeters.Count();

		for (int i = 0; i < m_aTrackedDistancesMeters.Count(); i++)
		{
			if (distanceMeters < m_aTrackedDistancesMeters[i])
			{
				insertIndex = i;
				break;
			}
		}

		m_aTrackedDrones.InsertAt(drone, insertIndex);
		m_aTrackedDistancesMeters.InsertAt(distanceMeters, insertIndex);
	}

	protected float CLBR_GetBeepCooldownForDistance(float distanceMeters)
	{
		float farCooldown = Math.Max(m_fSoundCooldown, 0.05);
		float nearCooldown = Math.Max(m_fMinSoundCooldown, 0.05);

		if (nearCooldown > farCooldown)
			nearCooldown = farCooldown;

		float currentRangeMeters = GetCurrentRangeMeters();
		if (currentRangeMeters <= 0.0)
			currentRangeMeters = 1.0;

		float alpha = Math.Clamp(distanceMeters / currentRangeMeters, 0.0, 1.0);
		return nearCooldown + (farCooldown - nearCooldown) * alpha;
	}

	protected bool CLBR_IsHeldByLocalPlayer()
	{
		IEntity owner = GetOwner();
		IEntity localPlayer = SCR_PlayerController.GetLocalControlledEntity();
		if (!owner || !localPlayer)
			return false;

		if (owner.GetRootParent() == localPlayer || owner.GetParent() == localPlayer)
			return true;

		return false;
	}

	protected int CLBR_GetPulseDriverPlayerId()
	{
		IEntity owner = GetOwner();
		if (!GetGame())
			return -1;

		PlayerManager playerManager = GetGame().GetPlayerManager();
		if (!owner || !playerManager)
			return -1;

		float maxDistSq = m_fGroundPulseDriverRangeMeters * m_fGroundPulseDriverRangeMeters;
		ref array<int> playerIds = {};
		playerManager.GetAllPlayers(playerIds);

		int bestPlayerId = -1;
		float bestDistSq = 0.0;

		foreach (int playerId : playerIds)
		{
			IEntity controlled = playerManager.GetPlayerControlledEntity(playerId);
			if (!controlled)
				continue;

			float distSq = vector.DistanceSq(owner.GetOrigin(), controlled.GetOrigin());
			if (m_fGroundPulseDriverRangeMeters > 0.0 && distSq > maxDistSq)
				continue;

			if (bestPlayerId == -1 || distSq < bestDistSq || (Math.AbsFloat(distSq - bestDistSq) < 0.01 && playerId < bestPlayerId))
			{
				bestPlayerId = playerId;
				bestDistSq = distSq;
			}
		}

		return bestPlayerId;
	}

	protected bool CLBR_IsHeldByPlayerId(int playerId)
	{
		if (playerId < 0 || !GetGame())
			return false;

		IEntity owner = GetOwner();
		PlayerManager playerManager = GetGame().GetPlayerManager();
		if (!owner || !playerManager)
			return false;

		IEntity controlled = playerManager.GetPlayerControlledEntity(playerId);
		if (!controlled)
			return false;

		return owner.GetRootParent() == controlled || owner.GetParent() == controlled;
	}

	bool CLBR_CanPlayerDrivePulse(int playerId)
	{
		if (playerId < 0)
			return false;

		if (CLBR_IsHeldByPlayerId(playerId))
			return true;

		return CLBR_GetPulseDriverPlayerId() == playerId;
	}

	protected bool CLBR_ShouldRequestDetectorPulse()
	{
		if (System.IsConsoleApp())
			return false;

		if (CLBR_IsHeldByLocalPlayer())
			return true;

		int localPlayerId = SCR_PlayerController.GetLocalPlayerId();
		if (localPlayerId < 0)
			return false;

		return CLBR_GetPulseDriverPlayerId() == localPlayerId;
	}

	protected bool CLBR_ShouldPredictDetectorPulseLocally()
	{
		return CLBR_IsHeldByLocalPlayer();
	}

	protected void UpdateCheck()
	{
		if (System.IsConsoleApp())
			return;

		if (!m_bPowered)
			return;

		IEntity owner = GetOwner();
		if (!owner)
			return;

		m_fTimeSinceLastBeepSec += m_fUpdateIntervalSec;
		CLBR_ClearTrackedContacts();

		foreach (CLBR_DroneInfoComponent droneInfo : CLBR_DroneInfoComponent.DRONE_EMITTERS)
		{
			IEntity droneEnt;
			float distSq;
			vector dronePos;
			if (!CLBR_TryGetDroneDetectionData(owner, droneInfo, droneEnt, distSq, dronePos))
				continue;

			float distanceMeters = Math.Sqrt(distSq);
			CLBR_InsertTrackedDroneSorted(droneEnt, distanceMeters);
		}

		if (m_aTrackedDrones.Count() <= 0)
		{
			m_bHasContact = false;
			StopSound();
			CLBR_StopDetectorLightPulse();
			CLBR_ClearTrackedDrone();
			m_fTimeSinceLastBeepSec = 999.0;
			CLBR_Log(string.Format("No contacts in range %1 filter=%2", GetCurrentRangeLabel(), GetSignalFilterModeLabel()));
			return;
		}

		m_bHasContact = true;
		m_TrackedDrone = m_aTrackedDrones[0];
		if (!m_TrackedDrone)
			return;
		m_vTrackedDronePos = m_TrackedDrone.GetOrigin();
		m_fTrackedDistanceMeters = m_aTrackedDistancesMeters[0];

		CLBR_Log(string.Format("Contacts=%1 nearest=%2m range=%3 filter=%4",
			m_aTrackedDrones.Count(),
			(int) Math.Round(m_fTrackedDistanceMeters),
			GetCurrentRangeLabel(),
			GetSignalFilterModeLabel()));

		PlayDetectedSound(m_fTrackedDistanceMeters);

		if (m_OnDroneDetected)
			m_OnDroneDetected.Invoke(m_vTrackedDronePos, m_fTrackedDistanceMeters);

		if (m_EventHandlerManager)
			m_EventHandlerManager.RaiseEvent(DRONE_DETECTED_EVENT, 2, m_vTrackedDronePos, m_fTrackedDistanceMeters);
	}

	protected void PlayDetectedSound(float distanceMeters)
	{
		if (!CLBR_ShouldRequestDetectorPulse())
			return;

		float requiredCooldown = CLBR_GetBeepCooldownForDistance(distanceMeters);
		if (m_fTimeSinceLastBeepSec < requiredCooldown)
			return;

		if (!m_bSilentMode && !m_SoundComponent)
		{
			CLBR_Log("PlayDetectedSound failed: no SoundComponent");
		}

		m_fTimeSinceLastBeepSec = 0.0;
		CLBR_RequestDetectorPulse(!m_bSilentMode);
		CLBR_Log(string.Format("Pulse requested cooldown=%1 dist=%2 audio=%3",
			requiredCooldown,
			(int) Math.Round(distanceMeters),
			GetSilentModeLabel()));
	}

	protected void CLBR_RequestDetectorPulse(bool playSound)
	{
		bool isHeldByLocalPlayer = CLBR_IsHeldByLocalPlayer();
		if (isHeldByLocalPlayer)
		{
			m_iLastPredictedPulseTick = System.GetTickCount();
			CLBR_PlayDetectorPulseLocal(playSound);
		}

		if (isHeldByLocalPlayer && !m_bReplicateHeldPulse)
			return;

		if (!playSound && !m_bReplicateSilentPulse)
			return;

		IEntity owner = GetOwner();
		if (!GetGame())
			return;

		SCR_PlayerController playerController = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (owner && playerController)
		{
			RplId detectorId = SCR_PlayerController.GetRplId(owner);
			if (detectorId != -1)
			{
				playerController.CLBR_RequestDetectorPulse(detectorId, playSound);
				return;
			}
		}

		CLBR_Log("Pulse stayed local: missing replicated detector or player controller");
	}

	bool CLBR_ConsumeDetectorPulseRequest(int playerId)
	{
		int now = System.GetTickCount();
		float minIntervalSec = m_fWorldPulseReplicationMinIntervalSec;
		if (CLBR_IsHeldByPlayerId(playerId))
			minIntervalSec = m_fHeldPulseReplicationMinIntervalSec;

		int minIntervalMs = Math.Max(50, (int) (Math.Max(minIntervalSec, 0.05) * 1000.0));
		if (m_iLastPulseBroadcastTick > 0 && now - m_iLastPulseBroadcastTick < minIntervalMs)
			return false;

		m_iLastPulseBroadcastTick = now;
		return true;
	}

	void CLBR_BroadcastDetectorPulse(bool playSound)
	{
		int playerId = CLBR_GetPulseDriverPlayerId();
		if (playerId < 0)
			return;

		if (!CLBR_ConsumeDetectorPulseRequest(playerId))
			return;

		CLBR_BroadcastDetectorPulseFromServer(playSound, playerId);
	}

	void CLBR_BroadcastDetectorPulseFromServer(bool playSound, int skipPlayerId = -1)
	{
		if (!GetGame())
			return;

		IEntity owner = GetOwner();
		PlayerManager playerManager = GetGame().GetPlayerManager();
		if (!owner || !playerManager)
			return;

		RplId detectorId = SCR_PlayerController.GetRplId(owner);
		if (detectorId == -1)
			return;

		float replicationRangeMeters = Math.Max(m_fPulseReplicationRangeMeters, 0.0);
		float replicationRangeSq = replicationRangeMeters * replicationRangeMeters;
		ref array<int> playerIds = {};
		playerManager.GetAllPlayers(playerIds);

		foreach (int playerId : playerIds)
		{
			if (playerId == skipPlayerId)
				continue;

			IEntity controlled = playerManager.GetPlayerControlledEntity(playerId);
			if (!controlled)
				continue;

			if (replicationRangeMeters > 0.0 && vector.DistanceSq(owner.GetOrigin(), controlled.GetOrigin()) > replicationRangeSq)
				continue;

			SCR_PlayerController controller = SCR_PlayerController.CLBR_FindRegisteredDetectorController(playerId);
			if (!controller)
				continue;

			controller.CLBR_SendDetectorPulseToOwner(detectorId, playSound);
		}
	}

	void CLBR_PlayDetectorPulseFromNetwork(bool playSound)
	{
		int now = System.GetTickCount();
		if (m_iLastPredictedPulseTick > 0 && now - m_iLastPredictedPulseTick < 350)
			return;

		CLBR_PlayDetectorPulseLocal(playSound);
	}

	protected void CLBR_PlayDetectorPulseLocal(bool playSound)
	{
		StopSound();

		if (playSound && m_SoundComponent)
			m_iSoundHandle = m_SoundComponent.SoundEvent(m_sDetectedSoundEvent);
		else
			m_iSoundHandle = AudioHandle.Invalid;

		CLBR_PulseDetectorLight();
	}

	protected void CLBR_PulseDetectorLight()
	{
		if (System.IsConsoleApp())
			return;

		if (!m_bPulseLightWithBeep || !m_LightManager)
			return;

		if (!GetGame() || !GetGame().GetCallqueue())
			return;

		GetGame().GetCallqueue().Remove(CLBR_StopDetectorLightPulse);
		m_bDetectorLightPulseOn = true;
		m_LightManager.SetLightsState(ELightType.SearchLight, true);

		int pulseDurationMs = Math.Max(m_iLightPulseDurationMs, 10);
		GetGame().GetCallqueue().CallLater(CLBR_StopDetectorLightPulse, pulseDurationMs, false);
	}

	protected void CLBR_StopDetectorLightPulse()
	{
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(CLBR_StopDetectorLightPulse);

		if (System.IsConsoleApp())
			return;

		if (!m_LightManager)
			return;

		if (!m_bDetectorLightPulseOn)
		{
			m_LightManager.SetLightsState(ELightType.SearchLight, false);
			return;
		}

		m_bDetectorLightPulseOn = false;
		m_LightManager.SetLightsState(ELightType.SearchLight, false);
	}

	protected void StopSound()
	{
		if (!m_SoundComponent || m_iSoundHandle == AudioHandle.Invalid)
			return;

		m_SoundComponent.Terminate(m_iSoundHandle);
		m_iSoundHandle = AudioHandle.Invalid;
	}

	override protected void OnDelete(IEntity owner)
	{
		UnRegister();
		StopSound();
		CLBR_StopDetectorLightPulse();
		CLBR_ClearTrackedContacts();
		CLBR_ClearTrackedDrone();
		super.OnDelete(owner);
	}
}
