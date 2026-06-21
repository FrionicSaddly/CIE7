[ComponentEditorProps(category: "CIE7 Drone Control/FPV", description: "Marks an entity as FPV goggles")]
class CIE7_DC_FPVGogglesComponentClass : ScriptComponentClass
{
}

class CIE7_DC_FPVGogglesComponent : ScriptComponent
{
	[Attribute("1", UIWidgets.CheckBox, "Goggles are powered")]
	bool m_bPowered;
	[Attribute("0", UIWidgets.CheckBox, "No signal overlay")]
	bool m_bNoSignalOverlay;

	bool CanLink()
	{
		return m_bPowered;
	}
}
