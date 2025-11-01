#include "pch.h"
#include <Windows.h>
#include <string>
#include <vector>
#include <sstream>
#include <iostream>

#include <fstream>
#include <iostream>
#include <iomanip>
#include "globals.h"
#include "hook.h"
#include "functions.h"



/*Author: Fiend Busa*/

DWORD_PTR GetBaseAddress(LPCWSTR module) {
    return (DWORD_PTR)GetModuleHandle(module);
}


struct HookInfo {
    DWORD_PTR offset;
    int length;
    void* hookFunction;
    const char* hookName;
    DWORD_PTR* returnAddress;
    int nopeLen;
};

void NopMemory(void* address, size_t size) {
    DWORD oldProtect;
    VirtualProtect(address, size, PAGE_EXECUTE_READWRITE, &oldProtect);
    memset(address, 0x90, size);
    VirtualProtect(address, size, oldProtect, &oldProtect);
}






TCHAR* GetExecutablePath(TCHAR* exePath, DWORD size) {
    GetModuleFileName(NULL, exePath, size);
    TCHAR* lastSlash = wcsrchr(exePath, '\\');
    if (lastSlash) {
        *lastSlash = '\0';
    }
    return exePath;
}
void LoadConfig() {
    TCHAR exePath[MAX_PATH];
    GetExecutablePath(exePath, MAX_PATH);




}






/*1D17F47*/
/*0x211DB40*/

HookInfo hooks[] = {
    {0x2132640, 16, Hooks::InjectLvlHelper, "InjecLvlHelper", &returnInjectLvlHelper, 0},
    {0x1D2A437, 21, Hooks::InjectNpcStatInfo, "InjectNpcStatInfo", &returnInjectNpcStatInfo, 0},


};

bool Hook(void* hookAddress, void* myFunc, int len, int nopeLen = 0) {

    if (len < 14 && nopeLen <= 0) {
        return false;
    }

    DWORD oldProtect;
    VirtualProtect(hookAddress, len, PAGE_EXECUTE_READWRITE, &oldProtect);


    *(BYTE*)hookAddress = 0xFF;
    *((BYTE*)hookAddress + 1) = 0x25;
    *(DWORD*)((BYTE*)hookAddress + 2) = 0;
    *(DWORD_PTR*)((BYTE*)hookAddress + 6) = (DWORD_PTR)myFunc;

    if (nopeLen > 0) {
        for (int i = 0; i < nopeLen; i++) {
            *((BYTE*)hookAddress + len + i) = 0x90;
        }
    }
    

    VirtualProtect(hookAddress, len, oldProtect, &oldProtect);

    return true;
}




void ApplyHooks(HookInfo* hooks, int count, DWORD_PTR baseAddress) {
    for (int i = 0; i < count; i++) {
        DWORD_PTR hookAddress = baseAddress + hooks[i].offset;
        if (hooks[i].returnAddress) {
            *(hooks[i].returnAddress) = hookAddress + hooks[i].length;
        }
        if (!Hook((void*)hookAddress, hooks[i].hookFunction, hooks[i].length, hooks[i].nopeLen)) {

        }
    }
}








void WriteMemory(void* address, const void* buffer, size_t size) {
    DWORD oldProtect;
    VirtualProtect(address, size, PAGE_EXECUTE_READWRITE, &oldProtect);
    memcpy(address, buffer, size);
    VirtualProtect(address, size, oldProtect, &oldProtect);
}





DWORD WINAPI MainThread(LPVOID param) {
    Sleep(5000);
    //MessageBoxA(NULL, "Failed to get base address of modules. \nEnemy HP will NOT be scaled", "ERROR", MB_OK);

    lopBaseAddress = (DWORD_PTR)GetModuleHandle(L"LOP-Win64-Shipping.exe");

    //lopBaseAddress = (DWORD_PTR)GetModuleHandle(L"LOP-Win64-Shipping.exe");

    injectHPScaler0875 += lopBaseAddress;
    

    if (lopBaseAddress == 0) {
        //MessageBoxA(NULL, "Failed to get base address of modules. \nEnemy HP will NOT be scaled", "ERROR", MB_OK);
        return 0;
    }


    int hookCount = sizeof(hooks) / sizeof(HookInfo);
    ApplyHooks(hooks, hookCount, lopBaseAddress);



    while (true) {
        /*  if (previousAddress != addressFnameString) {
              dumpMemoryToFile(addressFnameString, 64, "D:\\dump.txt");
              previousAddress = addressFnameString;
          }*/
        if (GetAsyncKeyState(0x26) & 0x8000) {
            std::string activeChapter = "Current Chapter: " + std::to_string(static_cast<uintptr_t>(currentChapter));
            MessageBoxA(NULL, activeChapter.c_str(), "Debug Info", MB_OK | MB_TOPMOST);
        }


        Sleep(10);

    }

    return 0;
}

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD dwReason, LPVOID lpReserved) {

    switch (dwReason) {
    case DLL_PROCESS_ATTACH:
        CreateThread(0, 0, MainThread, hinstDLL, 0, 0);
        break;

    }

    return true;
}








































































