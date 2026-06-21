[ComponentEditorProps(category: "CLBR|FPV", description: "Local no-signal overlay for active FPV goggles")]
class CLBR_FPVNoSignalOverlayComponentClass : ScriptComponentClass
{
}

class CLBR_FPVNoSignalOverlayComponent : ScriptComponent
{
	protected static const string CLBR_DRONE_CAMERA_PREFAB = "{D10C3C304FC29655}Prefabs/Editor/Camera/DroneCamera.et";
	protected static const ResourceName CLBR_FPV_NO_SIGNAL_LAYOUT = "{8BFC7A0A1C2D4E5F}UI/FPVHud/FPVGogglesNoSignal.layout";
	protected static const int CLBR_FPV_STATIC_FRAME_INTERVAL_MS = 80;
	protected static const int CLBR_FPV_UPDATE_INTERVAL_MS = 100;

	protected static Widget s_wCLBR_FpvNoSignalRoot;
	protected static ImageWidget s_wCLBR_FpvNoSignalStatic;
	protected static TextWidget s_wCLBR_FpvNoSignalText;
	protected static IEntity s_eCLBR_FpvOverlaySource;
	protected static int s_iCLBR_LastFpvStaticTick;
	protected static bool s_bCLBR_FpvStaticTexturesLoaded;

	protected IEntity m_CLBR_Owner;
	protected InventoryItemComponent m_CLBR_InventoryItem;
	protected bool m_bCLBR_LocalUpdateRegistered;

	override protected void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (!owner)
			return;

