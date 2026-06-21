[ComponentEditorProps(category: "CIE7 Drone Control/FPV", description: "FPV controller input component")]
class CIE7_DC_FPVControllerComponentClass : ScriptComponentClass
{
}

class CIE7_DC_FPVControllerComponent : ScriptComponent
{
	protected static const string ACTION_FPV_MOTOR_TOGGLE = "CIE7_FPV_MotorToggle";
	protected static const string ACTION_FPV_THROTTLE_UP = "CIE7_FPV_ThrottleUp";
	protected static const string ACTION_FPV_THROTTLE_DOWN = "CIE7_FPV_ThrottleDown";
	protected static const string ACTION_FPV_PITCH_FORWARD = "CIE7_FPV_PitchForward";
	protected static const string ACTION_FPV_PITCH_BACK = "CIE7_FPV_PitchBack";
	protected static const string ACTION_FPV_ROLL_LEFT = "CIE7_FPV_RollLeft";
	protected static const string ACTION_FPV_ROLL_RIGHT = "CIE7_FPV_RollRight";
	protected static const string ACTION_RCD_MOTOR_TOGGLE = "ArmDrone";
	protected static const string ACTION_RCD_THROTTLE = "DroneUp";
	protected static const string ACTION_RCD_PITCH = "DroneForward";
	protected static const string ACTION_RCD_ROLL = "DroneLeft";
	protected static const string ACTION_RCD_YAW = "DroneYaw";
	protected static const string ACTION_COLLECTIVE_UP = "HelicopterCollectiveIncrease";
	protected static const string ACTION_COLLECTIVE_DOWN = "HelicopterCollectiveDecrease";
	protected static const string ACTION_CYCLIC_FORWARD = "HelicopterCyclicForward";
	protected static const string ACTION_CYCLIC_BACK = "HelicopterCyclicBack";
	protected static const string ACTION_CYCLIC_LEFT = "HelicopterCyclicLeft";
	protected static const string ACTION_CYCLIC_RIGHT = "HelicopterCyclicRight";
	protected static const string ACTION_YAW_LEFT = "HelicopterAntiTorqueLeft";
	protected static const string ACTION_YAW_RIGHT = "HelicopterAntiTorqueRight";

	[Attribute("850", UIWidgets.Slider, "Nominal controller range", "50 5000 1")]
	float m_fNominalRange;
	[Attribute("1", UIWidgets.CheckBox, "Controller has power")]
	bool m_bPowered;
	[Attribute("1", UIWidgets.CheckBox, "Use helicopter input action names")]
	bool m_bUseHelicopterInputMap;
	[Attribute("0.85", UIWidgets.Slider, "RPM change per second while holding Shift/Ctrl", "0.1 3 0.05")]
	float m_fRpmChangePerSecond;

	protected bool m_bLocalControlActive;
	protected bool m_bMotorsArmed;
	protected bool m_bMotorTogglePressed;
	protected RplId m_ActiveDroneRplId;
	protected float m_fRpm;
	protected float m_fThrottleUp;
	protected float m_fThrottleDown;
	protected float m_fPitchForward;
	protected float m_fPitchBack;
	protected float m_fRollLeft;
	protected float m_fRollRight;
	protected float m_fYawLeft;
	protected float m_fYawRight;
	protected int m_iSequence;
	protected int m_iSendIntervalMs;
	protected SCR_PlayerController m_OwningPlayerController;

	bool CanLink()
	{
		return m_bPowered;
	}

	bool IsHeldBy(IEntity user)
	{
		IEntity owner = GetOwner();
		if (!owner || !user)
			return false;
		CharacterWeaponManagerComponent weaponManager = CharacterWeaponManagerComponent.Cast(user.FindComponent(CharacterWeaponManagerComponent));
		if (!weaponManager)
			return false;
		BaseWeaponComponent currentWeapon = weaponManager.GetCurrentWeapon();
		if (!currentWeapon)
			return false;
		return currentWeapon.GetOwner() == owner;
	}

	void BeginLocalControl(SCR_PlayerController playerController, RplId droneRplId, float inputRateHz)
	{
		if (!CanLink() || !playerController)
			return;
		m_OwningPlayerController = playerController;
		m_ActiveDroneRplId = droneRplId;
		m_bLocalControlActive = true;
		m_iSequence = 0;
		ResetInputs();
		m_iSendIntervalMs = 50;
		if (inputRateHz > 0)
			m_iSendIntervalMs = Math.Max(16, Math.Round(1000 / inputRateHz));
		RegisterInputListeners();
		GetGame().GetCallqueue().CallLater(BuildAndSendInputFrame, m_iSendIntervalMs, true);
		Print("[CIE7 FPV] Controller local control started. Press R to arm motors, Shift/Ctrl to change RPM, WASD to tilt.");
	}

