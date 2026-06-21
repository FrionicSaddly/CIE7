[ComponentEditorProps(category: "CIE/Drone", description: "CLBR Drops next loaded payload from magazine (sequential).")]
class CLBR_PayloadDropperComponentClass : ScriptComponentClass {}

class CLBR_PayloadDropperComponent : ScriptComponent
{
	protected CLBR_PayloadMagazineComponent m_Mag;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		SetEventMask(owner, EntityEvent.INIT);
	}

	override void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);
		m_Mag = CLBR_PayloadMagazineComponent.Cast(owner.FindComponent(CLBR_PayloadMagazineComponent));
	}

	void AskDropNext()
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!pc)
			return;

		pc.CLBR_DropPayload(GetOwner());
	}

	void CLBR_DropNext_Server()
	{
		return;
	}
}