		SetEventMask(owner, EntityEvent.INIT);
	}

	override void EOnInit(IEntity owner)
	{
		m_CLBR_Owner = owner;
		if (!owner || System.IsConsoleApp() || !GetGame())
			return;

		m_CLBR_InventoryItem = InventoryItemComponent.Cast(owner.FindComponent(InventoryItemComponent));
		if (m_CLBR_InventoryItem)
			m_CLBR_InventoryItem.m_OnParentSlotChangedInvoker.Insert(CLBR_OnParentSlotChanged);

		CLBR_StartLocalUpdates();
		CLBR_LocalUpdate();
	}

	protected void CLBR_StartLocalUpdates()
	{
		if (m_bCLBR_LocalUpdateRegistered || !GetGame() || !GetGame().GetCallqueue())
			return;

		GetGame().GetCallqueue().CallLater(CLBR_LocalUpdate, CLBR_FPV_UPDATE_INTERVAL_MS, true);
		m_bCLBR_LocalUpdateRegistered = true;
	}

	protected void CLBR_StopLocalUpdates()
	{
		if (!m_bCLBR_LocalUpdateRegistered || !GetGame() || !GetGame().GetCallqueue())
			return;

		GetGame().GetCallqueue().Remove(CLBR_LocalUpdate);
		m_bCLBR_LocalUpdateRegistered = false;
	}

	protected void CLBR_LocalUpdate()
	{
		IEntity owner = m_CLBR_Owner;
		if (!owner || System.IsConsoleApp() || !GetGame())
		{
			CLBR_DestroyOverlayIfOwned(owner);
			return;
		}

		if (!CLBR_IsOwnerLocalActiveFpvSource(owner))
		{
			CLBR_SetOverlayVisibleForOwner(owner, false);
			return;
		}

		if (CLBR_IsMenuOpen())
		{
			CLBR_SetOverlayVisibleForOwner(owner, false);
			return;
		}

		if (CLBR_IsDroneCameraActive())
		{
			CLBR_SetOverlayVisibleForOwner(owner, false);
			return;
		}

		CLBR_ShowOverlay(owner);
	}

	protected void CLBR_OnParentSlotChanged(InventoryStorageSlot oldSlot, InventoryStorageSlot newSlot)
	{
		CLBR_LocalUpdate();
	}

	override protected void OnDelete(IEntity owner)
	{
		if (m_CLBR_InventoryItem)
			m_CLBR_InventoryItem.m_OnParentSlotChangedInvoker.Remove(CLBR_OnParentSlotChanged);

		CLBR_StopLocalUpdates();
		CLBR_DestroyOverlayIfOwned(owner);
		super.OnDelete(owner);
	}

	protected bool CLBR_IsOwnerLocalActiveFpvSource(IEntity owner)
	{
		IEntity localPlayer = SCR_PlayerController.GetLocalControlledEntity();
		if (!localPlayer)
			return false;

		return CLBR_FPVGogglesHelper.IsPlayerFpvSource(localPlayer, owner);
	}

	protected bool CLBR_IsDroneCameraActive()
	{
		if (!GetGame())
			return false;

		CameraManager cameraManager = GetGame().GetCameraManager();
		if (!cameraManager)
			return false;

		CameraBase currentCamera = cameraManager.CurrentCamera();
		if (!currentCamera || !currentCamera.GetPrefabData())
			return false;

		return currentCamera.GetPrefabData().GetPrefabName() == CLBR_DRONE_CAMERA_PREFAB;
	}

	protected bool CLBR_IsMenuOpen()
	{
		if (!GetGame() || !GetGame().GetMenuManager())
			return false;

		return GetGame().GetMenuManager().IsAnyMenuOpen();
	}

	protected void CLBR_ShowOverlay(IEntity owner)
	{
		if (!owner)
			return;

		CLBR_EnsureOverlayWidget();
		if (!s_wCLBR_FpvNoSignalRoot)
			return;

		s_eCLBR_FpvOverlaySource = owner;
		s_wCLBR_FpvNoSignalRoot.SetVisible(true);
		CLBR_RefreshStaticIfNeeded();
	}

	protected void CLBR_SetOverlayVisibleForOwner(IEntity owner, bool visible)
	{
		if (!owner || !s_wCLBR_FpvNoSignalRoot)
			return;

		if (s_eCLBR_FpvOverlaySource != owner)
			return;

		s_wCLBR_FpvNoSignalRoot.SetVisible(visible);
	}

	protected void CLBR_DestroyOverlayIfOwned(IEntity owner)
	{
		if (!owner)
			return;

		if (s_eCLBR_FpvOverlaySource != owner)
			return;

		CLBR_DestroyOverlay();
	}

	protected void CLBR_EnsureOverlayWidget()
	{
		if (s_wCLBR_FpvNoSignalRoot)
			return;

		if (!GetGame() || !GetGame().GetWorkspace())
			return;

		s_wCLBR_FpvNoSignalRoot = GetGame().GetWorkspace().CreateWidgets(CLBR_FPV_NO_SIGNAL_LAYOUT);
		if (!s_wCLBR_FpvNoSignalRoot)
			return;

		s_wCLBR_FpvNoSignalStatic = ImageWidget.Cast(s_wCLBR_FpvNoSignalRoot.FindAnyWidget("Static"));
		s_wCLBR_FpvNoSignalText = TextWidget.Cast(s_wCLBR_FpvNoSignalRoot.FindAnyWidget("NoSignal"));
		CLBR_LoadStaticTextures();
		s_iCLBR_LastFpvStaticTick = 0;
		CLBR_RefreshStaticFrame();
	}

	protected void CLBR_LoadStaticTextures()
	{
		if (s_bCLBR_FpvStaticTexturesLoaded || !s_wCLBR_FpvNoSignalStatic)
			return;

		s_wCLBR_FpvNoSignalStatic.LoadImageTexture(1, "{980EF09C711CD338}UI/Textures/TVSTATIC.edds");
		s_wCLBR_FpvNoSignalStatic.LoadImageTexture(2, "{3A1849DED1F55B33}UI/Textures/TVSTATIC1.edds");
		s_wCLBR_FpvNoSignalStatic.LoadImageTexture(3, "{64F0609D6E78D53C}UI/Textures/TVSTATIC2.edds");
		s_wCLBR_FpvNoSignalStatic.LoadImageTexture(4, "{90F8270563A5BD48}UI/Textures/TVSTATIC3.edds");
		s_bCLBR_FpvStaticTexturesLoaded = true;
	}

	protected void CLBR_RefreshStaticIfNeeded()
	{
		int now = System.GetTickCount();
		if (s_iCLBR_LastFpvStaticTick != 0 && (now - s_iCLBR_LastFpvStaticTick) < CLBR_FPV_STATIC_FRAME_INTERVAL_MS)
			return;

		s_iCLBR_LastFpvStaticTick = now;
		CLBR_RefreshStaticFrame();
	}

	protected void CLBR_RefreshStaticFrame()
	{
		if (!s_wCLBR_FpvNoSignalStatic)
			return;

		CLBR_LoadStaticTextures();

		int staticFrame = Math.RandomInt(1, 5);
		s_wCLBR_FpvNoSignalStatic.SetImage(staticFrame);
		s_wCLBR_FpvNoSignalStatic.SetColor(Color.FromRGBA(255, 255, 255, Math.RandomInt(170, 231)));

		if (s_wCLBR_FpvNoSignalText)
			s_wCLBR_FpvNoSignalText.SetColor(Color.FromRGBA(245, 245, 245, Math.RandomInt(210, 256)));
	}

	protected void CLBR_DestroyOverlay()
	{
		if (s_wCLBR_FpvNoSignalRoot)
			s_wCLBR_FpvNoSignalRoot.RemoveFromHierarchy();

		s_wCLBR_FpvNoSignalRoot = null;
		s_wCLBR_FpvNoSignalStatic = null;
		s_wCLBR_FpvNoSignalText = null;
		s_eCLBR_FpvOverlaySource = null;
		s_iCLBR_LastFpvStaticTick = 0;
		s_bCLBR_FpvStaticTexturesLoaded = false;
	}
}