	void EndLocalControl()
	{
		GetGame().GetCallqueue().Remove(BuildAndSendInputFrame);
		RemoveInputListeners();
		m_bLocalControlActive = false;
		m_bMotorsArmed = false;
		m_bMotorTogglePressed = false;
		m_fRpm = 0;
		ResetInputs();
		m_OwningPlayerController = null;
		Print("[CIE7 FPV] Controller local control stopped");
	}

	protected void RegisterInputListeners()
	{
		InputManager input = GetGame().GetInputManager();
		if (!input)
			return;
		input.AddActionListener(ACTION_FPV_MOTOR_TOGGLE, EActionTrigger.DOWN, ActionMotorToggle);
		input.AddActionListener(ACTION_RCD_MOTOR_TOGGLE, EActionTrigger.DOWN, ActionMotorToggle);
		if (!m_bUseHelicopterInputMap)
			return;
		input.AddActionListener(ACTION_COLLECTIVE_UP, EActionTrigger.VALUE, ActionCollectiveIncrease);
		input.AddActionListener(ACTION_COLLECTIVE_DOWN, EActionTrigger.VALUE, ActionCollectiveDecrease);
		input.AddActionListener(ACTION_CYCLIC_FORWARD, EActionTrigger.VALUE, ActionCyclicForward);
		input.AddActionListener(ACTION_CYCLIC_BACK, EActionTrigger.VALUE, ActionCyclicBack);
		input.AddActionListener(ACTION_CYCLIC_LEFT, EActionTrigger.VALUE, ActionCyclicLeft);
		input.AddActionListener(ACTION_CYCLIC_RIGHT, EActionTrigger.VALUE, ActionCyclicRight);
		input.AddActionListener(ACTION_YAW_LEFT, EActionTrigger.VALUE, ActionYawLeft);
		input.AddActionListener(ACTION_YAW_RIGHT, EActionTrigger.VALUE, ActionYawRight);
	}

	protected void RemoveInputListeners()
	{
		InputManager input = GetGame().GetInputManager();
		if (!input)
			return;
		input.RemoveActionListener(ACTION_FPV_MOTOR_TOGGLE, EActionTrigger.DOWN, ActionMotorToggle);
		input.RemoveActionListener(ACTION_RCD_MOTOR_TOGGLE, EActionTrigger.DOWN, ActionMotorToggle);
		input.RemoveActionListener(ACTION_COLLECTIVE_UP, EActionTrigger.VALUE, ActionCollectiveIncrease);
		input.RemoveActionListener(ACTION_COLLECTIVE_DOWN, EActionTrigger.VALUE, ActionCollectiveDecrease);
		input.RemoveActionListener(ACTION_CYCLIC_FORWARD, EActionTrigger.VALUE, ActionCyclicForward);
		input.RemoveActionListener(ACTION_CYCLIC_BACK, EActionTrigger.VALUE, ActionCyclicBack);
		input.RemoveActionListener(ACTION_CYCLIC_LEFT, EActionTrigger.VALUE, ActionCyclicLeft);
		input.RemoveActionListener(ACTION_CYCLIC_RIGHT, EActionTrigger.VALUE, ActionCyclicRight);
		input.RemoveActionListener(ACTION_YAW_LEFT, EActionTrigger.VALUE, ActionYawLeft);
		input.RemoveActionListener(ACTION_YAW_RIGHT, EActionTrigger.VALUE, ActionYawRight);
	}

	protected void ActionCollectiveIncrease(float value, EActionTrigger trigger) { m_fThrottleUp = Math.Clamp(value, 0, 1); }
	protected void ActionCollectiveDecrease(float value, EActionTrigger trigger) { m_fThrottleDown = Math.Clamp(value, 0, 1); }
	protected void ActionCyclicForward(float value, EActionTrigger trigger) { m_fPitchForward = Math.Clamp(value, 0, 1); }
	protected void ActionCyclicBack(float value, EActionTrigger trigger) { m_fPitchBack = Math.Clamp(value, 0, 1); }
	protected void ActionCyclicLeft(float value, EActionTrigger trigger) { m_fRollLeft = Math.Clamp(value, 0, 1); }
	protected void ActionCyclicRight(float value, EActionTrigger trigger) { m_fRollRight = Math.Clamp(value, 0, 1); }
	protected void ActionYawLeft(float value, EActionTrigger trigger) { m_fYawLeft = Math.Clamp(value, 0, 1); }
	protected void ActionYawRight(float value, EActionTrigger trigger) { m_fYawRight = Math.Clamp(value, 0, 1); }
	protected void ActionMotorToggle(float value, EActionTrigger trigger)
	{
		if (!m_bLocalControlActive)
			return;
		ToggleMotors();
	}

