#include "pch.h"
#include "globals.h"
#include "hook.h"
#include "functions.h"
#include <array>
#include <cmath> 



bool AddScaledNpcWrapper(const uintptr_t address) {
    return Hooks::AddScaledNpc(address);
}

bool ApplyScaledNpcStatsWrapper(const uintptr_t address) {
    return Hooks::ApplyScaledNpcStats(address);
}



namespace Hooks {

    std::vector<ScaledNpcInfo> scaledNpcs;
    ScaledNpcValueApply scaledValuesToApply;


    const std::array<NpcMapZoneScaling, 13> npcMapZoneScaling = { {
    { MapZone::LD_Outer_Station,        0.20f,   500, 0.10f, 126, 1696, 138 },
    { MapZone::LV_Inner_UpperStreet,    0.35f,  1000, 0.15f, 150, 4696, 138 },
    { MapZone::LV_Inner_Factory,        0.45f,  1500, 0.20f, 180, 6437, 141 },
    { MapZone::LV_Inner_Cathedral,      0.60f,  2000, 0.25f, 210, 6183, 186 },

    { MapZone::LV_Krat_Old_Town,        0.65f,  2500, 0.35f, 275, 6183, 186 }, 
    { MapZone::LV_Krat_EastEndWard,     0.70f,  2500, 0.40f, 300, 8942, 179 }, 
    { MapZone::LV_Outer_Exhibition,     0.75f,  3000, 0.45f, 340, 8942, 186 },

    { MapZone::LV_Outer_Grave,          0.80f,  4500, 0.55f, 500, 10640, 257 }, 
    { MapZone::LV_Outer_CentralStatinB, 0.85f,  6000, 0.60f, 600, 11346, 285 }, 

    { MapZone::LV_Outer_Underdark_A,    0.90f,  8000, 0.70f, 750, 12588, 334 },
    { MapZone::LV_Monastery_A,          0.95f, 10000, 0.75f, 850, 12588, 334 }, 
    { MapZone::LV_Monastery_B,          1.00f, 12000, 0.80f,1000, 12616, 361 }  
} };

     bool AddScaledNpc(const uintptr_t address) {
        auto it = std::find_if(scaledNpcs.begin(), scaledNpcs.end(),
        [address](const ScaledNpcInfo& info) {
                return info.address == address;
            });
        if (it == scaledNpcs.end()) {
            ScaledNpcInfo npcInfo = { address,MapZone(currentChapter), *(uint32_t*)(address + NpcStatInfoOffsets::HP) };
            scaledNpcs.push_back(npcInfo);
            return false;
        }
        
          
        return true;
    }

     void LogScaledNpc(uintptr_t address, int originalHp, int originalPower, int scaledHp, int scaledPower, int enemyType, MapZone zone) {
         if (!debugMode) return;

         std::ofstream logFile("C:\\lopscale data\\scale_log.txt", std::ios::app);
         if (!logFile.is_open()) return;

         std::string typeStr = "Unknown";
         if (enemyType == EnemyType::Boss)
             typeStr = "Boss";
         else if (enemyType == EnemyType::Stalker || enemyType == EnemyType::StalkerBRabbit || enemyType == EnemyType::StalkerQST)
             typeStr = "Stalker";
         else
             typeStr = "Trash";

         logFile << std::dec;
         logFile << "NPC " << typeStr
             << " @ " << address
             << " | Chapter: " << static_cast<int>(zone)
             << " | HP: " << originalHp << " > " << scaledHp
             << " | Power: " << originalPower << " > " << scaledPower
             << std::endl;
     }


