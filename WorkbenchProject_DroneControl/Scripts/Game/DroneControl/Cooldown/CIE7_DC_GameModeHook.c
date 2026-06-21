modded class SCR_BaseGameMode : BaseGameMode
{
	protected ref CIE7_DC_CooldownManager m_DC_CooldownManager;
	protected ref CIE7_DC_FPVSessionManager m_DC_FPVSessionManager;
#ifdef WORKBENCH
	static const bool DC_WORKBENCH_SELFTEST_AUTORUN = false;
	static const bool DC_WORKBENCH_MANUAL_TEST_SETUP = true;
	protected ref CIE7_DC_WorkbenchSelfTest m_DC_WorkbenchSelfTest;
	protected ref CIE7_DC_WorkbenchManualTestSetup m_DC_WorkbenchManualTestSetup;
#endif

	override void OnGameStart()
	{
		super.OnGameStart();

#ifdef WORKBENCH
		if (DC_WORKBENCH_SELFTEST_AUTORUN && !m_DC_WorkbenchSelfTest)
		{
			m_DC_WorkbenchSelfTest = new CIE7_DC_WorkbenchSelfTest();
			m_DC_WorkbenchSelfTest.Start();
		}
		if (DC_WORKBENCH_MANUAL_TEST_SETUP && !m_DC_WorkbenchManualTestSetup)
		{
			m_DC_WorkbenchManualTestSetup = new CIE7_DC_WorkbenchManualTestSetup();
			m_DC_WorkbenchManualTestSetup.Start();
		}
#endif

		if (!Replication.IsServer())
			return;

		if (!m_DC_CooldownManager)
			m_DC_CooldownManager = new CIE7_DC_CooldownManager();

		if (!m_DC_FPVSessionManager)
			m_DC_FPVSessionManager = new CIE7_DC_FPVSessionManager();

		GetGame().GetCallqueue().CallLater(TickManager, 60000, true);
		GetGame().GetCallqueue().CallLater(TickFPVManager, 50, true);
	}

	override void OnControllableSpawned(IEntity entity)
	{
		super.OnControllableSpawned(entity);

		if (!Replication.IsServer())
			return;

		PlayerManager pm = GetGame().GetPlayerManager();
		if (!pm)
			return;

		int playerId = pm.GetPlayerIdFromControlledEntity(entity);
		if (playerId <= 0)
			return;

		if (m_DC_CooldownManager)
			m_DC_CooldownManager.OnPlayerSpawned(playerId, entity);
		if (m_DC_FPVSessionManager)
			m_DC_FPVSessionManager.OnPlayerSpawned(playerId, entity);
	}

	override void OnPlayerDisconnected(int playerId, KickCauseCode cause, int timeout)
	{
		if (Replication.IsServer() && m_DC_CooldownManager)
			m_DC_CooldownManager.OnPlayerDisconnected(playerId);

		if (Replication.IsServer() && m_DC_FPVSessionManager)
			m_DC_FPVSessionManager.OnPlayerDisconnected(playerId);

		super.OnPlayerDisconnected(playerId, cause, timeout);
	}

	protected void TickManager()
	{
		if (m_DC_CooldownManager)
			m_DC_CooldownManager.Tick();
	}

	protected void TickFPVManager()
	{
		if (m_DC_FPVSessionManager)
			m_DC_FPVSessionManager.Tick();
	}
}
