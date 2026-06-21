enum CIE7_DC_ETakeResult
{
	OK,
	NO_STATION,
	NO_ITEM,
	NO_PLAYER,
	RANK_TOO_LOW,
	FACTION_BLOCKED,
	ON_COOLDOWN,
	NO_STOCK,
	NO_INVENTORY,
	NO_SPACE,
	SPAWN_FAILED,
}

[ComponentEditorProps(category: "CIE7 Drone Control", description: "Drone arsenal station logic")]
class CIE7_DC_DroneArsenalComponentClass : ScriptComponentClass
{
}

class CIE7_DC_DroneArsenalComponent : ScriptComponent
{
	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Drone catalog config (.conf)", "conf")]
	protected ResourceName m_sCatalogResource;

	[Attribute("", UIWidgets.EditBox, "Override catalog id")]
	protected string m_sCatalogIdOverride;

	[Attribute("0", UIWidgets.CheckBox, "Reset stock when game mode restarts")]
	protected bool m_bResetStockOnRestart;

	[Attribute("1", UIWidgets.CheckBox, "Log take events")]
	protected bool m_bAdminLogTakes;

	protected ref CIE7_DC_DroneCatalogConfig m_Catalog;
	protected ref map<string, int> m_mStock = new map<string, int>();
	protected ref map<string, int> m_mReplenishAt = new map<string, int>();

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (!Replication.IsServer())
			return;
		LoadCatalog();
		InitStock();
		GetGame().GetCallqueue().CallLater(TickReplenish, 1000, true);
	}

	protected void LoadCatalog()
	{
		if (m_sCatalogResource.IsEmpty())
			return;
		Resource res = Resource.Load(m_sCatalogResource);
		if (res && res.IsValid())
			m_Catalog = CIE7_DC_DroneCatalogConfig.Cast(BaseContainerTools.CreateInstanceFromContainer(res.GetResource().ToBaseContainer()));
	}

	protected void InitStock()
	{
		if (!m_Catalog || !m_Catalog.m_aItems)
			return;
		foreach (CIE7_DC_DroneItemConfig item : m_Catalog.m_aItems)
		{
			if (item && item.m_iStockCount > 0)
				m_mStock.Set(item.GetCooldownId(), item.m_iStockCount);
		}
	}

	CIE7_DC_DroneCatalogConfig GetCatalog()
	{
		return m_Catalog;
	}

	string GetCatalogId()
	{
		if (!m_sCatalogIdOverride.IsEmpty())
			return m_sCatalogIdOverride;
		if (m_Catalog)
			return m_Catalog.m_sCatalogId;
		return "<no-catalog>";
	}

	int GetStockFor(string itemKey)
	{
		int v;
		if (m_mStock.Find(itemKey, v))
			return v;
		return -1;
	}

	bool ConsumeStock(CIE7_DC_DroneItemConfig item)
	{
		if (!item || item.m_iStockCount <= 0)
			return true;
		string key = item.GetCooldownId();
		int current = GetStockFor(key);
		if (current <= 0)
			return false;
		m_mStock.Set(key, current - 1);
		if (item.m_iStockReplenishSec > 0 && !m_mReplenishAt.Contains(key))
			m_mReplenishAt.Set(key, System.GetUnixTime() + item.m_iStockReplenishSec);
		return true;
	}

	protected void TickReplenish()
	{
		if (m_mReplenishAt.IsEmpty() || !m_Catalog || !m_Catalog.m_aItems)
			return;
		int now = System.GetUnixTime();
		array<string> done = {};
		foreach (string key, int nextAt : m_mReplenishAt)
		{
			if (now < nextAt)
				continue;
			CIE7_DC_DroneItemConfig item = FindItemByKey(key);
			if (!item)
			{
				done.Insert(key);
				continue;
			}
			int current = GetStockFor(key);
			if (current < item.m_iStockCount)
				m_mStock.Set(key, current + 1);
			if (GetStockFor(key) < item.m_iStockCount && item.m_iStockReplenishSec > 0)
				m_mReplenishAt.Set(key, now + item.m_iStockReplenishSec);
			else
				done.Insert(key);
		}
		foreach (string key : done)
			m_mReplenishAt.Remove(key);
	}

	CIE7_DC_DroneItemConfig FindItemByKey(string key)
	{
		if (!m_Catalog || !m_Catalog.m_aItems)
			return null;
		foreach (CIE7_DC_DroneItemConfig item : m_Catalog.m_aItems)
		{
			if (item && item.GetCooldownId() == key)
				return item;
		}
		return null;
	}

	CIE7_DC_DroneItemConfig FindItemByIndex(int index)
	{
		if (!m_Catalog || !m_Catalog.m_aItems || index < 0 || index >= m_Catalog.m_aItems.Count())
			return null;
		return m_Catalog.m_aItems[index];
	}

	bool LogTakesToAdmin()
	{
		return m_bAdminLogTakes;
	}

	RplComponent GetRplComponent()
	{
		IEntity owner = GetOwner();
		if (!owner)
			return null;
		return RplComponent.Cast(owner.FindComponent(RplComponent));
	}

	void ClientRequestTake(int itemIndex)
	{
		PlayerController pc = GetGame().GetPlayerController();
		if (pc)
			Rpc(RpcAsk_Take, itemIndex, pc.GetPlayerId());
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_Take(int itemIndex, int playerId)
	{
		CIE7_DC_ETakeResult result = TryTake(itemIndex, playerId);
		SCR_PlayerController target = SCR_PlayerController.DC_GetByPlayerId(playerId);
		RplComponent rpl = GetRplComponent();
		if (target && rpl)
			target.DC_RouteTakeResult(rpl.Id(), itemIndex, result);
	}

	void HandleTakeResultClient(int itemIndex, int result)
	{
		CIE7_DC_ArsenalMenuUI menu = CIE7_DC_ArsenalMenuUI.GetActiveFor(this);
		if (menu)
			menu.OnTakeResult(itemIndex, result);
	}

	CIE7_DC_ETakeResult TryTake(int itemIndex, int playerId)
	{
		if (!Replication.IsServer())
			return CIE7_DC_ETakeResult.NO_STATION;
		PlayerManager pm = GetGame().GetPlayerManager();
		if (!pm)
			return CIE7_DC_ETakeResult.NO_PLAYER;
		IEntity user = pm.GetPlayerControlledEntity(playerId);
		if (!user)
			return CIE7_DC_ETakeResult.NO_PLAYER;
		CIE7_DC_DroneItemConfig item = FindItemByIndex(itemIndex);
		if (!item || item.m_sPrefab.IsEmpty())
			return CIE7_DC_ETakeResult.NO_ITEM;
		SCR_PlayerController pc = SCR_PlayerController.DC_GetByPlayerId(playerId);
		if (pc && pc.DC_IsOnCooldown(item.GetCooldownId()))
			return CIE7_DC_ETakeResult.ON_COOLDOWN;
		if (item.m_iStockCount > 0 && GetStockFor(item.GetCooldownId()) <= 0)
			return CIE7_DC_ETakeResult.NO_STOCK;
		SCR_InventoryStorageManagerComponent inv = SCR_InventoryStorageManagerComponent.Cast(user.FindComponent(SCR_InventoryStorageManagerComponent));
		if (!inv)
			return CIE7_DC_ETakeResult.NO_INVENTORY;
		if (!inv.CanInsertResource(item.m_sPrefab))
			return CIE7_DC_ETakeResult.NO_SPACE;
		if (!inv.TrySpawnPrefabToStorage(item.m_sPrefab))
			return CIE7_DC_ETakeResult.SPAWN_FAILED;
		if (pc && item.m_iCooldownSeconds > 0)
			pc.DC_SetCooldown(item.GetCooldownId(), item.m_iCooldownSeconds);
		ConsumeStock(item);
		CIE7_DC_CooldownManager mgr = CIE7_DC_CooldownManager.GetInstance();
		if (mgr && item.m_iCooldownSeconds > 0)
			mgr.NotifyCooldownSet(playerId, item.GetCooldownId(), item.m_iCooldownSeconds);
		if (LogTakesToAdmin())
			CIE7_DC_AdminLog.LogTake(playerId, this, item);
		return CIE7_DC_ETakeResult.OK;
	}
}
