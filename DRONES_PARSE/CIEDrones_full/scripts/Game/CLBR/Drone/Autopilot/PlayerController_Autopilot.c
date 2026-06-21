// AUTOPLAYER.c
// Keybinds -> call autopilot methods on SAL_DroneControllerComponent
// EXTENDED: adds Combat position Set + Return keybinds

modded class SCR_PlayerController
{
	// Add keybinds
	override protected void UpdateLocalPlayerController()
	{
		super.UpdateLocalPlayerController();

		m_bIsLocalPlayerController = this == GetGame().GetPlayerController();
		if (!m_bIsLocalPlayerController)
			return;

		InputManager im = GetGame().GetInputManager();

		// Эти action должны быть добавлены в input config
		im.AddActionListener("DroneAutoSetHome",        EActionTrigger.DOWN, DroneAutoSetHome);
		im.AddActionListener("DroneAutoReturnHome",     EActionTrigger.DOWN, DroneAutoReturnXY);
		im.AddActionListener("DroneAutoOff",            EActionTrigger.DOWN, DroneAutoOff);

		// NEW: Combat
		im.AddActionListener("DroneAutoSetCombat",      EActionTrigger.DOWN, DroneAutoSetCombat);
		im.AddActionListener("DroneAutoReturnCombat",   EActionTrigger.DOWN, DroneAutoReturnCombat);
	}

	void DroneAutoSetHome()
	{
		SAL_DroneConnectionManager mgr = SAL_DroneConnectionManager.GetInstance();
		if (!mgr) return;

		IEntity drone = mgr.GetPlayersActiveDrone(GetPlayerId());
		if (!drone) return;

		SAL_DroneControllerComponent ctrl = SAL_DroneControllerComponent.Cast(drone.FindComponent(SAL_DroneControllerComponent));
		if (!ctrl) return;

		ctrl.AP_SetHomeXY();
	}

	void DroneAutoReturnXY()
	{
		SAL_DroneConnectionManager mgr = SAL_DroneConnectionManager.GetInstance();
		if (!mgr) return;

		IEntity drone = mgr.GetPlayersActiveDrone(GetPlayerId());
		if (!drone) return;

		SAL_DroneControllerComponent ctrl = SAL_DroneControllerComponent.Cast(drone.FindComponent(SAL_DroneControllerComponent));
		if (!ctrl) return;

		ctrl.AP_ToggleReturnToHomeXY();
	}

	// NEW: Combat Set
	void DroneAutoSetCombat()
	{
		SAL_DroneConnectionManager mgr = SAL_DroneConnectionManager.GetInstance();
		if (!mgr) return;

		IEntity drone = mgr.GetPlayersActiveDrone(GetPlayerId());
		if (!drone) return;

		SAL_DroneControllerComponent ctrl = SAL_DroneControllerComponent.Cast(drone.FindComponent(SAL_DroneControllerComponent));
		if (!ctrl) return;

		ctrl.AP_SetCombatXY();
	}

	// NEW: Combat Return
	void DroneAutoReturnCombat()
	{
		SAL_DroneConnectionManager mgr = SAL_DroneConnectionManager.GetInstance();
		if (!mgr) return;

		IEntity drone = mgr.GetPlayersActiveDrone(GetPlayerId());
		if (!drone) return;

		SAL_DroneControllerComponent ctrl = SAL_DroneControllerComponent.Cast(drone.FindComponent(SAL_DroneControllerComponent));
		if (!ctrl) return;

		ctrl.AP_ToggleReturnToCombatXY();
	}

	void DroneAutoOff()
	{
		SAL_DroneConnectionManager mgr = SAL_DroneConnectionManager.GetInstance();
		if (!mgr) return;

		IEntity drone = mgr.GetPlayersActiveDrone(GetPlayerId());
		if (!drone) return;

		SAL_DroneControllerComponent ctrl = SAL_DroneControllerComponent.Cast(drone.FindComponent(SAL_DroneControllerComponent));
		if (!ctrl) return;

		ctrl.AP_Disable();
	}
};
