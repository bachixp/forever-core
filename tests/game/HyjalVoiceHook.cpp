#include "HyjalVoiceHook.h"

// Test executables do not link the optional voice script.
std::function<void(Player*, std::string const&)> HyjalVoiceAddonHook;
