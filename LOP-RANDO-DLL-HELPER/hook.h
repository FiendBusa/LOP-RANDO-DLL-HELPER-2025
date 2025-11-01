#pragma once
#include <cstdint>
#include <vector>
#include <fstream>
#include <filesystem>
#include <iomanip>  

extern "C" bool AddScaledNpcWrapper(const uintptr_t address);
extern "C" bool ApplyScaledNpcStatsWrapper(const uintptr_t address);


namespace Hooks {
	void InjectPinoBaseAddress();
	void InjectLvlHelper();
	void InjectNpcStatInfo();
	bool AddScaledNpc(const uintptr_t address);
	bool ApplyScaledNpcStats(const uintptr_t address);




	enum MapZone {
		LD_Outer_Station = 1,
		LV_Inner_UpperStreet = 2,
		LV_Inner_Factory = 3,
		LV_Inner_Cathedral = 4,
		LV_Krat_Old_Town = 5,
		LV_Krat_EastEndWard = 6,
		LV_Outer_Exhibition = 7,
		LV_Outer_Grave = 8,
		LV_Outer_CentralStatinB = 9,
		LV_Outer_Underdark_A = 11,
		LV_Monastery_A = 12,
		LV_Monastery_B = 13
	};

	enum NpcStatInfoOffsets {
		HP = 0x30,
		PhysicalPower = 0x34,
		EnemyType = 0x1AC
	};
	enum EnemyType {
		Boss = 10,
		Stalker = 11,
		StalkerBRabbit = 12,
		StalkerQST = 13
	};

	struct NpcMapZoneScaling
	{
		MapZone mapZone;
		float hpScale;
		int minHpThreshold;
	    float physicalPowerScale;
		int minPhysicalPowerThreshold;
		int stalkerHP;
		int stalkerPower;

	};
	struct ScaledNpcInfo
	{

		uintptr_t address;
	    MapZone mapZone;
		uint32_t originalHPValue;
	};

	struct ScaledNpcValueApply
	{
		uint32_t hp;
		uint32_t physicalPower;
	};



	struct NpcStatInfo
	{
		int32_t HP;                         // 0x30
		int32_t PhysicalPower;             // 0x34
		int32_t FireAttack;                // 0x38
		int32_t ElectricAttack;            // 0x3C
		int32_t AcidAttack;                // 0x40

		int32_t PhysicalDefense;           // 0x44
		int32_t SlashDefense;              // 0x48
		int32_t StrikeDefense;             // 0x4C
		int32_t PierceDefense;             // 0x50

		int32_t SlashReduce;               // 0x64
		int32_t StrikeReduce;              // 0x68
		int32_t PierceReduce;              // 0x6C
		int32_t FireReduce;                // 0x70
		int32_t ElectricReduce;            // 0x74
		int32_t AcidReduce;                // 0x78

		int32_t EXP;                       // 0xB0
		int32_t Toughness;                 // 0xB8
		int32_t ToughRestoreBase;          // 0xBC

		int32_t DestructionPower;          // 0xDC

		int32_t RegainHpGainRatio;         // 0xEC
		int32_t RegainHpHealRatio;         // 0xF0
		int32_t RegainHpHealTime;          // 0xF4
		int32_t RegainHpMaxExist;          // 0xF8

		int32_t WalkRunSpeedRatio;         // 0x120
		int32_t MaxStamina;                // 0x124
		int32_t RestoreStaminaPerSec;      // 0x128

		int32_t Rigidity;                  // 0x148

		int32_t AttackSpeedRatio;          // 0x154

		int32_t GuardStaminaDamage;        // 0x17C

		int32_t BossChallenge;             // 0x1AC
	};

    extern std::vector<ScaledNpcInfo> scaledNpcs;

	extern "C" ScaledNpcValueApply scaledValuesToApply;
	void LogScaledNpc(uintptr_t address, int originalHp, int originalPower, int scaledHp, int scaledPower, int enemyType, MapZone zone);
}



