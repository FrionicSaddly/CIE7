// =========================================================
// 0) DROP LOGIC
// =========================================================
enum CLBR_EDropLogic
{
	SIMPLE   = 0, // spawn prefab + sim
	ACTIVATE = 1, // spawn + activate
	HELD     = 2  // hold real projectile in slot, release it, then arm after short free-fall
};

// =========================================================
// 1) SLOT TYPE + SLOT MARKERS
// =========================================================
enum CLBR_EPayloadSlotType
{
	// Normal group (does not self-block)
	NORMAL   = 0,
	NORMAL_B = 10,
	NORMAL_C = 11,
	NORMAL_D = 12,

	// Heavy (exclusive)
	HEAVY = 1,

	// Cassette A
	CASS_A_AMMO = 2,
	CASS_A_CONT = 3,

	// Cassette B
	CASS_B_AMMO = 4,
	CASS_B_CONT = 5,

	// Cassette C
	CASS_C_AMMO = 6,
	CASS_C_CONT = 7,

	// Cassette D
	CASS_D_AMMO = 8,
	CASS_D_CONT = 9
}

// Normal slot markers
class CLBR_PayloadSlotInfo_Normal  : EntitySlotInfo {}
class CLBR_PayloadSlotInfo_NormalB : EntitySlotInfo {}
class CLBR_PayloadSlotInfo_NormalC : EntitySlotInfo {}
class CLBR_PayloadSlotInfo_NormalD : EntitySlotInfo {}

// Heavy
class CLBR_PayloadSlotInfo_Heavy : EntitySlotInfo {}

// Cassette A
class CLBR_PayloadSlotInfo_CassA_Ammo : EntitySlotInfo {}
class CLBR_PayloadSlotInfo_CassA_Cont : EntitySlotInfo {}

// Cassette B
class CLBR_PayloadSlotInfo_CassB_Ammo : EntitySlotInfo {}
class CLBR_PayloadSlotInfo_CassB_Cont : EntitySlotInfo {}

// Cassette C
class CLBR_PayloadSlotInfo_CassC_Ammo : EntitySlotInfo {}
class CLBR_PayloadSlotInfo_CassC_Cont : EntitySlotInfo {}

// Cassette D
class CLBR_PayloadSlotInfo_CassD_Ammo : EntitySlotInfo {}
class CLBR_PayloadSlotInfo_CassD_Cont : EntitySlotInfo {}
