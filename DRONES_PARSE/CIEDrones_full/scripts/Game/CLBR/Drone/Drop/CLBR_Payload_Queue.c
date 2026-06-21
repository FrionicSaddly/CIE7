class CLBR_PayloadInfo : Managed
{
	ref EntitySlotInfo slot;

	// What is actually attached into slot (visual OR held real entity)
	IEntity loadedEntity;
	RplComponent rplComponent;

	// Used only for SIMPLE/ACTIVATE (spawn-on-drop)
	ResourceName dropPrefab;

	int dropLogic = CLBR_EDropLogic.SIMPLE;
	CLBR_EPayloadSlotType slotType;

	// Spawn tweak (LOCAL relative to slot dummy / current entity basis)
	vector spawnOffsetLS = "0 0 0";
	vector spawnAnglesLS = "0 0 0";

	// Delayed activation tuning (0 = logic default)
	float activationArmDistanceMeters = 0.0;
	int activationArmDelayMs = 0;
}

class CLBR_PayloadQueue : Managed
{
	protected ref array<ref CLBR_PayloadInfo> m_aInfo = {};

	int GetSize() { return m_aInfo.Count(); }
	array<ref CLBR_PayloadInfo> GetInfo() { return m_aInfo; }

	protected void CLBR_ClearInfo(CLBR_PayloadInfo it)
	{
		if (!it)
			return;

		it.loadedEntity = null;
		it.rplComponent = null;
		it.dropPrefab = string.Empty;
		it.dropLogic = CLBR_EDropLogic.SIMPLE;
		it.spawnOffsetLS = "0 0 0";
		it.spawnAnglesLS = "0 0 0";
		it.activationArmDistanceMeters = 0.0;
		it.activationArmDelayMs = 0;
	}

	void ClearInfoAt(int index)
	{
		if (!m_aInfo.IsIndexValid(index))
			return;

		CLBR_ClearInfo(m_aInfo[index]);
	}

	void ClearInfoRef(CLBR_PayloadInfo info)
	{
		CLBR_ClearInfo(info);
	}

	bool HasAnyPayloadLoaded()
	{
		foreach (CLBR_PayloadInfo it : m_aInfo)
		{
			if (it && it.slot && it.slot.GetAttachedEntity())
				return true;
		}

		return false;
	}

	void ResetAllPayloadState(bool deleteAttachedEntities = false)
	{
		foreach (CLBR_PayloadInfo it : m_aInfo)
		{
			if (!it)
				continue;

			if (deleteAttachedEntities && it.slot)
			{
				IEntity attached = it.slot.GetAttachedEntity();
				if (attached)
				{
					it.slot.DetachEntity();

					SCR_EntityHelper.DeleteEntityAndChildren(attached);
				}
			}

			CLBR_ClearInfo(it);
		}
	}

	// ---------- Type helpers ----------
	int MaxByType(CLBR_EPayloadSlotType t)
	{
		int m;
		foreach (CLBR_PayloadInfo it : m_aInfo)
		{
			if (it.slotType == t)
				m++;
		}
		return m;
	}

	int CalculateAmountByType(CLBR_EPayloadSlotType t)
	{
		int count;
		foreach (CLBR_PayloadInfo it : m_aInfo)
		{
			if (it.slotType != t)
				continue;

			if (it.slot && it.slot.GetAttachedEntity())
				count++;
		}
		return count;
	}

	bool IsTypeEmpty(CLBR_EPayloadSlotType t) { return CalculateAmountByType(t) == 0; }
	bool IsTypeFull(CLBR_EPayloadSlotType t)  { return CalculateAmountByType(t) == MaxByType(t); }

	// ---------- Next item ----------
	int GetNextByType(CLBR_EPayloadSlotType t, out CLBR_PayloadInfo info)
	{
		foreach (int i, CLBR_PayloadInfo it : m_aInfo)
		{
			if (it.slotType != t)
				continue;

			if (it.slot && it.slot.GetAttachedEntity())
			{
				info = it;
				return i;
			}
		}
		return -1;
	}

