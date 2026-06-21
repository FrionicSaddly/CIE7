modded class SCR_PlayerController : PlayerController
{
	protected ref map<string, int> m_mDC_CooldownExpiry = new map<string, int>();

	bool DC_IsOnCooldown(string cooldownId)
	{
		int expiry;
		if (!m_mDC_CooldownExpiry.Find(cooldownId, expiry))
			return false;

		if (System.GetUnixTime() >= expiry)
		{
			m_mDC_CooldownExpiry.Remove(cooldownId);
			return false;
		}
		return true;
	}

	int DC_GetRemainingSeconds(string cooldownId)
	{
		int expiry;
		if (!m_mDC_CooldownExpiry.Find(cooldownId, expiry))
			return 0;

		int remaining = expiry - System.GetUnixTime();
		if (remaining <= 0)
		{
			m_mDC_CooldownExpiry.Remove(cooldownId);
			return 0;
		}
		return remaining;
	}

	void DC_SetCooldown(string cooldownId, int seconds)
	{
		if (seconds <= 0)
		{
			m_mDC_CooldownExpiry.Remove(cooldownId);
			return;
		}
		m_mDC_CooldownExpiry.Set(cooldownId, System.GetUnixTime() + seconds);
		Rpc(DC_RpcDo_SetCooldown, cooldownId, seconds);
	}

	void DC_HydrateFromSnapshot(map<string, int> snapshot)
	{
		m_mDC_CooldownExpiry.Clear();
		if (!snapshot)
			return;

		int now = System.GetUnixTime();
		foreach (string id, int expiry : snapshot)
		{
			if (expiry > now)
			{
				m_mDC_CooldownExpiry.Set(id, expiry);
				Rpc(DC_RpcDo_SetCooldown, id, expiry - now);
			}
		}
	}

	map<string, int> DC_Snapshot()
	{
		map<string, int> snap = new map<string, int>();
		int now = System.GetUnixTime();
		foreach (string id, int expiry : m_mDC_CooldownExpiry)
		{
			if (expiry > now)
				snap.Set(id, expiry);
		}
		return snap;
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void DC_RpcDo_SetCooldown(string cooldownId, int seconds)
	{
		m_mDC_CooldownExpiry.Set(cooldownId, System.GetUnixTime() + seconds);
	}

	static SCR_PlayerController DC_GetByPlayerId(int playerId)
	{
		if (playerId <= 0)
			return null;

		PlayerManager pm = GetGame().GetPlayerManager();
		if (!pm)
			return null;

		return SCR_PlayerController.Cast(pm.GetPlayerController(playerId));
	}

	void DC_RouteTakeResult(RplId stationRplId, int itemIndex, int result)
	{
		Rpc(DC_RpcDo_TakeResult, stationRplId, itemIndex, result);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void DC_RpcDo_TakeResult(RplId stationRplId, int itemIndex, int result)
	{
		RplComponent rpl = RplComponent.Cast(Replication.FindItem(stationRplId));
		if (!rpl)
			return;

		IEntity stationEntity = rpl.GetEntity();
		if (!stationEntity)
			return;

		CIE7_DC_DroneArsenalComponent station = CIE7_DC_DroneArsenalComponent.Cast(stationEntity.FindComponent(CIE7_DC_DroneArsenalComponent));
		if (station)
			station.HandleTakeResultClient(itemIndex, result);
	}
}
