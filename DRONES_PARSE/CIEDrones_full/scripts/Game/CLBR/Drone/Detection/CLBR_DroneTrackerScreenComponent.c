[ComponentEditorProps(category: "CIE/Detector", description: "Stylized tracker screen for the non-PiP drone detector item.")]
class CLBR_DroneTrackerScreenComponentClass : ScriptComponentClass
{
}

class CLBR_DroneTrackerScreenComponent : ScriptComponent
{
	[Attribute("{7C1D5A8E21A64C30}UI/Detector/ChuikaCalib.layout", UIWidgets.ResourceNamePicker, "Tracker screen layout", params: "layout", category: "Screen")]
	protected ResourceName m_sScreenLayout;

	[Attribute("6.0", UIWidgets.Slider, "Enable local screen rendering when detector is near the player or attached to them", params: "0 25 0.5", category: "Performance")]
	protected float m_fLocalActivationRangeMeters;

	[Attribute("", UIWidgets.EditBox, "Search screen text", category: "Style")]
	protected string m_sSearchText;

	[Attribute("122 203 194 255", UIWidgets.EditBox, "Search screen RGBA", category: "Style")]
	protected string m_sSearchScreenColor;

	[Attribute("250 144 140 255", UIWidgets.EditBox, "Contact screen RGBA", category: "Style")]
	protected string m_sContactScreenColor;

	[Attribute("0", category: "Debug")]
	protected bool m_bDebugPrint;

	protected CLBR_DroneDetectorComponent m_Detector;

	protected Widget m_wScreenRoot;
	protected RTTextureWidget m_wRenderTexture;
	protected Widget m_wScreenColor;
	protected Widget m_wFrameMask;
	protected Widget m_wSearchRoot;
	protected Widget m_wLiveRoot;
	protected TextWidget m_wSearchText;
	protected TextWidget m_wSearchTimerText;
	protected TextWidget m_wLiveModelText;
	protected TextWidget m_wDroneCountText;
	protected TextWidget m_wLiveTimerText;
	protected TextWidget m_wBottomDigitsText;
	protected TextWidget m_wFilterModeText;
	protected Widget m_wSilentIcon;
	protected Widget m_wBarsRoot;
	protected Widget m_wBar1;
	protected Widget m_wBar2;
	protected Widget m_wBar3;
	protected Widget m_wBar4;
	protected Widget m_wBar5;

	protected IEntity m_CurrentTargetDrone;
	protected float m_fCurrentTargetSeenSec;
	protected float m_fCurrentTargetDistanceMeters;
	protected float m_fSearchElapsedSec;
	protected int m_iSelectedTargetIndex = -1;
	protected ref array<IEntity> m_aSeenDrones = {};
	protected ref array<float> m_aSeenDurationsSec = {};