     __attribute__((noinline, used))
    bool ApplyScaledNpcStats(const uintptr_t address) {

         scaledValuesToApply.hp = 0;
         scaledValuesToApply.physicalPower = 0;

         int originalHp = *(volatile int*)(address + NpcStatInfoOffsets::HP);
         int originalPower = *(volatile int*)(address + NpcStatInfoOffsets::PhysicalPower);
         __asm__ volatile("" ::: "memory");

         //BOSS MARKING
         
        int enemyType = *(volatile int*)(address + NpcStatInfoOffsets::EnemyType);
        __asm__ volatile("" ::: "memory");

        if (enemyType == EnemyType::Boss || enemyType == EnemyType::StalkerBRabbit || enemyType == EnemyType::StalkerQST) {
            LogScaledNpc(
                address,
                originalHp,
                originalPower,
                scaledValuesToApply.hp,
                scaledValuesToApply.physicalPower,
                enemyType,
                MapZone(currentChapter)
            ); 
            return false; }

        float hpScale = 0.0f;
        int minHpThreshold = 0;
        float physicalPowerScale = 0.0f;
        int minPhysicalPowerThreshold = 0;
        int stalkerHP = 0;
        int stalkerPower = 0;
        bool canScale = false;

        

        __asm__ volatile("" ::: "memory");
        for (const auto& map : npcMapZoneScaling) {
            if (currentChapter == map.mapZone) {
                hpScale = map.hpScale;
                minHpThreshold = map.minHpThreshold;
                physicalPowerScale = map.physicalPowerScale;
                minPhysicalPowerThreshold = map.minPhysicalPowerThreshold;
                stalkerHP = map.stalkerHP;
                stalkerPower = map.stalkerPower;
                canScale = true;
                break;
            }
 

        }
        if (!canScale) { return false; }

        int scaledHpValue = std::round((*(volatile int*)(address + NpcStatInfoOffsets::HP)) * hpScale);
        int scaledPhysicalPowerValue = std::round((*(volatile int*)(address + NpcStatInfoOffsets::PhysicalPower)) * physicalPowerScale);

        if (enemyType == EnemyType::Stalker) {
            __asm__ volatile("" ::: "memory");
            scaledValuesToApply.hp = stalkerHP;
            scaledValuesToApply.physicalPower = stalkerPower;
            LogScaledNpc(
                address,
                originalHp,
                originalPower,
                scaledValuesToApply.hp,
                scaledValuesToApply.physicalPower,
                enemyType,
                MapZone(currentChapter)
            );
            return true;
        }


        //TRASH MOB SCALING
        if (scaledHpValue >= minHpThreshold) { 
           __asm__ volatile("" ::: "memory");
            //*(volatile int*)(address + NpcStatInfoOffsets::HP) = scaledHpValue;
            scaledValuesToApply.hp = scaledHpValue;
        }
        else {
            __asm__ volatile("" ::: "memory");
           //*(volatile int*)(address + NpcStatInfoOffsets::HP) = minHpThreshold;
            scaledValuesToApply.hp = minHpThreshold;
        }

        if (scaledPhysicalPowerValue >= minPhysicalPowerThreshold) { 
            __asm__ volatile("" ::: "memory");
            //*(volatile int*)(address + NpcStatInfoOffsets::PhysicalPower) = scaledPhysicalPowerValue; 
            scaledValuesToApply.physicalPower = scaledPhysicalPowerValue;
        }
        else {
            __asm__ volatile("" ::: "memory");
            //*(volatile int*)(address + NpcStatInfoOffsets::PhysicalPower) = minPhysicalPowerThreshold;
            scaledValuesToApply.physicalPower = minPhysicalPowerThreshold;
        }

        LogScaledNpc(
    address,
    originalHp,
    originalPower,
    scaledValuesToApply.hp,
    scaledValuesToApply.physicalPower,
    enemyType,
    MapZone(currentChapter)
);


        return true;

    }




