modded class SAL_DroneHUDComponent
{
	[RplProp()] protected bool m_bHasGrenade;
	[RplProp()] protected bool m_bHasGrenade2;
	[RplProp()] protected bool m_bHasGrenade3;
	[RplProp()] protected bool m_bHasGrenade4;

	// NEW
	[RplProp()] protected bool m_bHasGrenadeBig;

	protected float m_fSyncAcc;

	override void EOnFrame(IEntity owner, float timeSlice)
	{
		super.EOnFrame(owner, timeSlice);

		// только DJI
		if (m_eHudType != SAL_HUDType.DJI)
			return;

		// ------------------------------------------------------------
		// SERVER: проверяем слоты и реплицируем состояние
		// ------------------------------------------------------------
		if (Replication.IsServer())
		{
			m_fSyncAcc += timeSlice;
			if (m_fSyncAcc < 0.15)
				return;
			m_fSyncAcc = 0;

			SlotManagerComponent slotManSrv =
				SlotManagerComponent.Cast(owner.FindComponent(SlotManagerComponent));
			if (!slotManSrv)
				return;

			bool new1 = false, new2 = false, new3 = false, new4 = false;
			bool newBig = false;

			// Первый — БЕЗ цифры
			EntitySlotInfo s1 = slotManSrv.GetSlotByName("GrenadeDropper");
			if (s1) new1 = (s1.GetAttachedEntity() != null);

			EntitySlotInfo s2 = slotManSrv.GetSlotByName("GrenadeDropper2");
			if (s2) new2 = (s2.GetAttachedEntity() != null);

			EntitySlotInfo s3 = slotManSrv.GetSlotByName("GrenadeDropper3");
			if (s3) new3 = (s3.GetAttachedEntity() != null);

			EntitySlotInfo s4 = slotManSrv.GetSlotByName("GrenadeDropper4");
			if (s4) new4 = (s4.GetAttachedEntity() != null);

			// NEW: Big
			EntitySlotInfo sBig = slotManSrv.GetSlotByName("GrenadeDropperBig");
			if (sBig) newBig = (sBig.GetAttachedEntity() != null);

			if (new1 != m_bHasGrenade ||
				new2 != m_bHasGrenade2 ||
				new3 != m_bHasGrenade3 ||
				new4 != m_bHasGrenade4 ||
				newBig != m_bHasGrenadeBig)
			{
				m_bHasGrenade  = new1;
				m_bHasGrenade2 = new2;
				m_bHasGrenade3 = new3;
				m_bHasGrenade4 = new4;
				m_bHasGrenadeBig = newBig;

				Replication.BumpMe();
			}

			return; // серверу HUD не нужен
		}

		// ------------------------------------------------------------
		// CLIENT: рисуем HUD по реплицированным флагам
		// ------------------------------------------------------------

		if (System.IsConsoleApp())
			return;

		if (!m_wOverlayWidget)
			return;

		Widget grenadeWidget = m_wOverlayWidget.FindWidget("Grenade");
		if (grenadeWidget)
			grenadeWidget.SetVisible(m_bHasGrenade);

		Widget grenade2Widget = m_wOverlayWidget.FindWidget("Grenade2");
		if (grenade2Widget)
			grenade2Widget.SetVisible(m_bHasGrenade2);

		Widget grenade3Widget = m_wOverlayWidget.FindWidget("Grenade3");
		if (grenade3Widget)
			grenade3Widget.SetVisible(m_bHasGrenade3);

		Widget grenade4Widget = m_wOverlayWidget.FindWidget("Grenade4");
		if (grenade4Widget)
			grenade4Widget.SetVisible(m_bHasGrenade4);

		// NEW: Big widget
		Widget grenadeBigWidget = m_wOverlayWidget.FindWidget("GrenadeBig");
		if (grenadeBigWidget)
			grenadeBigWidget.SetVisible(m_bHasGrenadeBig);
	}
}
