#pragma once
#include "InputCommon/GCPadStatus.h"
namespace Core { class System; }
namespace TestHook
{
void OnField(Core::System& system);   // CPU thread, once per video field
void HostPoll(Core::System& system);  // host thread
extern bool g_pad_active;
extern GCPadStatus g_pads[4];
}
