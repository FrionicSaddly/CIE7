// Вешается ТОЛЬКО на твой FPV prefab (копия Rhino/PНВ)

[ComponentEditorProps(category: "CLBR|FPV", description: "Rhino FPV wrapper for Drone camera sync")]
class CLBR_RhinoFpvAttachmentComponentClass : RHS_RhinoAttachmentComponentClass
{
	// Можно оставить пустым — нам нужны только базовые параметры от RHS
}

[ComponentEditorProps(category: "CLBR|FPV", description: "Rhino FPV wrapper for Drone camera sync")]
class CLBR_RhinoFpvAttachmentComponent : RHS_RhinoAttachmentComponent
{
	// Геттер для helper’а
	bool CLBR_IsFpvActive()
	{
		return m_bActivated;
	}

	// Когда игрок включает/выключает "NVG" на твоих очках -> синкаем дрон-камеру
	override void OnToggleActive(bool state)
	{
		super.OnToggleActive(state);
		CLBR_SyncDroneCameraWithFpvState_Local();
	}

	// Когда предмет надевают/снимают/перекладывают -> тоже синк
	protected override void ModeSwitch(EGadgetMode mode, IEntity charOwner)
	{
		super.ModeSwitch(mode, charOwner);
		CLBR_SyncDroneCameraWithFpvState_Local();
	}

	protected void CLBR_SyncDroneCameraWithFpvState_Local()
	{
		if (!GetGame())
			return;

		IEntity localChar = SCR_PlayerController.GetLocalControlledEntity();
		if (!localChar)
			return;

		// Очки должны быть надеты на локальном игроке
		if (!m_CharacterOwner || m_CharacterOwner != localChar)
			return;

		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!pc)
			return;

		if (m_bActivated)
		{
			SAL_DroneConnectionManager dm = SAL_DroneConnectionManager.GetInstance();
			if (!dm)
				return;

			RplId droneId = dm.GetPlayersDroneRplId(SCR_PlayerController.GetLocalPlayerId());
			if (!droneId.IsValid())
				return;

			pc.EnterDrone(droneId);
		}
		else
		{
			pc.ExitDrone();
		}
	}
}