    void  __attribute__((naked))InjectPinoBaseAddress() {

        __asm__ volatile(".intel_syntax noprefix;"
            "push rax;"
            "mov r15,[rcx+0x00000210];"
            "mov rax,r15;"
            "mov rax, qword ptr [rax+0xE0];"
            "test rax,rax;"
            "je exitPinoBaseAddress;"
            "mov rax, qword ptr [rax+0x28];"
            "mov [rip + pinoBaseAddress], rax;"
            "exitPinoBaseAddress:"
            "pop rax;"
            "xor r14d,r14d;"
            "mov rbx,rdx;"
            "mov rdi,rcx;"
            "jmp qword ptr [rip + returnInjectPinoBaseAddress];"





            );
    }

    void  __attribute__((naked))InjectLvlHelper() {

        __asm__ volatile(".intel_syntax noprefix;"
            "push rax;"
            "push rcx;"
            "push rdi;"
            "push rsi;"
            "mov rsi, r9;"
            "xor rcx,rcx;"

            //Maybe i should of just moved to two xmm registers lol but w.e
            //CHAPTER 1
            "lea rdi, qword ptr [rip+LD_Outer_Station];"
            "movzx rcx, byte ptr [rip+LD_Outer_Station_Size];"
            "repe cmpsb;"
            "je setChapter1;"

            //CHAPTER 2
            "lea rdi, qword ptr [rip+LV_Inner_UpperStreet];"
            "movzx rcx, byte ptr [rip+LV_Inner_UpperStreet_Size];"
            "repe cmpsb;"
            "je setChapter2;"

            //CHAPTER 3
            "lea rdi, qword ptr [rip+LV_Inner_Factory];"
            "movzx rcx, byte ptr [rip+LV_Inner_Factory_Size];"
            "repe cmpsb;"
            "je setChapter3;"


            //CHAPTER 5
            "lea rdi, qword ptr [rip+LV_Krat_Old_Town];"
            "movzx rcx, byte ptr [rip+LV_Krat_Old_Town_Size];"
            "repe cmpsb;"
            "je setChapter5;"

            //CHAPTER 6
            "lea rdi, qword ptr [rip+LV_Krat_EastEndWard];"
            "movzx rcx, byte ptr [rip+LV_Krat_EastEndWard_Size];"
            "repe cmpsb;"
            "je setChapter6;"

            //CHAPTER 7
            "lea rdi, qword ptr [rip+LV_Outer_Exhibition];"
            "movzx rcx, byte ptr [rip+LV_Outer_Exhibition_Size];"
            "repe cmpsb;"
            "je setChapter7;"

            //CHAPTER 9
            "lea rdi, qword ptr [rip+LV_Outer_CentralStatinB];"
            "movzx rcx, byte ptr [rip+LV_Outer_CentralStatinB_Size];"
            "repe cmpsb;"
            "je setChapter9;"

            //CHAPTER 11
            "lea rdi, qword ptr [rip+LV_Outer_Underdark_A];"
            "movzx rcx, byte ptr [rip+LV_Outer_Underdark_A_Size];"
            "repe cmpsb;"
            "je setChapter11;"

            //CHAPTER 12
            "lea rdi, qword ptr [rip+LV_Monastery_A];"
            "movzx rcx, byte ptr [rip+LV_Monastery_A_Size];"
            "repe cmpsb;"
            "je setChapter12;"

            //CHAPTER 13
            "lea rdi, qword ptr [rip+LV_Monastery_B];"
            "movzx rcx, byte ptr [rip+LV_Monastery_B_Size];"
            "repe cmpsb;"
            "je setChapter13;"

            //CHAPTER 4
            "lea rdi, qword ptr [rip+LV_Inner_Cathedral];"
            "movzx rcx, byte ptr [rip+LV_Inner_Cathedral_Size];"
            "repe cmpsb;"
            "je setChapter4;"

            //CHAPTER 8
            "lea rdi, qword ptr [rip+LV_Outer_Grave];"
            "movzx rcx, byte ptr [rip+LV_Outer_Grave_Size];"
            "repe cmpsb;"
            "je setChapter8;"

            "jmp exitHelper;"

            "setChapter1:"
            "mov byte ptr [rip + currentChapter], 0x01;"
            "jmp exitHelper;"

            "setChapter2:"
            "mov byte ptr [rip + currentChapter], 0x02;"
            "jmp exitHelper;"

            "setChapter3:"
            "mov byte ptr [rip + currentChapter], 0x03;"
            "jmp exitHelper;"

            "setChapter4:"
            "mov byte ptr [rip + currentChapter], 0x04;"
            "jmp exitHelper;"

            "setChapter5:"
            "mov byte ptr [rip + currentChapter], 0x05;"
            "jmp exitHelper;"

            "setChapter6:"
            "mov byte ptr [rip + currentChapter], 0x06;"
            "jmp exitHelper;"

            "setChapter7:"
            "mov byte ptr [rip + currentChapter], 0x07;"
            "jmp exitHelper;"

            "setChapter8:"
            "mov byte ptr [rip + currentChapter], 0x08;"
            "jmp exitHelper;"

            "setChapter9:"
            "mov byte ptr [rip + currentChapter], 0x09;"
            "jmp exitHelper;"

            "setChapter11:"
            "mov byte ptr [rip + currentChapter], 0x0B;"
            "jmp exitHelper;"

            "setChapter12:"
            "mov byte ptr [rip + currentChapter], 0x0C;"
            "jmp exitHelper;"

            "setChapter13:"
            "mov byte ptr [rip + currentChapter], 0x0D;"
            "jmp exitHelper;"



            "exitHelper:"
            "pop rsi;"
            "pop rdi;"
            "pop rcx;"
            "pop rax;"

            //ORIGINAL
            "movzx eax, byte ptr [r11+r9];"
            "movzx r8d, byte ptr [r9];"
            "lea r9, qword ptr [r9+0x01];"
            "cmp al,r8b;"
            "jmp qword ptr [rip + returnInjectLvlHelper];"


            );
    }

