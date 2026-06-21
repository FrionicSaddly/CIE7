[BaseContainerProps(configRoot: true)]
class CIE7_DC_FPVControlSettings
{
	[Attribute("850", UIWidgets.Slider, "Maximum controller link range in meters", "50 5000 1")]
	float m_fMaxControlRange;
	[Attribute("20", UIWidgets.Slider, "Client input send rate in Hz", "5 60 1")]
	float m_fInputSendRateHz;
	[Attribute("4.5", UIWidgets.Slider, "Throttle smoothing response", "0.1 20 0.1")]
	float m_fThrottleResponse;
	[Attribute("16", UIWidgets.Slider, "Pitch authority", "1 100 0.5")]
	float m_fPitchTorque;
	[Attribute("16", UIWidgets.Slider, "Roll authority", "1 100 0.5")]
	float m_fRollTorque;
	[Attribute("9", UIWidgets.Slider, "Yaw authority", "1 100 0.5")]
	float m_fYawTorque;
	[Attribute("45", UIWidgets.Slider, "Maximum tilt", "5 85 1")]
	float m_fMaxTiltDeg;
	[Attribute("2.0", UIWidgets.Slider, "Autoland descent speed", "0.1 12 0.1")]
	float m_fAutolandDescentSpeed;
	[Attribute("300", UIWidgets.Slider, "Reconnect recovery seconds", "30 3600 1")]
	int m_iReconnectRecoverySeconds;
	[Attribute("0.9", UIWidgets.Slider, "Input timeout seconds", "0.1 10 0.1")]
	float m_fInputTimeoutSeconds;
	[Attribute("1.2", UIWidgets.Slider, "Landed AGL threshold", "0.1 5 0.1")]
	float m_fLandedAGL;
	[Attribute("1", UIWidgets.CheckBox, "Require controller")]
	bool m_bRequireController;
	[Attribute("1", UIWidgets.CheckBox, "Require goggles")]
	bool m_bRequireGoggles;
}
