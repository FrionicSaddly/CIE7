modded class SCR_GarbageSystem
{
	// “почти бесконечность” в секундах: 365 дней
	protected const float CLBR_NEVER_CLEANUP_LIFETIME = 60.0 * 60.0;

	override protected float OnInsertRequested(IEntity entity, float lifetime)
	{
		// если на entity есть маркер — даём огромный lifetime
		if (entity && entity.FindComponent(CLBR_NoGarbageCleanupComponent))
			return CLBR_NEVER_CLEANUP_LIFETIME;

		// иначе стандартная логика ванилы/твоего скрипта
		return super.OnInsertRequested(entity, lifetime);
	}
}
