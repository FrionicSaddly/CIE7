class CLBR_ReloadNormalTypeActionBase : ScriptedUserAction
{
	[Attribute("", UIWidgets.ResourceNamePicker, desc: "Drop prefab (or HELD prefab if dropLogic=HELD).", params: "et", category: "Payload")]
	protected ResourceName m_DropPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, desc: "Inventory item prefab to consume.", params: "et", category: "Payload")]
	protected ResourceName m_ConsumeItemPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, desc: "Visual prefab override (optional; ignored for HELD).", params: "et", category: "Payload")]
	protected ResourceName m_LoadedVisualPrefab;

	[Attribute("0", desc: "Drop logic: 0=SIMPLE, 1=ACTIVATE, 2=HELD", category: "Payload")]
	protected int m_iDropLogic;

	[Attribute("0 0 0", desc: "Spawn offset LOCAL: X=right Y=up Z=forward", category: "Payload")]
	protected vector m_vSpawnOffsetLS;

	[Attribute("0 0 0", desc: "Spawn rotation LOCAL degrees: pitch yaw roll", category: "Payload")]
	protected vector m_vSpawnAnglesLS;

	[Attribute("0.0", desc: "Arm after traveled distance in meters. 0 = logic default.", category: "Payload")]
	protected float m_fActivationArmDistanceMeters;

	[Attribute("0", desc: "Arm after max delay in ms. 0 = logic default.", category: "Payload")]
	protected int m_iActivationArmDelayMs;

	protected CLBR_PayloadMagazineComponent m_Mag;

	protected CLBR_EPayloadSlotType CLBR_GetNormalType() { return CLBR_EPayloadSlotType.NORMAL; }

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Mag = CLBR_PayloadMagazineComponent.Cast(pOwnerEntity.FindComponent(CLBR_PayloadMagazineComponent));
	}

	override bool CanBeShownScript(IEntity user)
	{
		if (!m_Mag) return false;
		if (m_DropPrefab.IsEmpty()) return false;

		CLBR_EPayloadSlotType t = CLBR_GetNormalType();

		if (!m_Mag.CanLoadNormalType(t))
			return false;

		if (m_Mag.IsNormalTypeFull(t))
			return false;

		if (!m_ConsumeItemPrefab.IsEmpty())
		{
			InventoryStorageManagerComponent inv = InventoryStorageManagerComponent.Cast(user.FindComponent(InventoryStorageManagerComponent));
			if (!inv) return false;

			ref array<IEntity> items = {};
			inv.GetItems(items);

			bool found;
			foreach (IEntity it : items)
			{
				if (it && it.GetPrefabData() && it.GetPrefabData().GetPrefabName() == m_ConsumeItemPrefab)
				{
					found = true;
					break;
				}
			}
			if (!found) return false;
		}

		return true;
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!m_Mag) return;

		m_Mag.AskLoadPayload(
			CLBR_GetNormalType(),
			m_DropPrefab,
			m_ConsumeItemPrefab,
			m_LoadedVisualPrefab,
			m_iDropLogic,
			m_vSpawnOffsetLS,
			m_vSpawnAnglesLS,
			m_fActivationArmDistanceMeters,
			m_iActivationArmDelayMs);
	}
}

class CLBR_ReloadPayloadAction : CLBR_ReloadNormalTypeActionBase
{
	override protected CLBR_EPayloadSlotType CLBR_GetNormalType() { return CLBR_EPayloadSlotType.NORMAL; }
}
class CLBR_ReloadPayloadBAction : CLBR_ReloadNormalTypeActionBase
{
	override protected CLBR_EPayloadSlotType CLBR_GetNormalType() { return CLBR_EPayloadSlotType.NORMAL_B; }
}
class CLBR_ReloadPayloadCAction : CLBR_ReloadNormalTypeActionBase
{
	override protected CLBR_EPayloadSlotType CLBR_GetNormalType() { return CLBR_EPayloadSlotType.NORMAL_C; }
}
class CLBR_ReloadPayloadDAction : CLBR_ReloadNormalTypeActionBase
{
	override protected CLBR_EPayloadSlotType CLBR_GetNormalType() { return CLBR_EPayloadSlotType.NORMAL_D; }
}

