modded class SAL_DroneControllerComponent
{
	[Attribute("0.0", desc: "Linear damping used when motors are off or throttle is near idle")]
	protected float m_fIdleLinearDamping;

	[Attribute("0.0", desc: "Angular damping used when motors are off or throttle is near idle")]
	protected float m_fIdleAngularDamping;

	[Attribute("0.08", desc: "Throttle threshold under which the drone switches to low-damping fall")]
	protected float m_fIdleThrottleThreshold;

	[Attribute("-1.0", desc: "Override mass while motors are off or throttle is near idle. Negative value keeps the default mass")]
	protected float m_fIdleMassOverride;

	[Attribute("5.0", desc: "Delay in seconds before restoring normal mass and damping after leaving idle rotor state")]
	protected float m_fIdleRecoveryDelaySeconds;

	[Attribute("0.0", desc: "How long the motors must stay off before idle mass and damping are applied. Zero = apply immediately")]
	protected float m_fIdleEngineOffActivationDelaySeconds;

	protected float m_fCLBR_LastAppliedLinearDamping = -999.0;
	protected float m_fCLBR_LastAppliedAngularDamping = -999.0;
	protected float m_fCLBR_DefaultMass = -1.0;
	protected float m_fCLBR_LastAppliedMass = -999.0;
	protected int m_iCLBR_LastIdleStateTick = 0;
	protected int m_iCLBR_EngineOffStartTick = 0;

	protected float CLBR_GetActiveFlightDamping(Physics rb)
	{
		if (!rb)
			return 0.0;

		float mass = rb.GetMass();
		if (m_fCLBR_DefaultMass > 0.0)
			mass = m_fCLBR_DefaultMass;

		if (m_bStabilized)
		{
			float scaledRatio = Math.Clamp((mass - 0.8) / (2.0 - 0.8), 0.0, 1.0);
			return Math.Lerp(0.7, 0.99, scaledRatio);
		}

		float scaledRatio = Math.Clamp((mass - 0.8) / (4.0 - 0.8), 0.0, 1.0);
		return Math.Lerp(0.4, 0.99, scaledRatio);
	}

	protected float CLBR_GetAverageRotorRPM()
	{
		float rpmSum = 0.0;

		for (int i = 0; i < 4; i++)
			rpmSum += Math.Max(0.0, m_aRotorRPM[i]);

		return rpmSum * 0.25;
	}

	protected bool CLBR_ShouldUseIdleFromEngineOff()
	{
		if (!m_SoundComponent || m_SoundComponent.IsEngineOn())
		{
			m_iCLBR_EngineOffStartTick = 0;
			return false;
		}

		int now = System.GetTickCount();
		if (m_iCLBR_EngineOffStartTick <= 0)
			m_iCLBR_EngineOffStartTick = now;

		float delaySeconds = Math.Max(0.0, m_fIdleEngineOffActivationDelaySeconds);
		if (delaySeconds <= 0.0)
			return true;

		int activationDelayMs = Math.Round(delaySeconds * 1000.0);
		if (activationDelayMs <= 0)
			return true;

		return (now - m_iCLBR_EngineOffStartTick) >= activationDelayMs;
	}

	protected bool CLBR_ShouldUseIdleDamping()
	{
		if (m_bIsDestroyed || m_bIsTriggered)
			return true;

		if (CLBR_ShouldUseIdleFromEngineOff())
			return true;

		if (m_iThrottle <= m_fIdleThrottleThreshold)
			return true;

		float avgRotorRPM = CLBR_GetAverageRotorRPM();
		if (m_iMaxThrustRPM > 0 && avgRotorRPM <= (m_iMaxThrustRPM * m_fIdleThrottleThreshold))
			return true;

		return false;
	}

	protected bool CLBR_ShouldHoldIdleRecovery()
	{
		if (m_iCLBR_LastIdleStateTick <= 0)
			return false;

		float delaySeconds = Math.Max(0.0, m_fIdleRecoveryDelaySeconds);
		if (delaySeconds <= 0.0)
			return false;

		int recoveryDelayMs = Math.Round(delaySeconds * 1000.0);
		if (recoveryDelayMs <= 0)
			return false;

		return (System.GetTickCount() - m_iCLBR_LastIdleStateTick) < recoveryDelayMs;
	}

	protected void CLBR_ApplyDynamicDamping(IEntity owner)
	{
		if (!owner)
			return;

		Physics rb = owner.GetPhysics();
		if (!rb)
			return;

		if (m_fCLBR_DefaultMass <= 0.0)
			m_fCLBR_DefaultMass = rb.GetMass();

		bool useIdleState = CLBR_ShouldUseIdleDamping();
		if (useIdleState)
			m_iCLBR_LastIdleStateTick = System.GetTickCount();
		else if (CLBR_ShouldHoldIdleRecovery())
			useIdleState = true;

		float linearDamping;
		float angularDamping;
		float targetMass = m_fCLBR_DefaultMass;

		if (useIdleState)
		{
			linearDamping = Math.Max(0.0, m_fIdleLinearDamping);
			angularDamping = Math.Max(0.0, m_fIdleAngularDamping);

			if (m_fIdleMassOverride > 0.0)
				targetMass = m_fIdleMassOverride;
		}
		else
		{
			float activeDamping = CLBR_GetActiveFlightDamping(rb);
			linearDamping = activeDamping;
			angularDamping = activeDamping;
		}

		if (Math.AbsFloat(targetMass - m_fCLBR_LastAppliedMass) >= 0.001)
		{
			rb.SetMass(targetMass);
			m_fCLBR_LastAppliedMass = targetMass;
		}

		if (Math.AbsFloat(linearDamping - m_fCLBR_LastAppliedLinearDamping) < 0.001
			&& Math.AbsFloat(angularDamping - m_fCLBR_LastAppliedAngularDamping) < 0.001)
			return;

		rb.SetDamping(linearDamping, angularDamping);
		m_fCLBR_LastAppliedLinearDamping = linearDamping;
		m_fCLBR_LastAppliedAngularDamping = angularDamping;
	}

	override void EOnFrame(IEntity owner, float timeSlice)
	{
		super.EOnFrame(owner, timeSlice);
		CLBR_ApplyDynamicDamping(owner);
	}
}
