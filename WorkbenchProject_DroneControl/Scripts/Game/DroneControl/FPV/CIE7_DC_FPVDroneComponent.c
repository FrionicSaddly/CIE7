[ComponentEditorProps(category: "CIE7 Drone Control/FPV", description: "FPV drone control receiver and failsafe autoland")]
class CIE7_DC_FPVDroneComponentClass : ScriptComponentClass
{
}

class CIE7_DC_FPVDroneComponent : ScriptComponent
{
	[Attribute("18", UIWidgets.Slider, "Maximum horizontal speed in m/s", "1 80 0.5")]
	protected float m_fMaxHorizontalSpeed;
	[Attribute("9", UIWidgets.Slider, "Maximum climb speed in m/s", "1 40 0.5")]
	protected float m_fMaxClimbSpeed;
	[Attribute("4", UIWidgets.Slider, "Passive drag", "0 20 0.1")]
	protected float m_fDrag;
	[Attribute("FPV Generic", UIWidgets.EditBox, "Flight profile label")]
	protected string m_sFlightProfileName;
	[Attribute("1.2", UIWidgets.Slider, "Frame mass kg", "0.1 40 0.1")]
	protected float m_fFrameMassKg;
	[Attribute("0.5", UIWidgets.Slider, "Payload mass kg", "0 40 0.1")]
	protected float m_fPayloadMassKg;
	[Attribute("1.0", UIWidgets.Slider, "Agility", "0.1 3 0.05")]
	protected float m_fAgility;
	[Attribute("12", UIWidgets.Slider, "Horizontal acceleration", "1 80 0.5")]
	protected float m_fHorizontalAcceleration;
	[Attribute("8", UIWidgets.Slider, "Vertical acceleration", "1 60 0.5")]
	protected float m_fVerticalAcceleration;
	[Attribute("120", UIWidgets.Slider, "Yaw rate deg/s", "10 360 1")]
	protected float m_fYawRateDegPerSec;
	[Attribute("0.15", UIWidgets.Slider, "Minimum responsiveness", "0.05 1 0.05")]
	protected float m_fMinResponsiveness;
	[Attribute("1", UIWidgets.CheckBox, "Recoverable after autoland")]
	protected bool m_bRecoverableAfterAutoland;

	protected CIE7_DC_EFPVSessionState m_eState = CIE7_DC_EFPVSessionState.IDLE;
	protected string m_sPilotUid;
	protected ref CIE7_DC_FPVInputFrame m_LastInput;
	protected ref CIE7_DC_FPVControlSettings m_Settings;
	protected float m_fThrottleSmoothed;
	protected float m_fYawDegrees;
	protected int m_iLastServerInputAt;

	bool IsDestroyedOrInvalid()
	{
		IEntity owner = GetOwner();
		if (!owner)
			return true;
		DamageManagerComponent dmg = DamageManagerComponent.Cast(owner.FindComponent(DamageManagerComponent));
		return dmg && dmg.IsDestroyed();
	}

	void ServerAssignSession(CIE7_DC_FPVSession session, CIE7_DC_FPVControlSettings settings)
	{
		if (!Replication.IsServer() || !session)
			return;
		m_sPilotUid = session.m_sPilotUid;
		m_Settings = settings;
		m_eState = CIE7_DC_EFPVSessionState.ACTIVE;
		m_iLastServerInputAt = System.GetUnixTime();
		m_LastInput = new CIE7_DC_FPVInputFrame();
		IEntity owner = GetOwner();
		if (owner)
			m_fYawDegrees = owner.GetAngles()[1];
		Print(string.Format("[CIE7 FPV] Drone profile '%1' active. frame=%2kg payload=%3kg agility=%4", m_sFlightProfileName, m_fFrameMassKg, m_fPayloadMassKg, m_fAgility), LogLevel.NORMAL);
	}

	void ServerResumeSession(CIE7_DC_FPVSession session, CIE7_DC_FPVControlSettings settings)
	{
		ServerAssignSession(session, settings);
	}

	void ServerClearSession()
	{
		m_sPilotUid = string.Empty;
		m_eState = CIE7_DC_EFPVSessionState.IDLE;
		m_LastInput = null;
		m_fThrottleSmoothed = 0;
	}

	void ServerEnterFailsafeAutoland(CIE7_DC_FPVSession session)
	{
		if (!Replication.IsServer())
			return;
		if (session)
			m_sPilotUid = session.m_sPilotUid;
		m_eState = CIE7_DC_EFPVSessionState.FAILSAFE_AUTOLAND;
		m_LastInput = null;
		m_fThrottleSmoothed = 0;
	}

