/*
    This is a SampVoice project file
    Author: CyberMor <cyber.mor.2020@gmail.ru>
    open.mp version author: AmyrAhmady (iAmir) <hhm6@yahoo.com>

    See more here https://github.com/AmyrAhmady/sampvoice
    Original repository: https://github.com/CyberMor/sampvoice

    Copyright (c) Daniel (CyberMor) 2020 All rights reserved
*/

#include "Plugin.h"

#include <util/Render.h>

#include <sstream>
#include <string>

static DWORD WINAPI PluginInitializationThread(const LPVOID parameter)
{
    const auto pluginModule = static_cast<HMODULE>(parameter);

    // Install the call-site hook before the rest of plugin startup. GTA may
    // create its Direct3D9 device before the worker gets through Logger/Storage
    // initialization, and this must not run inside DllMain while omp-cef or
    // another ASI loader is also initializing.
    Render::PrepareDirect3DCreate9Hook();

    if (!Plugin::OnPluginLoad(pluginModule))
        return FALSE;

    std::string libraryName { "samp.dll" };

    if (const auto cmdLine = GetCommandLine(); cmdLine != nullptr)
    {
        std::istringstream cmdStream { cmdLine };
        std::string iString;

        while (cmdStream >> iString && iString != "-svlib");
        if (cmdStream >> iString) libraryName = std::move(iString);
    }

    HMODULE sampBaseAddress { nullptr };

    while ((sampBaseAddress = GetModuleHandle(libraryName.c_str())) == nullptr)
        SleepForMilliseconds(50);

    Plugin::OnSampLoad(sampBaseAddress);

    return 0;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD dwReasonForCall, LPVOID)
{
    if (dwReasonForCall != DLL_PROCESS_ATTACH)
        return TRUE;

    DisableThreadLibraryCalls(hModule);

    const auto initializationThread = CreateThread(NULL, 0,
        PluginInitializationThread, hModule, NULL, NULL);

    if (initializationThread == nullptr)
        return FALSE;

    CloseHandle(initializationThread);
    return TRUE;
}
