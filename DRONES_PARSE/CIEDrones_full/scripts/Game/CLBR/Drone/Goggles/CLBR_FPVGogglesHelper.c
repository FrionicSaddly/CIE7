class CLBR_FPVGogglesHelper
{
	static const ref array<string> CLBR_ALLOWED_FPV_GOGGLES_PREFABS =
	{
		"{8951045BFE8BC8E4}Prefabs/Characters/HeadGear/FPV_Goggles.et",
		"{04D40D695AC69784}Prefabs/Characters/HeadGear/FPV_Goggles+.et",
		"{C1E9961FF7AF1CD4}Prefabs/Characters/HeadGear/FPV.et"
	};

	protected static bool CLBR_IsKnownFpvPrefab(IEntity entity)
	{
		if (!entity || !entity.GetPrefabData())
			return false;

		string prefabName = entity.GetPrefabData().GetPrefabName();
		foreach (string allowed : CLBR_ALLOWED_FPV_GOGGLES_PREFABS)
		{
			if (prefabName == allowed)
				return true;
		}

		return false;
	}

	protected static bool CLBR_IsRhinoFpvActive(IEntity entity)
	{
		if (!entity)
			return false;

		CLBR_RhinoFpvAttachmentComponent rhinoFpv = CLBR_RhinoFpvAttachmentComponent.Cast(entity.FindComponent(CLBR_RhinoFpvAttachmentComponent));
		if (!rhinoFpv)
			return false;

		return rhinoFpv.CLBR_IsFpvActive();
	}

	static bool IsNestedActiveFpvEntity(IEntity entity)
	{
		return CLBR_IsNestedActiveFpvEntity(entity);
	}

	// Directly worn in the head slot: FPV headgear should trigger auto-entry.
	// Only nested goggles inside a helmet must be actively lowered.
	static bool IsFpvGogglesEntity(IEntity entity)
	{
		if (!entity)
			return false;

		// If the goggles item itself is equipped in the head slot, it should trigger auto-entry.
		if (entity.FindComponent(SAL_DroneGogglesComponent))
			return true;

		if (CLBR_IsKnownFpvPrefab(entity))
			return true;

		return CLBR_IsRhinoFpvActive(entity);
	}

	// Nested inside helmet inventory/hierarchy: only actively lowered FPV goggles count.
	protected static bool CLBR_IsNestedActiveFpvEntity(IEntity entity)
	{
		return CLBR_IsRhinoFpvActive(entity);
	}

	protected static bool CLBR_HierarchyContainsEntity(IEntity root, IEntity candidate, int depth = 0)
	{
		if (!root || !candidate)
			return false;

		if (depth > 16)
			return false;

		IEntity child = root.GetChildren();
		while (child)
		{
			if (child == candidate)
				return true;

			if (CLBR_HierarchyContainsEntity(child, candidate, depth + 1))
				return true;

			child = child.GetSibling();
		}

		return false;
	}

	protected static bool CLBR_InventoryContainsEntity(IEntity entity, IEntity candidate, int depth = 0)
	{
		if (!entity || !candidate)
			return false;

		if (depth > 16)
			return false;

		BaseInventoryStorageComponent storage = BaseInventoryStorageComponent.Cast(entity.FindComponent(BaseInventoryStorageComponent));
		if (!storage)
			return false;

		array<IEntity> items = {};
		storage.GetAll(items);

		foreach (IEntity item : items)
		{
			if (!item)
				continue;

			if (item == candidate)
				return true;

			if (CLBR_HierarchyContainsEntity(item, candidate, depth + 1))
				return true;

			if (CLBR_InventoryContainsEntity(item, candidate, depth + 1))
				return true;
		}

		return false;
	}

	static bool HasFpvGogglesInHierarchy(IEntity root, int depth = 0)
	{
		if (!root)
			return false;

		if (depth > 16)
			return false;

		IEntity child = root.GetChildren();
		while (child)
		{
			if (CLBR_IsNestedActiveFpvEntity(child))
				return true;

			if (HasFpvGogglesInHierarchy(child, depth + 1))
				return true;

			child = child.GetSibling();
		}

		return false;
	}

	static bool HasFpvGogglesInInventory(IEntity entity, int depth = 0)
	{
		if (!entity)
			return false;

		if (depth > 16)
			return false;

		BaseInventoryStorageComponent storage = BaseInventoryStorageComponent.Cast(entity.FindComponent(BaseInventoryStorageComponent));
		if (!storage)
			return false;

		array<IEntity> items = {};
		storage.GetAll(items);

		foreach (IEntity item : items)
		{
			if (!item)
				continue;

			if (CLBR_IsNestedActiveFpvEntity(item))
				return true;

			if (HasFpvGogglesInHierarchy(item, depth + 1))
				return true;

			if (HasFpvGogglesInInventory(item, depth + 1))
				return true;
		}

		return false;
	}

	// Head slot only. Direct headgear may be always-on; nested FPV inside a helmet must be lowered.
	static bool PlayerHasFpvGoggles(IEntity player)
	{
		if (!player)
			return false;

		SCR_CharacterInventoryStorageComponent inventory = SCR_CharacterInventoryStorageComponent.Cast(player.FindComponent(SCR_CharacterInventoryStorageComponent));
		if (!inventory)
			return false;

		IEntity headItem = inventory.Get(0);
		if (!headItem)
			return false;

		if (IsFpvGogglesEntity(headItem))
			return true;

		if (HasFpvGogglesInHierarchy(headItem))
			return true;

		if (HasFpvGogglesInInventory(headItem))
			return true;

		return false;
	}

	static bool IsPlayerFpvSource(IEntity player, IEntity candidate)
	{
		if (!player || !candidate)
			return false;

		SCR_CharacterInventoryStorageComponent inventory = SCR_CharacterInventoryStorageComponent.Cast(player.FindComponent(SCR_CharacterInventoryStorageComponent));
		if (!inventory)
			return false;

		IEntity headItem = inventory.Get(0);
		if (!headItem)
			return false;

		if (headItem == candidate)
			return IsFpvGogglesEntity(candidate);

		bool isNestedUnderHead = CLBR_HierarchyContainsEntity(headItem, candidate) || CLBR_InventoryContainsEntity(headItem, candidate);
		if (!isNestedUnderHead)
			return false;

		return IsNestedActiveFpvEntity(candidate);
	}
}