	void ServerApplyInput(CIE7_DC_FPVSession session, CIE7_DC_FPVInputFrame input)
	{
		if (!Replication.IsServer() || !session || !input)
			return;
		if (m_eState != CIE7_DC_EFPVSessionState.ACTIVE || session.m_sPilotUid != m_sPilotUid)
			return;
		m_LastInput = input;
		m_iLastServerInputAt = System.GetUnixTime();
	}

	void ServerTickSession(CIE7_DC_FPVSession session, CIE7_DC_FPVControlSettings settings)
	{
		if (!Replication.IsServer() || !session || !settings)
			return;
		if (IsDestroyedOrInvalid())
		{
			session.Abandon();
			ServerClearSession();
			return;
		}
		m_Settings = settings;
		if (m_eState == CIE7_DC_EFPVSessionState.ACTIVE)
		{
			int now = System.GetUnixTime();
			if (now - m_iLastServerInputAt > Math.Ceil(settings.m_fInputTimeoutSeconds))
			{
				session.MarkDisconnected(settings.m_iReconnectRecoverySeconds);
				ServerEnterFailsafeAutoland(session);
			}
		}
		if (m_eState == CIE7_DC_EFPVSessionState.FAILSAFE_AUTOLAND && IsLanded(settings))
		{
			if (m_bRecoverableAfterAutoland)
			{
				session.MarkLandedRecoverable();
				m_eState = CIE7_DC_EFPVSessionState.LANDED_RECOVERABLE;
			}
			else
			{
				session.Abandon();
				ServerClearSession();
			}
		}
		if (m_eState == CIE7_DC_EFPVSessionState.ACTIVE)
			TickActiveControl();
		else if (m_eState == CIE7_DC_EFPVSessionState.FAILSAFE_AUTOLAND)
			TickAutoland();
	}

	protected void TickActiveControl()
	{
		if (!m_LastInput || !m_Settings)
			return;
		IEntity owner = GetOwner();
		if (!owner)
			return;
		Physics physics = owner.GetPhysics();
		if (!physics)
			return;
		vector velocity = physics.GetVelocity();
		float dt = 0.05;
		float scale = GetResponsivenessScale();
		float response = Math.Clamp(m_Settings.m_fThrottleResponse * m_fVerticalAcceleration * scale * dt, 0, 1);
		m_fThrottleSmoothed = m_fThrottleSmoothed + ((m_LastInput.m_fThrottle - m_fThrottleSmoothed) * response);
		m_fYawDegrees = m_fYawDegrees + (m_LastInput.m_fYaw * m_fYawRateDegPerSec * scale * dt);
		float yawRad = m_fYawDegrees * Math.DEG2RAD;
		vector forward = Vector(Math.Sin(yawRad), 0, Math.Cos(yawRad));
		vector right = Vector(Math.Cos(yawRad), 0, -Math.Sin(yawRad));
		vector desiredHorizontal = (forward * m_LastInput.m_fPitch + right * m_LastInput.m_fRoll) * m_fMaxHorizontalSpeed;
		vector horizontal = Vector(velocity[0], 0, velocity[2]);
		horizontal = horizontal + ((desiredHorizontal - horizontal) * Math.Clamp(m_fHorizontalAcceleration * scale * dt, 0, 1));
		float vertical = m_fThrottleSmoothed * m_fMaxClimbSpeed;
		physics.SetVelocity(Vector(horizontal[0], vertical, horizontal[2]));
	}

	protected void TickAutoland()
	{
		if (!m_Settings)
			return;
		IEntity owner = GetOwner();
		if (!owner)
			return;
		Physics physics = owner.GetPhysics();
		if (!physics)
			return;
		vector velocity = physics.GetVelocity();
		float damp = Math.Clamp(m_fDrag * 0.05, 0, 1);
		velocity[0] = velocity[0] * (1 - damp);
		velocity[2] = velocity[2] * (1 - damp);
		velocity[1] = -Math.AbsFloat(m_Settings.m_fAutolandDescentSpeed);
		physics.SetVelocity(velocity);
	}

	protected float GetResponsivenessScale()
	{
		float mass = Math.Max(0.1, m_fFrameMassKg + m_fPayloadMassKg);
		return Math.Clamp(m_fAgility / mass, m_fMinResponsiveness, 2);
	}

	protected bool IsLanded(CIE7_DC_FPVControlSettings settings)
	{
		IEntity owner = GetOwner();
		if (!owner)
			return false;
		Physics physics = owner.GetPhysics();
		if (!physics)
			return false;
		vector pos = owner.GetOrigin();
		vector vel = physics.GetVelocity();
		return pos[1] <= settings.m_fLandedAGL && Math.AbsFloat(vel[1]) <= settings.m_fAutolandDescentSpeed + 0.2;
	}
}
