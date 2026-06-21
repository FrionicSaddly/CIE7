enum CIE7_DC_EFPVSessionState
{
	IDLE,
	PAIRING,
	ACTIVE,
	FAILSAFE_AUTOLAND,
	LANDED_RECOVERABLE,
	ABANDONED
}

enum CIE7_DC_EFPVConnectResult
{
	OK,
	NO_PLAYER,
	NO_DRONE,
	NO_RPL,
	NO_CONTROLLER,
	CONTROLLER_NOT_IN_HAND,
	NO_GOGGLES,
	TOO_FAR,
	DRONE_BUSY,
	DRONE_DESTROYED,
	SESSION_LOCKED,
	RECOVERY_EXPIRED
}

class CIE7_DC_FPVInputFrame
{
	float m_fThrottle;
	float m_fPitch;
	float m_fRoll;
	float m_fYaw;
	int m_iSequence;

	void Clamp()
	{
		m_fThrottle = Math.Clamp(m_fThrottle, -1, 1);
		m_fPitch = Math.Clamp(m_fPitch, -1, 1);
		m_fRoll = Math.Clamp(m_fRoll, -1, 1);
		m_fYaw = Math.Clamp(m_fYaw, -1, 1);
	}
}
