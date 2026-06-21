modded class SAL_DroneConnectionManager
{
	// Задержка в миллисекундах (1000 = 1 сек, 2000 = 2 сек)
	const int DETONATE_DELAY_MS = 100;

	// Клиент попросил взорвать: делаем проверку и вызываем с задержкой
	void ExplodeDroneInstant_Server(RplId droneId, int playerId)
	{
		Print("[CLBR] ExplodeInstant_S pid=" + playerId);
		if (!Replication.IsServer())
			return;

		// игрок должен быть владельцем дронов
		if (!IsPlayerDroneOwner(playerId))
			return;

		// дрон должен существовать
		if (!Replication.FindItem(droneId))
			return;

		// этот дрон реально принадлежит игроку
		if (GetDronesOwner(droneId) != playerId)
			return;

		// только активный дрон
		if (!m_aActiveDrones.Contains(droneId))
			return;

		// ✅ задержка (как у тебя)
		if (!GetGame() || !GetGame().GetCallqueue())
			return;

		GetGame().GetCallqueue().CallLater(ExplodeDroneDelayed_Server, DETONATE_DELAY_MS, false, droneId, playerId);
	}

	// Реальный взрыв после задержки
	void ExplodeDroneDelayed_Server(RplId droneId, int playerId)
	{
		if (!Replication.IsServer())
			return;

		Print("[CLBR] ExplodeDroneDelayed_S pid=" + playerId);

		// Пока ждали — дрон мог исчезнуть
		RplComponent rpl = RplComponent.Cast(Replication.FindItem(droneId));
		if (!rpl)
		{
			Print("[CLBR] ExplodeDroneDelayed_S: rpl null (drone gone)");
			return;
		}

		// повторная проверка владельца
		if (GetDronesOwner(droneId) != playerId)
			return;

		// ✅ КЛЮЧЕВОЕ: принудительно "ARM WARHEAD" на сервере,
		// чтобы убийства шли в статистику как при обычном ArmDroneWarhead
		IEntity drone = rpl.GetEntity();
		if (!drone)
			return;

		SAL_DroneExplosionComponent expComp = SAL_DroneExplosionComponent.Cast(drone.FindComponent(SAL_DroneExplosionComponent));
		if (expComp)
			expComp.m_bIsWarheadArmed = true;

		Print("[CLBR] ExplodeDroneDelayed_S: calling ExplodeDrone");
		SAL_DroneNetworkPacket packet = new SAL_DroneNetworkPacket();
		packet.SetDrone(droneId);

		ExplodeDrone(packet);
		Print("[CLBR] ExplodeDroneDelayed_S: done");
	}
}
