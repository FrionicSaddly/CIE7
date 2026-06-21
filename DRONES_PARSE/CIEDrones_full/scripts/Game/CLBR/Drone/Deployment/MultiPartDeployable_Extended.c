// 1) Настройка в префабе
modded class SCR_MultiPartDeployableItemComponentClass
{
	[Attribute(defvalue: "0", desc: "Also search required parts in the deployment user's inventory", category: "Validation")]
	protected bool m_bSearchInUserInventory;

	bool SearchInUserInventory()
	{
		return m_bSearchInUserInventory;
	}
}

// 2) Компонент: хранит пользователя и расширяет ванильный поиск
modded class SCR_MultiPartDeployableItemComponent
{
	protected IEntity m_SearchUser; // кто пытается собрать (для поиска в инвентаре)

	void SetSearchUser(IEntity user)
	{
		m_SearchUser = user;
	}

	protected void EvaluateInventoryItemsForRequirements(notnull IEntity userEntity, vector origin)
	{
		if (!m_aFoundElements || m_aFoundElements.IsEmpty())
			return;

		InventoryStorageManagerComponent invComp =
			InventoryStorageManagerComponent.Cast(userEntity.FindComponent(InventoryStorageManagerComponent));
		if (!invComp)
			return;

		array<IEntity> items = {};
		invComp.GetItems(items);

		float distSq = 0; // можно 0, требования обычно не завязаны на дистанцию

		foreach (IEntity item : items)
		{
			if (!item || !item.GetPrefabData())
				continue;

			// строго только вещи этого игрока
			if (item.GetRootParent() != userEntity)
				continue;

			BaseContainer foundPrefab = item.GetPrefabData().GetPrefab();

			foreach (SCR_RequiredDeployablePart partReq : m_aFoundElements)
			{
				partReq.EvaluateFoundEntity(origin, distSq, foundPrefab, item);
			}
		}
	}

	// ВАЖНО: мы НЕ меняем сигнатуру — просто расширяем ванильный метод
	override bool FindRequiredElements(out string failReason, vector position = -vector.One)
	{
		// 1) сначала ваниль: земля/радиус/кэш/проверки
		bool ok = super.FindRequiredElements(failReason, position);
		if (!ok)
		{
			// Ваниль могла вернуть false из-за недостачи.
			// Но мы можем добрать из инвентаря и пересчитать.
			// Поэтому не выходим сразу — продолжим только если включена галка.
		}

		IEntity owner = GetOwner();
		SCR_MultiPartDeployableItemComponentClass data =
			SCR_MultiPartDeployableItemComponentClass.Cast(GetComponentData(owner));
		if (!data)
			return ok;

		if (!data.SearchInUserInventory())
			return ok;

		if (!m_SearchUser)
			return ok;

		// 2) добираем из инвентаря (НЕ ломая землю)
		vector origin = owner.GetOrigin();
		EvaluateInventoryItemsForRequirements(m_SearchUser, origin);

		// 3) пересчитываем требования заново
		foreach (SCR_RequiredDeployablePart partReq : m_aFoundElements)
		{
			int difference;
			if (!partReq.IsRequirementMet(difference))
			{
				failReason = WidgetManager.Translate(
					SEARCH_FAIL_REASON_MISSING_PART,
					difference.ToString(),
					partReq.GetMissingPartName()
				);
				return false;
			}
		}

		return true;
	}
}

// 3) Action: просто передаём user в компонент перед ванильной проверкой/сборкой
modded class SCR_DeployMultiPartInventoryItemAction
{
	override bool CanBePerformedScript(IEntity user)
	{
		SCR_MultiPartDeployableItemComponent mp =
			SCR_MultiPartDeployableItemComponent.Cast(m_DeployableItemComp);
		if (mp) mp.SetSearchUser(user);

		return super.CanBePerformedScript(user);
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		SCR_MultiPartDeployableItemComponent mp =
			SCR_MultiPartDeployableItemComponent.Cast(m_DeployableItemComp);
		if (mp) mp.SetSearchUser(pUserEntity);

		super.PerformAction(pOwnerEntity, pUserEntity);
	}
}