    void  __attribute__((naked))InjectNpcStatInfo() {

        __asm__ volatile(".intel_syntax noprefix;"
            

            "cmp byte ptr [rip + currentChapter],0x00;"
            "jz applyNormalScaling;"

            "push rax;"
            "push rcx;"
            "push rdx;"

            

            "sub rsp,0x28;"
            /*"mov rcx,rbx;"
            "lea rdx, qword ptr [rip + AddScaledNpcWrapper];"
            "call rdx;"
           
            "test al,al;"
            "jnz exitNpcStatInfo;"*/

            "mov rcx,rbx;"
            "lea rdx, qword ptr [rip + ApplyScaledNpcStatsWrapper];"
            "call rdx;"

            "test al,al;"
            "jz exitNpcStatInfo;"

            "mov esi, [rip + scaledValuesToApply];"
            "test esi,esi;"
            "jz applyNormalScaling;"
            "mov r12d, esi;"
            "mov ebp, [rip + scaledValuesToApply + 0x04];"
            "mov r14d, [rip + scaledValuesToApply + 0x04];"
            "mov r15d, [rip + scaledValuesToApply + 0x04];"
            "mov r13d, [rip + scaledValuesToApply + 0x04];"


            "add rsp,0x28;"
            "pop rdx;"
            "pop rcx;"
            "pop rax;"
            "jmp exitNpcScaling;"



            "exitNpcStatInfo:"
            "add rsp,0x28;"
            "pop rdx;"
            "pop rcx;"
            "pop rax;"
           
            
            "applyNormalScaling:"
            "mov esi, [rbx + 0x30];"
            "mov r12d, esi;"
            "mov ebp, [rbx + 0x34];"
            "mov r14d, [rbx + 0x38];"
            "mov r15d, [rbx + 0x3C];"
            "mov r13d, [rbx + 0x40];"



            "exitNpcScaling:"
            "jmp qword ptr [rip + returnInjectNpcStatInfo];"




            );
    }
}



















