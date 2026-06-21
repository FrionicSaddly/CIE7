// AUTOCONTROLLER.c
// Autopilot with smart altitude order:
// - if target is above current altitude -> climb first, then travel in XY
// - if target is below current altitude -> travel in XY first, then descend/ascend vertically
// Works ONLY when stabilized mode is enabled (m_bStabilized == true)
// EXTENDED: adds second saved position COMBAT + autopilot toggle for it
// EXTENDED: adds AP_GetTargetSlot() for HUD (AP1/AP2 indicator)

modded class SAL_DroneControllerComponent
{
	// --- Autopilot state ---
	protected bool  m_AP_Enabled = false;
	protected bool  m_AP_HasHome = false;

	// Phase state with hysteresis (prevents "probing" and jitter)
	protected bool  m_AP_InXYZone = false;

	// Home target (we save full XYZ; phase order is chosen automatically)
	protected vector m_AP_HomePos = "0 0 0";

	// Hold altitude used during XY travel:
	// - current altitude if target is below
	// - target altitude if target is above
	protected float m_AP_HoldAlt = 0.0;

	// If target altitude is higher than current altitude, rise to hold altitude before XY travel
	protected bool  m_AP_PreClimbToHoldAlt = false;

	// --------------------------------------------------------------------
	// NEW: Second saved position (COMBAT) + active target selection
	protected bool   m_AP_HasCombat = false;
	protected vector m_AP_CombatPos = "0 0 0";

	// Which target autopilot uses: 0 = HOME, 1 = COMBAT
	protected int m_AP_TargetSlot = 0;

	// --------------------------------------------------------------------
	// PREFAB SETTINGS (per-drone)
	[Attribute(defvalue: "1", desc: "Enable/disable autopilot feature for this drone prefab")]
	protected bool m_AP_FeatureEnabled = true;

	[Attribute(defvalue: "1.0", desc: "Extra meters added to saved Home altitude (Y)")]
	protected float m_AP_HomeAltSafetyOffset = 1.0;

	// --------------------------------------------------------------------
	// Tuning (prefab-configurable)

	[Attribute(defvalue: "8.0", desc: "Enter XY zone radius (m). When inside -> switch to vertical phase")]
	protected float m_AP_XYEnterRadius = 8.0;

	[Attribute(defvalue: "14.0", desc: "Exit XY zone radius (m). If drift outside -> go back to XY travel")]
	protected float m_AP_XYExitRadius  = 14.0;

	[Attribute(defvalue: "1.0", desc: "Altitude considered reached (m)")]
	protected float m_AP_AltArriveEps  = 1.0;

	[Attribute(defvalue: "0.30", desc: "Throttle adjust clamp around hover (0.5 +/-)")]
	protected float m_AP_MaxAltRateAdj = 0.30;

	[Attribute(defvalue: "10.0", desc: "Yaw alignment threshold (deg). If error bigger -> rotate first")]
	protected float m_AP_YawAlignDeg   = 10.0;

	[Attribute(defvalue: "0.030", desc: "Yaw proportional gain")]
	protected float m_AP_YawKp         = 0.030;

	[Attribute(defvalue: "0.95", desc: "Max yaw input clamp")]
	protected float m_AP_MaxYawInput   = 0.95;

	[Attribute(defvalue: "0.85", desc: "Max pitch input clamp (forward tilt)")]
	protected float m_AP_MaxPitchInput = 0.85;

	[Attribute(defvalue: "0.42", desc: "Speed->pitch gain")]
	protected float m_AP_SpeedKp       = 0.42;

	[Attribute(defvalue: "0.12", desc: "Pitch feed-forward (forward push)")]
	protected float m_AP_PitchFF       = 0.12;

	[Attribute(defvalue: "18.0", desc: "Minimum slow radius (m)")]
	protected float m_AP_SlowRadiusMin = 18.0;

	[Attribute(defvalue: "0.25", desc: "Minimum slow factor (0..1)")]
	protected float m_AP_SlowFactorMin = 0.25;

	[Attribute(defvalue: "0.10", desc: "Altitude hold gain during XY travel")]
	protected float m_AP_AltKp         = 0.10;

	[Attribute(defvalue: "2.80", desc: "How quickly autopilot increases command input toward a target value")]
	protected float m_AP_InputRiseRate = 2.80;

	[Attribute(defvalue: "4.20", desc: "How quickly autopilot relaxes command input back down")]
	protected float m_AP_InputFallRate = 4.20;

	[Attribute(defvalue: "0.15", desc: "Minimum travel factor while yaw is still correcting")]
	protected float m_AP_TurnSlowFactorMin = 0.15;

	[Attribute(defvalue: "0.18", desc: "Maximum braking pitch used while settling inside the final XY zone")]
	protected float m_AP_FinalBrakePitch = 0.18;

	protected float m_AP_SmoothedPitch = 0.0;
	protected float m_AP_SmoothedRoll = 0.0;
	protected float m_AP_SmoothedYaw = 0.0;
	protected float m_AP_SmoothedThrottle = 0.5;

	// --------------------------------------------------------------------
	// Helpers
	protected static vector Cross(vector a, vector b)
	{
		return Vector(
			a[1] * b[2] - a[2] * b[1],
			a[2] * b[0] - a[0] * b[2],
			a[0] * b[1] - a[1] * b[0]
		);
	}

	protected static float Clamp(float v, float lo, float hi)
	{
		if (v < lo) return lo;
		if (v > hi) return hi;
		return v;
	}

	protected static float MoveTowards(float current, float target, float maxDelta)
	{
		if (current < target)
			return Math.Min(current + maxDelta, target);

		return Math.Max(current - maxDelta, target);
	}

	protected static float Deg(float rad)
	{
		return rad * Math.RAD2DEG;
	}

	protected static float SignedAngleOnPlane(vector fromDir, vector toDir, vector planeNormal)
	{
		float d = Clamp(vector.Dot(fromDir, toDir), -1.0, 1.0);
		float ang = Math.Acos(d);

		vector c = Cross(fromDir, toDir);
		float s = vector.Dot(c, planeNormal);
		if (s < 0) ang = -ang;

		return ang; // radians
	}

	protected float GetMaxHorizSpeed()
	{
		if (m_DroneStablizerProfile)
			return m_DroneStablizerProfile.m_fMaxHorizontalSpeed;

		return 8.0;
	}

	protected void AP_ApplyPrefabTuningIfNeeded()
	{
		if (m_AP_XYExitRadius < m_AP_XYEnterRadius)
			m_AP_XYExitRadius = m_AP_XYEnterRadius + 1.0;

		m_AP_XYEnterRadius = Math.Max(m_AP_XYEnterRadius, 0.1);
		m_AP_XYExitRadius  = Math.Max(m_AP_XYExitRadius, 0.2);
		m_AP_AltArriveEps  = Math.Max(m_AP_AltArriveEps, 0.05);

		m_AP_MaxAltRateAdj = Clamp(m_AP_MaxAltRateAdj, 0.0, 1.0);
		m_AP_MaxYawInput   = Clamp(m_AP_MaxYawInput, 0.0, 1.0);
		m_AP_MaxPitchInput = Clamp(m_AP_MaxPitchInput, 0.0, 1.0);

		m_AP_YawKp   = Math.Max(m_AP_YawKp, 0.0);
		m_AP_SpeedKp = Math.Max(m_AP_SpeedKp, 0.0);
		m_AP_AltKp   = Math.Max(m_AP_AltKp, 0.0);

		m_AP_SlowRadiusMin = Math.Max(m_AP_SlowRadiusMin, 0.1);
		m_AP_SlowFactorMin = Clamp(m_AP_SlowFactorMin, 0.0, 1.0);

		m_AP_HomeAltSafetyOffset = Math.Max(m_AP_HomeAltSafetyOffset, 0.0);
	}

	protected void AP_ResetRuntimeState()
	{
		m_AP_Enabled = false;
		m_AP_InXYZone = false;
		m_AP_PreClimbToHoldAlt = false;
		m_AP_SmoothedPitch = 0.0;
		m_AP_SmoothedRoll = 0.0;
		m_AP_SmoothedYaw = 0.0;
		m_AP_SmoothedThrottle = 0.5;
	}

	protected void AP_BeginRouteToTarget(vector targetPos)
	{
		if (!m_Drone)
			return;

		float startAlt = m_Drone.GetOrigin()[1];
		m_AP_HoldAlt = Math.Max(startAlt, targetPos[1]);
		m_AP_PreClimbToHoldAlt = (startAlt + m_AP_AltArriveEps) < targetPos[1];
		m_AP_InXYZone = false;
		m_AP_SmoothedPitch = m_iPitch;
		m_AP_SmoothedRoll = m_iRoll;
		m_AP_SmoothedYaw = m_iYaw;
		m_AP_SmoothedThrottle = m_iThrottle;
	}

	protected void AP_ApplySmoothedInputs(float targetPitch, float targetRoll, float targetYaw, float targetThrottle, float timeSlice)
	{
		float riseDelta = Math.Max(m_AP_InputRiseRate, 0.01) * timeSlice;
		float fallDelta = Math.Max(m_AP_InputFallRate, 0.01) * timeSlice;

		float pitchDelta = fallDelta;
		if (Math.AbsFloat(targetPitch) > Math.AbsFloat(m_AP_SmoothedPitch))
			pitchDelta = riseDelta;

		float rollDelta = fallDelta;
		if (Math.AbsFloat(targetRoll) > Math.AbsFloat(m_AP_SmoothedRoll))
			rollDelta = riseDelta;

		float yawDelta = fallDelta;
		if (Math.AbsFloat(targetYaw) > Math.AbsFloat(m_AP_SmoothedYaw))
			yawDelta = riseDelta;

		float throttleDelta = fallDelta;
		if (Math.AbsFloat(targetThrottle - 0.5) > Math.AbsFloat(m_AP_SmoothedThrottle - 0.5))
			throttleDelta = riseDelta;

		m_AP_SmoothedPitch = MoveTowards(m_AP_SmoothedPitch, targetPitch, pitchDelta);
		m_AP_SmoothedRoll = MoveTowards(m_AP_SmoothedRoll, targetRoll, rollDelta);
		m_AP_SmoothedYaw = MoveTowards(m_AP_SmoothedYaw, targetYaw, yawDelta);
		m_AP_SmoothedThrottle = MoveTowards(m_AP_SmoothedThrottle, targetThrottle, throttleDelta);

		m_iPitch = m_AP_SmoothedPitch;
		m_iRoll = m_AP_SmoothedRoll;
		m_iYaw = m_AP_SmoothedYaw;
		m_iThrottle = m_AP_SmoothedThrottle;
	}

	// --------------------------------------------------------------------
	// Public API called from PlayerController

	// HOME: save
	void AP_SetHomeXY()
	{
		if (!m_AP_FeatureEnabled) return;
		if (!m_Drone) return;

		AP_ApplyPrefabTuningIfNeeded();

		m_AP_HomePos = m_Drone.GetOrigin();
		m_AP_HomePos[1] = m_AP_HomePos[1] + m_AP_HomeAltSafetyOffset;

		m_AP_HasHome = true;
		m_AP_TargetSlot = 0;

	}

	// COMBAT: save
	void AP_SetCombatXY()
	{
		if (!m_AP_FeatureEnabled) return;
		if (!m_Drone) return;

		AP_ApplyPrefabTuningIfNeeded();

		m_AP_CombatPos = m_Drone.GetOrigin();
		m_AP_CombatPos[1] = m_AP_CombatPos[1] + m_AP_HomeAltSafetyOffset;

		m_AP_HasCombat = true;
		m_AP_TargetSlot = 1;

	}

	// HOME: autopilot toggle
	void AP_ToggleReturnToHomeXY()
	{
		if (!m_AP_FeatureEnabled)
		{
			AP_ResetRuntimeState();
			return;
		}

		if (!m_Drone) return;

		if (!m_bStabilized)
		{
			return;
		}

		if (!m_AP_HasHome)
		{
			return;
		}

		AP_ApplyPrefabTuningIfNeeded();

		m_AP_TargetSlot = 0; // IMPORTANT FOR HUD

		m_AP_Enabled = !m_AP_Enabled;

		if (m_AP_Enabled)
		{
			AP_BeginRouteToTarget(m_AP_HomePos);
		}
		else
		{
			m_AP_InXYZone = false;
			m_AP_PreClimbToHoldAlt = false;
		}
	}

	// COMBAT: autopilot toggle
	void AP_ToggleReturnToCombatXY()
	{
		if (!m_AP_FeatureEnabled)
		{
			AP_ResetRuntimeState();
			return;
		}

		if (!m_Drone) return;

		if (!m_bStabilized)
		{
			return;
		}

		if (!m_AP_HasCombat)
		{
			return;
		}

		AP_ApplyPrefabTuningIfNeeded();

		m_AP_TargetSlot = 1; // IMPORTANT FOR HUD

		m_AP_Enabled = !m_AP_Enabled;

		if (m_AP_Enabled)
		{
			AP_BeginRouteToTarget(m_AP_CombatPos);
		}
		else
		{
			m_AP_InXYZone = false;
			m_AP_PreClimbToHoldAlt = false;
		}
	}

	void AP_Disable()
	{
		AP_ResetRuntimeState();
	}

	bool AP_IsEnabled()
	{
		return m_AP_Enabled;
	}

	// HUD "HOME SET"
	bool AP_HasHome()
	{
		return m_AP_HasHome;
	}

	// HUD "COMBAT SET"
	bool AP_HasCombat()
	{
		return m_AP_HasCombat;
	}

	// HUD needs this for AP1/AP2
	// 0 = HOME, 1 = COMBAT
	int AP_GetTargetSlot()
	{
		return m_AP_TargetSlot;
	}

	// --------------------------------------------------------------------
	// Core autopilot: sets m_iPitch/m_iRoll/m_iYaw/m_iThrottle to emulate player input
	protected void AP_ApplyAutopilotInputs(IEntity owner, float timeSlice)
	{
		if (!m_AP_FeatureEnabled)
		{
			AP_ResetRuntimeState();
			return;
		}

		if (!m_AP_Enabled) return;
		if (!m_bStabilized) { AP_ResetRuntimeState(); return; }
		if (!m_Drone) return;

		Physics rigidBody = owner.GetPhysics();
		if (!rigidBody) return;

		vector pos = owner.GetOrigin();

		// Choose target by slot
		vector targetPos = m_AP_HomePos;

		if (m_AP_TargetSlot == 1)
		{
			if (!m_AP_HasCombat)
			{
				AP_ResetRuntimeState();
				return;
			}
			targetPos = m_AP_CombatPos;
		}
		else
		{
			if (!m_AP_HasHome)
			{
				AP_ResetRuntimeState();
				return;
			}
			targetPos = m_AP_HomePos;
		}

		// XY delta to target
		vector deltaXY = (targetPos - pos);
		deltaXY[1] = 0;
		float distXY = deltaXY.Length();

		// Hysteresis state machine
		if (!m_AP_InXYZone)
		{
			if (distXY <= m_AP_XYEnterRadius)
				m_AP_InXYZone = true;
		}
		else
		{
			if (distXY >= m_AP_XYExitRadius)
				m_AP_InXYZone = false;
		}

		// Common: yaw alignment toward target (horizontal)
		vector desiredDir = deltaXY;
		if (desiredDir.Length() < 0.001)
			desiredDir = Vector(0, 0, 1);
		else
			desiredDir.Normalize();

		vector forward = owner.GetTransformAxis(2);
		forward[1] = 0;
		if (forward.Length() < 0.001)
			forward = Vector(0, 0, 1);
		else
			forward.Normalize();

		vector worldUp = vector.Up;
		float yawErrRad = SignedAngleOnPlane(forward, desiredDir, worldUp);
		float yawErrDeg = Math.AbsFloat(Deg(yawErrRad));

		// PHASE 0: if target altitude is above current altitude, climb first before moving in XY
		if (m_AP_PreClimbToHoldAlt)
		{
			float climbErr = (m_AP_HoldAlt - pos[1]);
			if (climbErr <= m_AP_AltArriveEps)
			{
				m_AP_PreClimbToHoldAlt = false;
			}
			else
			{
				float yawCmdClimb = Clamp(yawErrRad * m_AP_YawKp, -0.35, 0.35);
				float thrAdjClimb = Clamp(climbErr * m_AP_AltKp, -m_AP_MaxAltRateAdj, m_AP_MaxAltRateAdj);
				float throttleCmdClimb = Clamp(0.5 + thrAdjClimb, 0.0, 1.0);
				AP_ApplySmoothedInputs(0.0, 0.0, yawCmdClimb, throttleCmdClimb, timeSlice);
				return;
			}
		}

		// PHASE A: Travel in XY plane, keep hold altitude
		if (!m_AP_InXYZone)
		{
			float altErr = (m_AP_HoldAlt - pos[1]);
			float thrAdj = Clamp(altErr * m_AP_AltKp, -m_AP_MaxAltRateAdj, m_AP_MaxAltRateAdj);
			float throttleCmd = Clamp(0.5 + thrAdj, 0.0, 1.0);

			if (yawErrDeg > m_AP_YawAlignDeg)
			{
				float yawCmd = Clamp(yawErrRad * m_AP_YawKp, -m_AP_MaxYawInput, m_AP_MaxYawInput);
				yawCmd = Clamp(yawCmd + Clamp(yawErrRad / 0.8, -0.6, 0.6), -m_AP_MaxYawInput, m_AP_MaxYawInput);
				AP_ApplySmoothedInputs(0.0, 0.0, yawCmd, throttleCmd, timeSlice);
				return;
			}

			vector vel = rigidBody.GetVelocity();
			vector horizVel = vel; horizVel[1] = 0;
			float closingSpeed = vector.Dot(horizVel, desiredDir);

			float maxSpeed = GetMaxHorizSpeed();

			float slowRadius = Math.Max(m_AP_SlowRadiusMin, maxSpeed * 2.5);
			float slowAlpha = Clamp(distXY / slowRadius, 0.0, 1.0);
			slowAlpha = slowAlpha * slowAlpha * (3.0 - 2.0 * slowAlpha);
			float slowFactor = Math.Lerp(m_AP_SlowFactorMin, 1.0, slowAlpha);
			float yawTravelFactor = Clamp(1.0 - yawErrDeg / Math.Max(m_AP_YawAlignDeg * 3.0, 1.0), m_AP_TurnSlowFactorMin, 1.0);
			slowFactor = slowFactor * yawTravelFactor;
			float targetSpeed = maxSpeed * slowFactor;

			float speedErr = targetSpeed - closingSpeed;

			float pitchCmd = -(speedErr * m_AP_SpeedKp);

			if (targetSpeed > 0.5)
				pitchCmd -= m_AP_PitchFF * yawTravelFactor;

			pitchCmd = Clamp(pitchCmd, -m_AP_MaxPitchInput, m_AP_MaxPitchInput);

			float yawCmdTravel = Clamp(yawErrRad * m_AP_YawKp, -0.55, 0.55);
			AP_ApplySmoothedInputs(pitchCmd, 0.0, yawCmdTravel, throttleCmd, timeSlice);
			return;
		}

		// PHASE B: Inside XY zone -> loiter then go to target altitude
		{
			float yawCmdFinal = Clamp(yawErrRad * m_AP_YawKp, -0.35, 0.35);
			vector finalVel = rigidBody.GetVelocity();
			vector finalHorizVel = finalVel;
			finalHorizVel[1] = 0;
			float finalClosingSpeed = vector.Dot(finalHorizVel, desiredDir);
			float finalPitchBrake = Clamp(finalClosingSpeed * (m_AP_SpeedKp * 0.6), -m_AP_FinalBrakePitch, m_AP_FinalBrakePitch);

			float targetAlt = targetPos[1];
			float altErr = (targetAlt - pos[1]);

			if (Math.AbsFloat(altErr) <= m_AP_AltArriveEps)
			{
				float thrAdj = Clamp(altErr * (m_AP_AltKp * 0.8), -m_AP_MaxAltRateAdj, m_AP_MaxAltRateAdj);
				float throttleCmdFinal = Clamp(0.5 + thrAdj, 0.0, 1.0);
				AP_ApplySmoothedInputs(finalPitchBrake, 0.0, yawCmdFinal, throttleCmdFinal, timeSlice);
				return;
			}

			float thrAdj2 = Clamp(altErr * m_AP_AltKp, -m_AP_MaxAltRateAdj, m_AP_MaxAltRateAdj);
			float throttleCmdAlt = Clamp(0.5 + thrAdj2, 0.0, 1.0);
			AP_ApplySmoothedInputs(finalPitchBrake, 0.0, yawCmdFinal, throttleCmdAlt, timeSlice);
			return;
		}
	}

	override void EOnSimulate(IEntity owner, float timeSlice)
	{
		AP_ApplyAutopilotInputs(owner, timeSlice);
		super.EOnSimulate(owner, timeSlice);
	}

	override void EOnFrame(IEntity owner, float timeSlice)
	{
		super.EOnFrame(owner, timeSlice);

		if (!m_AP_FeatureEnabled && m_AP_Enabled)
		{
			AP_ResetRuntimeState();
		}

		if (!m_bIsArmed && m_AP_Enabled)
		{
			AP_ResetRuntimeState();
		}

		if (!m_bStabilized && m_AP_Enabled)
		{
			AP_ResetRuntimeState();
		}
	}
};