	protected void ToggleMotors()
	{
		m_bMotorsArmed = !m_bMotorsArmed;
		if (!m_bMotorsArmed)
			m_fRpm = 0;
		Print(string.Format("[CIE7 FPV] Motors %1. RPM=%2", m_bMotorsArmed, m_fRpm));
	}

	protected void ResetInputs()
	{
		m_fThrottleUp = 0;
		m_fThrottleDown = 0;
		m_fPitchForward = 0;
		m_fPitchBack = 0;
		m_fRollLeft = 0;
		m_fRollRight = 0;
		m_fYawLeft = 0;
		m_fYawRight = 0;
	}

	protected void BuildAndSendInputFrame()
	{
		if (!m_bLocalControlActive || !m_OwningPlayerController)
			return;
		PollDirectFPVInput();
		m_iSequence++;
		float throttle = 0;
		if (m_bMotorsArmed)
			throttle = Math.Clamp(m_fRpm + (m_fThrottleUp - m_fThrottleDown), 0, 1);
		float pitch = Math.Clamp(m_fPitchForward - m_fPitchBack, -1, 1);
		float roll = Math.Clamp(m_fRollRight - m_fRollLeft, -1, 1);
		float yaw = Math.Clamp(m_fYawRight - m_fYawLeft, -1, 1);
		m_OwningPlayerController.DC_FPV_SendControllerInput(m_ActiveDroneRplId, throttle, pitch, roll, yaw, m_iSequence);
	}

	protected void PollDirectFPVInput()
	{
		InputManager input = GetGame().GetInputManager();
		if (!input)
			return;

		float dt = Math.Max(0.001, m_iSendIntervalMs * 0.001);
		float toggleValue = Math.Max(Math.Clamp(input.GetActionValue(ACTION_FPV_MOTOR_TOGGLE), 0, 1), Math.Clamp(input.GetActionValue(ACTION_RCD_MOTOR_TOGGLE), 0, 1));
		bool togglePressed = toggleValue > 0.5;
		if (togglePressed && !m_bMotorTogglePressed)
			ToggleMotors();
		m_bMotorTogglePressed = togglePressed;

		float rcdThrottle = Math.Clamp(input.GetActionValue(ACTION_RCD_THROTTLE), -1, 1);
		float rpmDelta = Math.Clamp(input.GetActionValue(ACTION_FPV_THROTTLE_UP), 0, 1) - Math.Clamp(input.GetActionValue(ACTION_FPV_THROTTLE_DOWN), 0, 1);
		if (rpmDelta == 0 && rcdThrottle != 0)
			rpmDelta = rcdThrottle;
		if (m_bMotorsArmed && rpmDelta != 0)
			m_fRpm = Math.Clamp(m_fRpm + (rpmDelta * m_fRpmChangePerSecond * dt), 0, 1);

		float rcdPitch = Math.Clamp(input.GetActionValue(ACTION_RCD_PITCH), -1, 1);
		float rcdRoll = Math.Clamp(input.GetActionValue(ACTION_RCD_ROLL), -1, 1);
		float rcdYaw = Math.Clamp(input.GetActionValue(ACTION_RCD_YAW), -1, 1);
		m_fPitchForward = Math.Max(Math.Clamp(input.GetActionValue(ACTION_FPV_PITCH_FORWARD), 0, 1), Math.Max(Math.Clamp(input.GetActionValue(ACTION_CYCLIC_FORWARD), 0, 1), Math.Clamp(rcdPitch, 0, 1)));
		m_fPitchBack = Math.Max(Math.Clamp(input.GetActionValue(ACTION_FPV_PITCH_BACK), 0, 1), Math.Max(Math.Clamp(input.GetActionValue(ACTION_CYCLIC_BACK), 0, 1), Math.Clamp(-rcdPitch, 0, 1)));
		m_fRollLeft = Math.Max(Math.Clamp(input.GetActionValue(ACTION_FPV_ROLL_LEFT), 0, 1), Math.Max(Math.Clamp(input.GetActionValue(ACTION_CYCLIC_LEFT), 0, 1), Math.Clamp(rcdRoll, 0, 1)));
		m_fRollRight = Math.Max(Math.Clamp(input.GetActionValue(ACTION_FPV_ROLL_RIGHT), 0, 1), Math.Max(Math.Clamp(input.GetActionValue(ACTION_CYCLIC_RIGHT), 0, 1), Math.Clamp(-rcdRoll, 0, 1)));
		m_fYawLeft = Math.Max(m_fYawLeft, Math.Clamp(-rcdYaw, 0, 1));
		m_fYawRight = Math.Max(m_fYawRight, Math.Clamp(rcdYaw, 0, 1));
	}
}