class CLBR_ReloadHeavyPayloadAction : ScriptedUserAction
{
	[Attribute("", UIWidgets.ResourceNamePicker, desc: "Drop prefab (or HELD prefab if dropLogic=HELD).", params: "et", category: "Payload")]
	protected ResourceName m_DropPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, desc: "Inventory item prefab to consume (HEAVY).", params: "et", category: "Payload")]
	protected ResourceName m_ConsumeItemPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, desc: "Visual prefab override (optional; ignored for HELD).", params: "et", category: "Payload")]
	protected ResourceName m_LoadedVisualPrefab;

	[Attribute("0", desc: "Drop logic: 0=SIMPLE, 1=ACTIVATE, 2=HELD", category: "Payload")]
	protected int m_iDropLogic;

	[Attribute("0 0 0", desc: "Spawn offset LOCAL", category: "Payload")]
	protected vector m_vSpawnOffsetLS;

	[Attribute("0 0 0", desc: "Spawn rotation LOCAL degrees", category: "Payload")]
	protected vector m_vSpawnAnglesLS;

	[Attribute("0.0", desc: "Arm after traveled distance in meters. 0 = logic default.", category: "Payload")]
	protected float m_fActivationArmDistanceMeters;

	[Attribute("0", desc: "Arm after max delay in ms. 0 = logic default.", category: "Payload")]
	protected int m_iActivationArmDelayMs;

	protected CLBR_PayloadMagazineComponent m_Mag;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Mag = CLBR_PayloadMagazineComponent.Cast(pOwnerEntity.FindComponent(CLBR_PayloadMagazineComponent));
	}

	override bool CanBeShownScript(IEntity user)
	{
		if (!m_Mag) return false;
		if (m_DropPrefab.IsEmpty()) return false;

		if (!m_Mag.CanLoadHeavy())
			return false;

		if (m_Mag.GetQueue().IsTypeFull(CLBR_EPayloadSlotType.HEAVY))
			return false;

		if (!m_ConsumeItemPrefab.IsEmpty())
		{
			InventoryStorageManagerComponent inv = InventoryStorageManagerComponent.Cast(user.FindComponent(InventoryStorageManagerComponent));
			if (!inv) return false;

			ref array<IEntity> items = {};
			inv.GetItems(items);

			bool found;
			foreach (IEntity it : items)
			{
				if (it && it.GetPrefabData() && it.GetPrefabData().GetPrefabName() == m_ConsumeItemPrefab)
				{
					found = true;
					break;
				}
			}
			if (!found) return false;
		}

		return true;
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!m_Mag) return;

		m_Mag.AskLoadPayload(
			CLBR_EPayloadSlotType.HEAVY,
			m_DropPrefab,
			m_ConsumeItemPrefab,
			m_LoadedVisualPrefab,
			m_iDropLogic,
			m_vSpawnOffsetLS,
			m_vSpawnAnglesLS,
			m_fActivationArmDistanceMeters,
			m_iActivationArmDelayMs);
	}
}

