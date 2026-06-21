// Compatibility shim for LegionConflict/CIEDrones UI script compilation.
class GunBuilderUI_CategoryButtonsUIComponent : ScriptedWidgetComponent
{
	void InitCategoryButtons()
	{
	}
}

class RHS_RhinoAttachmentComponentClass : ScriptComponentClass
{
}

class RHS_RhinoAttachmentComponent : ScriptComponent
{
	protected bool m_bActivated;
	protected IEntity m_CharacterOwner;

	void OnToggleActive()
	{
	}

	void OnToggleActive(bool state)
	{
	}

	protected void ModeSwitch()
	{
	}

	protected void ModeSwitch(EGadgetMode mode, IEntity charOwner)
	{
		m_CharacterOwner = charOwner;
	}

	void ModeSwitch(int mode)
	{
	}

	void ModeSwitch(bool state)
	{
	}

	void ModeSwitch(string mode)
	{
	}
}
