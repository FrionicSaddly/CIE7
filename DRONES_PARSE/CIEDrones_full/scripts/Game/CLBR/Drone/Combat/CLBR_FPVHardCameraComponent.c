class CLBR_FPVHardCameraComponentClass : ScriptComponentClass
{
}

class CLBR_FPVHardCameraComponent : ScriptComponent
{
	// Настройки в префабе
	[Attribute("5", UIWidgets.EditBox, "Pitch Min (deg)")]
	float m_fPitchMin = -5.0;

	[Attribute("30", UIWidgets.EditBox, "Pitch Max (deg)")]
	float m_fPitchMax = 30.0;

	[Attribute("1.0", UIWidgets.EditBox, "Sensitivity")]
	float m_fSensitivity = 1.0;

	[Attribute("0", UIWidgets.CheckBox, "Invert Input")]
	bool m_bInvertInput = false;

	// Внутреннее состояние
	InputManager m_InputManager;
	IEntity m_CameraEntity;

	float m_fPitchOffset = 0.0;

	override void OnPostInit(IEntity owner)
	{
		SetEventMask(owner, EntityEvent.INIT | EntityEvent.POSTFRAME);
	}

	override void EOnInit(IEntity owner)
	{
		m_CameraEntity = owner;
		m_InputManager = GetGame().GetInputManager();

		// стартовое значение в пределах
		m_fPitchOffset = Math.Clamp(m_fPitchOffset, m_fPitchMin, m_fPitchMax);
	}

	override void EOnPostFrame(IEntity owner, float timeSlice)
	{
		if (System.IsConsoleApp())
			return;

		// 1) Читаем ввод
		float pitchCmd = m_InputManager.GetActionValue("CameraPitch");
		if (pitchCmd != 0.0)
		{
			if (m_bInvertInput)
				pitchCmd = -pitchCmd;

			// Если хочешь одинаково на любом FPS — оставь множитель timeSlice*60
			m_fPitchOffset += pitchCmd * m_fSensitivity * timeSlice * 60.0;
			m_fPitchOffset = Math.Clamp(m_fPitchOffset, m_fPitchMin, m_fPitchMax);
		}

		// 2) ЖЁСТКО: трогаем ТОЛЬКО pitch, yaw/roll оставляем как есть
		vector ang = m_CameraEntity.GetLocalYawPitchRoll();
		ang[1] = m_fPitchOffset;

		m_CameraEntity.SetYawPitchRoll(ang);
	}

	// Если нужно, чтобы угол сохранялся в сети/после переподключения
	override bool RplSave(ScriptBitWriter writer)
	{
		writer.WriteFloat(m_fPitchOffset);
		return true;
	}

	override bool RplLoad(ScriptBitReader reader)
	{
		reader.ReadFloat(m_fPitchOffset);
		m_fPitchOffset = Math.Clamp(m_fPitchOffset, m_fPitchMin, m_fPitchMax);
		return true;
	}
}
