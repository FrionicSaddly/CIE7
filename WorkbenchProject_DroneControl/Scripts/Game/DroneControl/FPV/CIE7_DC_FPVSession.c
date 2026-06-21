class CIE7_DC_FPVSession
{
	string m_sPilotUid;
	string m_sPilotName;
	RplId m_DroneRplId;
	CIE7_DC_EFPVSessionState m_eState;
	int m_iCreatedAt;
	int m_iDisconnectedAt;
	int m_iRecoveryExpiresAt;
	int m_iLastInputAt;

	void Bind(string pilotUid, string pilotName, RplId droneRplId)
	{
		m_sPilotUid = pilotUid;
		m_sPilotName = pilotName;
		m_DroneRplId = droneRplId;
		m_eState = CIE7_DC_EFPVSessionState.ACTIVE;
		m_iCreatedAt = System.GetUnixTime();
		m_iLastInputAt = m_iCreatedAt;
	}

	void MarkInput()
	{
		m_iLastInputAt = System.GetUnixTime();
	}

	void MarkDisconnected(int recoverySeconds)
	{
		m_iDisconnectedAt = System.GetUnixTime();
		m_iRecoveryExpiresAt = m_iDisconnectedAt + recoverySeconds;
		m_eState = CIE7_DC_EFPVSessionState.FAILSAFE_AUTOLAND;
	}

	void MarkLandedRecoverable()
	{
		if (m_eState != CIE7_DC_EFPVSessionState.ABANDONED)
			m_eState = CIE7_DC_EFPVSessionState.LANDED_RECOVERABLE;
	}

	void MarkActive()
	{
		m_eState = CIE7_DC_EFPVSessionState.ACTIVE;
		m_iDisconnectedAt = 0;
		m_iRecoveryExpiresAt = 0;
		MarkInput();
	}

	void Abandon()
	{
		m_eState = CIE7_DC_EFPVSessionState.ABANDONED;
	}

	bool IsRecoverable()
	{
		if (m_eState != CIE7_DC_EFPVSessionState.FAILSAFE_AUTOLAND && m_eState != CIE7_DC_EFPVSessionState.LANDED_RECOVERABLE)
			return false;
		if (m_iRecoveryExpiresAt <= 0)
			return false;
		return System.GetUnixTime() <= m_iRecoveryExpiresAt;
	}

	IEntity GetDroneEntity()
	{
		RplComponent rpl = RplComponent.Cast(Replication.FindItem(m_DroneRplId));
		if (!rpl)
			return null;
		return rpl.GetEntity();
	}

	CIE7_DC_FPVDroneComponent GetDroneComponent()
	{
		IEntity drone = GetDroneEntity();
		if (!drone)
			return null;
		return CIE7_DC_FPVDroneComponent.Cast(drone.FindComponent(CIE7_DC_FPVDroneComponent));
	}
}
