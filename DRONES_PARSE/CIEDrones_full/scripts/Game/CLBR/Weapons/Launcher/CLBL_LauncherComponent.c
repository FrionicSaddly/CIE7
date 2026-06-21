// =========================================================
// CLBL_Launcher_WCSStyle_OneFile.c
//
// WCS-style launcher (MODIFIED):
// - Holds REAL entity "ammo" in SlotManager slots (SimulationState.NONE)
// - Fire by INPUT (button), not by Action
// - Reload by Action (consumes inventory item and loads 1 entity)
// - IMPORTANT CHANGE: Fire logic is now "GRENADE-STYLE ACTIVATION":
//    Detach -> transform -> offsets/dispersion -> SIMULATION -> Activate() -> BaseTriggerComponent.SetLive()
// - No ProjectileMoveComponent.Launch() anymore (we arm the entity instead)
// =========================================================


// =========================================================
// 1) Slot type for SlotManager
// =========================================================
class CLBL_LauncherProjectileSlotInfo : EntitySlotInfo {}

class CLBL_LauncherPendingActivation : Managed
{
	IEntity projectileEntity;
	vector launchDirection = "0 0 1";
	vector parentVelocity = "0 0 0";
	int playerId;
	int activateTick;
}


// =========================================================
// 2) Component
// =========================================================
[ComponentEditorProps(category: "CIE/Launcher", description: "WCS-style launcher: holds entity in SlotManager and fires by input (grenade-style arm).")]
class CLBL_LauncherComponentClass : ScriptComponentClass {}

class CLBL_LauncherComponent : ScriptComponent
{
	// -----------------------
	// CONFIG (PUBLIC so Actions can read)
	// -----------------------

	[Attribute("FireLauncher", desc: "Input action name for firing (must exist in input config).", category: "Input")]
	string m_sFireInputAction;

