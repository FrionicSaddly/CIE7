class CIE7_DC_CooldownManager
{
	protected ref map<string, ref map<string, int>> m_mStorage = new map<string, ref map<string, int>>();
	protected static CIE7_DC_CooldownManager s_Instance;

	static CIE7_DC_CooldownManager GetInstance()
	{
		return s_Instance;
	}

	void CIE7_DC_CooldownManager()
	{
		s_Instance = this;
	}

	void ~CIE7_DC_CooldownManager()
	{
		if (s_Instance == this)
			s_Instance = null;
	}

	void OnPlayerSpawned(int playerId, IEntity controlledEntity)
	{
		string identity = GetIdentity(playerId);
		if (identity.IsEmpty())
			return;

		SCR_PlayerController pc = SCR_PlayerController.DC_GetByPlayerId(playerId);
		if (!pc)
			return;

		map<string, int> stored;
		if (m_mStorage.Find(identity, stored))
			pc.DC_HydrateFromSnapshot(stored);
	}

	void OnPlayerDisconnected(int playerId)
	{
		string identity = GetIdentity(playerId);
		if (identity.IsEmpty())
			return;

		SCR_PlayerController pc = SCR_PlayerController.DC_GetByPlayerId(playerId);
		if (!pc)
			return;

		map<string, int> snap = pc.DC_Snapshot();
		if (snap.IsEmpty())
			m_mStorage.Remove(identity);
		else
			m_mStorage.Set(identity, snap);
	}

	void NotifyCooldownSet(int playerId, string cooldownId, int seconds)
	{
		if (seconds <= 0)
			return;

		string identity = GetIdentity(playerId);
		if (identity.IsEmpty())
			return;

		map<string, int> stored;
		if (!m_mStorage.Find(identity, stored))
		{
			stored = new map<string, int>();
			m_mStorage.Set(identity, stored);
		}

		stored.Set(cooldownId, System.GetUnixTime() + seconds);
	}

	void Tick()
	{
		int now = System.GetUnixTime();
		array<string> identitiesToRemove = {};
		foreach (string identity, map<string, int> stored : m_mStorage)
		{
			array<string> keysToRemove = {};
			foreach (string id, int expiry : stored)
			{
				if (expiry <= now)
					keysToRemove.Insert(id);
			}
			foreach (string id : keysToRemove)
				stored.Remove(id);

			if (stored.IsEmpty())
				identitiesToRemove.Insert(identity);
		}
		foreach (string identity : identitiesToRemove)
			m_mStorage.Remove(identity);
	}

	protected string GetIdentity(int playerId)
	{
		PlayerManager pm = GetGame().GetPlayerManager();
		if (!pm || playerId <= 0)
			return string.Empty;

		UUID uuid = SCR_PlayerIdentityUtils.GetPlayerIdentityId(playerId);
		if (uuid != UUID.NULL_UUID)
			return string.Format("%1", uuid);

		return pm.GetPlayerName(playerId);
	}
}