	protected void CLBR_Log(string msg)
	{
	}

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
		if (!m_Detector)
			m_Detector = CLBR_DroneDetectorComponent.Cast(owner.FindComponent(CLBR_DroneTrackerDetectorComponent));
	}

	override protected void EOnPostFrame(IEntity owner, float timeSlice)
	{
		super.EOnPostFrame(owner, timeSlice);

		if (System.IsConsoleApp() || !owner)
			return;

		if (!m_Detector || !m_Detector.IsPowered() || !CLBR_IsLocallyRelevant())
		{
			if (!m_Detector || !m_Detector.IsPowered())
				CLBR_ResetTrackerState();

			CLBR_DestroyWidgets();
			return;
		}

		CLBR_EnsureWidgets();
		if (!m_wScreenRoot || !m_wRenderTexture)
			return;

		CLBR_UpdateScreen(timeSlice);
	}

	override protected void OnDelete(IEntity owner)
	{
		CLBR_DestroyWidgets();
		super.OnDelete(owner);
	}

	bool CanCycleTargets()
	{
		if (!m_Detector)
			return false;

		return m_Detector.GetTrackedDroneCount() > 1;
	}

	string GetTargetCycleLabel()
	{
		array<IEntity> trackedDrones = {};
		CLBR_GetTrackedDrones(trackedDrones);

		int count = trackedDrones.Count();
		if (count <= 0)
			return "0/0";

		int currentIndex = CLBR_FindDroneIndex(trackedDrones, m_CurrentTargetDrone);
		if (currentIndex < 0)
			currentIndex = CLBR_ClampIndex(m_iSelectedTargetIndex, count);

		return string.Format("%1/%2", currentIndex + 1, count);
	}

	void CycleTarget(int direction)
	{
		array<IEntity> trackedDrones = {};
		array<float> trackedDistances = {};
		CLBR_GetTrackedContacts(trackedDrones, trackedDistances);

		int count = trackedDrones.Count();
		if (count <= 0)
		{
			CLBR_ClearCurrentTarget();
			return;
		}

		int currentIndex = CLBR_FindDroneIndex(trackedDrones, m_CurrentTargetDrone);
		if (currentIndex < 0)
			currentIndex = CLBR_ClampIndex(m_iSelectedTargetIndex, count);

		if (currentIndex < 0)
			currentIndex = 0;

		int nextIndex = currentIndex + direction;
		while (nextIndex < 0)
			nextIndex += count;

		while (nextIndex >= count)
			nextIndex -= count;

		m_iSelectedTargetIndex = nextIndex;
		CLBR_SetCurrentTarget(trackedDrones[nextIndex], CLBR_GetTrackedDistanceByIndex(trackedDrones[nextIndex], nextIndex, trackedDistances));
		CLBR_Log("CycleTarget -> " + GetTargetCycleLabel());
	}

	protected bool CLBR_IsLocallyRelevant()
	{
		IEntity owner = GetOwner();
		IEntity localPlayer = SCR_PlayerController.GetLocalControlledEntity();
		if (!owner || !localPlayer)
			return false;

		IEntity root = owner.GetRootParent();
		if (root == localPlayer || owner.GetParent() == localPlayer)
			return true;

		float maxDistance = Math.Max(m_fLocalActivationRangeMeters, 0.0);
		if (maxDistance <= 0.0)
			return false;

		return vector.DistanceSq(owner.GetOrigin(), localPlayer.GetOrigin()) <= maxDistance * maxDistance;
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
		m_wScreenColor = m_wScreenRoot.FindAnyWidget("ScreenColor");
		m_wFrameMask = m_wScreenRoot.FindAnyWidget("FrameMask");
		m_wSearchRoot = m_wScreenRoot.FindAnyWidget("SearchRoot");
		m_wLiveRoot = m_wScreenRoot.FindAnyWidget("LiveRoot");
		m_wSearchText = TextWidget.Cast(m_wScreenRoot.FindAnyWidget("SearchText"));
		m_wSearchTimerText = TextWidget.Cast(m_wScreenRoot.FindAnyWidget("SearchTimerText"));
		m_wLiveModelText = TextWidget.Cast(m_wScreenRoot.FindAnyWidget("ModelText"));
		m_wDroneCountText = TextWidget.Cast(m_wScreenRoot.FindAnyWidget("DroneCountText"));
		if (!m_wDroneCountText)
			m_wDroneCountText = TextWidget.Cast(m_wScreenRoot.FindAnyWidget("CountText"));
		if (!m_wDroneCountText)
			m_wDroneCountText = TextWidget.Cast(m_wScreenRoot.FindAnyWidget("DistanceText"));
		m_wLiveTimerText = TextWidget.Cast(m_wScreenRoot.FindAnyWidget("LiveTimerText"));
		m_wBottomDigitsText = TextWidget.Cast(m_wScreenRoot.FindAnyWidget("BottomDigitsText"));
		m_wFilterModeText = TextWidget.Cast(m_wScreenRoot.FindAnyWidget("FilterModeText"));
		m_wSilentIcon = m_wScreenRoot.FindAnyWidget("SilentIndicator");
		m_wBarsRoot = m_wScreenRoot.FindAnyWidget("BarsRoot");
		m_wBar1 = m_wScreenRoot.FindAnyWidget("Bar1");
		m_wBar2 = m_wScreenRoot.FindAnyWidget("Bar2");
		m_wBar3 = m_wScreenRoot.FindAnyWidget("Bar3");
		m_wBar4 = m_wScreenRoot.FindAnyWidget("Bar4");
		m_wBar5 = m_wScreenRoot.FindAnyWidget("Bar5");

		if (m_wRenderTexture)
			m_wRenderTexture.SetRenderTarget(owner);
	}

	protected void CLBR_DestroyWidgets()
	{
		if (m_wRenderTexture)
			m_wRenderTexture.SetRenderTarget(null);

		delete m_wScreenRoot;

		m_wScreenRoot = null;
		m_wRenderTexture = null;
		m_wScreenColor = null;
		m_wFrameMask = null;
		m_wSearchRoot = null;
		m_wLiveRoot = null;
		m_wSearchText = null;
		m_wSearchTimerText = null;
		m_wLiveModelText = null;
		m_wDroneCountText = null;
		m_wLiveTimerText = null;
		m_wBottomDigitsText = null;
		m_wFilterModeText = null;
		m_wSilentIcon = null;
		m_wBarsRoot = null;
		m_wBar1 = null;
		m_wBar2 = null;
		m_wBar3 = null;
		m_wBar4 = null;
		m_wBar5 = null;
	}

	protected void CLBR_UpdateScreen(float timeSlice)
	{
		array<IEntity> trackedDrones = {};
		array<float> trackedDistances = {};
		CLBR_GetTrackedContacts(trackedDrones, trackedDistances);
		CLBR_UpdateSeenDurations(trackedDrones, timeSlice);

		CLBR_UpdateStaticIndicators();

		if (trackedDrones.IsEmpty())
		{
			m_fSearchElapsedSec += timeSlice;
			CLBR_ClearCurrentTarget();
			CLBR_SetSearchState();
			return;
		}

		m_fSearchElapsedSec = 0.0;

		int desiredIndex = CLBR_FindDroneIndex(trackedDrones, m_CurrentTargetDrone);
		if (desiredIndex < 0)
			desiredIndex = CLBR_ClampIndex(m_iSelectedTargetIndex, trackedDrones.Count());

		if (desiredIndex < 0 || desiredIndex >= trackedDrones.Count())
			desiredIndex = 0;

		IEntity desiredTarget = trackedDrones[desiredIndex];
		float desiredDistance = CLBR_GetTrackedDistanceByIndex(desiredTarget, desiredIndex, trackedDistances);

		if (desiredTarget != m_CurrentTargetDrone)
			CLBR_SetCurrentTarget(desiredTarget, desiredDistance);

		m_iSelectedTargetIndex = desiredIndex;
		m_fCurrentTargetDistanceMeters = desiredDistance;
		m_fCurrentTargetSeenSec = CLBR_GetSeenDurationForDrone(m_CurrentTargetDrone);
		CLBR_SetLiveState(trackedDrones.Count());
	}

	protected void CLBR_SetCurrentTarget(IEntity drone, float distanceMeters)
	{
		m_CurrentTargetDrone = drone;
		m_fCurrentTargetDistanceMeters = distanceMeters;
		m_fCurrentTargetSeenSec = CLBR_GetSeenDurationForDrone(drone);
	}

	protected void CLBR_ClearCurrentTarget()
	{
		m_CurrentTargetDrone = null;
		m_fCurrentTargetSeenSec = 0.0;
		m_fCurrentTargetDistanceMeters = 0.0;
		m_iSelectedTargetIndex = -1;
	}

	protected void CLBR_ResetTrackerState()
	{
		CLBR_ClearCurrentTarget();
		m_fSearchElapsedSec = 0.0;
		m_aSeenDrones.Clear();
		m_aSeenDurationsSec.Clear();
	}

	protected void CLBR_SetSearchState()
	{
		CLBR_SetScreenBackground(CLBR_ParseColorString(m_sSearchScreenColor, 122, 203, 194, 255));

		if (m_wSearchRoot)
			m_wSearchRoot.SetVisible(true);

		if (m_wLiveRoot)
			m_wLiveRoot.SetVisible(false);

		if (m_wSearchText)
		{
			string searchText = m_sSearchText;
			if (searchText.IsEmpty())
				searchText = m_wSearchText.GetText();

			m_wSearchText.SetText(searchText);
		}

		if (m_wSearchTimerText)
			m_wSearchTimerText.SetVisible(false);

		if (m_wBarsRoot)
			m_wBarsRoot.SetVisible(false);
	}

	protected void CLBR_SetLiveState(int trackedDroneCount)
	{
		CLBR_SetScreenBackground(CLBR_ParseColorString(m_sContactScreenColor, 250, 144, 140, 255));

		if (m_wSearchRoot)
			m_wSearchRoot.SetVisible(false);

		if (m_wLiveRoot)
			m_wLiveRoot.SetVisible(true);

		if (m_wBarsRoot)
			m_wBarsRoot.SetVisible(true);

		CLBR_DroneInfoComponent droneInfo;
		if (m_CurrentTargetDrone)
			droneInfo = CLBR_DroneInfoComponent.Cast(m_CurrentTargetDrone.FindComponent(CLBR_DroneInfoComponent));

		if (m_wLiveModelText)
		{
			if (droneInfo)
				m_wLiveModelText.SetText(droneInfo.CLBR_GetDetectorDisplayModelLabel());
			else
				m_wLiveModelText.SetText("UAV");
		}

		if (m_wDroneCountText)
			m_wDroneCountText.SetText(string.Format("%1", trackedDroneCount));

		if (m_wLiveTimerText)
			m_wLiveTimerText.SetText(CLBR_FormatElapsed(m_fCurrentTargetSeenSec));

		if (m_wFilterModeText && m_Detector)
			m_wFilterModeText.SetText(m_Detector.GetSignalFilterModeLabel());

		CLBR_SetSignalBars(CLBR_GetDistanceBars(m_fCurrentTargetDistanceMeters));
	}

	protected void CLBR_UpdateStaticIndicators()
	{
		if (m_wSilentIcon && m_Detector)
			m_wSilentIcon.SetVisible(m_Detector.IsSilentMode());

		CLBR_UpdateBottomDigits();
	}

	protected void CLBR_UpdateBottomDigits()
	{
		if (!m_wBottomDigitsText)
			return;

		string serialCode = "0123456789";
		CLBR_DroneTrackerDetectorComponent trackerDetector = CLBR_DroneTrackerDetectorComponent.Cast(m_Detector);
		if (trackerDetector)
			serialCode = trackerDetector.CLBR_GetDeviceSerialCode();

		m_wBottomDigitsText.SetText(serialCode);
	}

	protected void CLBR_UpdateSeenDurations(array<IEntity> trackedDrones, float timeSlice)
	{
		foreach (IEntity drone : trackedDrones)
		{
			if (!drone)
				continue;

			int idx = CLBR_FindDroneIndex(m_aSeenDrones, drone);
			if (idx < 0)
			{
				m_aSeenDrones.Insert(drone);
				m_aSeenDurationsSec.Insert(0.0);
				idx = m_aSeenDrones.Count() - 1;
			}

			while (idx >= m_aSeenDurationsSec.Count())
				m_aSeenDurationsSec.Insert(0.0);

			m_aSeenDurationsSec[idx] = m_aSeenDurationsSec[idx] + timeSlice;
		}

		for (int i = m_aSeenDrones.Count() - 1; i >= 0; i--)
		{
			if (CLBR_FindDroneIndex(trackedDrones, m_aSeenDrones[i]) >= 0)
				continue;

			m_aSeenDrones.Remove(i);
			m_aSeenDurationsSec.Remove(i);
		}
	}

	protected float CLBR_GetSeenDurationForDrone(IEntity drone)
	{
		if (!drone)
			return 0.0;

		int idx = CLBR_FindDroneIndex(m_aSeenDrones, drone);
		if (idx < 0 || idx >= m_aSeenDurationsSec.Count())
			return 0.0;

		return m_aSeenDurationsSec[idx];
	}

	protected void CLBR_SetScreenBackground(Color color)
	{
		if (m_wScreenColor)
			m_wScreenColor.SetColor(color);
	}

	protected void CLBR_GetTrackedDrones(notnull out array<IEntity> outDrones)
	{
		outDrones.Clear();
		if (!m_Detector)
			return;

		m_Detector.GetTrackedDrones(outDrones);
	}

	protected void CLBR_GetTrackedContacts(notnull out array<IEntity> outDrones, notnull out array<float> outDistances)
	{
		outDrones.Clear();
		outDistances.Clear();

		if (!m_Detector)
			return;

		m_Detector.GetTrackedDrones(outDrones);
		m_Detector.GetTrackedDistancesMeters(outDistances);
	}

	protected float CLBR_GetTrackedDistanceByIndex(IEntity drone, int index, array<float> trackedDistances)
	{
		if (index >= 0 && index < trackedDistances.Count())
			return trackedDistances[index];

		IEntity owner = GetOwner();
		if (!owner || !drone)
			return 0.0;

		return vector.Distance(owner.GetOrigin(), drone.GetOrigin());
	}

	protected int CLBR_FindDroneIndex(array<IEntity> drones, IEntity targetDrone)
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

	protected int CLBR_GetDistanceBars(float distanceMeters)
	{
		if (!m_Detector)
			return 0;

		float rangeMeters = Math.Max(m_Detector.GetCurrentRangeMeters(), 0.0);
		if (rangeMeters <= 0.0)
			return 4;

		float normalizedDistance = Math.Clamp(distanceMeters / rangeMeters, 0.0, 0.999);
		int bars = 5 - (int) Math.Floor(normalizedDistance * 5.0);
		if (bars < 1)
			return 1;

		if (bars > 5)
			return 5;

		return bars;
	}

	protected int CLBR_ClampIndex(int index, int count)
	{
		if (count <= 0)
			return -1;

		if (index < 0)
			return 0;

		if (index >= count)
			return count - 1;

		return index;
	}

	protected void CLBR_SetSignalBars(int activeBars)
	{
		if (m_wBar1)
			m_wBar1.SetVisible(activeBars >= 1);
		if (m_wBar2)
			m_wBar2.SetVisible(activeBars >= 2);
		if (m_wBar3)
			m_wBar3.SetVisible(activeBars >= 3);
		if (m_wBar4)
			m_wBar4.SetVisible(activeBars >= 4);
		if (m_wBar5)
			m_wBar5.SetVisible(activeBars >= 5);
	}

	protected string CLBR_FormatElapsed(float elapsedSec)
	{
		int totalSeconds = (int) Math.Floor(elapsedSec);
		if (totalSeconds < 0)
			totalSeconds = 0;

		int minutes = totalSeconds / 60;
		int seconds = totalSeconds % 60;
		return CLBR_FormatTwoDigits(minutes) + ":" + CLBR_FormatTwoDigits(seconds);
	}

	protected string CLBR_FormatTwoDigits(int value)
	{
		if (value < 10)
			return "0" + value.ToString();

		return value.ToString();
	}

	protected Color CLBR_ParseColorString(string rawColor, int defaultR, int defaultG, int defaultB, int defaultA)
	{
		if (rawColor.IsEmpty())
			return Color.FromRGBA(defaultR, defaultG, defaultB, defaultA);

		ref array<string> parts = {};
		rawColor.Split(" ", parts, false);
		if (parts.Count() < 3)
			return Color.FromRGBA(defaultR, defaultG, defaultB, defaultA);

		int red = parts[0].ToInt();
		int green = parts[1].ToInt();
		int blue = parts[2].ToInt();
		int alpha = defaultA;
		if (parts.Count() >= 4)
			alpha = parts[3].ToInt();

		red = CLBR_ClampByte(red, defaultR);
		green = CLBR_ClampByte(green, defaultG);
		blue = CLBR_ClampByte(blue, defaultB);
		alpha = CLBR_ClampByte(alpha, defaultA);
		return Color.FromRGBA(red, green, blue, alpha);
	}

	protected int CLBR_ClampByte(int value, int fallback)
	{
		if (value < 0)
			return 0;

		if (value > 255)
			return 255;

		return value;
	}
}
