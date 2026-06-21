class CIE7_DC_FPVDisconnectAction : ScriptedUserAction
{
	[Attribute("1", UIWidgets.CheckBox, "Drone enters autoland instead of immediate release")]
	protected bool m_bAutolandOnDisconnect;

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!pOwnerEntity || !pUserEntity)
			return;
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
			return;
		if (pOwnerEntity.FindComponent(CIE7_DC_FPVControllerComponent))
		{
			RplComponent controllerRpl = RplComponent.Cast(pOwnerEntity.FindComponent(RplComponent));
			if (controllerRpl)
				pc.DC_FPV_SetControllerLinked(false, controllerRpl.Id());
			if (Replication.IsServer())
			{
				CIE7_DC_FPVSessionManager mgr = CIE7_DC_FPVSessionManager.GetInstance();
				if (mgr)
					mgr.StopSession(playerId, true);
			}
			return;
		}
		if (pOwnerEntity.FindComponent(CIE7_DC_FPVGogglesComponent))
		{
			pc.DC_FPV_SetGogglesLinked(false);
			if (Replication.IsServer())
			{
				CIE7_DC_FPVSessionManager mgr = CIE7_DC_FPVSessionManager.GetInstance();
				if (mgr)
					mgr.StopSession(playerId, true);
			}
			else
				pc.DC_FPV_StopMode();
			return;
		}
		if (pOwnerEntity.FindComponent(CIE7_DC_FPVDroneComponent))
		{
			Print(string.Format("[CIE7 FPV] Requesting drone session stop playerId=%1 autoland=%2", playerId, m_bAutolandOnDisconnect));
			pc.DC_FPV_RequestStopSession(m_bAutolandOnDisconnect);
		}
	}

	override bool CanBeShownScript(IEntity user)
	{
		IEntity owner = GetOwner();
		if (!owner)
			return false;
		return owner.FindComponent(CIE7_DC_FPVControllerComponent) != null || owner.FindComponent(CIE7_DC_FPVGogglesComponent) != null || owner.FindComponent(CIE7_DC_FPVDroneComponent) != null;
	}

	override bool GetActionNameScript(out string outName)
	{
		IEntity owner = GetOwner();
		if (!owner)
			return false;

		if (owner.FindComponent(CIE7_DC_FPVControllerComponent))
			outName = "Unlink FPV Controller";
		else if (owner.FindComponent(CIE7_DC_FPVGogglesComponent))
			outName = "Unlink FPV Goggles";
		else if (owner.FindComponent(CIE7_DC_FPVDroneComponent))
			outName = "Disconnect FPV Drone";
		else
			return false;

		return true;
	}
}
