class CLBR_DroneTrackerDetectorComponentClass : CLBR_DroneDetectorComponentClass
{
}

class CLBR_DroneTrackerDetectorComponent : CLBR_DroneDetectorComponent
{
	protected static const int CLBR_SERIAL_DIGITS = 10;

	protected string m_sDeviceSerialCode;

	override protected void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);
		m_sDeviceSerialCode = CLBR_BuildDeviceSerialCode(owner);
	}

	string CLBR_GetDeviceSerialCode()
	{
		if (m_sDeviceSerialCode.IsEmpty())
			m_sDeviceSerialCode = CLBR_BuildDeviceSerialCode(GetOwner());

		return m_sDeviceSerialCode;
	}

	void CLBR_SetSilentMode(bool silentMode)
	{
		if (m_bSilentMode == silentMode)
			return;

		m_bSilentMode = silentMode;

		if (m_bSilentMode)
			StopSound();

		CLBR_Log("Audio mode = " + GetSilentModeLabel());
	}

	void CLBR_SelectNextRangePreset()
	{
		CLBR_StepRangePreset(1);
	}

	void CLBR_SelectPreviousRangePreset()
	{
		CLBR_StepRangePreset(-1);
	}

	protected string CLBR_BuildDeviceSerialCode(IEntity owner)
	{
		int seed = 24681357;

		if (owner)
		{
			RplComponent rpl = RplComponent.Cast(owner.FindComponent(RplComponent));
			if (rpl)
				seed = CLBR_MixSerialSeed(seed, CLBR_SeedFromString(rpl.Id().ToString()));

			vector origin = owner.GetOrigin();
			seed = CLBR_MixSerialSeed(seed, (int) (origin[0] * 100.0));
			seed = CLBR_MixSerialSeed(seed, (int) (origin[1] * 100.0));
			seed = CLBR_MixSerialSeed(seed, (int) (origin[2] * 100.0));
		}

		string serialCode = string.Empty;
		int value = seed;
		for (int i = 0; i < CLBR_SERIAL_DIGITS; i++)
		{
			value = CLBR_AdvanceSerialSeed(value, seed + i * 97 + 13);

			int digitBase = 10;
			int digit = value % digitBase;
			if (i == 0)
				digit = 1 + (digit % 9);

			serialCode += digit.ToString();
		}

		return serialCode;
	}

	protected int CLBR_SeedFromString(string value)
	{
		if (value.IsEmpty())
			return 0;

		int seed = 0;
		int length = value.Length();
		for (int i = 0; i < length; i++)
		{
			string ch = value.Substring(i, 1);
			seed = CLBR_MixSerialSeed(seed + 17, ch.ToInt() + i * 13 + length * 7);
		}

		return seed;
	}

	protected int CLBR_MixSerialSeed(int seed, int value)
	{
		if (seed < 0)
			seed = -seed;

		if (value < 0)
			value = -value;

		seed = (seed % 1000000) * 941 + 12345 + (value % 1000000) * 313;
		seed = seed % 1000000000;
		if (seed <= 0)
			seed = 135791357;

		return seed;
	}

	protected int CLBR_AdvanceSerialSeed(int seed, int salt)
	{
		if (seed < 0)
			seed = -seed;

		if (salt < 0)
			salt = -salt;

		seed = (seed % 1000000) * 683 + 97 + (salt % 1000000) * 229;
		seed = seed % 1000000000;
		if (seed <= 0)
			seed = 975318642;

		return seed;
	}

	protected void CLBR_StepRangePreset(int step)
	{
		int presetCount = CLBR_EDetectorRangePreset.LONG + 1;
		if (presetCount <= 0)
			return;

		m_iRangePresetIndex += step;
		if (m_iRangePresetIndex < CLBR_EDetectorRangePreset.SHORT)
			m_iRangePresetIndex = CLBR_EDetectorRangePreset.SHORT;

		if (m_iRangePresetIndex > CLBR_EDetectorRangePreset.LONG)
			m_iRangePresetIndex = CLBR_EDetectorRangePreset.LONG;

		CLBR_Log("Range preset = " + GetCurrentRangeLabel());
	}
}
