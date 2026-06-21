class CLBR_InstantDetonateComponentClass : ScriptComponentClass
{
}

class CLBR_InstantDetonateComponent : ScriptComponent
{
	InputManager m_InputManager;
	SAL_DroneConnectionManager m_DroneManager;
	SAL_DroneControllerComponent m_DroneController;
	RplId m_Id;

	// анти-спам на удержании
	bool m_bPressed;

	override void OnPostInit(IEntity owner)
	{
		if (!owner)
			return;

		SetEventMask(owner, EntityEvent.INIT | EntityEvent.FRAME);
	}

	override void EOnInit(IEntity owner)
	{
		if (!owner || !GetGame())
			return;

		m_InputManager   = GetGame().GetInputManager();
		m_DroneManager   = SAL_DroneConnectionManager.GetInstance();
		m_DroneController = SAL_DroneControllerComponent.Cast(owner.FindComponent(SAL_DroneControllerComponent));
		m_Id = SCR_PlayerController.GetRplId(owner);
	}

	override void EOnFrame(IEntity owner, float timeSlice)
	{
		if (!owner || !GetGame() || !m_InputManager || !m_DroneManager || !m_DroneController)
			return;

		if (m_Id == -1)
		{
			RplComponent rpl = RplComponent.Cast(owner.FindComponent(RplComponent));
			if (!rpl)
				return;

			m_Id = rpl.Id();
		}

		// Только локальный владелец и только если дрон активный (как у Dropper)
		if (m_DroneController.m_iOwner != SCR_PlayerController.GetLocalPlayerId())
			return;

		if (!m_DroneManager.m_aActiveDrones.Contains(m_Id))
			return;

		// Кнопка
		float v = m_InputManager.GetActionValue("DetonateDroneNow");
		if (v == 1 && !m_bPressed)
		{
			m_bPressed = true;
			SCR_PlayerController playerController = SCR_PlayerController.Cast(GetGame().GetPlayerController());
			if (playerController)
				playerController.RequestDetonateDrone(m_Id);
		}
		else if (v == 0)
		{
			m_bPressed = false;
		}
	}
}