	[Attribute("", UIWidgets.ResourceNamePicker, "Entity prefab (.et) to load & 'arm' on fire", "et", category: "Projectile")]
	ResourceName m_ProjectilePrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "Inventory item prefab to consume on reload (.et)", "et", category: "Reload")]
	ResourceName m_ConsumeItemPrefab;

	[Attribute("1", desc: "How many entities to load per reload action", category: "Reload")]
	int m_iReloadCount;

	[Attribute("0 0 0", category: "Launch", desc: "Local offset applied at fire time. X=right Y=up Z=forward (in entity basis).")]
	vector m_vFireOffsetLS;

	[Attribute("0 0 0", category: "Launch", desc: "Local rotation degrees applied at fire time (pitch yaw roll).")]
	vector m_vFireAnglesLS;

	[Attribute("0 0 0", category: "Launch", desc: "Random dispersion in degrees (pitch yaw roll max).")]
	vector m_vDispersionDeg;

	[Attribute("0.0", category: "Launch", desc: "Forward offset along axis2 to avoid collision (meters).")]
	float m_fLaunchOffset;

	[Attribute("true", category: "Launch", desc: "Inherit parent velocity (kept, but NOT used for Launch() now).")]
	bool m_bInheritParentVelocity;

	[Attribute("1.0", category: "Launch", desc: "Scale for inherited parent velocity if enabled (kept, but NOT used for Launch() now).")]
	float m_fParentVelocityScale;

	[Attribute("true", category: "Launch", desc: "Set instigator on explosive trigger when firing.")]
	bool m_bSetInstigator;

	[Attribute("true", category: "Launch", desc: "Release the projectile into physics first, then activate/launch it after a short delay.")]
	bool m_bDelayedActivation;

	[Attribute("180", category: "Launch", desc: "Delayed activation time in milliseconds.")]
	int m_iActivationDelayMs;

	[Attribute("0.35", category: "Launch", desc: "Forward release speed before delayed activation.")]
	float m_fPreLaunchForwardSpeed;

	[Attribute("0.15", category: "Launch", desc: "Downward release speed before delayed activation.")]
	float m_fPreLaunchDownwardSpeed;

	[Attribute("false", category: "Debug")]
	bool m_bDebug;

	// -----------------------
	// RUNTIME
	// -----------------------
	protected InputManager m_Input;
	protected bool m_bPressedLast;

	protected ref array<ref EntitySlotInfo> m_aSlots = {};
	protected ref array<ref CLBL_LauncherPendingActivation> m_aPendingActivations = {};
	protected RplComponent m_RplComp;

	// ------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		SetEventMask(owner, EntityEvent.INIT | EntityEvent.FRAME);
	}

	// ------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		m_Input = GetGame().GetInputManager();
		m_RplComp = RplComponent.Cast(owner.FindComponent(RplComponent));

		CacheSlots();
		m_bPressedLast = false;
	}

	// ------------------------------------------------------------
	protected void CacheSlots()
	{
		m_aSlots.Clear();

		SlotManagerComponent sm = SlotManagerComponent.Cast(GetOwner().FindComponent(SlotManagerComponent));
		if (!sm)
			return;

		array<EntitySlotInfo> all = {};
		sm.GetSlotInfos(all);

		foreach (EntitySlotInfo s : all)
		{
			if (!s || !s.IsEnabled())
				continue;
			if (!s.IsInherited(CLBL_LauncherProjectileSlotInfo))
				continue;

			m_aSlots.Insert(s);
		}
	}

	// ------------------------------------------------------------
	protected void CLBL_Log(string s)
	{
		if (m_bDebug)
			Print("[CLBL_Launcher] " + s);
	}

	protected IEntity CLBL_GetPlayerControlledEntitySafe(int playerId)
	{
		PlayerManager pm = GetGame().GetPlayerManager();
		if (!pm)
			return null;

		return pm.GetPlayerControlledEntity(playerId);
	}

	protected vector CLBL_GetEntityVelocity(IEntity ent)
	{
		if (!ent)
			return vector.Zero;

		Physics physics = ent.GetPhysics();
		if (!physics)
			return vector.Zero;

		return physics.GetVelocity();
	}

	protected void CLBL_SetEntityVelocity(IEntity ent, vector velocity)
	{
		if (!ent)
			return;

		Physics physics = ent.GetPhysics();
		if (!physics)
			return;

		physics.ChangeSimulationState(SimulationState.SIMULATION);
		physics.SetVelocity(velocity);
	}

	protected void CLBL_AssignProjectileOwnership(IEntity projectileEnt, int playerId)
	{
		if (!projectileEnt)
			return;

		Instigator instigator = null;

		ProjectileMoveComponent move = ProjectileMoveComponent.Cast(projectileEnt.FindComponent(ProjectileMoveComponent));
		if (move)
			instigator = move.GetInstigator();

		BaseTriggerComponent trigger = BaseTriggerComponent.Cast(projectileEnt.FindComponent(BaseTriggerComponent));
		if (!instigator && trigger)
			instigator = trigger.GetInstigator();

		SCR_ExplosiveTriggerComponent explosiveTrigger = SCR_ExplosiveTriggerComponent.Cast(projectileEnt.FindComponent(SCR_ExplosiveTriggerComponent));
		if (!instigator && explosiveTrigger)
			instigator = explosiveTrigger.GetInstigator();

		if (!instigator)
			return;

		IEntity operatorEntity = CLBL_GetPlayerControlledEntitySafe(playerId);
		if (operatorEntity)
			instigator.SetInstigator(operatorEntity);
		else
			instigator.SetInstigatorByPlayerID(playerId);

		if (move)
			move.SetInstigator(instigator);

		if (trigger)
			trigger.SetInstigator(instigator);
	}

	protected void CLBL_ProcessPendingActivations_Server()
	{
		int now = System.GetTickCount();

		for (int i = m_aPendingActivations.Count() - 1; i >= 0; i--)
		{
			CLBL_LauncherPendingActivation pending = m_aPendingActivations[i];
			if (!pending || !pending.projectileEntity)
			{
				m_aPendingActivations.Remove(i);
				continue;
			}

			if (now < pending.activateTick)
				continue;

			CLBL_ActivateProjectile_Server(pending.projectileEntity, pending.playerId, pending.launchDirection, pending.parentVelocity);
			m_aPendingActivations.Remove(i);
		}

		if (m_aPendingActivations.Count() == 0)
			GetGame().GetCallqueue().Remove(CLBL_ProcessPendingActivations_Server);
	}

	protected void CLBL_BeginPendingActivation_Server(IEntity projectileEnt, int playerId, vector launchDirection, vector parentVelocity)
	{
		if (!projectileEnt)
			return;

		vector releaseVelocity = vector.Zero;
		if (m_bInheritParentVelocity)
			releaseVelocity = parentVelocity * m_fParentVelocityScale;

		releaseVelocity = releaseVelocity + launchDirection * m_fPreLaunchForwardSpeed;
		releaseVelocity[1] = releaseVelocity[1] - m_fPreLaunchDownwardSpeed;
		CLBL_SetEntityVelocity(projectileEnt, releaseVelocity);

		CLBL_LauncherPendingActivation pending = new CLBL_LauncherPendingActivation();
		pending.projectileEntity = projectileEnt;
		pending.playerId = playerId;
		pending.launchDirection = launchDirection;
		pending.parentVelocity = parentVelocity;
		pending.activateTick = System.GetTickCount() + Math.Max(m_iActivationDelayMs, 0);

		bool startPump = (m_aPendingActivations.Count() == 0);
		m_aPendingActivations.Insert(pending);

		if (startPump)
			GetGame().GetCallqueue().CallLater(CLBL_ProcessPendingActivations_Server, 25, true);
	}

	protected void CLBL_ActivateProjectile_Server(IEntity projectileEnt, int playerId, vector launchDirection, vector parentVelocity)
	{
		if (!projectileEnt)
			return;

		GenericEntity ge = GenericEntity.Cast(projectileEnt);
		if (ge)
			ge.Activate();

		CLBL_AssignProjectileOwnership(projectileEnt, playerId);

		IEntity operatorEntity = CLBL_GetPlayerControlledEntitySafe(playerId);
		ProjectileMoveComponent move = ProjectileMoveComponent.Cast(projectileEnt.FindComponent(ProjectileMoveComponent));
		if (move)
			move.Launch(launchDirection, parentVelocity, 0.0, projectileEnt, operatorEntity, GetOwner(), null, null);

		BaseTriggerComponent trig = BaseTriggerComponent.Cast(projectileEnt.FindComponent(BaseTriggerComponent));
		if (trig)
			trig.SetLive();
	}

	// ------------------------------------------------------------
	// INPUT fire (client only)
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		if (!m_Input)
			return;

		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!pc)
			return;

		// simple local control check
		IEntity controlled = pc.GetControlledEntity();
		if (!controlled)
			return;

		IEntity root = owner.GetRootParent();
		if (controlled != owner && controlled != root)
			return;

		float v = m_Input.GetActionValue(m_sFireInputAction);
		bool pressed = (v == 1);

		if (pressed && !m_bPressedLast)
		{
			pc.CLBL_LauncherFire(owner);
		}

		m_bPressedLast = pressed;
	}

	// ============================================================
	// SERVER: Reload
	// ============================================================
	void CLBL_Reload_Server(int playerId)
	{
		if (!Replication.IsServer())
			return;

		if (m_ProjectilePrefab.IsEmpty())
		{
			CLBL_Log("Projectile prefab empty");
			return;
		}

		int count = m_iReloadCount;
		if (count <= 0) count = 1;

		// consume items if required
		if (!m_ConsumeItemPrefab.IsEmpty())
		{
			PlayerManager pm = GetGame().GetPlayerManager();
			if (!pm) return;

			IEntity user = pm.GetPlayerControlledEntity(playerId);
			if (!user) return;

			for (int i = 0; i < count; i++)
			{
				if (!CLBL_ConsumeOne(user, m_ConsumeItemPrefab))
				{
					CLBL_Log("Not enough items to reload");
					return;
				}

				if (!CLBL_LoadOneProjectileEntity())
					return;
			}
		}
		else
		{
			for (int j = 0; j < count; j++)
			{
				if (!CLBL_LoadOneProjectileEntity())
					return;
			}
		}
	}

	protected bool CLBL_ConsumeOne(IEntity user, ResourceName prefabToConsume)
	{
		InventoryStorageManagerComponent inv = InventoryStorageManagerComponent.Cast(user.FindComponent(InventoryStorageManagerComponent));
		if (!inv) return false;

		ref array<IEntity> items = {};
		inv.GetItems(items);

		foreach (IEntity it : items)
		{
			if (!it) continue;
			if (it.GetPrefabData().GetPrefabName() == prefabToConsume)
			{
				SCR_EntityHelper.DeleteEntityAndChildren(it);
				return true;
			}
		}
		return false;
	}

	protected bool CLBL_LoadOneProjectileEntity()
	{
		// find free slot
		EntitySlotInfo freeSlot;
		foreach (EntitySlotInfo s : m_aSlots)
		{
			if (!s) continue;
			if (!s.GetAttachedEntity())
			{
				freeSlot = s;
				break;
			}
		}

		if (!freeSlot)
		{
			CLBL_Log("No free projectile slots");
			return false;
		}

		Resource res = Resource.Load(m_ProjectilePrefab);
		if (!res || !res.IsValid())
		{
			CLBL_Log("Invalid resource: " + m_ProjectilePrefab);
			return false;
		}

		IEntity projEnt = GetGame().SpawnEntityPrefab(res);
		if (!projEnt)
		{
			CLBL_Log("Spawn projectile failed");
			return false;
		}

		freeSlot.AttachEntity(projEnt);

		Physics ph = projEnt.GetPhysics();
		if (ph)
			ph.ChangeSimulationState(SimulationState.NONE); // HOLD like WCS

		return true;
	}

	// ============================================================
	// SERVER: Fire (GRENADE-STYLE activation)
	// ============================================================
	void CLBL_Fire_Server(int playerId)
	{
		if (!Replication.IsServer())
			return;

		// find next loaded projectile
		EntitySlotInfo loadedSlot;
		IEntity projectileEnt;

		foreach (EntitySlotInfo s : m_aSlots)
		{
			if (!s) continue;
			IEntity ent = s.GetAttachedEntity();
			if (ent)
			{
				loadedSlot = s;
				projectileEnt = ent;
				break;
			}
		}

		if (!loadedSlot || !projectileEnt)
		{
			CLBL_Log("No projectile loaded");
			return;
		}

		// DETACH like WCS
		loadedSlot.DetachEntity();

		// transform (current)
		vector tr[4];
		projectileEnt.GetTransform(tr);

		// DISPERSION (deg -> rad)
		vector dispRad = vector.Zero;
		if (m_vDispersionDeg != "0 0 0")
		{
			dispRad = Vector(
				Math.RandomFloatInclusive(-m_vDispersionDeg[0], m_vDispersionDeg[0]) * Math.DEG2RAD,
				Math.RandomFloatInclusive(-m_vDispersionDeg[1], m_vDispersionDeg[1]) * Math.DEG2RAD,
				Math.RandomFloatInclusive(-m_vDispersionDeg[2], m_vDispersionDeg[2]) * Math.DEG2RAD
			);
		}

		// apply dispersion rotation
		CLBL_RotateBasisLocal(tr, dispRad);

		// apply custom local rotation (deg -> rad)
		if (m_vFireAnglesLS != "0 0 0")
			CLBL_RotateBasisLocal(tr, m_vFireAnglesLS * Math.DEG2RAD);

		// forward offset like WCS
		if (m_fLaunchOffset > 0.0)
			tr[3] = tr[3] + tr[2] * m_fLaunchOffset;

		// local offset (right/up/fwd)
		if (m_vFireOffsetLS != "0 0 0")
			tr[3] = tr[3] + tr[0] * m_vFireOffsetLS[0] + tr[1] * m_vFireOffsetLS[1] + tr[2] * m_vFireOffsetLS[2];

		projectileEnt.SetTransform(tr);

		// enable physics
		Physics ph2 = projectileEnt.GetPhysics();
		if (ph2)
			ph2.ChangeSimulationState(SimulationState.SIMULATION);

		vector launchDirection = tr[2];
		launchDirection.Normalize();
		vector parentVelocity = CLBL_GetEntityVelocity(GetOwner());

		if (m_bSetInstigator)
			CLBL_AssignProjectileOwnership(projectileEnt, playerId);

		if (m_bDelayedActivation)
		{
			CLBL_BeginPendingActivation_Server(projectileEnt, playerId, launchDirection, parentVelocity);
			return;
		}

		CLBL_ActivateProjectile_Server(projectileEnt, playerId, launchDirection, parentVelocity);
	}

	// ============================================================
	// Basis rotation helper (no SCR_Math3D dependency)
	// anglesRad = (pitchX, yawY, rollZ) in radians in LOCAL space
	// ============================================================
	protected void CLBL_RotateBasisLocal(inout vector tr[4], vector anglesRad)
	{
		vector rr, uu, ff;
		CLBL_AnglesToBasis_Rad(anglesRad, rr, uu, ff);

		vector br = tr[0];
		vector bu = tr[1];
		vector bf = tr[2];

		tr[0] = br * rr[0] + bu * rr[1] + bf * rr[2];
		tr[1] = br * uu[0] + bu * uu[1] + bf * uu[2];
		tr[2] = br * ff[0] + bu * ff[1] + bf * ff[2];
	}

	// anglesRad = (pitch, yaw, roll)
	protected void CLBL_AnglesToBasis_Rad(vector anglesRad, out vector right, out vector up, out vector fwd)
	{
		float pitch = anglesRad[0];
		float yaw   = anglesRad[1];
		float roll  = anglesRad[2];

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

	// ============================================================
	// Replication: store attached entities by RplId (one per slot)
	// ============================================================
	override protected bool RplSave(ScriptBitWriter writer)
	{
		foreach (EntitySlotInfo s : m_aSlots)
		{
			IEntity ent = s.GetAttachedEntity();
			if (ent)
			{
				RplComponent r = RplComponent.Cast(ent.FindComponent(RplComponent));
				if (r)
					writer.WriteRplId(r.Id());
				else
					writer.WriteRplId(RplId.Invalid());
			}
			else
			{
				writer.WriteRplId(RplId.Invalid());
			}
		}
		return true;
	}

	override protected bool RplLoad(ScriptBitReader reader)
	{
		if (m_aSlots.IsEmpty())
			CacheSlots();

		for (int i = 0; i < m_aSlots.Count(); i++)
		{
			RplId id;
			reader.ReadRplId(id);

			if (!id.IsValid())
				continue;

			RplComponent rpl = RplComponent.Cast(Replication.FindItem(id));
			if (!rpl) continue;

			IEntity ent = rpl.GetEntity();
			if (!ent) continue;

			EntitySlotInfo s = m_aSlots[i];
			if (s && !s.GetAttachedEntity())
				s.AttachEntity(ent);
		}
		return true;
	}

	override protected void OnDelete(IEntity owner)
	{
		GetGame().GetCallqueue().Remove(CLBL_ProcessPendingActivations_Server);
		super.OnDelete(owner);
	}
}


