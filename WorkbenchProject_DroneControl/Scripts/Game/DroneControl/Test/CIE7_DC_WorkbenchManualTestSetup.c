class CIE7_DC_WorkbenchManualTestSetup
{
	static const ResourceName CONTROLLER_PREFAB = "{2C8170CE0F65A1D3}Prefabs/Items/CIE7_FPV/CIE7_DC_FPV_Controller_CIE.et";
	static const ResourceName GOGGLES_PREFAB = "{4F96910D1B918F4C}Prefabs/Items/CIE7_FPV/CIE7_DC_FPV_Goggles_CIE.et";
	static const ResourceName LIGHT_DRONE_PREFAB = "{FA4664260ED3A293}Prefabs/Drones/CIE7_FPV/CIE7_DC_FPV_OG7_Light.et";
	static const ResourceName HEAVY_DRONE_PREFAB = "{28A2B7D6B38AEA78}Prefabs/Drones/CIE7_FPV/CIE7_DC_FPV_PG7_Heavy.et";

	protected int m_iAttempts;
	protected bool m_bDone;

	void Start()
	{
		GetGame().GetCallqueue().CallLater(TickUntilPlayerReady, 1000, true);
	}

	protected void TickUntilPlayerReady()
	{
		if (m_bDone)
			return;

		m_iAttempts++;
		IEntity player = FindLocalControlledEntity();
		if (!player)
		{
			if (m_iAttempts >= 45)
			{
				m_bDone = true;
				GetGame().GetCallqueue().Remove(TickUntilPlayerReady);
				Print("[CIE7_MANUAL_TEST] FAIL player controlled entity was not available", LogLevel.ERROR);
			}
			return;
		}

		m_bDone = true;
		GetGame().GetCallqueue().Remove(TickUntilPlayerReady);

		vector origin = player.GetOrigin();
		SpawnPrefab(CONTROLLER_PREFAB, origin + Vector(1.25, 0.25, 1.5), "controller");
		SpawnPrefab(GOGGLES_PREFAB, origin + Vector(-1.25, 0.25, 1.5), "goggles");
		SpawnPrefab(LIGHT_DRONE_PREFAB, origin + Vector(4, 1.2, 4), "light_drone");
		SpawnPrefab(HEAVY_DRONE_PREFAB, origin + Vector(7, 1.2, 4), "heavy_drone");
		Print("[CIE7_MANUAL_TEST] READY");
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

	protected IEntity SpawnPrefab(ResourceName prefab, vector position, string label)
	{
		Resource res = Resource.Load(prefab);
		if (!res || !res.IsValid())
		{
			Print(string.Format("[CIE7_MANUAL_TEST] FAIL %1 resource invalid", label), LogLevel.ERROR);
			return null;
		}

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		Math3D.MatrixIdentity4(params.Transform);
		params.Transform[3] = position;
		IEntity entity = GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), params);
		if (!entity)
			Print(string.Format("[CIE7_MANUAL_TEST] FAIL %1 spawn failed", label), LogLevel.ERROR);
		else
			entity.SetName("CIE7_MANUAL_" + label);
		return entity;
	}

}
