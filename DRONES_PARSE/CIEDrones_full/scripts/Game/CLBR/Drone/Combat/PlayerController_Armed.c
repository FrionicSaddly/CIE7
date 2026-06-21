modded class SCR_PlayerController
{
	override protected void UpdateLocalPlayerController()
	{
		super.UpdateLocalPlayerController();

		m_bIsLocalPlayerController = this == GetGame().GetPlayerController();
		if (!m_bIsLocalPlayerController)
			return;

		// ТУТ НЕ обязательно AddActionListener, потому что компонент читает GetActionValue().
		// Но можешь оставить, если тебе так удобнее.
	}

	// Вызывается компонентом на клиенте
	void RequestDetonateDrone(RplId droneId)
	{
		Rpc(RpcDo_RequestDetonateDrone, droneId, GetPlayerId());
	}

	// На сервере: просим менеджер сделать подрыв
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	void RpcDo_RequestDetonateDrone(RplId droneId, int playerId)
	{
		Print("[CLBR] RequestDetonateDrone_S pid=" + playerId);
		SAL_DroneConnectionManager dm = SAL_DroneConnectionManager.GetInstance();
		if (!dm)
			return;

		dm.ExplodeDroneInstant_Server(droneId, playerId);
	}
}
