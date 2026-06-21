modded class SAL_DroneHUDComponent
{
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		super.EOnFrame(owner, timeSlice);

		// работаем только на клиенте
		if (System.IsConsoleApp())
			return;

		// HUD должен быть создан
		if (!m_wOverlayWidget)
			return;

		// добавляем только для DJI
		if (m_eHudType != SAL_HUDType.DJI)
			return;

		SlotManagerComponent slotMan = SlotManagerComponent.Cast(owner.FindComponent(SlotManagerComponent));
		if (!slotMan)
			return;

		// ------------------------------------------------------------
		// Dropper2 -> Grenade2
		// ------------------------------------------------------------
		EntitySlotInfo grenadeSlot2 = slotMan.GetSlotByName("GrenadeDropper2");
		if (grenadeSlot2)
		{
			Widget grenade2Widget = m_wOverlayWidget.FindWidget("Grenade2");
			if (grenade2Widget)
				grenade2Widget.SetVisible(grenadeSlot2.GetAttachedEntity() != null);
		}

		// ------------------------------------------------------------
		// Dropper3 -> Grenade3
		// ------------------------------------------------------------
		EntitySlotInfo grenadeSlot3 = slotMan.GetSlotByName("GrenadeDropper3");
		if (grenadeSlot3)
		{
			Widget grenade3Widget = m_wOverlayWidget.FindWidget("Grenade3");
			if (grenade3Widget)
				grenade3Widget.SetVisible(grenadeSlot3.GetAttachedEntity() != null);
		}

		// ------------------------------------------------------------
		// Dropper4 -> Grenade4
		// ------------------------------------------------------------
		EntitySlotInfo grenadeSlot4 = slotMan.GetSlotByName("GrenadeDropper4");
		if (grenadeSlot4)
		{
			Widget grenade4Widget = m_wOverlayWidget.FindWidget("Grenade4");
			if (grenade4Widget)
				grenade4Widget.SetVisible(grenadeSlot4.GetAttachedEntity() != null);
		}

		// ------------------------------------------------------------
		// NEW: DropperBig -> GrenadeBig
		// ------------------------------------------------------------
		EntitySlotInfo grenadeSlotBig = slotMan.GetSlotByName("GrenadeDropperBig");
		if (grenadeSlotBig)
		{
			Widget grenadeBigWidget = m_wOverlayWidget.FindWidget("GrenadeBig");
			if (grenadeBigWidget)
				grenadeBigWidget.SetVisible(grenadeSlotBig.GetAttachedEntity() != null);
		}
	}
}
