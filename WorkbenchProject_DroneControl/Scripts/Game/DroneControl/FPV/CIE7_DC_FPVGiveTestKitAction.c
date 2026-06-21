class CIE7_DC_FPVGiveTestKitAction : ScriptedUserAction
{
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!pOwnerEntity || !pUserEntity)
			return;
		if (!pOwnerEntity.FindComponent(CIE7_DC_FPVDroneComponent))
			return;

		SCR_InventoryStorageManagerComponent inv = SCR_InventoryStorageManagerComponent.Cast(pUserEntity.FindComponent(SCR_InventoryStorageManagerComponent));
		if (!inv)
		{
			Print("[CIE7 FPV] Test kit failed: no inventory", LogLevel.ERROR);
			return;
		}

		bool controllerOk = inv.TrySpawnPrefabToStorage("{2C8170CE0F65A1D3}Prefabs/Items/CIE7_FPV/CIE7_DC_FPV_Controller_CIE.et");
		bool gogglesOk = inv.TrySpawnPrefabToStorage("{4F96910D1B918F4C}Prefabs/Items/CIE7_FPV/CIE7_DC_FPV_Goggles_CIE.et");
		Print(string.Format("[CIE7 FPV] Test kit action: controller=%1 goggles=%2", controllerOk, gogglesOk));
	}

	override bool CanBeShownScript(IEntity user)
	{
		IEntity owner = GetOwner();
		return owner && owner.FindComponent(CIE7_DC_FPVDroneComponent) != null;
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "Give FPV Test Kit";
		return true;
	}
}
