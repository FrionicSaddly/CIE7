class CLBR_HeldDropPendingActivation : Managed
{
	IEntity droppedEntity;
	IEntity droneEntity;
	vector releaseOrigin = "0 0 0";
	vector releaseDirection = "0 0 1";
	int startTick;
	int playerId = -1;
	float armDistanceMeters = 0.0;
	int armMaxDelayMs = 0;
}

modded class SCR_PlayerController
{
	// remember last processed requestId per (droneId + playerId + type)
	protected ref map<string, int> m_CLBR_LastReq = new map<string, int>();
	protected ref array<ref CLBR_HeldDropPendingActivation> m_CLBR_PendingHeldActivations = new array<ref CLBR_HeldDropPendingActivation>();

	protected const float CLBR_HELD_ARM_DISTANCE_METERS = 2.0;
	protected const int CLBR_HELD_ARM_MAX_DELAY_MS = 1200;
	protected const int CLBR_HELD_ARM_POLL_MS = 50;
	protected const float CLBR_HELD_RELEASE_FORWARD_SPEED = 0.75;
	protected const float CLBR_HELD_RELEASE_DOWNWARD_SPEED = 0.35;
	protected const float CLBR_HELD_PARENT_VELOCITY_SCALE = 1.0;
	protected const float CLBR_ACTIVATE_ARM_DISTANCE_METERS = 1.5;
	protected const int CLBR_ACTIVATE_ARM_MAX_DELAY_MS = 800;
	protected const float CLBR_ACTIVATE_RELEASE_FORWARD_SPEED = 0.55;
	protected const float CLBR_ACTIVATE_RELEASE_DOWNWARD_SPEED = 0.45;
	protected const float CLBR_ACTIVATE_PARENT_VELOCITY_SCALE = 1.0;

	//=========================================================
	// Request dedup
	protected bool CLBR_CheckRequestId(RplId droneId, int playerId, int requestId, int typeInt)
	{
		string key = droneId.ToString() + ":" + playerId.ToString() + ":" + typeInt.ToString();

		int last;
		if (m_CLBR_LastReq.Find(key, last))
		{
			if (requestId <= last)
				return false;
		}

		m_CLBR_LastReq.Set(key, requestId);
		return true;
	}

	//=========================================================
	// derive cassette container type from ammo type
	protected CLBR_EPayloadSlotType CLBR_GetContTypeFromAmmoType(CLBR_EPayloadSlotType ammoType)
	{
		switch (ammoType)
		{
			case CLBR_EPayloadSlotType.CASS_A_AMMO: return CLBR_EPayloadSlotType.CASS_A_CONT;
			case CLBR_EPayloadSlotType.CASS_B_AMMO: return CLBR_EPayloadSlotType.CASS_B_CONT;
			case CLBR_EPayloadSlotType.CASS_C_AMMO: return CLBR_EPayloadSlotType.CASS_C_CONT;
			case CLBR_EPayloadSlotType.CASS_D_AMMO: return CLBR_EPayloadSlotType.CASS_D_CONT;
		}
		return ammoType;
	}

	// =========================================================
	// RPC LIMIT FIX: pack/unpack without sscanf (string -> vector works)
	// format: "ox oy oz|ax ay az"
	// =========================================================
	protected string CLBR_PackSpawnTweak(vector off, vector ang)
	{
		return string.Format("%1 %2 %3|%4 %5 %6",
			off[0], off[1], off[2],
			ang[0], ang[1], ang[2]);
	}

	protected void CLBR_UnpackSpawnTweak(string packed, out vector off, out vector ang)
	{
		off = "0 0 0";
		ang = "0 0 0";

		if (packed.IsEmpty())
			return;

		int sep = packed.IndexOf("|");
		if (sep <= 0)
			return;

		string a = packed.Substring(0, sep);
		string b = packed.Substring(sep + 1, packed.Length() - (sep + 1));

		CLBR_ParseVec3(a, off);
		CLBR_ParseVec3(b, ang);
	}

	protected string CLBR_PackSpawnActivation(vector off, vector ang, float armDistanceMeters, int armDelayMs)
	{
		return string.Format("%1|%2|%3", CLBR_PackSpawnTweak(off, ang), armDistanceMeters, armDelayMs);
	}

	protected void CLBR_UnpackSpawnActivation(string packed, out vector off, out vector ang, out float armDistanceMeters, out int armDelayMs)
	{
		off = "0 0 0";
		ang = "0 0 0";
		armDistanceMeters = 0.0;
		armDelayMs = 0;

		if (packed.IsEmpty())
			return;

		ref array<string> parts = {};
		packed.Split("|", parts, true);

		ref array<string> cleaned = {};
		foreach (string part : parts)
		{
			part.Trim();
			if (!part.IsEmpty())
				cleaned.Insert(part);
		}

		if (cleaned.Count() < 2)
			return;

		CLBR_ParseVec3(cleaned[0], off);
		CLBR_ParseVec3(cleaned[1], ang);

		if (cleaned.Count() > 2)
			armDistanceMeters = cleaned[2].ToFloat();

		if (cleaned.Count() > 3)
			armDelayMs = cleaned[3].ToInt();
	}

	// parse "x y z" -> vector without sscanf
	protected bool CLBR_ParseVec3(string s, out vector v)
	{
		v = "0 0 0";

		s.Trim();
		if (s.IsEmpty())
			return false;

		ref array<string> parts = {};
		s.Split(" ", parts, true);

		// иногда из-за двойных пробелов Split даст пустые элементы — чистим
		ref array<string> cleaned = {};
		foreach (string p : parts)
		{
			p.Trim();
			if (!p.IsEmpty())
				cleaned.Insert(p);
		}

		if (cleaned.Count() < 3)
			return false;

		float x = cleaned[0].ToFloat();
		float y = cleaned[1].ToFloat();
		float z = cleaned[2].ToFloat();

		v = Vector(x, y, z);
		return true;
	}

	// Cassette pack (dropLogic + spawn)
	// format: "dropLogic|ox oy oz|ax ay az"
	protected string CLBR_PackCassetteParams(int dropLogic, vector off, vector ang, float armDistanceMeters = 0.0, int armDelayMs = 0)
	{
		return string.Format("%1|%2|%3|%4", dropLogic, CLBR_PackSpawnTweak(off, ang), armDistanceMeters, armDelayMs);
	}

	protected void CLBR_UnpackCassetteParams(string packed, out int dropLogic, out vector off, out vector ang, out float armDistanceMeters, out int armDelayMs)
	{
		dropLogic = CLBR_EDropLogic.SIMPLE;
		off = "0 0 0";
		ang = "0 0 0";
		armDistanceMeters = 0.0;
		armDelayMs = 0;

		if (packed.IsEmpty())
			return;

		ref array<string> parts = {};
		packed.Split("|", parts, true);

		ref array<string> cleaned = {};
		foreach (string part : parts)
		{
			part.Trim();
			if (!part.IsEmpty())
				cleaned.Insert(part);
		}

		if (cleaned.Count() < 3)
			return;

		dropLogic = cleaned[0].ToInt();
		CLBR_ParseVec3(cleaned[1], off);
		CLBR_ParseVec3(cleaned[2], ang);

		if (cleaned.Count() > 3)
			armDistanceMeters = cleaned[3].ToFloat();

		if (cleaned.Count() > 4)
			armDelayMs = cleaned[4].ToInt();
	}

	// =========================================================
	// ---------- RELOAD normal/heavy ----------
	// =========================================================
	void CLBR_LoadPayload(
		IEntity drone,
		int requestId,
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
		string spawnPacked = CLBR_PackSpawnActivation(spawnOffsetLS, spawnAnglesLS, activationArmDistanceMeters, activationArmDelayMs);

		Rpc(CLBR_Rpc_LoadPayload_S,
			GetRplId(drone),
			requestId,
			loadType,
			dropPrefab,
			consumeItemPrefab,
			visualPrefabOverride,
			dropLogic,
			spawnPacked);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	void CLBR_Rpc_LoadPayload_S(
		RplId droneId,
		int requestId,
		CLBR_EPayloadSlotType loadType,
		ResourceName dropPrefab,
		ResourceName consumeItemPrefab,
		ResourceName visualPrefabOverride,
		int dropLogic,
		string spawnPacked)
	{
		Print("[CLBR] LoadPayload_S pid=" + GetPlayerId() + " type=" + loadType + " logic=" + dropLogic);

		vector spawnOffsetLS, spawnAnglesLS;
		float activationArmDistanceMeters;
		int activationArmDelayMs;
		CLBR_UnpackSpawnActivation(spawnPacked, spawnOffsetLS, spawnAnglesLS, activationArmDistanceMeters, activationArmDelayMs);

		int playerId = GetPlayerId();

		if (!CLBR_CheckRequestId(droneId, playerId, requestId, loadType))
			return;

		RplComponent rpl = RplComponent.Cast(Replication.FindItem(droneId));
		if (!rpl)
			return;

		IEntity drone = rpl.GetEntity();
		if (!drone)
			return;

		CLBR_PayloadMagazineComponent mag = CLBR_PayloadMagazineComponent.Cast(drone.FindComponent(CLBR_PayloadMagazineComponent));
		if (!mag)
			return;

		// МАГАЗИН НЕ ТРОГАЕМ — как ты просил
		mag.CLBR_LoadPayload_Server(playerId, loadType, dropPrefab, consumeItemPrefab, visualPrefabOverride, dropLogic, spawnOffsetLS, spawnAnglesLS, activationArmDistanceMeters, activationArmDelayMs);
	}

	// =========================================================
	// ---------- RELOAD cassette ----------
	// =========================================================
	void CLBR_LoadCassetteType(
		IEntity drone,
		int requestId,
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
		string packed = CLBR_PackCassetteParams(dropLogic, spawnOffsetLS, spawnAnglesLS, activationArmDistanceMeters, activationArmDelayMs);

		Rpc(CLBR_Rpc_LoadCassetteType_S,
			GetRplId(drone),
			requestId,
			ammoType,
			dropPrefab,
			containerVisualPrefab,
			consumeItemPrefab,
			ammoVisualPrefab,
			packed);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	void CLBR_Rpc_LoadCassetteType_S(
		RplId droneId,
		int requestId,
		CLBR_EPayloadSlotType ammoType,
		ResourceName dropPrefab,
		ResourceName containerVisualPrefab,
		ResourceName consumeItemPrefab,
		ResourceName ammoVisualPrefab,
		string packed)
	{
		Print("[CLBR] LoadCassetteType_S pid=" + GetPlayerId() + " ammoType=" + ammoType);
		int dropLogic;
		vector spawnOffsetLS, spawnAnglesLS;
		float activationArmDistanceMeters;
		int activationArmDelayMs;
		CLBR_UnpackCassetteParams(packed, dropLogic, spawnOffsetLS, spawnAnglesLS, activationArmDistanceMeters, activationArmDelayMs);

		int playerId = GetPlayerId();

		if (!CLBR_CheckRequestId(droneId, playerId, requestId, ammoType))
			return;

		RplComponent rpl = RplComponent.Cast(Replication.FindItem(droneId));
		if (!rpl)
			return;

		IEntity drone = rpl.GetEntity();
		if (!drone)
			return;

		CLBR_PayloadMagazineComponent mag = CLBR_PayloadMagazineComponent.Cast(drone.FindComponent(CLBR_PayloadMagazineComponent));
		if (!mag)
			return;

		CLBR_EPayloadSlotType contType = CLBR_GetContTypeFromAmmoType(ammoType);

		// МАГАЗИН НЕ ТРОГАЕМ — как ты просил
		mag.CLBR_LoadCassetteType_Server(playerId, ammoType, contType, dropPrefab, containerVisualPrefab, consumeItemPrefab, ammoVisualPrefab, dropLogic, spawnOffsetLS, spawnAnglesLS, activationArmDistanceMeters, activationArmDelayMs);
	}

	// =========================================================
	// ---------- DROP ----------
	// =========================================================
	void CLBR_DropPayload(IEntity drone)
	{
		Rpc(CLBR_Rpc_DropPayload_S, GetRplId(drone));
	}

	// ---------- helpers for SIMPLE/ACTIVATE (spawn-on-drop) ----------
	protected float CLBR_Deg2Rad(float d) { return d * 0.01745329252; } // PI/180

	// anglesLS = (pitch, yaw, roll) degrees
	// order: yaw(Y) -> pitch(X) -> roll(Z) in LOCAL space
	protected void CLBR_AnglesToBasis(vector anglesDeg, out vector right, out vector up, out vector fwd)
	{
		float pitch = CLBR_Deg2Rad(anglesDeg[0]);
		float yaw   = CLBR_Deg2Rad(anglesDeg[1]);
		float roll  = CLBR_Deg2Rad(anglesDeg[2]);

		float sp = Math.Sin(pitch);
		float cp = Math.Cos(pitch);

		float sy = Math.Sin(yaw);
		float cy = Math.Cos(yaw);

		float sr = Math.Sin(roll);
		float cr = Math.Cos(roll);

		fwd   = Vector(sy * cp, -sp, cy * cp);
		right = Vector(cy * cr + sy * sp * sr, cp * sr, -sy * cr + cy * sp * sr);
		up    = Vector(-cy * sr + sy * sp * cr, cp * cr, sy * sr + cy * sp * cr);
	}

	protected void CLBR_ApplyOffsetAndRotation(inout vector tr[4], vector offsetLS, vector anglesLS)
	{
		// Apply local rotation by composing basis: baseBasis * rotBasis
		if (anglesLS != "0 0 0")
		{
			vector rr, uu, ff;
			CLBR_AnglesToBasis(anglesLS, rr, uu, ff);

			vector br = tr[0];
			vector bu = tr[1];
			vector bf = tr[2];

			tr[0] = br * rr[0] + bu * rr[1] + bf * rr[2];
			tr[1] = br * uu[0] + bu * uu[1] + bf * uu[2];
			tr[2] = br * ff[0] + bu * ff[1] + bf * ff[2];
		}

		// Apply local offset
		if (offsetLS != "0 0 0")
		{
			vector pos = tr[3];
			pos = pos + tr[0] * offsetLS[0];
			pos = pos + tr[1] * offsetLS[1];
			pos = pos + tr[2] * offsetLS[2];
			tr[3] = pos;
		}
	}

	// HELD: only position offset, keep orientation untouched
	protected void CLBR_ApplyOffsetOnly_KeepOrientation(IEntity ent, vector offsetLS)
	{
		if (!ent) return;
		if (offsetLS == "0 0 0") return;

		vector pos = ent.GetOrigin();
		pos = pos + ent.GetTransformAxis(0) * offsetLS[0];
		pos = pos + ent.GetTransformAxis(1) * offsetLS[1];
		pos = pos + ent.GetTransformAxis(2) * offsetLS[2];
		ent.SetOrigin(pos);
	}

	protected vector CLBR_GetEntityVelocity(IEntity ent)
	{
		if (!ent)
			return vector.Zero;

		Physics physics = ent.GetPhysics();
		if (!physics)
			return vector.Zero;

		return physics.GetVelocity();
	}

	protected void CLBR_SetEntityVelocity(IEntity ent, vector velocity)
	{
		if (!ent)
			return;

		Physics physics = ent.GetPhysics();
		if (!physics)
			return;

		physics.ChangeSimulationState(SimulationState.SIMULATION);
		physics.SetActive(true);
		physics.SetVelocity(velocity);
	}

	protected vector CLBR_GetHeldReleaseDirection(IEntity drone)
	{
		vector dir = Vector(0, 0, 1);

		if (drone)
			dir = drone.GetTransformAxis(2);

		if (dir.Length() < 0.001)
			dir = Vector(0, 0, 1);

		dir.Normalize();
		return dir;
	}

	protected void CLBR_ProcessPendingHeldActivations_Server()
	{
		int now = System.GetTickCount();

		for (int i = m_CLBR_PendingHeldActivations.Count() - 1; i >= 0; i--)
		{
			CLBR_HeldDropPendingActivation pending = m_CLBR_PendingHeldActivations[i];
			if (!pending || !pending.droppedEntity)
			{
				Print("[CLBR] PendingHeld: removed stale entry i=" + i);
				m_CLBR_PendingHeldActivations.Remove(i);
				continue;
			}

			vector travel = pending.droppedEntity.GetOrigin() - pending.releaseOrigin;
			float armDistanceMeters = pending.armDistanceMeters;
			if (armDistanceMeters <= 0.0)
				armDistanceMeters = CLBR_HELD_ARM_DISTANCE_METERS;

			int armMaxDelayMs = pending.armMaxDelayMs;
			if (armMaxDelayMs <= 0)
				armMaxDelayMs = CLBR_HELD_ARM_MAX_DELAY_MS;

			bool reachedDistance = travel.Length() >= armDistanceMeters;
			bool reachedTimeout = (now - pending.startTick) >= armMaxDelayMs;

			if (!reachedDistance && !reachedTimeout)
				continue;

			Print("[CLBR] PendingHeld: arming pid=" + pending.playerId);
			vector carriedVelocity = CLBR_GetEntityVelocity(pending.droppedEntity);
			CLBR_ActivateDroppedEntityAdvanced(pending.droneEntity, pending.droppedEntity, pending.releaseDirection, carriedVelocity, pending.playerId);
			m_CLBR_PendingHeldActivations.Remove(i);
			Print("[CLBR] PendingHeld: armed done");
		}

		if (m_CLBR_PendingHeldActivations.Count() == 0)
			GetGame().GetCallqueue().Remove(CLBR_ProcessPendingHeldActivations_Server);
	}

	protected void CLBR_BeginPendingActivation_Server(
		IEntity drone,
		IEntity dropped,
		vector releaseDirection,
		int playerId,
		float parentVelocityScale,
		float releaseForwardSpeed,
		float releaseDownwardSpeed,
		float armDistanceMeters,
		int armMaxDelayMs)
	{
		if (!dropped)
			return;

		GenericEntity ge = GenericEntity.Cast(dropped);
		if (ge)
			ge.Activate();

		CLBR_AssignProjectileOwnership(dropped, playerId);

		vector parentVelocity = CLBR_GetEntityVelocity(drone) * parentVelocityScale;
		vector releaseVelocity = parentVelocity;
		releaseVelocity = releaseVelocity + releaseDirection * releaseForwardSpeed;
		releaseVelocity[1] = releaseVelocity[1] - releaseDownwardSpeed;

		CLBR_SetEntityVelocity(dropped, releaseVelocity);

		CLBR_HeldDropPendingActivation pending = new CLBR_HeldDropPendingActivation();
		pending.droppedEntity = dropped;
		pending.droneEntity = drone;
		pending.releaseOrigin = dropped.GetOrigin();
		pending.releaseDirection = releaseDirection;
		pending.startTick = System.GetTickCount();
		pending.playerId = playerId;
		pending.armDistanceMeters = armDistanceMeters;
		pending.armMaxDelayMs = armMaxDelayMs;

		bool startPump = (m_CLBR_PendingHeldActivations.Count() == 0);
		m_CLBR_PendingHeldActivations.Insert(pending);

		if (startPump)
			GetGame().GetCallqueue().CallLater(CLBR_ProcessPendingHeldActivations_Server, CLBR_HELD_ARM_POLL_MS, true);
	}

	protected void CLBR_BeginHeldDrop_Server(IEntity drone, IEntity dropped, vector spawnOffsetLS, float activationArmDistanceMeters = 0.0, int activationArmDelayMs = 0)
	{
		if (!dropped)
			return;

		CLBR_ApplyOffsetOnly_KeepOrientation(dropped, spawnOffsetLS);
		vector releaseDirection = CLBR_GetHeldReleaseDirection(drone);
		if (activationArmDistanceMeters <= 0.0)
			activationArmDistanceMeters = CLBR_HELD_ARM_DISTANCE_METERS;
		if (activationArmDelayMs <= 0)
			activationArmDelayMs = CLBR_HELD_ARM_MAX_DELAY_MS;
		CLBR_BeginPendingActivation_Server(
			drone,
			dropped,
			releaseDirection,
			GetPlayerId(),
			CLBR_HELD_PARENT_VELOCITY_SCALE,
			CLBR_HELD_RELEASE_FORWARD_SPEED,
			CLBR_HELD_RELEASE_DOWNWARD_SPEED,
			activationArmDistanceMeters,
			activationArmDelayMs);
	}

	protected void CLBR_BeginActivateDrop_Server(IEntity drone, IEntity dropped, float activationArmDistanceMeters = 0.0, int activationArmDelayMs = 0)
	{
		if (!dropped)
			return;

		vector releaseDirection = CLBR_GetHeldReleaseDirection(drone);
		vector parentVelocity = CLBR_GetEntityVelocity(drone) * CLBR_ACTIVATE_PARENT_VELOCITY_SCALE;

		// ACTIVATE is kept on the old direct server-side flow:
		// spawn at the placeholder transform and immediately Launch/SetLive.
		// This avoids the delayed pending state that could leave payloads hanging.
		CLBR_ActivateDroppedEntityAdvanced(drone, dropped, releaseDirection, parentVelocity, GetPlayerId());
	}

	protected IEntity CLBR_GetPlayerControlledEntitySafe(int playerId)
	{
		PlayerManager pm = GetGame().GetPlayerManager();
		if (!pm)
			return null;

		return pm.GetPlayerControlledEntity(playerId);
	}

	protected void CLBR_AssignProjectileOwnership(IEntity dropped, int playerId)
	{
		if (!dropped)
			return;

		Instigator instigator = null;
		BaseProjectileComponent projectile = BaseProjectileComponent.Cast(dropped.FindComponent(BaseProjectileComponent));
		if (projectile)
			instigator = projectile.GetInstigator();

		ProjectileMoveComponent move = ProjectileMoveComponent.Cast(dropped.FindComponent(ProjectileMoveComponent));
		if (!instigator && move)
			instigator = move.GetInstigator();

		BaseTriggerComponent trigger = BaseTriggerComponent.Cast(dropped.FindComponent(BaseTriggerComponent));
		if (!instigator && trigger)
			instigator = trigger.GetInstigator();

		SCR_ExplosiveTriggerComponent explosiveTrigger = SCR_ExplosiveTriggerComponent.Cast(dropped.FindComponent(SCR_ExplosiveTriggerComponent));
		if (!instigator && explosiveTrigger)
			instigator = explosiveTrigger.GetInstigator();

		if (!instigator)
			return;

		IEntity operatorEntity = CLBR_GetPlayerControlledEntitySafe(playerId);
		if (!operatorEntity && playerId <= 0)
			return;

		if (operatorEntity)
			instigator.SetInstigator(operatorEntity);
		else
			instigator.SetInstigatorByPlayerID(playerId);

		if (projectile)
			projectile.SetInstigator(instigator);

		if (move)
			move.SetInstigator(instigator);

		if (trigger)
			trigger.SetInstigator(instigator);
		else
		{
			BaseTriggerComponent explosiveAsBase = BaseTriggerComponent.Cast(explosiveTrigger);
			if (explosiveAsBase)
				explosiveAsBase.SetInstigator(instigator);
		}
	}

	protected void CLBR_TryResetEmptyMagazine_Server(CLBR_PayloadMagazineComponent mag)
	{
		if (!Replication.IsServer() || !mag)
			return;

		if (mag.HasAnyPayloadLoaded())
			return;

		mag.CLBR_ResetMagazineState_Server();
	}

	// =========================================================
	// Activation helper:
	// - delayed ACTIVATE and HELD both end up here
	// - HELD/ACTIVATE can pass preserved carried velocity on arm
	// =========================================================
	protected void CLBR_ActivateDroppedEntity(IEntity drone, IEntity dropped)
	{
		CLBR_ActivateDroppedEntityAdvanced(drone, dropped, vector.Zero, vector.Zero, -1);
	}

	protected void CLBR_ActivateDroppedEntityAdvanced(IEntity drone, IEntity dropped, vector directionOverride, vector parentVelocity, int playerId = -1)
	{
		if (!dropped)
			return;

		if (playerId < 0)
			playerId = GetPlayerId();

		IEntity operatorEntity = CLBR_GetPlayerControlledEntitySafe(playerId);

		GenericEntity ge = GenericEntity.Cast(dropped);
		if (ge)
			ge.Activate();

		// enable physics
		Physics p = dropped.GetPhysics();
		if (p)
			p.ChangeSimulationState(SimulationState.SIMULATION);

		CLBR_AssignProjectileOwnership(dropped, playerId);

		ProjectileMoveComponent move = ProjectileMoveComponent.Cast(dropped.FindComponent(ProjectileMoveComponent));
		BaseTriggerComponent trigger = BaseTriggerComponent.Cast(dropped.FindComponent(BaseTriggerComponent));
		if (!move && !trigger)
			return;

		vector dir = directionOverride;
		if (dir.Length() < 0.001)
		{
			dir = Vector(0, 0, 1);
			if (drone)
				dir = drone.GetTransformAxis(2);
		}

		dir.Normalize();
		if (move)
		{
			move.EnableSimulation(dropped);
			move.Launch(dir, parentVelocity, 0.0, dropped, operatorEntity, drone, null, null);
		}
		if (trigger)
			trigger.SetLive();

		// Some projectile/trigger instigator objects are only fully initialized after
		// Launch/SetLive, so stamp ownership again here for reliable kill attribution.
		CLBR_AssignProjectileOwnership(dropped, playerId);
		return;
		/*
		if (drone)
			dir = drone.GetTransformAxis(2); // forward (куда смотрит)

		dir.Normalize();

		vector parentVel = vector.Zero; // <-- ВОТ ОНО: не берём скорость дрона

		move.Launch(dir, parentVel, 0.0, dropped, null, drone, null, null);
		*/
	}

	// =========================================================
	// Cassette ammo drop helper (supports HELD)
	// =========================================================
	protected bool CLBR_TryDropOneByType(CLBR_PayloadQueue q, CLBR_PayloadMagazineComponent mag, IEntity drone, CLBR_EPayloadSlotType ammoType, CLBR_EPayloadSlotType contType)
	{
		CLBR_PayloadInfo info;
		int idx = q.GetNextByType(ammoType, info);
		if (idx < 0 || !info || !info.slot || !info.slot.GetAttachedEntity())
			return false;

		IEntity entInSlot = info.slot.GetAttachedEntity();
		if (!entInSlot)
			return false;

		int logic = info.dropLogic;

		// ===== HELD: detach held real entity, let it free-fall, then arm after short travel =====
		if (logic == CLBR_EDropLogic.HELD)
		{
			info.slot.DetachEntity();

			CLBR_BeginHeldDrop_Server(drone, entInSlot, info.spawnOffsetLS, info.activationArmDistanceMeters, info.activationArmDelayMs);

			q.ClearInfoRef(info);

			// remove container if last ammo
			if (q.CalculateAmountByType(ammoType) == 0)
			{
				CLBR_PayloadInfo contInfo;
				int contIdx = q.FindFirstSlotIndexByType(contType, contInfo);
				if (contIdx >= 0 && contInfo && contInfo.slot && contInfo.slot.GetAttachedEntity())
				{
					IEntity contEnt = contInfo.slot.GetAttachedEntity();
					contInfo.slot.DetachEntity();
					SCR_EntityHelper.DeleteEntityAndChildren(contEnt);

					q.ClearInfoRef(contInfo);
				}
			}

			CLBR_TryResetEmptyMagazine_Server(mag);

			return true;
		}

		// ===== SIMPLE / ACTIVATE: spawn-on-drop =====
		if (info.dropPrefab.IsEmpty())
			return false;

		info.slot.DetachEntity();

		vector tr[4];
		entInSlot.GetTransform(tr);

		CLBR_ApplyOffsetAndRotation(tr, info.spawnOffsetLS, info.spawnAnglesLS);

		SCR_EntityHelper.DeleteEntityAndChildren(entInSlot);

		Resource res = Resource.Load(info.dropPrefab);
		if (!res.IsValid())
			return false;

		EntitySpawnParams params = new EntitySpawnParams();
		params.Transform = tr;

		IEntity dropped = GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), params);
		if (!dropped)
			return false;

		if (logic == CLBR_EDropLogic.ACTIVATE)
			CLBR_BeginActivateDrop_Server(drone, dropped, info.activationArmDistanceMeters, info.activationArmDelayMs);
		else
		{
			Physics pS = dropped.GetPhysics();
			if (pS)
				pS.ChangeSimulationState(SimulationState.SIMULATION);
		}

		q.ClearInfoRef(info);

		// remove container if last ammo
		if (q.CalculateAmountByType(ammoType) == 0)
		{
			CLBR_PayloadInfo contInfo2;
			int contIdx2 = q.FindFirstSlotIndexByType(contType, contInfo2);
			if (contIdx2 >= 0 && contInfo2 && contInfo2.slot && contInfo2.slot.GetAttachedEntity())
			{
				IEntity contEnt2 = contInfo2.slot.GetAttachedEntity();
				contInfo2.slot.DetachEntity();
				SCR_EntityHelper.DeleteEntityAndChildren(contEnt2);

				q.ClearInfoRef(contInfo2);
			}
		}

		CLBR_TryResetEmptyMagazine_Server(mag);

		return true;
	}

	// =========================================================
	// DROP RPC (server)
	// =========================================================
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	void CLBR_Rpc_DropPayload_S(RplId droneId)
	{
		Print("[CLBR] DropPayload_S pid=" + GetPlayerId());

		RplComponent rpl = RplComponent.Cast(Replication.FindItem(droneId));
		if (!rpl)
		{
			Print("[CLBR] DropPayload_S: rpl null");
			return;
		}

		IEntity drone = rpl.GetEntity();
		if (!drone)
		{
			Print("[CLBR] DropPayload_S: drone null");
			return;
		}

		CLBR_PayloadMagazineComponent mag = CLBR_PayloadMagazineComponent.Cast(drone.FindComponent(CLBR_PayloadMagazineComponent));
		if (!mag)
			return;

		CLBR_PayloadQueue q = mag.GetQueue();
		if (!q)
			return;

		Print("[CLBR] DropPayload_S: trying cassette slots");
		// cassette drop priority A->B->C->D
		if (CLBR_TryDropOneByType(q, mag, drone, CLBR_EPayloadSlotType.CASS_A_AMMO, CLBR_EPayloadSlotType.CASS_A_CONT)) return;
		if (CLBR_TryDropOneByType(q, mag, drone, CLBR_EPayloadSlotType.CASS_B_AMMO, CLBR_EPayloadSlotType.CASS_B_CONT)) return;
		if (CLBR_TryDropOneByType(q, mag, drone, CLBR_EPayloadSlotType.CASS_C_AMMO, CLBR_EPayloadSlotType.CASS_C_CONT)) return;
		if (CLBR_TryDropOneByType(q, mag, drone, CLBR_EPayloadSlotType.CASS_D_AMMO, CLBR_EPayloadSlotType.CASS_D_CONT)) return;

		// then HEAVY, then NORMAL group A->B->C->D
		CLBR_PayloadInfo info;
		int idx = q.GetNextByType(CLBR_EPayloadSlotType.HEAVY, info);
		if (idx < 0) idx = q.GetNextByType(CLBR_EPayloadSlotType.NORMAL, info);
		if (idx < 0) idx = q.GetNextByType(CLBR_EPayloadSlotType.NORMAL_B, info);
		if (idx < 0) idx = q.GetNextByType(CLBR_EPayloadSlotType.NORMAL_C, info);
		if (idx < 0) idx = q.GetNextByType(CLBR_EPayloadSlotType.NORMAL_D, info);

		if (idx < 0 || !info || !info.slot || !info.slot.GetAttachedEntity())
		{
			Print("[CLBR] DropPayload_S: no normal/heavy slot found");
			return;
		}

		IEntity entInSlot = info.slot.GetAttachedEntity();
		if (!entInSlot)
			return;

		int logic = info.dropLogic;
		Print("[CLBR] DropPayload_S: normal/heavy drop logic=" + logic);

		// ===== HELD: detach held real entity, let it free-fall, then arm after short travel =====
		if (logic == CLBR_EDropLogic.HELD)
		{
			Print("[CLBR] DropPayload_S: HELD begin");
			info.slot.DetachEntity();

			CLBR_BeginHeldDrop_Server(drone, entInSlot, info.spawnOffsetLS, info.activationArmDistanceMeters, info.activationArmDelayMs);

			q.ClearInfoRef(info);
			CLBR_TryResetEmptyMagazine_Server(mag);
			Print("[CLBR] DropPayload_S: HELD done");
			return;
		}

		// ===== SIMPLE / ACTIVATE =====
		if (info.dropPrefab.IsEmpty())
			return;

		Print("[CLBR] DropPayload_S: SIMPLE/ACTIVATE prefab=" + info.dropPrefab);
		info.slot.DetachEntity();

		vector tr2[4];
		entInSlot.GetTransform(tr2);

		CLBR_ApplyOffsetAndRotation(tr2, info.spawnOffsetLS, info.spawnAnglesLS);

		SCR_EntityHelper.DeleteEntityAndChildren(entInSlot);
		Print("[CLBR] DropPayload_S: visual deleted, spawning drop");

		Resource res2 = Resource.Load(info.dropPrefab);
		if (!res2.IsValid())
		{
			Print("[CLBR] DropPayload_S: prefab load failed");
			return;
		}

		EntitySpawnParams params2 = new EntitySpawnParams();
		params2.Transform = tr2;

		IEntity dropped2 = GetGame().SpawnEntityPrefab(res2, GetGame().GetWorld(), params2);
		if (!dropped2)
		{
			Print("[CLBR] DropPayload_S: spawn failed");
			return;
		}

		Print("[CLBR] DropPayload_S: spawned, activating logic=" + logic);
		if (logic == CLBR_EDropLogic.ACTIVATE)
			CLBR_BeginActivateDrop_Server(drone, dropped2, info.activationArmDistanceMeters, info.activationArmDelayMs);
		else
		{
			Physics p2 = dropped2.GetPhysics();
			if (p2)
				p2.ChangeSimulationState(SimulationState.SIMULATION);
		}

		q.ClearInfoRef(info);
		CLBR_TryResetEmptyMagazine_Server(mag);
		Print("[CLBR] DropPayload_S: done");
	}
}
