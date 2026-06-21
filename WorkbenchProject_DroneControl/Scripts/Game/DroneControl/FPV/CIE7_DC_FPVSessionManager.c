class CIE7_DC_FPVSessionManager
{
	protected static CIE7_DC_FPVSessionManager s_Instance;
	protected ref map<string, ref CIE7_DC_FPVSession> m_mSessionsByUid = new map<string, ref CIE7_DC_FPVSession>();
	protected ref CIE7_DC_FPVControlSettings m_Settings;
	static const ResourceName DEFAULT_SETTINGS = "{0DB34D7D002B7476}Configs/DroneControl/CIE7_DC_FPVControlSettings.conf";

	void CIE7_DC_FPVSessionManager()
	{
		s_Instance = this;
		LoadSettings();
	}

	void ~CIE7_DC_FPVSessionManager()
	{
		if (s_Instance == this)
			s_Instance = null;
	}

	static CIE7_DC_FPVSessionManager GetInstance()
	{
		return s_Instance;
	}

	protected void LoadSettings()
	{
		Resource res = Resource.Load(DEFAULT_SETTINGS);
		if (res && res.IsValid())
			m_Settings = CIE7_DC_FPVControlSettings.Cast(BaseContainerTools.CreateInstanceFromContainer(res.GetResource().ToBaseContainer()));
		if (!m_Settings)
		{
			m_Settings = new CIE7_DC_FPVControlSettings();
			m_Settings.m_fMaxControlRange = 850;
			m_Settings.m_fInputSendRateHz = 20;
			m_Settings.m_fThrottleResponse = 4.5;
			m_Settings.m_iReconnectRecoverySeconds = 300;
			m_Settings.m_fInputTimeoutSeconds = 0.9;
			m_Settings.m_fLandedAGL = 1.2;
			m_Settings.m_bRequireController = true;
			m_Settings.m_bRequireGoggles = true;
		}
	}

	CIE7_DC_EFPVConnectResult TryStartSession(int playerId, IEntity user, IEntity drone)
	{
		if (!Replication.IsServer() || !user)
			return CIE7_DC_EFPVConnectResult.NO_PLAYER;
		if (!drone)
			return CIE7_DC_EFPVConnectResult.NO_DRONE;
		CIE7_DC_FPVDroneComponent droneComp = CIE7_DC_FPVDroneComponent.Cast(drone.FindComponent(CIE7_DC_FPVDroneComponent));
		if (!droneComp)
			return CIE7_DC_EFPVConnectResult.NO_DRONE;
		if (droneComp.IsDestroyedOrInvalid())
			return CIE7_DC_EFPVConnectResult.DRONE_DESTROYED;
		RplComponent droneRpl = RplComponent.Cast(drone.FindComponent(RplComponent));
		if (!droneRpl)
			return CIE7_DC_EFPVConnectResult.NO_RPL;
		SCR_PlayerController pc = SCR_PlayerController.DC_GetByPlayerId(playerId);
		if (!pc)
			return CIE7_DC_EFPVConnectResult.NO_PLAYER;
		if (m_Settings.m_bRequireController)
		{
			CIE7_DC_FPVControllerComponent controller = pc.DC_FPV_GetLinkedController();
			if (!controller)
				controller = pc.DC_FPV_GetHeldController();
			if (!controller || !controller.CanLink())
				return CIE7_DC_EFPVConnectResult.NO_CONTROLLER;
			if (!controller.IsHeldBy(user))
				return CIE7_DC_EFPVConnectResult.CONTROLLER_NOT_IN_HAND;
			RplComponent controllerRpl = RplComponent.Cast(controller.GetOwner().FindComponent(RplComponent));
			if (controllerRpl)
				pc.DC_FPV_SetControllerLinked(true, controllerRpl.Id());
		}
		if (m_Settings.m_bRequireGoggles && !pc.DC_FPV_HasGogglesLinked())
			return CIE7_DC_EFPVConnectResult.NO_GOGGLES;
		if (vector.Distance(user.GetOrigin(), drone.GetOrigin()) > m_Settings.m_fMaxControlRange)
			return CIE7_DC_EFPVConnectResult.TOO_FAR;

		string uid = GetIdentity(playerId);
		if (uid.IsEmpty())
			return CIE7_DC_EFPVConnectResult.NO_PLAYER;
		CIE7_DC_FPVSession existingForUid;
		if (m_mSessionsByUid.Find(uid, existingForUid) && existingForUid)
		{
			if (existingForUid.IsRecoverable() && existingForUid.GetDroneEntity() == drone)
				return ResumeSession(playerId, existingForUid);
			if (existingForUid.m_eState == CIE7_DC_EFPVSessionState.ACTIVE)
				return CIE7_DC_EFPVConnectResult.SESSION_LOCKED;
			if (!existingForUid.IsRecoverable())
				existingForUid.Abandon();
		}
		CIE7_DC_FPVSession droneSession = FindBlockingSessionForDrone(droneRpl.Id());
		if (droneSession && droneSession.m_sPilotUid != uid)
			return CIE7_DC_EFPVConnectResult.DRONE_BUSY;

		CIE7_DC_FPVSession session = new CIE7_DC_FPVSession();
		session.Bind(uid, GetPlayerName(playerId), droneRpl.Id());
		m_mSessionsByUid.Set(uid, session);
		droneComp.ServerAssignSession(session, m_Settings);
		pc.DC_FPV_StartMode(droneRpl.Id(), m_Settings.m_fInputSendRateHz);
		Print(string.Format("[CIE7 FPV] %1 linked to drone %2", session.m_sPilotName, drone), LogLevel.NORMAL);
		return CIE7_DC_EFPVConnectResult.OK;
	}

	CIE7_DC_EFPVConnectResult ResumeSession(int playerId, CIE7_DC_FPVSession session)
	{
		if (!session || !session.IsRecoverable())
			return CIE7_DC_EFPVConnectResult.RECOVERY_EXPIRED;
		CIE7_DC_FPVDroneComponent drone = session.GetDroneComponent();
		if (!drone)
			return CIE7_DC_EFPVConnectResult.NO_DRONE;
		SCR_PlayerController pc = SCR_PlayerController.DC_GetByPlayerId(playerId);
		if (!pc)
			return CIE7_DC_EFPVConnectResult.NO_PLAYER;
		session.MarkActive();
		drone.ServerResumeSession(session, m_Settings);
		pc.DC_FPV_StartMode(session.m_DroneRplId, m_Settings.m_fInputSendRateHz);
		return CIE7_DC_EFPVConnectResult.OK;
	}

	void StopSession(int playerId, bool autoland)
	{
		string uid = GetIdentity(playerId);
		CIE7_DC_FPVSession session;
		if (!m_mSessionsByUid.Find(uid, session) || !session)
			return;
		CIE7_DC_FPVDroneComponent drone = session.GetDroneComponent();
		if (drone)
		{
			if (autoland)
			{
				session.MarkDisconnected(m_Settings.m_iReconnectRecoverySeconds);
				drone.ServerEnterFailsafeAutoland(session);
			}
			else
			{
				drone.ServerClearSession();
				session.Abandon();
			}
		}
		else
			session.Abandon();
		SCR_PlayerController pc = SCR_PlayerController.DC_GetByPlayerId(playerId);
		if (pc)
			pc.DC_FPV_StopMode();
	}

	void OnPlayerDisconnected(int playerId)
	{
		StopSession(playerId, true);
	}

	void OnPlayerSpawned(int playerId, IEntity controlledEntity)
	{
		string uid = GetIdentity(playerId);
		CIE7_DC_FPVSession session;
		if (!m_mSessionsByUid.Find(uid, session) || !session || !session.IsRecoverable())
			return;
		SCR_PlayerController pc = SCR_PlayerController.DC_GetByPlayerId(playerId);
		if (pc)
			pc.DC_FPV_NotifyRecoverable(session.m_DroneRplId, session.m_iRecoveryExpiresAt);
	}

	void ReceiveInput(int playerId, RplId droneRplId, float throttle, float pitch, float roll, float yaw, int sequence)
	{
		string uid = GetIdentity(playerId);
		CIE7_DC_FPVSession session;
		if (!m_mSessionsByUid.Find(uid, session) || !session)
			return;
		if (session.m_DroneRplId != droneRplId || session.m_eState != CIE7_DC_EFPVSessionState.ACTIVE)
			return;
		CIE7_DC_FPVDroneComponent drone = session.GetDroneComponent();
		if (!drone)
			return;
		CIE7_DC_FPVInputFrame frame = new CIE7_DC_FPVInputFrame();
		frame.m_fThrottle = throttle;
		frame.m_fPitch = pitch;
		frame.m_fRoll = roll;
		frame.m_fYaw = yaw;
		frame.m_iSequence = sequence;
		frame.Clamp();
		session.MarkInput();
		drone.ServerApplyInput(session, frame);
	}

	void Tick()
	{
		if (m_mSessionsByUid.IsEmpty())
			return;
		array<string> toRemove = {};
		foreach (string uid, CIE7_DC_FPVSession session : m_mSessionsByUid)
		{
			if (!session)
			{
				toRemove.Insert(uid);
				continue;
			}
			CIE7_DC_FPVDroneComponent drone = session.GetDroneComponent();
			if (drone)
				drone.ServerTickSession(session, m_Settings);
			else
				session.Abandon();
			if (!session.IsRecoverable() && session.m_eState == CIE7_DC_EFPVSessionState.LANDED_RECOVERABLE)
				session.Abandon();
			if (session.m_eState == CIE7_DC_EFPVSessionState.ABANDONED)
				toRemove.Insert(uid);
		}
		foreach (string uid : toRemove)
			m_mSessionsByUid.Remove(uid);
	}

	protected CIE7_DC_FPVSession FindBlockingSessionForDrone(RplId droneRplId)
	{
		foreach (string uid, CIE7_DC_FPVSession session : m_mSessionsByUid)
		{
			if (session && session.m_DroneRplId == droneRplId && (session.m_eState == CIE7_DC_EFPVSessionState.ACTIVE || session.IsRecoverable()))
				return session;
		}
		return null;
	}

	protected string GetIdentity(int playerId)
	{
		PlayerManager pm = GetGame().GetPlayerManager();
		if (!pm || playerId <= 0)
			return string.Empty;
		UUID uuid = SCR_PlayerIdentityUtils.GetPlayerIdentityId(playerId);
		if (uuid != UUID.NULL_UUID)
			return string.Format("%1", uuid);
		return pm.GetPlayerName(playerId);
	}

	protected string GetPlayerName(int playerId)
	{
		PlayerManager pm = GetGame().GetPlayerManager();
		if (!pm || playerId <= 0)
			return string.Empty;
		return pm.GetPlayerName(playerId);
	}
}
