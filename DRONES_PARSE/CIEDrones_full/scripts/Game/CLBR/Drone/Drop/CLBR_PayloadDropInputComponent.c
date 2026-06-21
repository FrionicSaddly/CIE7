// =========================================================
// INPUT COMPONENT (client only logic, calls Dropper RPC path)
// =========================================================

[ComponentEditorProps(category: "CIE/Drone", description: "Drops payload on input for active drone control.")]
class CLBR_PayloadDropInputComponentClass : ScriptComponentClass {}

class CLBR_PayloadDropInputComponent : ScriptComponent
{
	[Attribute("DropGrenadeDrone", desc: "Input action name for drop", category: "Input")]
	protected string m_sDropInputActionName;

	[Attribute("1", UIWidgets.ComboBox, desc: "Trigger mode", enums: ParamEnumArray.FromEnum(EActionTrigger), category: "Input")]
	protected EActionTrigger m_eTrigger;

	[Attribute("250", desc: "Cooldown in ms between drops", category: "Input")]
	protected int m_iCooldownMs;

	protected CLBR_PayloadDropperComponent m_Dropper;
	protected bool m_bRegistered;
	protected int m_iLastDropTick;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		SetEventMask(owner, EntityEvent.INIT);
	}

	override void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);

		m_Dropper = CLBR_PayloadDropperComponent.Cast(owner.FindComponent(CLBR_PayloadDropperComponent));
		GetGame().GetCallqueue().CallLater(CLBR_CheckRegisterInput, 250, true);
	}

	protected void CLBR_CheckRegisterInput()
	{
		if (!m_Dropper)
		{
			CLBR_Unregister();
			return;
		}

		if (CLBR_IsThisPlayersActiveDrone())
			CLBR_Register();
		else
			CLBR_Unregister();
	}

	protected bool CLBR_IsThisPlayersActiveDrone()
	{
		if (!GetGame().GetPlayerController())
			return false;

		SAL_DroneConnectionManager mgr = SAL_DroneConnectionManager.GetInstance();
		if (!mgr)
			return false;

		int pid = SCR_PlayerController.GetLocalPlayerId();
		IEntity activeDrone = mgr.GetPlayersActiveDrone(pid);
		if (!activeDrone)
			return false;

		if (activeDrone == GetOwner())
			return true;

		IEntity root = GetOwner().GetRootParent();
		if (root && activeDrone == root)
			return true;

		return false;
	}

	protected void CLBR_Register()
	{
		if (m_bRegistered)
			return;

		if (!m_sDropInputActionName || m_sDropInputActionName == "")
			return;

		GetGame().GetInputManager().AddActionListener(m_sDropInputActionName, m_eTrigger, CLBR_OnDropPressed);
		m_bRegistered = true;
	}

	protected void CLBR_Unregister()
	{
		if (!m_bRegistered)
			return;

		GetGame().GetInputManager().RemoveActionListener(m_sDropInputActionName, m_eTrigger, CLBR_OnDropPressed);
		m_bRegistered = false;
	}

	void CLBR_OnDropPressed(float value, EActionTrigger reason)
	{
		int now = System.GetTickCount();
		if (now < m_iLastDropTick + m_iCooldownMs)
			return;

		m_iLastDropTick = now;

		if (!m_Dropper)
			return;

		m_Dropper.AskDropNext();
	}

	override void OnDelete(IEntity owner)
	{
		CLBR_Unregister();
		super.OnDelete(owner);
	}
}
