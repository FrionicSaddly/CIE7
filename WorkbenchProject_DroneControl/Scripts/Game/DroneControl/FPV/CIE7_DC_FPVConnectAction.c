class CIE7_DC_FPVConnectAction : SCR_InventoryAction
{
	protected IEntity m_DC_FPVOwner;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_DC_FPVOwner = pOwnerEntity;
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!pOwnerEntity || !pUserEntity)
			return;
		Print(string.Format("[CIE7 FPV] Connect action owner=%1 user=%2", pOwnerEntity, pUserEntity));

		PlayerManager pm = GetGame().GetPlayerManager();
		if (!pm)
			return;

		int playerId = pm.GetPlayerIdFromControlledEntity(pUserEntity);
		SCR_PlayerController pc = SCR_PlayerController.DC_GetByPlayerId(playerId);
		if (!pc)
		{
			pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
			if (pc)
				playerId = pc.GetPlayerId();
		}
		if (!pc)
		{
			Print(string.Format("[CIE7 FPV] Connect action has no player controller. playerId=%1", playerId), LogLevel.WARNING);
			return;
		}

		CIE7_DC_FPVControllerComponent controller = CIE7_DC_FPVControllerComponent.Cast(pOwnerEntity.FindComponent(CIE7_DC_FPVControllerComponent));
		if (controller)
		{
			RplComponent controllerRpl = RplComponent.Cast(pOwnerEntity.FindComponent(RplComponent));
			if (!controllerRpl)
			{
				pc.DC_FPV_NotifyConnectResult(CIE7_DC_EFPVConnectResult.NO_RPL);
				return;
			}
			if (!controller.CanLink())
			{
				pc.DC_FPV_SetControllerLinked(false, controllerRpl.Id());
				pc.DC_FPV_NotifyConnectResult(CIE7_DC_EFPVConnectResult.NO_CONTROLLER);
				return;
			}
			if (!controller.IsHeldBy(pUserEntity))
			{
				pc.DC_FPV_SetControllerLinked(false, controllerRpl.Id());
				pc.DC_FPV_NotifyConnectResult(CIE7_DC_EFPVConnectResult.CONTROLLER_NOT_IN_HAND);
				return;
			}
			pc.DC_FPV_SetControllerLinked(true, controllerRpl.Id());
			pc.DC_FPV_NotifyConnectResult(CIE7_DC_EFPVConnectResult.OK);
			return;
		}

		CIE7_DC_FPVGogglesComponent goggles = CIE7_DC_FPVGogglesComponent.Cast(pOwnerEntity.FindComponent(CIE7_DC_FPVGogglesComponent));
		if (goggles)
		{
			pc.DC_FPV_SetGogglesLinked(goggles.CanLink());
			if (goggles.CanLink())
				pc.DC_FPV_NotifyConnectResult(CIE7_DC_EFPVConnectResult.OK);
			else
				pc.DC_FPV_NotifyConnectResult(CIE7_DC_EFPVConnectResult.NO_GOGGLES);
			return;
		}

		if (pOwnerEntity.FindComponent(CIE7_DC_FPVDroneComponent))
		{
			if (pc.DC_FPV_IsModeActive())
			{
				Print(string.Format("[CIE7 FPV] Requesting drone session stop from connect action playerId=%1", playerId));
				pc.DC_FPV_RequestStopSession(true);
				return;
			}

			RplComponent droneRpl = RplComponent.Cast(pOwnerEntity.FindComponent(RplComponent));
			if (!droneRpl)
			{
				pc.DC_FPV_NotifyConnectResult(CIE7_DC_EFPVConnectResult.NO_RPL);
				return;
			}

			Print(string.Format("[CIE7 FPV] Requesting drone session droneRpl=%1 playerId=%2", droneRpl.Id(), playerId));
			pc.DC_FPV_RequestStartSession(droneRpl.Id());
		}
	}

	override bool CanBePerformedScript(IEntity user)
	{
		IEntity owner = GetOwner();
		if (!owner)
			owner = m_DC_FPVOwner;
		return owner && (owner.FindComponent(CIE7_DC_FPVControllerComponent) != null || owner.FindComponent(CIE7_DC_FPVGogglesComponent) != null || owner.FindComponent(CIE7_DC_FPVDroneComponent) != null);
	}

	override bool CanBeShownScript(IEntity user)
	{
		IEntity owner = GetOwner();
		if (!owner)
			owner = m_DC_FPVOwner;
		if (!owner)
			return false;
		return owner.FindComponent(CIE7_DC_FPVControllerComponent) != null || owner.FindComponent(CIE7_DC_FPVGogglesComponent) != null || owner.FindComponent(CIE7_DC_FPVDroneComponent) != null;
	}

	override bool GetActionNameScript(out string outName)
	{
		IEntity owner = GetOwner();
		if (!owner)
			owner = m_DC_FPVOwner;
		if (!owner)
			return false;

		if (owner.FindComponent(CIE7_DC_FPVControllerComponent))
			outName = "Link FPV Controller";
		else if (owner.FindComponent(CIE7_DC_FPVGogglesComponent))
			outName = "Link FPV Goggles";
		else if (owner.FindComponent(CIE7_DC_FPVDroneComponent))
		{
			SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
			if (pc && pc.DC_FPV_IsModeActive())
				outName = "Disconnect FPV Drone";
			else
				outName = "Connect FPV Drone";
		}
		else
			return false;

		return true;
	}
}