	int FindFirstSlotIndexByType(CLBR_EPayloadSlotType t, out CLBR_PayloadInfo info)
	{
		foreach (int i, CLBR_PayloadInfo it : m_aInfo)
		{
			if (it.slotType != t)
				continue;

			info = it;
			return i;
		}
		return -1;
	}

	CLBR_PayloadInfo GetAt(int index)
	{
		if (!m_aInfo.IsIndexValid(index))
			return null;

		CLBR_PayloadInfo it = m_aInfo[index];
		if (!it || !it.slot || !it.slot.GetAttachedEntity())
			return null;

		return it;
	}

	// Attach some entity into slot and store params
	CLBR_PayloadInfo LoadEntityIntoSlot(
		int index,
		IEntity ent,
		ResourceName dropPrefab,
		int dropLogic,
		vector spawnOffsetLS,
		vector spawnAnglesLS,
		float activationArmDistanceMeters = 0.0,
		int activationArmDelayMs = 0)
	{
		if (!ent) return null;
		if (!m_aInfo.IsIndexValid(index)) return null;

		CLBR_PayloadInfo it = m_aInfo[index];

		it.slot.AttachEntity(ent);

		it.loadedEntity = ent;
		it.rplComponent = RplComponent.Cast(ent.FindComponent(RplComponent));
		it.dropPrefab = dropPrefab;
		it.dropLogic = dropLogic;

		it.spawnOffsetLS = spawnOffsetLS;
		it.spawnAnglesLS = spawnAnglesLS;
		it.activationArmDistanceMeters = activationArmDistanceMeters;
		it.activationArmDelayMs = activationArmDelayMs;

		return it;
	}

	int InitSlots(array<EntitySlotInfo> slots)
	{
		m_aInfo.Clear();

		int numActive;
		foreach (EntitySlotInfo slot : slots)
		{
			if (!slot.IsEnabled())
				continue;

			CLBR_PayloadInfo info = new CLBR_PayloadInfo();

			if (slot.IsInherited(CLBR_PayloadSlotInfo_Normal))
				info.slotType = CLBR_EPayloadSlotType.NORMAL;
			else if (slot.IsInherited(CLBR_PayloadSlotInfo_NormalB))
				info.slotType = CLBR_EPayloadSlotType.NORMAL_B;
			else if (slot.IsInherited(CLBR_PayloadSlotInfo_NormalC))
				info.slotType = CLBR_EPayloadSlotType.NORMAL_C;
			else if (slot.IsInherited(CLBR_PayloadSlotInfo_NormalD))
				info.slotType = CLBR_EPayloadSlotType.NORMAL_D;

			else if (slot.IsInherited(CLBR_PayloadSlotInfo_Heavy))
				info.slotType = CLBR_EPayloadSlotType.HEAVY;

			else if (slot.IsInherited(CLBR_PayloadSlotInfo_CassA_Ammo))
				info.slotType = CLBR_EPayloadSlotType.CASS_A_AMMO;
			else if (slot.IsInherited(CLBR_PayloadSlotInfo_CassA_Cont))
				info.slotType = CLBR_EPayloadSlotType.CASS_A_CONT;

			else if (slot.IsInherited(CLBR_PayloadSlotInfo_CassB_Ammo))
				info.slotType = CLBR_EPayloadSlotType.CASS_B_AMMO;
			else if (slot.IsInherited(CLBR_PayloadSlotInfo_CassB_Cont))
				info.slotType = CLBR_EPayloadSlotType.CASS_B_CONT;

			else if (slot.IsInherited(CLBR_PayloadSlotInfo_CassC_Ammo))
				info.slotType = CLBR_EPayloadSlotType.CASS_C_AMMO;
			else if (slot.IsInherited(CLBR_PayloadSlotInfo_CassC_Cont))
				info.slotType = CLBR_EPayloadSlotType.CASS_C_CONT;

			else if (slot.IsInherited(CLBR_PayloadSlotInfo_CassD_Ammo))
				info.slotType = CLBR_EPayloadSlotType.CASS_D_AMMO;
			else if (slot.IsInherited(CLBR_PayloadSlotInfo_CassD_Cont))
				info.slotType = CLBR_EPayloadSlotType.CASS_D_CONT;

			else
				continue;

			numActive++;

			info.slot = slot;
			info.loadedEntity = null;
			info.rplComponent = null;
			info.dropPrefab = string.Empty;
			info.dropLogic = CLBR_EDropLogic.SIMPLE;
			info.spawnOffsetLS = "0 0 0";
			info.spawnAnglesLS = "0 0 0";
			info.activationArmDistanceMeters = 0.0;
			info.activationArmDelayMs = 0;

			m_aInfo.Insert(info);
		}

		return numActive;
	}

