[ComponentEditorProps(category: "CIE/Drone", description: "CLBR Payload magazine: NORMAL x4 + HEAVY + 4 cassette types.")]
class CLBR_PayloadMagazineComponentClass : ScriptComponentClass {}

class CLBR_PayloadMagazineComponent : ScriptComponent
{
	[Attribute("", UIWidgets.ResourceNamePicker, desc: "Default visual prefab when loading NORMAL types (optional).", params: "et", category: "Payload")]
	protected ResourceName m_DefaultLoadedVisualPrefab_Normal;

	[Attribute("", UIWidgets.ResourceNamePicker, desc: "Default visual prefab when loading HEAVY (optional).", params: "et", category: "Payload")]
	protected ResourceName m_DefaultLoadedVisualPrefab_Heavy;

	protected ref CLBR_PayloadQueue m_Queue = new CLBR_PayloadQueue();
	protected RplComponent m_RplComp;

	protected int m_RequestSeq;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		SetEventMask(owner, EntityEvent.INIT);
	}

	override void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);
		m_RplComp = RplComponent.Cast(owner.FindComponent(RplComponent));
		CreateSlotsQueue();
		m_RequestSeq = 0;
	}

	protected void CreateSlotsQueue()
	{
		SlotManagerComponent slotManager = SlotManagerComponent.Cast(GetOwner().FindComponent(SlotManagerComponent));
		if (!slotManager)
			return;

		array<EntitySlotInfo> allSlots = {};
		slotManager.GetSlotInfos(allSlots);

		m_Queue.InitSlots(allSlots);
	}

	CLBR_PayloadQueue GetQueue() { return m_Queue; }
	bool HasAnyPayloadLoaded() { return m_Queue.HasAnyPayloadLoaded(); }

	bool IsHeavyEmpty() { return m_Queue.IsTypeEmpty(CLBR_EPayloadSlotType.HEAVY); }
	bool IsHeavyLoaded() { return !IsHeavyEmpty(); }

	bool AreAllNormalsEmpty()
	{
		return m_Queue.IsTypeEmpty(CLBR_EPayloadSlotType.NORMAL)
			&& m_Queue.IsTypeEmpty(CLBR_EPayloadSlotType.NORMAL_B)
			&& m_Queue.IsTypeEmpty(CLBR_EPayloadSlotType.NORMAL_C)
			&& m_Queue.IsTypeEmpty(CLBR_EPayloadSlotType.NORMAL_D);
	}

	bool IsNormalTypeFull(CLBR_EPayloadSlotType t) { return m_Queue.IsTypeFull(t); }

	bool CanLoadNormalType(CLBR_EPayloadSlotType t)
	{
		if (IsHeavyLoaded())
			return false;

		if (m_Queue.HasAnyCassetteLoaded())
			return false;

		return true;
	}

	bool CanLoadHeavy()
	{
		if (!AreAllNormalsEmpty())
			return false;

		if (!IsHeavyEmpty())
			return false;

		if (m_Queue.HasAnyCassetteLoaded())
			return false;

		return true;
	}

	bool CanLoadCassetteType()
	{
		return AreAllNormalsEmpty() && IsHeavyEmpty();
	}

	ResourceName GetDefaultVisualPrefab_Normal() { return m_DefaultLoadedVisualPrefab_Normal; }
	ResourceName GetDefaultVisualPrefab_Heavy()  { return m_DefaultLoadedVisualPrefab_Heavy;  }

	void CLBR_ResetMagazineState_Server()
	{
		if (!Replication.IsServer())
			return;

		m_Queue.ResetAllPayloadState(true);
		Rpc(RpcDo_ResetPayloadState_C);
	}

	// CLIENT -> route through PlayerController
	void AskLoadPayload(
		CLBR_EPayloadSlotType loadType,
		ResourceName dropPrefab,
		ResourceName consumeItemPrefab,
		ResourceName visualPrefabOverride,
		int dropLogic,
		vector spawnOffsetLS,
		vector spawnAnglesLS,
		float activationArmDistanceMeters = 0.0,
		int activationArmDelayMs = 0)
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!pc)
			return;

		m_RequestSeq++;
		pc.CLBR_LoadPayload(GetOwner(), m_RequestSeq, loadType, dropPrefab, consumeItemPrefab, visualPrefabOverride, dropLogic, spawnOffsetLS, spawnAnglesLS, activationArmDistanceMeters, activationArmDelayMs);
	}

	void AskLoadCassetteType(
		CLBR_EPayloadSlotType ammoType,
		ResourceName dropPrefab,
		ResourceName containerVisualPrefab,
		ResourceName consumeItemPrefab,
		ResourceName ammoVisualPrefab,
		int dropLogic,
		vector spawnOffsetLS,
		vector spawnAnglesLS,
		float activationArmDistanceMeters = 0.0,
		int activationArmDelayMs = 0)
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!pc)
			return;

		m_RequestSeq++;
		pc.CLBR_LoadCassetteType(GetOwner(), m_RequestSeq, ammoType, dropPrefab, containerVisualPrefab, consumeItemPrefab, ammoVisualPrefab, dropLogic, spawnOffsetLS, spawnAnglesLS, activationArmDistanceMeters, activationArmDelayMs);
	}

	// SERVER ONLY (normal/heavy)
	void CLBR_LoadPayload_Server(
		int playerId,
		CLBR_EPayloadSlotType loadType,
		ResourceName dropPrefab,
		ResourceName consumeItemPrefab,
		ResourceName visualPrefabOverride,
		int dropLogic,
		vector spawnOffsetLS,
		vector spawnAnglesLS,
		float activationArmDistanceMeters = 0.0,
		int activationArmDelayMs = 0)
	{
		if (!Replication.IsServer())
			return;

		// Validate type + block rules
		if (loadType == CLBR_EPayloadSlotType.HEAVY)
		{
			if (!CanLoadHeavy())
				return;
			if (m_Queue.IsTypeFull(CLBR_EPayloadSlotType.HEAVY))
				return;
		}
		else
		{
			if (!CanLoadNormalType(loadType))
				return;
			if (m_Queue.IsTypeFull(loadType))
				return;
		}

		PlayerManager pm = GetGame().GetPlayerManager();
		if (!pm) return;

		IEntity user = pm.GetPlayerControlledEntity(playerId);
		if (!user) return;

		if (!consumeItemPrefab.IsEmpty())
		{
			if (!CLBR_TryConsumeOneItemByPrefab(user, consumeItemPrefab))
				return;
		}

		// HELD ignores visual prefabs: we hold real dropPrefab entity
		bool bHeld = (dropLogic == CLBR_EDropLogic.HELD);

		ResourceName visualPrefab = visualPrefabOverride;
		if (!bHeld && visualPrefab.IsEmpty())
		{
			if (loadType == CLBR_EPayloadSlotType.HEAVY)
				visualPrefab = m_DefaultLoadedVisualPrefab_Heavy;
			else
				visualPrefab = m_DefaultLoadedVisualPrefab_Normal;
		}

		if (dropPrefab.IsEmpty())
			return;

		if (!bHeld && visualPrefab.IsEmpty())
			return;

		array<int> slotIndexes = {};
		array<RplId> entityIds = {};
		array<ResourceName> dropPrefabs = {};
		array<int> dropLogics = {};

		if (bHeld)
		{
			m_Queue.ResupplyServer_HeldEntity_ByType(
				dropPrefab, // held prefab
				1,
				loadType,
				spawnOffsetLS,
				spawnAnglesLS,
				activationArmDistanceMeters,
				activationArmDelayMs,
				slotIndexes,
				entityIds,
				dropPrefabs,
				dropLogics);
		}
		else
		{
			m_Queue.ResupplyServer_ByType(
				visualPrefab,
				dropPrefab,
				dropLogic,
				1,
				loadType,
				spawnOffsetLS,
				spawnAnglesLS,
				activationArmDistanceMeters,
				activationArmDelayMs,
				slotIndexes,
				entityIds,
				dropPrefabs,
				dropLogics);
		}

		if (entityIds.IsEmpty())
			return;

		Rpc(RpcDo_LoadPayload_C, entityIds, slotIndexes, dropPrefabs, dropLogics);
	}

	// SERVER ONLY: Cassette fill-all behavior
	void CLBR_LoadCassetteType_Server(
		int playerId,
		CLBR_EPayloadSlotType ammoType,
		CLBR_EPayloadSlotType contType,
		ResourceName dropPrefab,
		ResourceName containerVisualPrefab,
		ResourceName consumeItemPrefab,
		ResourceName ammoVisualPrefab,
		int dropLogic,
		vector spawnOffsetLS,
		vector spawnAnglesLS,
		float activationArmDistanceMeters = 0.0,
		int activationArmDelayMs = 0)
	{
		if (!Replication.IsServer())
			return;

		if (!CanLoadCassetteType())
			return;

		if (dropPrefab.IsEmpty() || containerVisualPrefab.IsEmpty() || consumeItemPrefab.IsEmpty() || ammoVisualPrefab.IsEmpty())
			return;

		int maxAmmo = m_Queue.MaxByType(ammoType);
		if (maxAmmo <= 0)
			return;

		int currentAmmo = m_Queue.CalculateAmountByType(ammoType);
		int freeAmmo = maxAmmo - currentAmmo;
		if (freeAmmo <= 0)
			return;

		PlayerManager pm = GetGame().GetPlayerManager();
		if (!pm) return;

		IEntity user = pm.GetPlayerControlledEntity(playerId);
		if (!user) return;

		if (!CLBR_TryConsumeOneItemByPrefab(user, consumeItemPrefab))
			return;

		array<int> slotIndexes = {};
		array<RplId> entityIds = {};
		array<ResourceName> dropPrefabsOut = {};
		array<int> dropLogicsOut = {};

		// ensure container exists (visual always)
		CLBR_PayloadInfo contInfo;
		int contIdx = m_Queue.FindFirstSlotIndexByType(contType, contInfo);
		if (contIdx >= 0 && contInfo && contInfo.slot)
		{
			if (!contInfo.slot.GetAttachedEntity())
			{
				Resource resCont = Resource.Load(containerVisualPrefab);
				if (!resCont.IsValid())
					return;

				IEntity contVis = GetGame().SpawnEntityPrefab(resCont);
				if (!contVis)
					return;

				CLBR_PayloadInfo loadedCont = m_Queue.LoadEntityIntoSlot(contIdx, contVis, string.Empty, CLBR_EDropLogic.SIMPLE, "0 0 0", "0 0 0");
				if (!loadedCont || !loadedCont.rplComponent)
				{
					SCR_EntityHelper.DeleteEntityAndChildren(contVis);
					return;
				}

				Physics phC = contVis.GetPhysics();
				if (phC)
					phC.ChangeSimulationState(SimulationState.NONE);

				slotIndexes.Insert(contIdx);
				entityIds.Insert(loadedCont.rplComponent.Id());
				dropPrefabsOut.Insert(string.Empty);
				dropLogicsOut.Insert(CLBR_EDropLogic.SIMPLE);
			}
		}

		bool bHeld = (dropLogic == CLBR_EDropLogic.HELD);

		if (bHeld)
		{
			// for HELD cassette: we hold real ammo entities in slots (dropPrefab is held prefab)
			m_Queue.ResupplyServer_HeldEntity_ByType(
				dropPrefab,
				freeAmmo,
				ammoType,
				spawnOffsetLS,
				spawnAnglesLS,
				activationArmDistanceMeters,
				activationArmDelayMs,
				slotIndexes,
				entityIds,
				dropPrefabsOut,
				dropLogicsOut);
		}
		else
		{
			m_Queue.ResupplyServer_ByType(
				ammoVisualPrefab,
				dropPrefab,
				dropLogic,
				freeAmmo,
				ammoType,
				spawnOffsetLS,
				spawnAnglesLS,
				activationArmDistanceMeters,
				activationArmDelayMs,
				slotIndexes,
				entityIds,
				dropPrefabsOut,
				dropLogicsOut);
		}

		if (entityIds.IsEmpty())
			return;

		Rpc(RpcDo_LoadPayload_C, entityIds, slotIndexes, dropPrefabsOut, dropLogicsOut);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_LoadPayload_C(array<RplId> entityIds, array<int> slotIndexes, array<ResourceName> dropPrefabs, array<int> dropLogics)
	{
		m_Queue.ResupplyClient(entityIds, slotIndexes, dropPrefabs, dropLogics);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_ResetPayloadState_C()
	{
		m_Queue.ResetAllPayloadState(false);
	}

	protected bool CLBR_TryConsumeOneItemByPrefab(IEntity user, ResourceName prefabToConsume)
	{
		InventoryStorageManagerComponent inv = InventoryStorageManagerComponent.Cast(user.FindComponent(InventoryStorageManagerComponent));
		if (!inv) return false;

		ref array<IEntity> items = {};
		inv.GetItems(items);

		foreach (IEntity it : items)
		{
			if (!it) continue;

			if (it.GetPrefabData() && it.GetPrefabData().GetPrefabName() == prefabToConsume)
			{
				SCR_EntityHelper.DeleteEntityAndChildren(it);
				return true;
			}
		}
		return false;
	}

	// ---------- Replication Save/Load ----------
	override protected bool RplSave(ScriptBitWriter writer)
	{
		foreach (CLBR_PayloadInfo it : m_Queue.GetInfo())
		{
			IEntity attached = it.slot.GetAttachedEntity();
			if (attached && it.rplComponent)
				writer.WriteRplId(it.rplComponent.Id());
			else
				writer.WriteRplId(RplId.Invalid());

			writer.WriteString(it.dropPrefab);
			writer.WriteInt(it.dropLogic);

			writer.WriteFloat(it.spawnOffsetLS[0]);
			writer.WriteFloat(it.spawnOffsetLS[1]);
			writer.WriteFloat(it.spawnOffsetLS[2]);

			writer.WriteFloat(it.spawnAnglesLS[0]);
			writer.WriteFloat(it.spawnAnglesLS[1]);
			writer.WriteFloat(it.spawnAnglesLS[2]);

			writer.WriteFloat(it.activationArmDistanceMeters);
			writer.WriteInt(it.activationArmDelayMs);
		}
		return true;
	}

	override protected bool RplLoad(ScriptBitReader reader)
	{
		RplId id;
		string drop;
		int logic;

		float ox, oy, oz;
		float ax, ay, az;
		float armDistanceMeters;
		int armDelayMs;

		if (m_Queue.GetSize() == 0) { CreateSlotsQueue(); }

		array<ref CLBR_PayloadInfo> list = m_Queue.GetInfo();
		int count = list.Count();
		Print("[CLBR] RplLoad slots=" + count);

		for (int i = 0; i < count; i++)
		{
			reader.ReadRplId(id);
			reader.ReadString(drop);
			reader.ReadInt(logic);

			reader.ReadFloat(ox); reader.ReadFloat(oy); reader.ReadFloat(oz);
			reader.ReadFloat(ax); reader.ReadFloat(ay); reader.ReadFloat(az);
			reader.ReadFloat(armDistanceMeters);
			reader.ReadInt(armDelayMs);

			m_Queue.ClearInfoAt(i);

			if (!id.IsValid())
				continue;

			m_Queue.LoadExistingIntoSlot(i, id, drop, logic, Vector(ox, oy, oz), Vector(ax, ay, az));

			CLBR_PayloadInfo loadedInfo = m_Queue.GetAt(i);
			if (loadedInfo)
			{
				loadedInfo.activationArmDistanceMeters = armDistanceMeters;
				loadedInfo.activationArmDelayMs = armDelayMs;
			}
		}
		return true;
	}
}
