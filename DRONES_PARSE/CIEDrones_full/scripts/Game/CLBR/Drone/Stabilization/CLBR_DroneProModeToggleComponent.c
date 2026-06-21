class CLBR_DroneProModeToggleComponentClass : ScriptComponentClass
{
}

class CLBR_DroneProModeToggleComponent : ScriptComponent
{
	// НЕ называй это "Enabled", чтобы не было второй галки.
	[Attribute("1")] bool m_bComponentEnabled;

	// Action name из Inputs (ты уже делал DroneStabilizeToggle)
	[Attribute("DroneStabilizeToggle")] string m_sToggleAction;

	[Attribute("1")] bool m_bApplyDampingOnToggle;
	[Attribute("0.25")] float m_fToggleCooldown;

	// --- Параметры в режиме STAB (стаб включена) ---
	[Attribute("1.0")] float m_fStabPitchSensitivity;
	[Attribute("4.0")] float m_fStabYawSensitivity;
	[Attribute("1.0")] float m_fStabRollSensitivity;
	[Attribute("1.9")] float m_fStabHoverMargin;

	// --- Параметры в режиме PRO (стаб выключена) ---
	[Attribute("16.0")] float m_fProPitchSensitivity;
	[Attribute("16.0")] float m_fProYawSensitivity;
	[Attribute("16.0")] float m_fProRollSensitivity;
	[Attribute("1.0")] float m_fProHoverMargin;

	// Можно ещё разные RPM если надо
	// [Attribute("35000")] int m_iStabMaxThrustRPM;
	// [Attribute("35000")] int m_iProMaxThrustRPM;

	protected InputManager m_Input;
	protected SAL_DroneControllerComponent m_Controller;
	protected float m_fCd;

	override void OnPostInit(IEntity owner)
	{
		SetEventMask(owner, EntityEvent.INIT | EntityEvent.FRAME);
	}

	override void EOnInit(IEntity owner)
	{
		m_Input = GetGame().GetInputManager();
		m_Controller = SAL_DroneControllerComponent.Cast(owner.FindComponent(SAL_DroneControllerComponent));
	}

	override void EOnFrame(IEntity owner, float timeSlice)
	{
		if (!m_bComponentEnabled)
			return;

		if (System.IsConsoleApp())
			return; // серверу это не нужно (логика управления у владельца)

		if (!m_Controller)
			return;

		// только владелец
		if (m_Controller.m_iOwner != SCR_PlayerController.GetLocalPlayerId())
			return;

		// кулдаун
		if (m_fCd > 0)
		{
			m_fCd -= timeSlice;
			return;
		}

		if (m_Input && m_Input.GetActionValue(m_sToggleAction) > 0)
		{
			m_fCd = m_fToggleCooldown;
			ToggleStabilization(owner);
		}
	}

	protected void ToggleStabilization(IEntity owner)
	{
		// Переключаем
		m_Controller.m_bStabilized = !m_Controller.m_bStabilized;

		// Применяем набор параметров
		ApplyModeSettings(owner, m_Controller.m_bStabilized);

		// (опционально) можно здесь же гасить/включать гимбал на камере
		ApplyCameraGimbal(owner, m_Controller.m_bStabilized);
	}

	protected void ApplyModeSettings(IEntity owner, bool stabilized)
	{
		if (stabilized)
		{
			m_Controller.m_fPitchSensitivity = m_fStabPitchSensitivity;
			m_Controller.m_fYawSensitivity   = m_fStabYawSensitivity;
			m_Controller.m_fRollSensitivity  = m_fStabRollSensitivity;
			m_Controller.m_fHoverMargin      = m_fStabHoverMargin;

			// если хочешь разные RPM:
			// m_Controller.m_iMaxThrustRPM = m_iStabMaxThrustRPM;
		}
		else
		{
			m_Controller.m_fPitchSensitivity = m_fProPitchSensitivity;
			m_Controller.m_fYawSensitivity   = m_fProYawSensitivity;
			m_Controller.m_fRollSensitivity  = m_fProRollSensitivity;
			m_Controller.m_fHoverMargin      = m_fProHoverMargin;

			// если хочешь разные RPM:
			// m_Controller.m_iMaxThrustRPM = m_iProMaxThrustRPM;
		}

		// Если хочешь “ощущение” разное — можно менять damping так же как в контроллере при init
		if (m_bApplyDampingOnToggle)
		{
			Physics rb = owner.GetPhysics();
			if (rb)
			{
				float mass = rb.GetMass();

				float dampening;
				if (stabilized)
				{
					float scaled = Math.Clamp((mass - 0.8) / (2 - 0.8), 0.0, 1.0);
					dampening = Math.Lerp(0.7, 0.99, scaled);
				}
				else
				{
					float scaled = Math.Clamp((mass - 0.8) / (4 - 0.8), 0.0, 1.0);
					dampening = Math.Lerp(0.4, 0.99, scaled);
				}

				rb.SetDamping(dampening, dampening);
			}
		}
	}

	protected void ApplyCameraGimbal(IEntity owner, bool stabilized)
	{
		// Идея: в “DJI режиме” (stabilized=true) — гимбал ВКЛ, в PRO — ВЫКЛ
		// Найдём камеру (обычно родитель камеры = дрон, а сам компонент на camera entity)
		// Если у тебя камера отдельным Entity в слоте — можно достать через SlotManager "CameraBody"

		SlotManagerComponent sm = SlotManagerComponent.Cast(owner.FindComponent(SlotManagerComponent));
		if (!sm)
			return;

		EntitySlotInfo camSlot = sm.GetSlotByName("CameraBody");
		if (!camSlot)
			return;

		IEntity cam = camSlot.GetAttachedEntity();
		if (!cam)
			return;

		SAL_GimbalCameraComponent g = SAL_GimbalCameraComponent.Cast(cam.FindComponent(SAL_GimbalCameraComponent));
		if (!g)
			return;

		// В PRO выключаем (stabilized=false)
		g.SetEnabled(stabilized);
	}
}