class CLBR_ReloadCassetteTypeActionBase : ScriptedUserAction
{
	[Attribute("", UIWidgets.ResourceNamePicker, desc: "1) Drop prefab (or HELD prefab if dropLogic=HELD).", params: "et", category: "Cassette")]
	protected ResourceName m_DropPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, desc: "2) Container visual prefab.", params: "et", category: "Cassette")]
	protected ResourceName m_ContainerVisualPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, desc: "3) Inventory item prefab to consume.", params: "et", category: "Cassette")]
	protected ResourceName m_ConsumeItemPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, desc: "4) Ammo visual prefab (ignored for HELD).", params: "et", category: "Cassette")]
	protected ResourceName m_AmmoVisualPrefab;

	[Attribute("0", desc: "Drop logic: 0=SIMPLE, 1=ACTIVATE, 2=HELD", category: "Cassette")]
	protected int m_iDropLogic;

	[Attribute("0 0 0", desc: "Spawn offset LOCAL", category: "Cassette")]
	protected vector m_vSpawnOffsetLS;

	[Attribute("0 0 0", desc: "Spawn rotation LOCAL degrees", category: "Cassette")]
	protected vector m_vSpawnAnglesLS;

	[Attribute("0.0", desc: "Arm after traveled distance in meters. 0 = logic default.", category: "Cassette")]
	protected float m_fActivationArmDistanceMeters;

	[Attribute("0", desc: "Arm after max delay in ms. 0 = logic default.", category: "Cassette")]
	protected int m_iActivationArmDelayMs;

	protected CLBR_PayloadMagazineComponent m_Mag;

	protected CLBR_EPayloadSlotType CLBR_GetAmmoType() { return CLBR_EPayloadSlotType.CASS_A_AMMO; }

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Mag = CLBR_PayloadMagazineComponent.Cast(pOwnerEntity.FindComponent(CLBR_PayloadMagazineComponent));
	}

	override bool CanBeShownScript(IEntity user)
	{
		if (!m_Mag) return false;

		if (m_DropPrefab.IsEmpty()) return false;
		if (m_ContainerVisualPrefab.IsEmpty()) return false;
		if (m_ConsumeItemPrefab.IsEmpty()) return false;
		if (m_AmmoVisualPrefab.IsEmpty() && m_iDropLogic != CLBR_EDropLogic.HELD) return false;

		if (!m_Mag.CanLoadCassetteType())
			return false;

		CLBR_EPayloadSlotType ammoType = CLBR_GetAmmoType();
		int maxAmmo = m_Mag.GetQueue().MaxByType(ammoType);
		if (maxAmmo <= 0) return false;

		int currentAmmo = m_Mag.GetQueue().CalculateAmountByType(ammoType);
		if (currentAmmo >= maxAmmo)
			return false;

		InventoryStorageManagerComponent inv = InventoryStorageManagerComponent.Cast(user.FindComponent(InventoryStorageManagerComponent));
		if (!inv) return false;

		ref array<IEntity> items = {};
		inv.GetItems(items);

		bool found;
		foreach (IEntity it : items)
		{
			if (it && it.GetPrefabData() && it.GetPrefabData().GetPrefabName() == m_ConsumeItemPrefab)
			{
				found = true;
				break;
			}
		}
		if (!found) return false;

		return true;
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!m_Mag) return;

		m_Mag.AskLoadCassetteType(
			CLBR_GetAmmoType(),
			m_DropPrefab,
			m_ContainerVisualPrefab,
			m_ConsumeItemPrefab,
			m_AmmoVisualPrefab,
			m_iDropLogic,
			m_vSpawnOffsetLS,
			m_vSpawnAnglesLS,
			m_fActivationArmDistanceMeters,
			m_iActivationArmDelayMs);
	}
}

class CLBR_ReloadCassetteAAction : CLBR_ReloadCassetteTypeActionBase
{
	override protected CLBR_EPayloadSlotType CLBR_GetAmmoType() { return CLBR_EPayloadSlotType.CASS_A_AMMO; }
}
class CLBR_ReloadCassetteBAction : CLBR_ReloadCassetteTypeActionBase
{
	override protected CLBR_EPayloadSlotType CLBR_GetAmmoType() { return CLBR_EPayloadSlotType.CASS_B_AMMO; }
}
class CLBR_ReloadCassetteCAction : CLBR_ReloadCassetteTypeActionBase
{
	override protected CLBR_EPayloadSlotType CLBR_GetAmmoType() { return CLBR_EPayloadSlotType.CASS_C_AMMO; }
}
class CLBR_ReloadCassetteDAction : CLBR_ReloadCassetteTypeActionBase
{
	override protected CLBR_EPayloadSlotType CLBR_GetAmmoType() { return CLBR_EPayloadSlotType.CASS_D_AMMO; }
}
