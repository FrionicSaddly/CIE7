[ComponentEditorProps(category: "CIE/Detector", description: "Local PiP screen for the drone detector item.")]
class CLBR_DroneDetectorPiPScreenComponentClass : ScriptComponentClass {}

class CLBR_DroneDetectorPiPScreenComponent : ScriptComponent
{
	protected const int CLBR_PIP_CAMERA_INDEX_START = 24;
	protected const float CLBR_ANALOG_DOTS_BASE_POS_X = -75.0;
	protected const float CLBR_ANALOG_DOTS_BASE_POS_Y = -75.0;
	protected const float CLBR_ANALOG_DOTS_PITCH_SCALE = 1.5;
	protected static int s_iNextCameraIndex = CLBR_PIP_CAMERA_INDEX_START;

	[Attribute("{7C1D5A8E21A64B10}UI/Detector/ChuikaPiPScreen.layout", UIWidgets.ResourceNamePicker, "Detector PiP layout", params: "layout", category: "Screen")]
	protected ResourceName m_sScreenLayout;

	[Attribute("DetectorCamera", UIWidgets.EditBox, "Drone slot name used for detector camera mounting", category: "Target")]
	protected string m_sDroneCameraSlotName;

	[Attribute("2.0", UIWidgets.Slider, "Keep the last picture alive for this long after signal loss", params: "0 10 0.1", category: "Target")]
	protected float m_fLostSignalGraceSec;

	[Attribute("1", UIWidgets.CheckBox, "Do not auto-switch targets. Use refresh/retune action instead.", category: "Target")]
	protected bool m_bManualRetuneOnly;

	[Attribute("5.0", UIWidgets.Slider, "Enable local PiP only when detector is near local player or attached to them", params: "0 25 0.5", category: "Performance")]
	protected float m_fLocalActivationRangeMeters;

	[Attribute("55.0", UIWidgets.Slider, "Detector PiP vertical FoV", params: "1 120 1", category: "Camera")]
	protected float m_fCameraFoVDeg;

	[Attribute("0.05", UIWidgets.Slider, "PiP near plane", params: "0.01 5 0.01", category: "Camera")]
	protected float m_fNearPlane;

	[Attribute("0.0", UIWidgets.Slider, "Override PiP far plane. 0 = use current view distance", params: "0 5000 10", category: "Camera")]
	protected float m_fFarPlaneOverride;

	[Attribute("-1.0", UIWidgets.Slider, "Manual HDR exposure. -1 = auto exposure", params: "-1 12 0.1", category: "Camera")]
	protected float m_fHDRBrightness;

	[Attribute("1.5", UIWidgets.Slider, "Extra EV boost for a brighter detector picture", params: "-4 4 0.1", category: "Camera")]
	protected float m_fExposureEV;

	[Attribute("2", UIWidgets.Slider, "Render refresh every N frames", params: "1 10 1", category: "Performance")]
	protected int m_iRefreshEveryNFrames;

	[Attribute("1", UIWidgets.CheckBox, "Apply analog video interference based on detector range and terrain obstruction", category: "Signal")]
	protected bool m_bUseAnalogInterference;

	[Attribute("0.05", UIWidgets.Slider, "How often to recalculate analog signal interference", params: "0.01 1 0.01", category: "Signal")]
	protected float m_fSignalUpdateIntervalSec;

	[Attribute("2.2", UIWidgets.Slider, "Distance loss exponent. Higher values keep the picture cleaner until mid-range.", params: "0.5 4 0.1", category: "Signal")]
	protected float m_fDistanceLossExponent;

	[Attribute("50.0", UIWidgets.Slider, "Distance where analog interference stays at minimum.", params: "0 5000 10", category: "Signal")]
	protected float m_fInterferenceMinDistanceMeters;

	[Attribute("500.0", UIWidgets.Slider, "Distance where analog interference reaches maximum.", params: "1 5000 10", category: "Signal")]
	protected float m_fInterferenceMaxDistanceMeters;

	[Attribute("1.50", UIWidgets.Slider, "How strongly obstruction depends on distance", params: "0.1 4 0.05", category: "Signal")]
	protected float m_fObstructionDistanceExponent;

	[Attribute("0.50", UIWidgets.Slider, "Obstacle penalty curve. Lower values make thin terrain obstacles hurt more.", params: "0.1 2 0.05", category: "Signal")]
	protected float m_fObstructionPower;

	[Attribute("0.50", UIWidgets.Slider, "Obstruction multiplier near the detector", params: "0 3 0.05", category: "Signal")]
	protected float m_fObstructionWeightNear;

	[Attribute("1.60", UIWidgets.Slider, "Obstruction multiplier toward the edge of the selected range", params: "0 3 0.05", category: "Signal")]
	protected float m_fObstructionWeightFar;

	[Attribute("2.5", UIWidgets.Slider, "Obstacle penalty smoothing speed", params: "0.1 10 0.1", category: "Signal")]
	protected float m_fObstructionSmoothSpeed;

	[Attribute("15", UIWidgets.Slider, "Static opacity when the analog link is very clean", params: "0 255 1", category: "Signal")]
	protected float m_fStaticMinAlpha;

	[Attribute("170", UIWidgets.Slider, "Static opacity when the analog link is very dirty", params: "0 255 1", category: "Signal")]
	protected float m_fStaticMaxAlpha;

	[Attribute("0", category: "Debug")]
	protected bool m_bDebugPrint;

	protected CLBR_DroneDetectorComponent m_Detector;

	protected Widget m_wScreenRoot;
	protected RTTextureWidget m_wRenderTexture;
	protected RenderTargetWidget m_wRenderTarget;
	protected Widget m_wPowerOff;
	protected Widget m_wNoSignal;
	protected Widget m_wHudRoot;
	protected Widget m_wAnalogHud;
	protected Widget m_wAnalogStatic;
	protected Widget m_wAnalogDots;
	protected Widget m_wAnalogPipper;
	protected Widget m_wAnalogSignalRoot;
	protected Widget m_wAnalogSignal0;
	protected Widget m_wAnalogSignal1;
	protected Widget m_wAnalogSignal2;
	protected Widget m_wAnalogBatteryFrame;
	protected Widget m_wAnalogBatteryLevel1;
	protected Widget m_wAnalogBatteryLevel2;
	protected TextWidget m_wAnalogSignalText;
	protected TextWidget m_wAnalogLQText;
	protected TextWidget m_wAnalogControllerWarning;
	protected TextWidget m_wAnalogMah1;
	protected TextWidget m_wAnalogMah0;
	protected TextWidget m_wAnalogUsedAmps;
	protected TextWidget m_wAnalogCurrentAmps;
	protected TextWidget m_wAnalogDate;
	protected TextWidget m_wAnalogTime;
	protected TextWidget m_wAnalogAltLabel;
	protected TextWidget m_wAnalogAltitude;
	protected TextWidget m_wAnalogHeading;
	protected TextWidget m_wAnalogArmedLabel;
	protected TextWidget m_wAnalogLowBattery;
	protected TextWidget m_wAnalogAllVolts;
	protected TextWidget m_wAnalogCellVolts;
	protected Widget m_wAnalogRecLabel;

	protected SCR_PIPCamera m_PIPCamera;
	protected int m_iWorldCameraIndex = -1;

	protected IEntity m_CurrentTargetDrone;
	protected int m_iSelectedTargetIndex = -1;
	protected EntitySlotInfo m_CurrentTargetSlot;
	protected IEntity m_CurrentTargetAnchor;
	protected IEntity m_LastMissingSlotDrone;
	protected bool m_bRetuneRequested = true;
	protected bool m_bManualCameraDisconnected;
	protected float m_fTimeSinceLastTargetSeen;
	protected string m_sLastDebugState;
	protected string m_sCurrentAnchorMode = "none";
	protected IEntity m_LastTelemetryDrone;
	protected float m_fLastBatteryMah = -1.0;
	protected float m_fEstimatedCurrentDrawA;
	protected float m_fAnalogSignalUpdateTimer;
	protected float m_fAnalogObstructionPenaltySmoothed;
	protected float m_fAnalogSignalLoss;
	protected float m_fAnalogRssiLoss;
	protected RplId m_iTelemetrySubscriptionDroneId = -1;
	protected bool m_bAnalogHudUsable;
	protected bool m_bAnalogStaticTexturesLoaded;
	protected bool m_bAnalogDotsTextureLoaded;
	protected bool m_bRenderBindingActive;
	protected int m_iLastArmedDebugState = -999;
	protected int m_iLastInterferenceDebugState = -999;