// ============================================================
// 3) Reload Action (Action menu) - consumes item and loads entity(ies)
// ============================================================
class CLBL_LauncherReloadAction : SCR_InventoryAction
{
	protected CLBL_LauncherComponent m_Launcher;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Launcher = CLBL_LauncherComponent.Cast(pOwnerEntity.FindComponent(CLBL_LauncherComponent));
	}

	override bool CanBeShownScript(IEntity user)
	{
		if (!m_Launcher)
			return false;

		if (m_Launcher.m_ProjectilePrefab.IsEmpty())
			return false;

		SlotManagerComponent sm = SlotManagerComponent.Cast(m_Launcher.GetOwner().FindComponent(SlotManagerComponent));
		if (!sm) return false;

		array<EntitySlotInfo> all = {};
		sm.GetSlotInfos(all);

		bool hasSlot = false;
		bool hasFree = false;

		foreach (EntitySlotInfo s : all)
		{
			if (!s || !s.IsEnabled()) continue;
			if (!s.IsInherited(CLBL_LauncherProjectileSlotInfo)) continue;

			hasSlot = true;
			if (!s.GetAttachedEntity())
				hasFree = true;
		}

		if (!hasSlot || !hasFree)
			return false;

		// if no consume required -> always show
		if (m_Launcher.m_ConsumeItemPrefab.IsEmpty())
			return true;

		InventoryStorageManagerComponent inv = InventoryStorageManagerComponent.Cast(user.FindComponent(InventoryStorageManagerComponent));
		if (!inv) return false;

		ref array<IEntity> items = {};
		inv.GetItems(items);

		foreach (IEntity it : items)
		{
			if (it && it.GetPrefabData().GetPrefabName() == m_Launcher.m_ConsumeItemPrefab)
				return true;
		}

		return false;
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!pc)
			return;

		pc.CLBL_LauncherReload(pOwnerEntity, SCR_PlayerController.GetLocalPlayerId());
	}
}