	// ---------- Free slots by type ----------
	protected void GetAvailableSlotsByType(out array<int> outSlots, int howMany, CLBR_EPayloadSlotType t)
	{
		int count;
		foreach (int i, CLBR_PayloadInfo it : m_aInfo)
		{
			if (it.slotType != t)
				continue;

			if (!it.slot.GetAttachedEntity())
			{
				outSlots.Insert(i);
				count++;
				if (count >= howMany)
					break;
			}
		}
	}

	// ========= SERVER: old behavior (visual in slot, spawn-on-drop) =========
	void ResupplyServer_ByType(
		ResourceName visualPrefab,
		ResourceName dropPrefab,
		int dropLogic,
		int count,
		CLBR_EPayloadSlotType slotType,
		vector spawnOffsetLS,
		vector spawnAnglesLS,
		float activationArmDistanceMeters,
		int activationArmDelayMs,
		out array<int> slotIndexes,
		out array<RplId> entityIds,
		out array<ResourceName> dropPrefabsOut,
		out array<int> dropLogicsOut)
	{
		Resource res = Resource.Load(visualPrefab);
		if (!res.IsValid())
			return;

		array<int> freeSlots = {};
		freeSlots.Reserve(count);
		GetAvailableSlotsByType(freeSlots, count, slotType);

		foreach (int slotIndex : freeSlots)
		{
			IEntity vis = GetGame().SpawnEntityPrefab(res);
			if (!vis)
				continue;

			CLBR_PayloadInfo it = LoadEntityIntoSlot(slotIndex, vis, dropPrefab, dropLogic, spawnOffsetLS, spawnAnglesLS, activationArmDistanceMeters, activationArmDelayMs);
			if (!it)
			{
				SCR_EntityHelper.DeleteEntityAndChildren(vis);
				continue;
			}

			if (!it.rplComponent)
			{
				SCR_EntityHelper.DeleteEntityAndChildren(vis);
				continue;
			}

			Physics ph = vis.GetPhysics();
			if (ph)
				ph.ChangeSimulationState(SimulationState.NONE);

			slotIndexes.Insert(slotIndex);
			entityIds.Insert(it.rplComponent.Id());
			dropPrefabsOut.Insert(dropPrefab);
			dropLogicsOut.Insert(dropLogic);
		}
	}