	override protected void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (!owner)
			return;

		if (System.IsConsoleApp())
			SetEventMask(owner, EntityEvent.INIT);
		else
			SetEventMask(owner, EntityEvent.INIT | EntityEvent.POSTFRAME);
	}

	override protected void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);
		if (!owner)
			return;

		m_Detector = CLBR_DroneDetectorComponent.Cast(owner.FindComponent(CLBR_DroneDetectorComponent));
		m_iWorldCameraIndex = CLBR_AllocateCameraIndex();

		int hasDetectorInt = CLBR_BoolToInt(m_Detector != null);
		CLBR_Log(string.Format("Init: detector=%1 layout=%2 cameraIndex=%3", hasDetectorInt, m_sScreenLayout, m_iWorldCameraIndex));
	}

	int GetSignalFilterMode()
	{
		if (!m_Detector)
			return CLBR_EDroneSignalType.ANY;

		return m_Detector.GetSignalFilterMode();
	}

	void RequestRetune()
	{
		m_bManualCameraDisconnected = false;
		m_iSelectedTargetIndex = -1;
		m_bRetuneRequested = true;
		m_CurrentTargetDrone = null;
		CLBR_DetachCameraFromCurrentSlot();
		CLBR_Log("Manual retune requested");
	}

	void RequestCameraDisconnect()
	{
		m_bManualCameraDisconnected = true;
		m_bRetuneRequested = false;
		CLBR_UpdateTelemetrySubscription(null);
		CLBR_ClearCurrentTarget();
		CLBR_SetNoSignalState();
		CLBR_Log("Manual camera disconnect requested");
	}

	void ToggleCameraConnection()
	{
		if (IsCameraConnected())
		{
			RequestCameraDisconnect();
			return;
		}

		RequestRetune();
	}

	bool IsCameraConnected()
	{
		return !m_bManualCameraDisconnected && m_CurrentTargetDrone != null;
	}

	bool IsCameraManuallyDisconnected()
	{
		return m_bManualCameraDisconnected;
	}

	int GetAvailableCameraTargetCount()
	{
		array<IEntity> cameraTargets = {};
		CLBR_GetAvailableCameraTargets(cameraTargets);
		return cameraTargets.Count();
	}

	bool CanCycleTargets()
	{
		return GetAvailableCameraTargetCount() > 1;
	}

	string GetTargetCycleLabel()
	{
		array<IEntity> cameraTargets = {};
		CLBR_GetAvailableCameraTargets(cameraTargets);

		int cameraCount = cameraTargets.Count();
		if (cameraCount <= 0)
			return "0/0";

		int currentIndex = CLBR_FindDroneIndex(cameraTargets, m_CurrentTargetDrone);
		if (currentIndex < 0)
			currentIndex = 0;

		return string.Format("%1/%2", currentIndex + 1, cameraCount);
	}

	void CycleTarget(int direction)
	{
		m_bManualCameraDisconnected = false;

		array<IEntity> cameraTargets = {};
		CLBR_GetAvailableCameraTargets(cameraTargets);

		int cameraCount = cameraTargets.Count();
		if (cameraCount <= 0)
		{
			CLBR_ClearCurrentTarget();
			CLBR_Log("CycleTarget skipped: no analog targets");
			return;
		}

		int currentIndex = CLBR_FindDroneIndex(cameraTargets, m_CurrentTargetDrone);
		int nextIndex;
		if (currentIndex < 0)
		{
			if (direction >= 0)
				nextIndex = 0;
			else
				nextIndex = cameraCount - 1;
		}
		else
		{
			nextIndex = currentIndex + direction;
			while (nextIndex < 0)
				nextIndex += cameraCount;

			while (nextIndex >= cameraCount)
				nextIndex -= cameraCount;
		}

		m_iSelectedTargetIndex = nextIndex;
		m_bRetuneRequested = false;
		CLBR_AdoptDesiredTarget(cameraTargets[nextIndex]);
		CLBR_Log(string.Format("CycleTarget -> %1", GetTargetCycleLabel()));
	}

	protected int CLBR_AllocateCameraIndex()
	{
		if (s_iNextCameraIndex > 31)
			s_iNextCameraIndex = CLBR_PIP_CAMERA_INDEX_START;

		int idx = s_iNextCameraIndex;
		s_iNextCameraIndex++;
		return idx;
	}

	protected bool CLBR_IsLocallyRelevant()
	{
		IEntity owner = GetOwner();
		IEntity localPlayer = SCR_PlayerController.GetLocalControlledEntity();
		if (!owner || !localPlayer)
			return false;

		IEntity root = owner.GetRootParent();
		if (root == localPlayer)
			return true;

		return owner.GetParent() == localPlayer;
	}

	protected TextWidget CLBR_FindTextWidgetByExactText(Widget root, string expectedText)
	{
		if (!root)
			return null;

		TextWidget textWidget = TextWidget.Cast(root);
		if (textWidget && textWidget.GetText() == expectedText)
			return textWidget;

		Widget child = root.GetChildren();
		while (child)
		{
			TextWidget nestedFound = CLBR_FindTextWidgetByExactText(child, expectedText);
			if (nestedFound)
				return nestedFound;

			child = child.GetSibling();
		}

		return null;
	}

	protected void CLBR_EnsureWidgets()
	{
		if (m_wScreenRoot || m_sScreenLayout.IsEmpty())
			return;

		IEntity owner = GetOwner();
		if (!owner)
			return;

		if (!GetGame() || !GetGame().GetWorkspace())
			return;

		m_wScreenRoot = GetGame().GetWorkspace().CreateWidgets(m_sScreenLayout);
		if (!m_wScreenRoot)
		{
			CLBR_Log("CreateWidgets failed for " + m_sScreenLayout);
			return;
		}

		m_wRenderTexture = RTTextureWidget.Cast(m_wScreenRoot.FindAnyWidget("RTTexture"));
		m_wRenderTarget = RenderTargetWidget.Cast(m_wScreenRoot.FindAnyWidget("RenderTarget"));
		m_wPowerOff = m_wScreenRoot.FindAnyWidget("PowerOff");
		m_wNoSignal = m_wScreenRoot.FindAnyWidget("NoSignal");
		m_wHudRoot = m_wScreenRoot.FindAnyWidget("SignalHUD");
		if (!m_wHudRoot)
			m_wHudRoot = m_wScreenRoot.FindAnyWidget("AnalogHD");

		m_wAnalogHud = m_wScreenRoot.FindAnyWidget("AnalogHUD");
		if (!m_wAnalogHud)
			m_wAnalogHud = m_wScreenRoot.FindAnyWidget("AnalogHD");
		if (!m_wAnalogHud)
			m_wAnalogHud = m_wScreenRoot.FindAnyWidget("AnalogHudRoot");
		if (!m_wAnalogHud)
			m_wAnalogHud = m_wHudRoot;

		Widget analogSearchRoot = m_wAnalogHud;
		if (!analogSearchRoot)
			analogSearchRoot = m_wScreenRoot;

		if (analogSearchRoot)
		{
			m_wAnalogStatic = m_wScreenRoot.FindAnyWidget("ScreenStatic");
			if (!m_wAnalogStatic)
				m_wAnalogStatic = analogSearchRoot.FindAnyWidget("Static");
			m_wAnalogDots = analogSearchRoot.FindAnyWidget("Dots");
			m_wAnalogPipper = analogSearchRoot.FindAnyWidget("Pipper");
			m_wAnalogSignalRoot = analogSearchRoot.FindAnyWidget("Signal");
			m_wAnalogSignal0 = analogSearchRoot.FindAnyWidget("Signal0");
			m_wAnalogSignal1 = analogSearchRoot.FindAnyWidget("Signal1");
			m_wAnalogSignal2 = analogSearchRoot.FindAnyWidget("Signal2");
			m_wAnalogBatteryFrame = analogSearchRoot.FindAnyWidget("BatteryFrame");
			m_wAnalogBatteryLevel1 = analogSearchRoot.FindAnyWidget("BatteryLevel1");
			m_wAnalogBatteryLevel2 = analogSearchRoot.FindAnyWidget("BatteryLevel2");

			m_wAnalogSignalText = TextWidget.Cast(analogSearchRoot.FindAnyWidget("SignalText"));
			m_wAnalogLQText = TextWidget.Cast(analogSearchRoot.FindAnyWidget("LQText"));
			m_wAnalogControllerWarning = TextWidget.Cast(analogSearchRoot.FindAnyWidget("ControllerWarning"));
			m_wAnalogMah1 = TextWidget.Cast(analogSearchRoot.FindAnyWidget("mah1"));
			m_wAnalogMah0 = TextWidget.Cast(analogSearchRoot.FindAnyWidget("mah0"));
			m_wAnalogUsedAmps = TextWidget.Cast(analogSearchRoot.FindAnyWidget("UsedAmps"));
			m_wAnalogCurrentAmps = TextWidget.Cast(analogSearchRoot.FindAnyWidget("CurrentAmps"));
			m_wAnalogDate = TextWidget.Cast(analogSearchRoot.FindAnyWidget("Date"));
			m_wAnalogTime = TextWidget.Cast(analogSearchRoot.FindAnyWidget("Time"));
			m_wAnalogAltLabel = TextWidget.Cast(analogSearchRoot.FindAnyWidget("ALT"));
			m_wAnalogAltitude = TextWidget.Cast(analogSearchRoot.FindAnyWidget("Altitude"));
			m_wAnalogHeading = TextWidget.Cast(analogSearchRoot.FindAnyWidget("Heading"));
			m_wAnalogArmedLabel = TextWidget.Cast(analogSearchRoot.FindAnyWidget("Armed"));
			if (!m_wAnalogArmedLabel)
				m_wAnalogArmedLabel = CLBR_FindTextWidgetByExactText(analogSearchRoot, "ARMED");
			m_wAnalogLowBattery = TextWidget.Cast(analogSearchRoot.FindAnyWidget("LowBattery"));
			m_wAnalogAllVolts = TextWidget.Cast(analogSearchRoot.FindAnyWidget("AllVolts"));
			m_wAnalogCellVolts = TextWidget.Cast(analogSearchRoot.FindAnyWidget("CellVolts"));
			m_wAnalogRecLabel = analogSearchRoot.FindAnyWidget("Rec");
		}

		CLBR_EnsureAnalogHudTheme();

		if (m_wRenderTexture)
		{
			if (m_bRenderBindingActive)
				m_wRenderTexture.SetRenderTarget(owner);
			else
				m_wRenderTexture.SetRenderTarget(null);
		}

		if (m_wRenderTarget && m_iWorldCameraIndex >= 0)
		{
			m_wRenderTarget.SetWorld(owner.GetWorld(), m_iWorldCameraIndex);
			m_wRenderTarget.SetResolutionScale(1.0, 1.0);
		}

		int hasRTTextureInt = CLBR_BoolToInt(m_wRenderTexture != null);
		int hasRenderTargetInt = CLBR_BoolToInt(m_wRenderTarget != null);
		int hasHudInt = CLBR_BoolToInt(m_wHudRoot != null);
		int hasAnalogInt = CLBR_BoolToInt(m_wAnalogHud != null);
		int hasSignalTextInt = CLBR_BoolToInt(m_wAnalogSignalText != null);
		int hasStaticInt = CLBR_BoolToInt(m_wAnalogStatic != null);
		int hasLqTextInt = CLBR_BoolToInt(m_wAnalogLQText != null);
		int hasArmedInt = CLBR_BoolToInt(m_wAnalogArmedLabel != null);

		m_bAnalogHudUsable = (hasStaticInt == 1 || hasSignalTextInt == 1 || hasLqTextInt == 1 || hasArmedInt == 1);

		CLBR_Log(string.Format("Widgets ready: rtTexture=%1 renderTarget=%2 hud=%3 analog=%4 signalText=%5 static=%6 lq=%7 armed=%8 usable=%9",
			hasRTTextureInt,
			hasRenderTargetInt,
			hasHudInt,
			hasAnalogInt,
			hasSignalTextInt,
			hasStaticInt,
			hasLqTextInt,
			hasArmedInt,
			CLBR_BoolToInt(m_bAnalogHudUsable)));

		if (!m_bAnalogHudUsable)
			CLBR_Log("Analog HUD layout does not expose named telemetry widgets. Effects and ARMED control will not work until the HUD layout is properly saved.");
	}

	protected void CLBR_ReleaseWidgetRefs()
	{
		m_wScreenRoot = null;
		m_wRenderTexture = null;
		m_wRenderTarget = null;
		m_wPowerOff = null;
		m_wNoSignal = null;
		m_wHudRoot = null;
		m_wAnalogHud = null;
		m_wAnalogStatic = null;
		m_wAnalogDots = null;
		m_wAnalogPipper = null;
		m_wAnalogSignalRoot = null;
		m_wAnalogSignal0 = null;
		m_wAnalogSignal1 = null;
		m_wAnalogSignal2 = null;
		m_wAnalogBatteryFrame = null;
		m_wAnalogBatteryLevel1 = null;
		m_wAnalogBatteryLevel2 = null;
		m_wAnalogSignalText = null;
		m_wAnalogLQText = null;
		m_wAnalogControllerWarning = null;
		m_wAnalogMah1 = null;
		m_wAnalogMah0 = null;
		m_wAnalogUsedAmps = null;
		m_wAnalogCurrentAmps = null;
		m_wAnalogDate = null;
		m_wAnalogTime = null;
		m_wAnalogAltLabel = null;
		m_wAnalogAltitude = null;
		m_wAnalogHeading = null;
		m_wAnalogArmedLabel = null;
		m_wAnalogLowBattery = null;
		m_wAnalogAllVolts = null;
		m_wAnalogCellVolts = null;
		m_wAnalogRecLabel = null;
	}

	protected void CLBR_DestroyWidgets()
	{
		if (m_wRenderTexture)
			m_wRenderTexture.SetRenderTarget(null);

		if (m_wScreenRoot)
			m_wScreenRoot.RemoveFromHierarchy();

		CLBR_ReleaseWidgetRefs();
		m_bAnalogHudUsable = false;
		m_bAnalogStaticTexturesLoaded = false;
		m_bAnalogDotsTextureLoaded = false;
		m_bRenderBindingActive = false;
	}

	protected void CLBR_DestroyPIPCamera()
	{
		if (m_PIPCamera && !m_PIPCamera.IsDeleted())
			SCR_EntityHelper.DeleteEntityAndChildren(m_PIPCamera);

		m_PIPCamera = null;
	}

	protected void CLBR_EnsurePIPCamera()
	{
		if (m_PIPCamera && !m_PIPCamera.IsDeleted())
			return;

		if (m_iWorldCameraIndex < 0)
			return;

		IEntity owner = GetOwner();
		if (!owner || !GetGame())
			return;

		BaseWorld baseWorld = owner.GetWorld();
		if (!baseWorld)
			return;

		EntitySpawnParams params = new EntitySpawnParams();
		m_PIPCamera = SCR_PIPCamera.Cast(GetGame().SpawnEntity(SCR_PIPCamera, baseWorld, params));
		if (!m_PIPCamera)
		{
			CLBR_Log("SpawnEntity(SCR_PIPCamera) failed");
			return;
		}

		m_PIPCamera.SetCameraIndex(m_iWorldCameraIndex);
		m_PIPCamera.SetNearPlane(m_fNearPlane);

		float farPlane = m_fFarPlaneOverride;
		if (farPlane <= 0.0)
			farPlane = GetGame().GetViewDistance();

		m_PIPCamera.SetFarPlane(farPlane);
		m_PIPCamera.SetFOVDegree(0.0);
		m_PIPCamera.ApplyProps(m_iWorldCameraIndex);
		m_PIPCamera.SetVerticalFOV(m_fCameraFoVDeg);
		CLBR_ApplyAnalogCameraTheme();
		CLBR_ApplyCameraExposure();

		if (m_wRenderTarget)
		{
			m_wRenderTarget.SetWorld(baseWorld, m_iWorldCameraIndex);
			m_wRenderTarget.SetResolutionScale(1.0, 1.0);
		}

		CLBR_Log(string.Format("PIP camera created: index=%1 near=%2 far=%3 fov=%4", m_iWorldCameraIndex, m_fNearPlane, farPlane, m_fCameraFoVDeg));
	}

	protected void CLBR_ApplyCameraExposure()
	{
		IEntity owner = GetOwner();
		if (!owner)
			return;

		BaseWorld baseWorld = owner.GetWorld();
		if (!baseWorld || m_iWorldCameraIndex < 0)
			return;

		baseWorld.SetCameraHDRBrightness(m_iWorldCameraIndex, m_fHDRBrightness);
		baseWorld.AdjustCameraEV(m_iWorldCameraIndex, m_fExposureEV);
	}

	protected void CLBR_DetachCameraFromCurrentSlot()
	{
		m_CurrentTargetSlot = null;
		m_CurrentTargetAnchor = null;
	}

	protected void CLBR_ClearCurrentTarget()
	{
		CLBR_DetachCameraFromCurrentSlot();
		m_CurrentTargetDrone = null;
		m_iSelectedTargetIndex = -1;
		m_fTimeSinceLastTargetSeen = 0.0;
		CLBR_ResetAnalogTelemetry();
	}

	protected void CLBR_UpdateTelemetrySubscription(IEntity drone)
	{
		if (System.IsConsoleApp() || !GetGame())
			return;

		RplId desiredDroneId = -1;
		if (drone)
		{
			CLBR_DroneInfoComponent droneInfo = CLBR_DroneInfoComponent.Cast(drone.FindComponent(CLBR_DroneInfoComponent));
			if (droneInfo && droneInfo.GetSignalType() == CLBR_EDroneSignalType.ANALOG)
				desiredDroneId = SCR_PlayerController.GetRplId(drone);
		}

		if (desiredDroneId == m_iTelemetrySubscriptionDroneId)
			return;

		SCR_PlayerController playerController = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!playerController)
			return;

		if (m_iTelemetrySubscriptionDroneId != -1)
			playerController.CLBR_RequestDroneTelemetrySubscription(m_iTelemetrySubscriptionDroneId, false);

		m_iTelemetrySubscriptionDroneId = -1;
		if (desiredDroneId == -1)
			return;

		playerController.CLBR_RequestDroneTelemetrySubscription(desiredDroneId, true);
		m_iTelemetrySubscriptionDroneId = desiredDroneId;
	}

	protected void CLBR_ResetHudData()
	{
		CLBR_SetHudWidgetVisible(m_wAnalogHud, false);
		CLBR_SetHudWidgetVisible(m_wAnalogStatic, false);
		CLBR_SetHudWidgetVisible(m_wAnalogDots, false);
		CLBR_SetHudWidgetVisible(m_wAnalogPipper, false);
		CLBR_SetHudWidgetVisible(m_wAnalogSignalRoot, false);
		CLBR_SetHudWidgetVisible(m_wAnalogSignal0, false);
		CLBR_SetHudWidgetVisible(m_wAnalogSignal1, false);
		CLBR_SetHudWidgetVisible(m_wAnalogSignal2, false);
		CLBR_SetHudWidgetVisible(m_wAnalogBatteryFrame, false);
		CLBR_SetHudWidgetVisible(m_wAnalogBatteryLevel1, false);
		CLBR_SetHudWidgetVisible(m_wAnalogBatteryLevel2, false);
		CLBR_SetHudWidgetVisible(m_wAnalogArmedLabel, false);
		CLBR_SetHudWidgetVisible(m_wAnalogLowBattery, false);
		CLBR_SetHudWidgetVisible(m_wAnalogControllerWarning, false);

		CLBR_SetHudText(m_wAnalogSignalText, "");
		CLBR_SetHudText(m_wAnalogLQText, "");
		CLBR_SetHudText(m_wAnalogControllerWarning, "");
		CLBR_SetHudText(m_wAnalogUsedAmps, "");
		CLBR_SetHudText(m_wAnalogCurrentAmps, "");
		CLBR_SetHudText(m_wAnalogDate, "");
		CLBR_SetHudText(m_wAnalogTime, "");
		CLBR_SetHudText(m_wAnalogAltLabel, "");
		CLBR_SetHudText(m_wAnalogAltitude, "");
		CLBR_SetHudText(m_wAnalogHeading, "");
		CLBR_SetHudText(m_wAnalogAllVolts, "");
		CLBR_SetHudText(m_wAnalogCellVolts, "");
		CLBR_SetHudWidgetVisible(m_wAnalogRecLabel, false);
		CLBR_ResetAnalogTelemetry();
	}

	protected EntitySlotInfo CLBR_FindCameraSlot(IEntity drone)
	{
		if (!drone || m_sDroneCameraSlotName.IsEmpty())
			return null;

		SlotManagerComponent sm = SlotManagerComponent.Cast(drone.FindComponent(SlotManagerComponent));
		if (!sm)
			return null;

		return sm.GetSlotByName(m_sDroneCameraSlotName);
	}

	protected EntitySlotInfo CLBR_FindFallbackCameraSlot(IEntity drone)
	{
		if (!drone)
			return null;

		SlotManagerComponent sm = SlotManagerComponent.Cast(drone.FindComponent(SlotManagerComponent));
		if (!sm)
			return null;

		EntitySlotInfo slot = sm.GetSlotByName("CameraBody");
		if (slot)
			return slot;

		slot = sm.GetSlotByName("CameraRotator");
		if (slot)
			return slot;

		return null;
	}

	protected IEntity CLBR_FindCameraAnchor(IEntity drone, out EntitySlotInfo slotInfo)
	{
		slotInfo = null;
		m_sCurrentAnchorMode = "none";

		if (!drone)
			return null;

		EntitySlotInfo slot = CLBR_FindCameraSlot(drone);
		if (slot)
		{
			IEntity attached = slot.GetAttachedEntity();
			if (attached)
			{
				slotInfo = slot;
				m_sCurrentAnchorMode = m_sDroneCameraSlotName;
				return attached;
			}
		}

		slot = CLBR_FindFallbackCameraSlot(drone);
		if (slot)
		{
			IEntity attached = slot.GetAttachedEntity();
			if (attached)
			{
				slotInfo = slot;
				m_sCurrentAnchorMode = "CameraBody/CameraRotator";
				return attached;
			}
		}

		m_sCurrentAnchorMode = "DroneOrigin";
		return drone;
	}

	protected int CLBR_FindDroneIndex(notnull array<IEntity> drones, IEntity targetDrone)
	{
		if (!targetDrone)
			return -1;

		for (int i = 0; i < drones.Count(); i++)
		{
			if (drones[i] == targetDrone)
				return i;
		}

		return -1;
	}

	protected void CLBR_InsertUniqueEntity(notnull array<IEntity> entities, IEntity entity)
	{
		if (!entity)
			return;

		if (CLBR_FindDroneIndex(entities, entity) >= 0)
			return;

		entities.Insert(entity);
	}

	protected void CLBR_GetAvailableCameraTargets(notnull out array<IEntity> outDrones)
	{
		outDrones.Clear();

		if (!m_Detector)
			return;

		array<IEntity> trackedDrones = {};
		m_Detector.GetTrackedDrones(trackedDrones);

		foreach (IEntity drone : trackedDrones)
		{
			if (!drone)
				continue;

			CLBR_DroneInfoComponent droneInfo = CLBR_DroneInfoComponent.Cast(drone.FindComponent(CLBR_DroneInfoComponent));
			if (!droneInfo)
				continue;

			if (droneInfo.GetSignalType() != CLBR_EDroneSignalType.ANALOG)
				continue;

			CLBR_InsertUniqueEntity(outDrones, drone);
		}
	}

	protected bool CLBR_BindToDrone(IEntity drone)
	{
		if (!drone)
			return false;

		EntitySlotInfo slot;
		IEntity anchor = CLBR_FindCameraAnchor(drone, slot);
		if (!anchor)
			return false;

		CLBR_EnsurePIPCamera();
		if (!m_PIPCamera || m_PIPCamera.IsDeleted())
			return false;

		if (slot != m_CurrentTargetSlot)
			CLBR_DetachCameraFromCurrentSlot();

		vector tr[4];
		CLBR_DroneInfoComponent droneInfo = CLBR_DroneInfoComponent.Cast(drone.FindComponent(CLBR_DroneInfoComponent));
		if (!droneInfo || !droneInfo.CLBR_TryGetReplicatedCameraWorldTransform(anchor, tr))
			anchor.GetTransform(tr);
		m_PIPCamera.SetTransform(tr);

		m_CurrentTargetSlot = slot;
		m_CurrentTargetAnchor = anchor;

		m_CurrentTargetDrone = drone;
		CLBR_Log("BindToDrone success: anchorMode=" + m_sCurrentAnchorMode);
		return true;
	}

	protected IEntity CLBR_GetDesiredTargetDrone(float timeSlice)
	{
		if (m_bManualCameraDisconnected)
			return null;

		if (GetSignalFilterMode() == CLBR_EDroneSignalType.DIGITAL)
		{
			m_iSelectedTargetIndex = -1;
			m_bRetuneRequested = false;
			return null;
		}

		array<IEntity> cameraTargets = {};
		CLBR_GetAvailableCameraTargets(cameraTargets);

		int cameraCount = cameraTargets.Count();
		if (cameraCount > 0)
		{
			int currentIndex = CLBR_FindDroneIndex(cameraTargets, m_CurrentTargetDrone);

			if (m_bRetuneRequested)
			{
				m_iSelectedTargetIndex = 0;
				m_bRetuneRequested = false;
				m_fTimeSinceLastTargetSeen = 0.0;
				return cameraTargets[0];
			}

			if (currentIndex >= 0)
			{
				m_iSelectedTargetIndex = currentIndex;
				m_bRetuneRequested = false;
				m_fTimeSinceLastTargetSeen = 0.0;
				return cameraTargets[currentIndex];
			}
		}

		if (m_CurrentTargetDrone)
		{
			m_fTimeSinceLastTargetSeen += timeSlice;
			if (m_fTimeSinceLastTargetSeen <= m_fLostSignalGraceSec)
				return m_CurrentTargetDrone;
		}

		m_iSelectedTargetIndex = -1;
		m_bRetuneRequested = false;
		return null;
	}

	protected void CLBR_RememberMissingSlotDrone(IEntity drone)
	{
		if (!drone || m_LastMissingSlotDrone == drone)
			return;

		m_LastMissingSlotDrone = drone;
		CLBR_Log("No explicit detector camera mount on target drone, using fallback search");
	}

	protected void CLBR_ClearMissingSlotWarning()
	{
		m_LastMissingSlotDrone = null;
	}

	protected void CLBR_AdoptDesiredTarget(IEntity drone)
	{
		if (!drone)
			return;

		if (m_CurrentTargetDrone != drone)
			CLBR_DetachCameraFromCurrentSlot();

		m_CurrentTargetDrone = drone;
		m_fTimeSinceLastTargetSeen = 0.0;
	}

	protected void CLBR_SetScreenState(bool powerOffVisible, bool noSignalVisible)
	{
		if (m_wPowerOff)
			m_wPowerOff.SetVisible(powerOffVisible);

		if (m_wNoSignal)
			m_wNoSignal.SetVisible(noSignalVisible);

		if (m_wRenderTarget)
			m_wRenderTarget.SetVisible(!powerOffVisible && !noSignalVisible);

		if (m_wHudRoot)
			m_wHudRoot.SetVisible(!powerOffVisible && !noSignalVisible);
	}

	protected void CLBR_SetRenderBindingEnabled(bool enabled)
	{
		if (m_bRenderBindingActive == enabled)
			return;

		m_bRenderBindingActive = enabled;

		if (!m_wRenderTexture)
			return;

		IEntity owner = GetOwner();
		if (enabled && owner)
			m_wRenderTexture.SetRenderTarget(owner);
		else
			m_wRenderTexture.SetRenderTarget(null);
	}

	protected void CLBR_SetPowerOffState()
	{
		CLBR_DestroyPIPCamera();
		CLBR_DestroyWidgets();
	}

	protected void CLBR_SetNoSignalState()
	{
		m_CurrentTargetSlot = null;
		m_CurrentTargetAnchor = null;
		CLBR_SetRenderBindingEnabled(true);
		CLBR_SetScreenState(false, true);
		CLBR_ResetHudData();
		CLBR_SetHudWidgetVisible(m_wAnalogStatic, true);
		CLBR_UpdateAnalogStaticFrame();
		CLBR_ApplyAnalogStaticAlpha(m_fStaticMaxAlpha);
	}

	protected void CLBR_SetLiveState()
	{
		CLBR_SetRenderBindingEnabled(true);
		CLBR_SetScreenState(false, false);
	}

	protected void CLBR_UpdateRenderRefresh()
	{
		if (!m_wRenderTarget)
			return;

		if (!GetGame() || !GetGame().GetWorld())
			return;

		int refreshFrames = Math.Max(m_iRefreshEveryNFrames, 1);
		int refreshFrame = Math.Mod(GetGame().GetWorld().GetFrameNumber(), refreshFrames);
		m_wRenderTarget.SetRefresh(refreshFrames, refreshFrame);
	}

	protected void CLBR_UpdateCameraTransform(float timeSlice)
	{
		if (!m_PIPCamera || m_PIPCamera.IsDeleted())
			return;

		if (m_CurrentTargetAnchor)
		{
			vector tr[4];
			CLBR_DroneInfoComponent droneInfo;
			if (m_CurrentTargetDrone)
				droneInfo = CLBR_DroneInfoComponent.Cast(m_CurrentTargetDrone.FindComponent(CLBR_DroneInfoComponent));

			if (!droneInfo || !droneInfo.CLBR_TryGetReplicatedCameraWorldTransform(m_CurrentTargetAnchor, tr))
				m_CurrentTargetAnchor.GetTransform(tr);
			m_PIPCamera.SetTransform(tr);
		}

		m_PIPCamera.SetVerticalFOV(m_fCameraFoVDeg);
		m_PIPCamera.ApplyTransform(timeSlice);
	}

	protected void CLBR_SetHudWidgetVisible(Widget widget, bool visible)
	{
		if (widget)
			widget.SetVisible(visible);
	}

	protected void CLBR_SetHudText(TextWidget widget, string value)
	{
		if (widget)
			widget.SetText(value);
	}

	protected void CLBR_SetHudModeBySignalType(int signalType)
	{
		bool showAnalog = (signalType == CLBR_EDroneSignalType.ANALOG) && m_bAnalogHudUsable;

		CLBR_SetHudWidgetVisible(m_wAnalogHud, showAnalog);
	}

	protected void CLBR_ResetAnalogTelemetry()
	{
		m_LastTelemetryDrone = null;
		m_fLastBatteryMah = -1.0;
		m_fEstimatedCurrentDrawA = 0.0;
		m_fAnalogSignalUpdateTimer = 0.0;
		m_fAnalogObstructionPenaltySmoothed = 0.0;
		m_fAnalogSignalLoss = 0.0;
		m_fAnalogRssiLoss = 0.0;
		CLBR_ApplyAnalogStaticAlpha(0.0);
	}

	protected void CLBR_EnsureAnalogHudTheme()
	{
		ImageWidget staticWidget = ImageWidget.Cast(m_wAnalogStatic);
		if (staticWidget && !m_bAnalogStaticTexturesLoaded)
		{
			staticWidget.LoadImageTexture(1, "{980EF09C711CD338}UI/Textures/TVSTATIC.edds");
			staticWidget.LoadImageTexture(2, "{3A1849DED1F55B33}UI/Textures/TVSTATIC1.edds");
			staticWidget.LoadImageTexture(3, "{64F0609D6E78D53C}UI/Textures/TVSTATIC2.edds");
			staticWidget.LoadImageTexture(4, "{90F8270563A5BD48}UI/Textures/TVSTATIC3.edds");
			staticWidget.SetImage(1);
			m_bAnalogStaticTexturesLoaded = true;
			CLBR_Log("Analog static textures loaded");
		}

		ImageWidget dotsWidget = ImageWidget.Cast(m_wAnalogDots);
		if (dotsWidget && !m_bAnalogDotsTextureLoaded)
		{
			dotsWidget.LoadImageTexture(1, "{5021E90D8407E44F}UI/FPVHud/Data/FPV_DOTS_THAT_MOVE.edds");
			dotsWidget.SetImage(1);
			m_bAnalogDotsTextureLoaded = true;
			CLBR_Log("Analog dots texture loaded");
		}
	}

	protected void CLBR_ApplyAnalogCameraTheme()
	{
		if (!GetGame())
			return;

		World world = GetGame().GetWorld();
		if (!world || m_iWorldCameraIndex < 0)
			return;

		world.SetCameraPostProcessEffect(m_iWorldCameraIndex, 8, PostProcessEffectType.Colors, "{BED69BE8F08A9063}Prefabs/Editor/Camera/CameraPPEffect.emat");
		world.SetCameraPostProcessEffect(m_iWorldCameraIndex, 9, PostProcessEffectType.ChromAber, "{FDDEEF9952D91012}Prefabs/Editor/Camera/FPVCameraChromAb.emat");
		world.SetCameraPostProcessEffect(m_iWorldCameraIndex, 7, PostProcessEffectType.FilmGrain, "{54CDAA35A1831F7F}Prefabs/Editor/Camera/FPVCameraSharpen.emat");
		CLBR_Log("Analog camera postprocess theme applied");
	}

	protected void CLBR_UpdateAnalogStaticFrame()
	{
		ImageWidget staticWidget = ImageWidget.Cast(m_wAnalogStatic);
		if (!staticWidget)
			return;

		CLBR_EnsureAnalogHudTheme();

		int randomInt = Math.RandomInt(1, 5);
		switch (randomInt)
		{
			case 1:
				staticWidget.SetImage(1);
				break;

			case 2:
				staticWidget.SetImage(2);
				break;

			case 3:
				staticWidget.SetImage(3);
				break;

			default:
				staticWidget.SetImage(4);
				break;
		}
	}

	protected void CLBR_UpdateAnalogAttitudeHud(CLBR_DroneInfoComponent droneInfo)
	{
		ImageWidget dotsWidget = ImageWidget.Cast(m_wAnalogDots);
		if (!dotsWidget || !droneInfo)
			return;

		float rollDegrees = droneInfo.CLBR_GetRollDegrees();
		float pitchDegrees = droneInfo.CLBR_GetPitchDegrees();
		float pitchOffsetY = pitchDegrees * CLBR_ANALOG_DOTS_PITCH_SCALE;

		dotsWidget.SetRotation(rollDegrees);
		FrameSlot.SetPos(dotsWidget, CLBR_ANALOG_DOTS_BASE_POS_X, CLBR_ANALOG_DOTS_BASE_POS_Y + pitchOffsetY);
	}

	protected vector CLBR_GetDetectorSignalOrigin()
	{
		IEntity owner = GetOwner();
		if (!owner)
			return "0 0 0";

		vector signalOrigin;
		IEntity root = owner.GetRootParent();
		if (root)
			signalOrigin = root.GetOrigin();
		else
			signalOrigin = owner.GetOrigin();

		signalOrigin[1] = signalOrigin[1] + 1.6;
		return signalOrigin;
	}

	protected void CLBR_CollectSignalTraceExcludes(notnull out array<IEntity> outEntities)
	{
		outEntities.Clear();

		IEntity owner = GetOwner();
		if (owner)
			CLBR_InsertUniqueEntity(outEntities, owner);

		IEntity localEntity = SCR_PlayerController.GetLocalControlledEntity();
		if (localEntity)
			CLBR_InsertUniqueEntity(outEntities, localEntity);

		if (m_CurrentTargetDrone)
			CLBR_InsertUniqueEntity(outEntities, m_CurrentTargetDrone);

		if (GetGame() && GetGame().GetPlayerManager())
		{
			ref array<int> playerIDs = {};
			GetGame().GetPlayerManager().GetAllPlayers(playerIDs);
			foreach (int playerID : playerIDs)
			{
				IEntity controlled = GetGame().GetPlayerManager().GetPlayerControlledEntity(playerID);
				if (controlled)
					CLBR_InsertUniqueEntity(outEntities, controlled);
			}
		}

		ref array<AIAgent> allAgents = {};
		if (GetGame() && GetGame().GetAIWorld())
		{
			GetGame().GetAIWorld().GetAIAgents(allAgents);
			foreach (AIAgent agent : allAgents)
			{
				if (!agent)
					continue;

				IEntity controlledAI = agent.GetControlledEntity();
				if (controlledAI)
					CLBR_InsertUniqueEntity(outEntities, controlledAI);
			}
		}
	}

	protected void CLBR_UpdateAnalogTelemetry(CLBR_DroneInfoComponent droneInfo, float timeSlice)
	{
		if (!droneInfo)
		{
			CLBR_ResetAnalogTelemetry();
			return;
		}

		if (m_LastTelemetryDrone != m_CurrentTargetDrone)
			CLBR_ResetAnalogTelemetry();

		float currentBatteryMah = droneInfo.CLBR_GetCurrentBatteryMah();
		if (m_fLastBatteryMah >= 0.0 && timeSlice > 0.0)
		{
			float usedBatteryDeltaMah = m_fLastBatteryMah - currentBatteryMah;
			if (usedBatteryDeltaMah < 0.0)
				usedBatteryDeltaMah = 0.0;

			float instantDrawA = (usedBatteryDeltaMah * 3.6) / timeSlice;
			instantDrawA = Math.Clamp(instantDrawA, 0.0, 200.0);

			if (m_fEstimatedCurrentDrawA <= 0.0)
				m_fEstimatedCurrentDrawA = instantDrawA;
			else
				m_fEstimatedCurrentDrawA = (m_fEstimatedCurrentDrawA * 0.85) + (instantDrawA * 0.15);
		}

		m_LastTelemetryDrone = m_CurrentTargetDrone;
		m_fLastBatteryMah = currentBatteryMah;
	}

	protected void CLBR_ApplyAnalogStaticAlpha(float alpha255)
	{
		ImageWidget staticWidget = ImageWidget.Cast(m_wAnalogStatic);
		if (!staticWidget)
		{
			if (m_bDebugPrint)
			{
				int staticDebugState = CLBR_BoolToInt(m_wAnalogStatic != null);
				if (staticDebugState != m_iLastInterferenceDebugState)
				{
					m_iLastInterferenceDebugState = staticDebugState;
					CLBR_Log("Static widget missing or not an ImageWidget, interference effect cannot be rendered");
				}
			}
			return;
		}

		CLBR_EnsureAnalogHudTheme();
		int alphaInt = (int) Math.Round(Math.Clamp(alpha255, 0.0, 255.0));
		staticWidget.SetColor(Color.FromRGBA(255, 255, 255, alphaInt));
	}

	protected float CLBR_TraceSignalLine(vector start, vector end, array<IEntity> excludedEntities = null)
	{
		autoptr TraceParam trace = new TraceParam();
		trace.Flags = TraceFlags.DEFAULT | TraceFlags.ANY_CONTACT;
		trace.LayerMask = EPhysicsLayerDefs.Terrain;
		trace.Start = start;
		trace.End = end;

		IEntity localEntity = SCR_PlayerController.GetLocalControlledEntity();
		if (localEntity)
			trace.Exclude = localEntity;

		if (excludedEntities)
			trace.ExcludeArray = excludedEntities;

		return CLBR_TraceSignalLineHit(trace);
	}

	protected float CLBR_TraceSignalLineHit(TraceParam trace)
	{
		if (!trace || !GetGame() || !GetGame().GetWorld())
			return 1.0;

		float hitFraction = GetGame().GetWorld().TraceMove(trace, null);
		if (!trace.TraceEnt)
			return 1.0;

		return hitFraction;
	}

	protected void CLBR_UpdateAnalogSignalInterference(CLBR_DroneInfoComponent droneInfo, float timeSlice)
	{
		if (!droneInfo || !m_CurrentTargetDrone)
		{
			m_fAnalogSignalLoss = 0.0;
			m_fAnalogRssiLoss = 0.0;
			m_fAnalogObstructionPenaltySmoothed = 0.0;
			CLBR_ApplyAnalogStaticAlpha(0.0);
			return;
		}

		if (!m_bUseAnalogInterference)
		{
			m_fAnalogSignalLoss = 0.0;
			m_fAnalogRssiLoss = 0.0;
			m_fAnalogObstructionPenaltySmoothed = 0.0;
			CLBR_ApplyAnalogStaticAlpha(0.0);
			return;
		}

		m_fAnalogSignalUpdateTimer += timeSlice;
		if (m_fAnalogSignalUpdateTimer < m_fSignalUpdateIntervalSec)
			return;

		m_fAnalogSignalUpdateTimer = 0.0;

		vector detectorSignal = CLBR_GetDetectorSignalOrigin();
		vector droneSignal = m_CurrentTargetDrone.GetOrigin();
		droneSignal[1] = droneSignal[1] + 0.5;
		droneSignal[2] = droneSignal[2] - 0.5;

		float distanceMeters = vector.Distance(detectorSignal, droneSignal);
		float minInterferenceDistance = Math.Max(0.0, m_fInterferenceMinDistanceMeters);
		float maxInterferenceDistance = Math.Max(minInterferenceDistance + 0.01, m_fInterferenceMaxDistanceMeters);
		float distancePercentage = Math.Clamp((distanceMeters - minInterferenceDistance) / (maxInterferenceDistance - minInterferenceDistance), 0.0, 1.0);
		float signalLoss = Math.Pow(distancePercentage, m_fDistanceLossExponent);

		ref array<IEntity> excludedEntities = {};
		CLBR_CollectSignalTraceExcludes(excludedEntities);

		float losFraction = CLBR_TraceSignalLine(droneSignal, detectorSignal, excludedEntities);
		float obstructionBase = 1.0 - losFraction;
		float distWeight = Math.Pow(distancePercentage, m_fObstructionDistanceExponent);
		float proximityWeight = Math.Lerp(m_fObstructionWeightNear, m_fObstructionWeightFar, losFraction);
		float targetObstructionPenalty = Math.Clamp(Math.Pow(obstructionBase, m_fObstructionPower) * distWeight * proximityWeight, 0.0, 1.0);

		m_fAnalogObstructionPenaltySmoothed = Math.Lerp(m_fAnalogObstructionPenaltySmoothed, targetObstructionPenalty, m_fSignalUpdateIntervalSec * m_fObstructionSmoothSpeed);

		float finalSignalLoss = Math.Clamp(signalLoss + m_fAnalogObstructionPenaltySmoothed, 0.0, 1.0);
		m_fAnalogSignalLoss = finalSignalLoss;
		m_fAnalogRssiLoss = Math.Clamp(signalLoss + m_fAnalogObstructionPenaltySmoothed, 0.0, 1.0);

		float staticAlpha = Math.Lerp(m_fStaticMinAlpha, m_fStaticMaxAlpha, finalSignalLoss);
		CLBR_ApplyAnalogStaticAlpha(staticAlpha);
	}

	protected string CLBR_Pad2(int value)
	{
		if (value < 10)
			return "0" + value.ToString();

		return value.ToString();
	}

	protected string CLBR_FormatFixed1(float value, string suffix = "")
	{
		bool isNegative = value < 0.0;
		float absValue = Math.AbsFloat(value);
		int whole = (int) Math.Floor(absValue);
		int frac = (int) Math.Round((absValue - whole) * 10.0);
		if (frac >= 10)
		{
			whole++;
			frac = 0;
		}

		if (isNegative)
			return string.Format("-%1.%2%3", whole, frac, suffix);

		return string.Format("%1.%2%3", whole, frac, suffix);
	}

	protected string CLBR_FormatFixed2(float value, string suffix = "")
	{
		bool isNegative = value < 0.0;
		float absValue = Math.AbsFloat(value);
		int whole = (int) Math.Floor(absValue);
		int frac = (int) Math.Round((absValue - whole) * 100.0);
		if (frac >= 100)
		{
			whole++;
			frac = 0;
		}

		string fracText = frac.ToString();
		if (frac < 10)
			fracText = "0" + fracText;

		if (isNegative)
			return string.Format("-%1.%2%3", whole, fracText, suffix);

		return string.Format("%1.%2%3", whole, fracText, suffix);
	}

	protected void CLBR_UpdateAnalogHud(CLBR_DroneInfoComponent droneInfo)
	{
		if (!droneInfo)
		{
			CLBR_ResetHudData();
			return;
		}

		if (!m_bAnalogHudUsable)
		{
			CLBR_ResetHudData();
			return;
		}

		int year;
		int month;
		int day;
		System.GetYearMonthDay(year, month, day);

		int hour;
		int minute;
		int second;
		System.GetHourMinuteSecond(hour, minute, second);

		float hudSignalLoss = m_fAnalogSignalLoss;
		float hudRssiLoss = m_fAnalogRssiLoss;
		float operatorSignalLoss;
		float operatorRssiLoss;
		if (droneInfo.CLBR_TryGetOperatorHudSignal(operatorSignalLoss, operatorRssiLoss))
		{
			hudSignalLoss = operatorSignalLoss;
			hudRssiLoss = operatorRssiLoss;
		}

		float signalQualityPercent = Math.Lerp(100.0, 0.0, hudSignalLoss);
		int signalDbm = Math.Round(Math.Lerp(-30.0, -120.0, hudRssiLoss));
		float batteryPercent = droneInfo.CLBR_GetBatteryPercent();
		float usedBatteryMah = droneInfo.CLBR_GetUsedBatteryMah();
		float currentBatteryMah = droneInfo.CLBR_GetCurrentBatteryMah();
		float totalVolts = droneInfo.CLBR_GetEstimatedPackVoltage();
		float cellVolts = droneInfo.CLBR_GetEstimatedCellVoltage();
		float altitudeMeters = droneInfo.CLBR_GetAltitudeMeters();
		float headingDegrees = droneInfo.CLBR_GetHeadingDegrees();
		bool isConnected = droneInfo.CLBR_IsConnected();
		bool isArmed = droneInfo.CLBR_IsWarheadArmed();

		CLBR_SetHudWidgetVisible(m_wAnalogStatic, true);
		CLBR_UpdateAnalogStaticFrame();
		CLBR_SetHudWidgetVisible(m_wAnalogDots, true);
		CLBR_UpdateAnalogAttitudeHud(droneInfo);
		CLBR_SetHudWidgetVisible(m_wAnalogPipper, true);
		CLBR_SetHudWidgetVisible(m_wAnalogSignalRoot, true);
		CLBR_SetHudWidgetVisible(m_wAnalogSignal0, signalQualityPercent > 5.0);
		CLBR_SetHudWidgetVisible(m_wAnalogSignal1, signalQualityPercent > 33.0);
		CLBR_SetHudWidgetVisible(m_wAnalogSignal2, signalQualityPercent > 66.0);
		CLBR_SetHudWidgetVisible(m_wAnalogBatteryFrame, true);
		CLBR_SetHudWidgetVisible(m_wAnalogBatteryLevel1, batteryPercent > 33.0);
		CLBR_SetHudWidgetVisible(m_wAnalogBatteryLevel2, batteryPercent > 66.0);
		CLBR_SetHudWidgetVisible(m_wAnalogRecLabel, true);
		CLBR_SetHudWidgetVisible(m_wAnalogArmedLabel, isArmed);
		CLBR_SetHudWidgetVisible(m_wAnalogLowBattery, batteryPercent < 20.0);
		CLBR_SetHudWidgetVisible(m_wAnalogControllerWarning, !isConnected);

		if (m_bDebugPrint)
		{
			int armedDebugState = CLBR_BoolToInt(isArmed) * 10 + CLBR_BoolToInt(m_wAnalogArmedLabel != null);
			if (armedDebugState != m_iLastArmedDebugState)
			{
				m_iLastArmedDebugState = armedDebugState;
				CLBR_Log(string.Format("ARMED debug: armed=%1 armedWidget=%2 currentDrone=%3",
					CLBR_BoolToInt(isArmed),
					CLBR_BoolToInt(m_wAnalogArmedLabel != null),
					CLBR_BoolToInt(m_CurrentTargetDrone != null)));
			}
		}

		CLBR_SetHudText(m_wAnalogLQText, string.Format("LQ: %1%%", (int) Math.Round(signalQualityPercent)));
		CLBR_SetHudText(m_wAnalogSignalText, signalDbm.ToString());
		CLBR_SetHudText(m_wAnalogUsedAmps, CLBR_FormatWholeNumber(usedBatteryMah, "mAh"));
		CLBR_SetHudText(m_wAnalogCurrentAmps, CLBR_FormatFixed2(m_fEstimatedCurrentDrawA, " A"));
		CLBR_SetHudText(m_wAnalogDate, string.Format("%1 - %2 - %3", year.ToString(), CLBR_Pad2(month), CLBR_Pad2(day)));
		CLBR_SetHudText(m_wAnalogTime, string.Format("%1:%2:%3", CLBR_Pad2(hour), CLBR_Pad2(minute), CLBR_Pad2(second)));
		CLBR_SetHudText(m_wAnalogAltLabel, "ALT");
		CLBR_SetHudText(m_wAnalogAltitude, CLBR_FormatFixed1(altitudeMeters, "m"));
		CLBR_SetHudText(m_wAnalogHeading, CLBR_FormatWholeNumber(headingDegrees));
		CLBR_SetHudText(m_wAnalogAllVolts, CLBR_FormatFixed2(totalVolts, "v"));
		CLBR_SetHudText(m_wAnalogCellVolts, CLBR_FormatFixed2(cellVolts, "v"));
		if (!isConnected)
			CLBR_SetHudText(m_wAnalogControllerWarning, "NO LINK");
		else
			CLBR_SetHudText(m_wAnalogControllerWarning, "");

		if (batteryPercent < 20.0)
			CLBR_SetHudText(m_wAnalogLowBattery, "LOW BATTERY");
		else
			CLBR_SetHudText(m_wAnalogLowBattery, "");

		if (currentBatteryMah <= 0.0)
			CLBR_SetHudText(m_wAnalogCurrentAmps, "0.00 A");
	}

	protected string CLBR_GetSignalTypeLabel(int signalType)
	{
		switch (signalType)
		{
			case CLBR_EDroneSignalType.ANALOG:
				return "ANALOG";

			case CLBR_EDroneSignalType.DIGITAL:
				return "DIGITAL";
		}

		return "ANY";
	}

	protected string CLBR_FormatWholeNumber(float value, string suffix = "")
	{
		return string.Format("%1%2", (int) Math.Round(value), suffix);
	}

	protected void CLBR_UpdateHudOverlay(float timeSlice)
	{
		if (!m_CurrentTargetDrone)
		{
			CLBR_ResetHudData();
			return;
		}

		CLBR_DroneInfoComponent droneInfo = CLBR_DroneInfoComponent.Cast(m_CurrentTargetDrone.FindComponent(CLBR_DroneInfoComponent));

		if (droneInfo)
		{
			CLBR_SetHudModeBySignalType(droneInfo.GetSignalType());

			if (droneInfo.GetSignalType() == CLBR_EDroneSignalType.ANALOG)
			{
				CLBR_UpdateAnalogTelemetry(droneInfo, timeSlice);
				CLBR_UpdateAnalogSignalInterference(droneInfo, timeSlice);
				CLBR_UpdateAnalogHud(droneInfo);
				return;
			}
		}

		CLBR_ResetHudData();
	}

	protected void CLBR_Log(string msg)
	{
	}

	protected int CLBR_BoolToInt(bool value)
	{
		if (value)
			return 1;

		return 0;
	}

	protected void CLBR_SetDebugState(string state)
	{
		m_sLastDebugState = state;
	}

	override void EOnPostFrame(IEntity owner, float timeSlice)
	{
		super.EOnPostFrame(owner, timeSlice);

		if (System.IsConsoleApp() || !owner)
			return;

		if (!CLBR_IsLocallyRelevant())
		{
			CLBR_SetDebugState("not-local");
			m_bManualCameraDisconnected = false;
			CLBR_UpdateTelemetrySubscription(null);
			CLBR_ClearMissingSlotWarning();
			CLBR_ClearCurrentTarget();
			CLBR_ResetHudData();
			CLBR_SetPowerOffState();
			return;
		}

		if (!m_Detector || !m_Detector.IsPowered())
		{
			CLBR_SetDebugState("power-off");
			m_bManualCameraDisconnected = false;
			CLBR_UpdateTelemetrySubscription(null);
			CLBR_ClearMissingSlotWarning();
			CLBR_ClearCurrentTarget();
			CLBR_ResetHudData();
			CLBR_SetPowerOffState();
			return;
		}

		CLBR_EnsureWidgets();

		IEntity desiredDrone = CLBR_GetDesiredTargetDrone(timeSlice);
		if (!desiredDrone)
		{
			CLBR_SetDebugState("no-target");
			CLBR_UpdateTelemetrySubscription(null);
			CLBR_ClearMissingSlotWarning();
			CLBR_ClearCurrentTarget();
			CLBR_SetNoSignalState();
			return;
		}

		CLBR_AdoptDesiredTarget(desiredDrone);
		if (!CLBR_BindToDrone(desiredDrone))
		{
			CLBR_SetDebugState("bind-failed");
			CLBR_UpdateTelemetrySubscription(null);
			CLBR_RememberMissingSlotDrone(desiredDrone);
			CLBR_SetNoSignalState();
			return;
		}

		CLBR_SetDebugState("live");
		CLBR_UpdateTelemetrySubscription(desiredDrone);
		CLBR_ClearMissingSlotWarning();
		CLBR_SetLiveState();
		CLBR_UpdateRenderRefresh();
		CLBR_UpdateCameraTransform(timeSlice);
		CLBR_UpdateHudOverlay(timeSlice);
	}

	override protected void OnDelete(IEntity owner)
	{
		CLBR_UpdateTelemetrySubscription(null);
		CLBR_ClearCurrentTarget();

		if (m_PIPCamera && !m_PIPCamera.IsDeleted())
			SCR_EntityHelper.DeleteEntityAndChildren(m_PIPCamera);

		if (m_wRenderTexture)
			m_wRenderTexture.SetRenderTarget(null);

		if (m_wScreenRoot)
			m_wScreenRoot.RemoveFromHierarchy();

		super.OnDelete(owner);
	}
}