// ============================================================
// 4) PlayerController RPC bridge
// ============================================================
modded class SCR_PlayerController
{
	// CLIENT -> SERVER fire
	void CLBL_LauncherFire(IEntity launcherEntity)
	{
		Rpc(CLBL_LauncherFire_S, GetRplId(launcherEntity), GetLocalPlayerId());
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	void CLBL_LauncherFire_S(RplId launcherId, int playerId)
	{
		RplComponent rpl = RplComponent.Cast(Replication.FindItem(launcherId));
		if (!rpl)
			return;

		IEntity launcherEntity = rpl.GetEntity();
		if (!launcherEntity)
			return;

		CLBL_LauncherComponent launcher = CLBL_LauncherComponent.Cast(launcherEntity.FindComponent(CLBL_LauncherComponent));
		if (!launcher)
			return;

		launcher.CLBL_Fire_Server(playerId);
	}

	// CLIENT -> SERVER reload
	void CLBL_LauncherReload(IEntity launcherEntity, int playerId)
	{
		Rpc(CLBL_LauncherReload_S, GetRplId(launcherEntity), playerId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	void CLBL_LauncherReload_S(RplId launcherId, int playerId)
	{
		RplComponent rpl = RplComponent.Cast(Replication.FindItem(launcherId));
		if (!rpl)
			return;

		IEntity launcherEntity = rpl.GetEntity();
		if (!launcherEntity)
			return;

		CLBL_LauncherComponent launcher = CLBL_LauncherComponent.Cast(launcherEntity.FindComponent(CLBL_LauncherComponent));
		if (!launcher)
			return;

		launcher.CLBL_Reload_Server(playerId);
	}
}
