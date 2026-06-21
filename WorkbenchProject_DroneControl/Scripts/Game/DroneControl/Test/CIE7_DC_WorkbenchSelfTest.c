class CIE7_DC_WorkbenchSelfTest
{
	static const ResourceName CONTROLLER_PREFAB = "{2C8170CE0F65A1D3}Prefabs/Items/CIE7_FPV/CIE7_DC_FPV_Controller_CIE.et";
	static const ResourceName GOGGLES_PREFAB = "{4F96910D1B918F4C}Prefabs/Items/CIE7_FPV/CIE7_DC_FPV_Goggles_CIE.et";
	static const ResourceName LIGHT_DRONE_PREFAB = "{FA4664260ED3A293}Prefabs/Drones/CIE7_FPV/CIE7_DC_FPV_OG7_Light.et";
	static const ResourceName HEAVY_DRONE_PREFAB = "{28A2B7D6B38AEA78}Prefabs/Drones/CIE7_FPV/CIE7_DC_FPV_PG7_Heavy.et";
	static const ResourceName FPV_BODY_MODEL = "{34EC35AE580BCC8C}Assets/Drones/FPVs/NewFPV/FPVNew.xob";
	static const ResourceName FPV_ROTOR_MODEL = "{882BD1D2F2A5FF47}Assets/Drones/FPVs/NewFPV/FPVNewRotor.xob";
	static const ResourceName FPV_PG7_MODEL = "{B54AAA016D3448B0}Assets/Drones/FPVs/RPGWarhead.xob";
	static const ResourceName FPV_OG7_MODEL = "{F4777308D7A7A69A}Assets/Drones/FPVs/MunitionsHolder.xob";

	protected int m_iAttempts;
	protected bool m_bFinished;

	void Start()
	{
		Print("[CIE7_SELFTEST] START");
		GetGame().GetCallqueue().CallLater(TickUntilPlayerReady, 1000, true);
	}

	protected void TickUntilPlayerReady()
	{
		if (m_bFinished)
			return;

		m_iAttempts++;
		IEntity player = FindLocalControlledEntity();
		if (!player)
		{
			if (m_iAttempts >= 45)
				Finish(false, "player controlled entity was not available");
			return;
		}

		GetGame().GetCallqueue().Remove(TickUntilPlayerReady);
		Run(player);
	}

	protected IEntity FindLocalControlledEntity()
	{
		PlayerController pc = GetGame().GetPlayerController();
		if (pc)
		{
			IEntity controlled = pc.GetControlledEntity();
			if (controlled)
				return controlled;
		}

		PlayerManager pm = GetGame().GetPlayerManager();
		if (pm)
			return pm.GetPlayerControlledEntity(1);

		return null;
	}

	protected void Run(IEntity player)
	{
		int failures = 0;
		failures += ExpectResource(CONTROLLER_PREFAB, "controller prefab");
		failures += ExpectResource(GOGGLES_PREFAB, "goggles prefab");
		failures += ExpectResource(LIGHT_DRONE_PREFAB, "light drone prefab");
		failures += ExpectResource(HEAVY_DRONE_PREFAB, "heavy drone prefab");
		failures += ExpectResource(FPV_BODY_MODEL, "FPV body xob");
		failures += ExpectResource(FPV_ROTOR_MODEL, "FPV rotor xob");
		failures += ExpectResource(FPV_PG7_MODEL, "FPV PG7 xob");
		failures += ExpectResource(FPV_OG7_MODEL, "FPV OG7 xob");

		SCR_InventoryStorageManagerComponent inv = SCR_InventoryStorageManagerComponent.Cast(player.FindComponent(SCR_InventoryStorageManagerComponent));
		if (!inv)
		{
			failures++;
			Print("[CIE7_SELFTEST] FAIL player has inventory storage manager", LogLevel.ERROR);
		}
		else
		{
			if (inv.CanInsertResource(GOGGLES_PREFAB))
				Print("[CIE7_SELFTEST] PASS inventory can insert goggles");
			else
			{
				failures++;
				Print("[CIE7_SELFTEST] FAIL inventory can insert goggles", LogLevel.ERROR);
			}

			if (inv.TrySpawnPrefabToStorage(GOGGLES_PREFAB))
				Print("[CIE7_SELFTEST] PASS inventory spawned goggles to storage");
			else
			{
				failures++;
				Print("[CIE7_SELFTEST] FAIL inventory spawned goggles to storage", LogLevel.ERROR);
			}
		}

		int removed = StripInventoryRecursive(player);
		Print(string.Format("[CIE7_SELFTEST] INFO bare_test_removed_items=%1", removed));

		vector origin = player.GetOrigin();
		IEntity controller = SpawnPrefab(CONTROLLER_PREFAB, origin + Vector(1.25, 0.25, 1.5), "floor controller");
		IEntity goggles = SpawnPrefab(GOGGLES_PREFAB, origin + Vector(-1.25, 0.25, 1.5), "floor goggles");
		IEntity lightDrone = SpawnPrefab(LIGHT_DRONE_PREFAB, origin + Vector(4, 1.2, 4), "light drone");
		IEntity heavyDrone = SpawnPrefab(HEAVY_DRONE_PREFAB, origin + Vector(7, 1.2, 4), "heavy drone");

		failures += ExpectEntity(controller, "controller spawned");
		failures += ExpectEntity(goggles, "goggles spawned");
		failures += ExpectEntity(lightDrone, "light drone spawned");
		failures += ExpectEntity(heavyDrone, "heavy drone spawned");

		if (controller)
		{
			failures += ExpectComponent(controller, CIE7_DC_FPVControllerComponent, "controller has FPV component");
			failures += ExpectComponent(controller, WeaponComponent, "controller has weapon component");
			failures += ExpectComponent(controller, SCR_WeaponAttachmentsStorageComponent, "controller has inventory item attributes");
		}

		if (goggles)
		{
			failures += ExpectComponent(goggles, CIE7_DC_FPVGogglesComponent, "goggles has FPV component");
			failures += ExpectComponent(goggles, InventoryItemComponent, "goggles has inventory component");
			failures += ExpectComponent(goggles, BaseLoadoutClothComponent, "goggles has wearable cloth component");
			failures += ExpectComponent(goggles, ActionsManagerComponent, "goggles has equip actions");
		}

		if (lightDrone)
		{
			failures += ExpectComponent(lightDrone, CIE7_DC_FPVDroneComponent, "light drone has FPV drone component");
			failures += ExpectComponent(lightDrone, SlotManagerComponent, "light drone has CIE rotor/payload slots");
		}
		if (heavyDrone)
		{
			failures += ExpectComponent(heavyDrone, CIE7_DC_FPVDroneComponent, "heavy drone has FPV drone component");
			failures += ExpectComponent(heavyDrone, SlotManagerComponent, "heavy drone has CIE rotor/payload slots");
		}

		Finish(failures == 0, string.Format("failures=%1", failures));
	}

	protected int ExpectResource(ResourceName prefab, string label)
	{
		Resource res = Resource.Load(prefab);
		if (res && res.IsValid())
		{
			Print(string.Format("[CIE7_SELFTEST] PASS %1", label));
			return 0;
		}

		Print(string.Format("[CIE7_SELFTEST] FAIL %1 resource=%2", label, prefab), LogLevel.ERROR);
		return 1;
	}

	protected IEntity SpawnPrefab(ResourceName prefab, vector position, string label)
	{
		Resource res = Resource.Load(prefab);
		if (!res || !res.IsValid())
		{
			Print(string.Format("[CIE7_SELFTEST] FAIL %1 resource invalid", label), LogLevel.ERROR);
			return null;
		}

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		Math3D.MatrixIdentity4(params.Transform);
		params.Transform[3] = position;

		IEntity entity = GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), params);
		if (entity)
			Print(string.Format("[CIE7_SELFTEST] PASS %1 spawned at %2", label, position));
		else
			Print(string.Format("[CIE7_SELFTEST] FAIL %1 spawn failed", label), LogLevel.ERROR);

		return entity;
	}

	protected int ExpectEntity(IEntity entity, string label)
	{
		if (entity)
		{
			Print(string.Format("[CIE7_SELFTEST] PASS %1", label));
			return 0;
		}

		Print(string.Format("[CIE7_SELFTEST] FAIL %1", label), LogLevel.ERROR);
		return 1;
	}

	protected int ExpectComponent(IEntity entity, typename componentType, string label)
	{
		if (entity && entity.FindComponent(componentType))
		{
			Print(string.Format("[CIE7_SELFTEST] PASS %1", label));
			return 0;
		}

		Print(string.Format("[CIE7_SELFTEST] FAIL %1", label), LogLevel.ERROR);
		return 1;
	}

	protected int StripInventoryRecursive(IEntity root, int depth = 0)
	{
		if (!root || depth > 8)
			return 0;

		BaseInventoryStorageComponent storage = BaseInventoryStorageComponent.Cast(root.FindComponent(BaseInventoryStorageComponent));
		if (!storage)
			return 0;

		array<IEntity> items = {};
		storage.GetAll(items);

		int removed;
		foreach (IEntity item : items)
		{
			if (!item || item.IsDeleted())
				continue;

			removed += StripInventoryRecursive(item, depth + 1);
			if (IsOurTestItem(item))
				continue;

			SCR_EntityHelper.DeleteEntityAndChildren(item);
			removed++;
		}

		return removed;
	}

	protected bool IsOurTestItem(IEntity entity)
	{
		return entity && (entity.FindComponent(CIE7_DC_FPVControllerComponent) || entity.FindComponent(CIE7_DC_FPVGogglesComponent));
	}

	protected void Finish(bool ok, string details)
	{
		m_bFinished = true;
		GetGame().GetCallqueue().Remove(TickUntilPlayerReady);
		if (ok)
			Print(string.Format("[CIE7_SELFTEST] RESULT PASS %1", details));
		else
			Print(string.Format("[CIE7_SELFTEST] RESULT FAIL %1", details), LogLevel.ERROR);
	}
}
