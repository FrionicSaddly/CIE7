class CIE_TakeDrone : SCR_ScriptedUserAction
{
	[Attribute("", UIWidgets.Object, "Drone")]
	protected ResourceName resourceName;
	
	[Attribute("", UIWidgets.Slider, "Drone", desc: "Quantity", params: "1 100 1")]
	protected int resourceQuantity;
	
	[Attribute("", UIWidgets.Object, "Additional Drones (used for random selection)")]
	protected ref array<ResourceName> m_aAdditionalResources;
	
	[Attribute("0", UIWidgets.CheckBox, "Use Random Resource (picks randomly from main + additional list)")]
	protected bool m_bUseRandomResource;
	
	[Attribute(SCR_ECharacterRank.PRIVATE.ToString(), uiwidget: UIWidgets.ComboBox, desc: "Player Rank", enums: ParamEnumArray.FromEnum(SCR_ECharacterRank))]
	protected SCR_ECharacterRank RequiredRank;
	
	[Attribute(defvalue: "10", uiwidget: UIWidgets.Slider, desc: "Cooldown (s)", params: "0 10000 1")]
	protected float m_fCooldownTime;
	
	[Attribute(defvalue: "TakeDrone", uiwidget: UIWidgets.EditBox, desc: "Cooldown ID")]
	protected string m_sCooldownId;
	
	[Attribute(defvalue: "", uiwidget: UIWidgets.EditBox, desc: "Faction Key")]
	protected string m_factionKey;
	
	protected string m_sBaseDisplayName;
	
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		super.Init(pOwnerEntity, pManagerComponent);
		UIInfo uiInfo = GetUIInfo();
		if (uiInfo)
			m_sBaseDisplayName = uiInfo.GetName();
	}
	
	protected ResourceName GetResourceToSpawn()
	{
		if (!m_bUseRandomResource)
			return resourceName;
		
		array<ResourceName> allResources = {};
		
		if (resourceName != "")
			allResources.Insert(resourceName);
		
		if (m_aAdditionalResources)
		{
			foreach (ResourceName res : m_aAdditionalResources)
			{
				if (res != "")
					allResources.Insert(res);
			}
		}
		
		if (allResources.IsEmpty())
			return "";
		
		int randomIndex = Math.RandomInt(0, allResources.Count());
		return allResources[randomIndex];
	}
		
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer())
			return;
		if (!CanBePerformedScript(pUserEntity))
			return;
		
		SCR_InventoryStorageManagerComponent genericInventoryManager = SCR_InventoryStorageManagerComponent.Cast(pUserEntity.FindComponent(SCR_InventoryStorageManagerComponent));
		if (!genericInventoryManager)
			return;
		
		PerformActionInternal(genericInventoryManager, pOwnerEntity, pUserEntity);
	}
	
	protected void PerformActionInternal(SCR_InventoryStorageManagerComponent manager, IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!manager)
			return;
		
		PlayerManager playerManager = GetGame().GetPlayerManager();
		if (!playerManager)
			return;
		
		int playerId = playerManager.GetPlayerIdFromControlledEntity(pUserEntity);
		if (playerId == 0)
			return;
		
		PlayerController pc = playerManager.GetPlayerController(playerId);
		if (!pc)
			return;
		
		CIE_CooldownComponent cooldownComp = CIE_CooldownComponent.Cast(pc.FindComponent(CIE_CooldownComponent));
		if (!cooldownComp)
			return;
		
		for (int i = 1; i <= resourceQuantity; i++)
		{
			string droneKey = m_sCooldownId + "_" + i.ToString();
			if (!cooldownComp.IsOnCooldown(droneKey))
			{
				ResourceName selectedResource = GetResourceToSpawn();
				if (selectedResource == "")
					return;
				
				if (manager.TrySpawnPrefabToStorage(selectedResource))
				{
					cooldownComp.SetCooldown(droneKey, m_fCooldownTime);
					PrintFormat("[CIE Drones System] Name: %1 ID: %2 took drone %3, Cooldown key: %4 set to %5",
						GetGame().GetPlayerManager().GetPlayerName(playerId),
						cooldownComp.GetPlayerIdentity(playerId),
						selectedResource,
						droneKey,
						m_fCooldownTime);
				}
				return;
			}
		}
		
		PrintFormat("[CIE Drones System] Name: %1 ID: %2: All drone slots are on cooldown.",
			GetGame().GetPlayerManager().GetPlayerName(playerId),
			cooldownComp.GetPlayerIdentity(playerId));
	}
	
	override bool CanBePerformedScript(IEntity user)
	{
		SCR_ChimeraCharacter userChar = SCR_ChimeraCharacter.Cast(user);
		if (!userChar)
			return false;
	
		SCR_Faction userFaction = SCR_Faction.Cast(userChar.GetFaction());
		if (!userFaction)
			return false;
	
		string requiredRankName = userFaction.GetRankName(RequiredRank);
		
		UIInfo uiInfo = GetUIInfo();
		if (uiInfo)
			uiInfo.SetName(m_sBaseDisplayName + " (" + requiredRankName + ")");
		
		PlayerManager playerManager = GetGame().GetPlayerManager();
		if (!playerManager)
			return false;
			
		int playerId = playerManager.GetPlayerIdFromControlledEntity(user);
		if (playerId == 0)
			return false;
			
		PlayerController pc = playerManager.GetPlayerController(playerId);
		if (!pc)
			return false;
		
		CIE_CooldownComponent cooldownComp = CIE_CooldownComponent.Cast(pc.FindComponent(CIE_CooldownComponent));
		int maxDrones = Math.Max(resourceQuantity, 1);
		int availableDrones = 0;
		float shortestCooldown = float.MAX;
	
		if (cooldownComp)
		{
			for (int i = 1; i <= resourceQuantity; i++)
			{
				string droneKey = m_sCooldownId + "_" + i.ToString();
				if (!cooldownComp.IsOnCooldown(droneKey))
					availableDrones++;
				else
				{
					float timeLeft = cooldownComp.GetCooldownRemaining(droneKey);
					if (timeLeft < shortestCooldown)
						shortestCooldown = timeLeft;
				}
			}
		}
	
		if (availableDrones == 0)
		{
			uiInfo.SetName(m_sBaseDisplayName + " (Cooldown " + Math.Ceil(shortestCooldown).ToString() + "s)");
			return false;
		}
	
		SCR_ECharacterRank currentRank = SCR_CharacterRankComponent.GetCharacterRank(user);
		if (currentRank < RequiredRank)
		{
			string currentRankName = userFaction.GetRankName(currentRank);
			SetCannotPerformReason(WidgetManager.Translate("#CIE-DS_RankTooLow", currentRankName, requiredRankName));
			return false;
		}
		
		SCR_InventoryStorageManagerComponent genericInventoryManager = SCR_InventoryStorageManagerComponent.Cast(user.FindComponent(SCR_InventoryStorageManagerComponent));
		if (!genericInventoryManager)
			return false;
		
		if (m_bUseRandomResource)
		{
			bool anyFits = false;
			
			if (resourceName != "" && genericInventoryManager.CanInsertResource(resourceName))
				anyFits = true;
			
			if (!anyFits && m_aAdditionalResources)
			{
				foreach (ResourceName res : m_aAdditionalResources)
				{
					if (res != "" && genericInventoryManager.CanInsertResource(res))
					{
						anyFits = true;
						break;
					}
				}
			}
			
			if (!anyFits)
			{
				SetCannotPerformReason("#CIE-DS_NotEnoughSpace");
				return false;
			}
		}
		else
		{
			if (!genericInventoryManager.CanInsertResource(resourceName))
			{
				SetCannotPerformReason("#CIE-DS_NotEnoughSpace");
				return false;
			}
		}
	
		uiInfo.SetName(m_sBaseDisplayName + " (" + availableDrones.ToString() + "/" + maxDrones.ToString() + ")");
		return true;
	}
	
	override bool CanBeShownScript(IEntity user)
	{
		super.CanBeShownScript(user);
		return IsUserFactionSame(user);
	}
	
	bool IsUserFactionSame(notnull IEntity user)
	{
		if (m_factionKey == "")
			return true;
		
		Faction userFaction = GetEntityFaction(user);
		if (!userFaction)
			return false;

		return m_factionKey == userFaction.GetFactionKey();
	}
	
	protected Faction GetEntityFaction(notnull IEntity ent)
	{
		FactionAffiliationComponent factionComp = FactionAffiliationComponent.Cast(ent.FindComponent(FactionAffiliationComponent));

		while (!factionComp && ent)
		{
			ent = ent.GetParent();
			if (ent)
				factionComp = FactionAffiliationComponent.Cast(ent.FindComponent(FactionAffiliationComponent));
		}

		if (!factionComp)
			return null;

		Faction faction = factionComp.GetAffiliatedFaction();
		if (!faction)
			faction = factionComp.GetDefaultAffiliatedFaction();

		return faction;
	}
}