	// ========= SERVER: NEW behavior (HELD real entity in slot) =========
	void ResupplyServer_HeldEntity_ByType(
		ResourceName heldPrefab, // this is the real entity that will be dropped
		int count,
		CLBR_EPayloadSlotType slotType,
		vector spawnOffsetLS,
		vector spawnAnglesLS,
		float activationArmDistanceMeters,
		int activationArmDelayMs,
		out array<int> slotIndexes,
		out array<RplId> entityIds,
		out array<ResourceName> dropPrefabsOut,
		out array<int> dropLogicsOut)
	{
		Resource res = Resource.Load(heldPrefab);
		if (!res.IsValid())
			return;

		array<int> freeSlots = {};
		freeSlots.Reserve(count);
		GetAvailableSlotsByType(freeSlots, count, slotType);

		foreach (int slotIndex : freeSlots)
		{
			IEntity ent = GetGame().SpawnEntityPrefab(res);
			if (!ent)
				continue;

			CLBR_PayloadInfo it = LoadEntityIntoSlot(slotIndex, ent, string.Empty, CLBR_EDropLogic.HELD, spawnOffsetLS, spawnAnglesLS, activationArmDistanceMeters, activationArmDelayMs);
			if (!it)
			{
				SCR_EntityHelper.DeleteEntityAndChildren(ent);
				continue;
			}

			if (!it.rplComponent)
			{
				SCR_EntityHelper.DeleteEntityAndChildren(ent);
				continue;
			}

			Physics ph = ent.GetPhysics();
			if (ph)
				ph.ChangeSimulationState(SimulationState.NONE); // WCS-style hold

			slotIndexes.Insert(slotIndex);
			entityIds.Insert(it.rplComponent.Id());
			dropPrefabsOut.Insert(string.Empty);
			dropLogicsOut.Insert(CLBR_EDropLogic.HELD);
		}
	}

	// ========= CLIENT: attach replicated entities by RplId =========
	void ResupplyClient(array<RplId> entityIds, array<int> slotIndexes, array<ResourceName> dropPrefabsIn, array<int> dropLogicsIn)
	{
		int n = entityIds.Count();
		if (slotIndexes.Count() < n) n = slotIndexes.Count();
		if (dropPrefabsIn.Count() < n) n = dropPrefabsIn.Count();
		if (dropLogicsIn.Count() < n) n = dropLogicsIn.Count();

		for (int i = 0; i < n; i++)
		{
			RplComponent rpl = RplComponent.Cast(Replication.FindItem(entityIds[i]));
			if (!rpl) continue;

			IEntity ent = rpl.GetEntity();
			if (!ent) continue;

			// offsets/angles not needed client-side for spawning; they are replicated in RplLoad anyway
			LoadEntityIntoSlot(slotIndexes[i], ent, dropPrefabsIn[i], dropLogicsIn[i], "0 0 0", "0 0 0", 0.0, 0);
		}
	}

	void LoadExistingIntoSlot(int index, RplId entId, ResourceName dropPrefab, int dropLogic, vector spawnOffsetLS, vector spawnAnglesLS)
	{
		RplComponent rpl = RplComponent.Cast(Replication.FindItem(entId));
		if (!rpl) return;

		IEntity ent = rpl.GetEntity();
		if (!ent) return;

		LoadEntityIntoSlot(index, ent, dropPrefab, dropLogic, spawnOffsetLS, spawnAnglesLS, 0.0, 0);
	}

	bool HasAnyCassetteLoaded()
	{
		foreach (CLBR_PayloadInfo it : m_aInfo)
		{
			bool isCass =
				(it.slotType == CLBR_EPayloadSlotType.CASS_A_AMMO) || (it.slotType == CLBR_EPayloadSlotType.CASS_A_CONT) ||
				(it.slotType == CLBR_EPayloadSlotType.CASS_B_AMMO) || (it.slotType == CLBR_EPayloadSlotType.CASS_B_CONT) ||
				(it.slotType == CLBR_EPayloadSlotType.CASS_C_AMMO) || (it.slotType == CLBR_EPayloadSlotType.CASS_C_CONT) ||
				(it.slotType == CLBR_EPayloadSlotType.CASS_D_AMMO) || (it.slotType == CLBR_EPayloadSlotType.CASS_D_CONT);

			if (!isCass)
				continue;

			if (it.slot && it.slot.GetAttachedEntity())
				return true;
		}
		return false;
	}
}
