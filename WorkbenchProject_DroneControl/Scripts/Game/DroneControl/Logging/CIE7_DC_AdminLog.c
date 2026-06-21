class CIE7_DC_AdminLog
{
	static void LogTake(int playerId, CIE7_DC_DroneArsenalComponent station, CIE7_DC_DroneItemConfig item)
	{
		if (!station || !item)
			return;
		PlayerManager pm = GetGame().GetPlayerManager();
		if (!pm)
			return;
		string playerName = pm.GetPlayerName(playerId);
		string playerUid = string.Format("%1", SCR_PlayerIdentityUtils.GetPlayerIdentityId(playerId));
		string itemLabel = item.m_sDisplayNameKey;
		if (itemLabel.IsEmpty())
			itemLabel = FilePath.StripExtension(FilePath.StripPath(item.m_sPrefab.GetPath()));
		Print(string.Format("[CIE7 DC] %1 (%2) took '%3' from station %4 (catalog %5). CD=%6s stock=%7", playerName, playerUid, itemLabel, station.GetOwner(), station.GetCatalogId(), item.m_iCooldownSeconds, station.GetStockFor(item.GetCooldownId())), LogLevel.NORMAL);
	}
}
