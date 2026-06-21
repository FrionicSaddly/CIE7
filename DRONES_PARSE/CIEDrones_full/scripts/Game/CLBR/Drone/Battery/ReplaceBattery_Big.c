modded class SAL_ReplaceBattery
{
	// --- helper: совместимость батареи с дроном (FPV/DJI + BIG) ---
	protected bool IsBatteryCompatible(IEntity item)
	{
		if (!item)
			return false;

		SAL_BatteryComponent batt = SAL_BatteryComponent.Cast(item.FindComponent(SAL_BatteryComponent));
		if (!batt || !m_DroneBatteryComp)
			return false;

		// BIG должен совпадать
		if (batt.IsBigBattery() != m_DroneBatteryComp.IsBigBattery())
			return false;

		// если НЕ BIG — сравниваем старый enum FPV/DJI как раньше
		if (!m_DroneBatteryComp.IsBigBattery())
		{
			if (batt.m_eBatteryType != m_DroneBatteryComp.m_eBatteryType)
				return false;
		}

		return true;
	}

	protected int GetStorage(IEntity item)
	{
		if (!item)
			return 0;

		SAL_BatteryComponent batt = SAL_BatteryComponent.Cast(item.FindComponent(SAL_BatteryComponent));
		if (!batt)
			return 0;

		return batt.GetBatteryStorage();
	}

	// --- наши версии (НЕ override!) ---
	protected IEntity GetLargestBatteryBIG()
	{
		if (!m_ePlayer)
			return null;

		InventoryStorageManagerComponent invComp = InventoryStorageManagerComponent.Cast(m_ePlayer.FindComponent(InventoryStorageManagerComponent));
		if (!invComp)
			return null;

		IEntity best;
		ref array<IEntity> items = {};
		invComp.GetItems(items);

		foreach (IEntity item : items)
		{
			if (!item || !item.FindComponent(SAL_BatteryComponent))
				continue;

			if (!IsBatteryCompatible(item))
				continue;

			if (!best)
			{
				best = item;
				continue;
			}

			if (GetStorage(item) > GetStorage(best))
				best = item;
		}

		return best;
	}

	protected bool HasBatteryBIG(IEntity user)
	{
		if (!user)
			return false;

		InventoryStorageManagerComponent invComp = InventoryStorageManagerComponent.Cast(user.FindComponent(InventoryStorageManagerComponent));
		if (!invComp)
			return false;

		ref array<IEntity> items = {};
		invComp.GetItems(items);

		foreach (IEntity item : items)
		{
			if (!item || !item.FindComponent(SAL_BatteryComponent))
				continue;

			if (IsBatteryCompatible(item))
				return true;
		}

		return false;
	}

	// --- override только virtual методы ---
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!pOwnerEntity || !pUserEntity || !GetGame())
			return;

		m_ePlayer = pUserEntity;
		m_eDrone = pOwnerEntity;

		IEntity largestBattery = GetLargestBatteryBIG();
		if (!largestBattery)
			return;

		RplComponent rpl = RplComponent.Cast(pOwnerEntity.FindComponent(RplComponent));
		if (!rpl)
			return;

		SCR_PlayerController playerController = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!playerController)
			return;

		SAL_DroneNetworkPacket packet = new SAL_DroneNetworkPacket();
		packet.SetDrone(rpl.Id());
		packet.SetBatteryLevel(GetStorage(largestBattery));

		playerController.UpdateBattery(packet);
		delete largestBattery;
	}

	override bool CanBeShownScript(IEntity user)
	{
		if (!user)
			return false;

		if (m_DroneController && m_DroneController.m_bIsArmed)
			return false;

		if (!HasBatteryBIG(user))
			return false;

		return true;
	}
}
