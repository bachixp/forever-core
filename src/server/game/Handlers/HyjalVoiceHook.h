/*
 * Hyjal Voice: addon messages with the prefix "HYJALV" go to the voice script (hyjal_voice.cpp) instead of a channel.
 */
#ifndef HYJAL_VOICE_HOOK_H
#define HYJAL_VOICE_HOOK_H

#include "Define.h"
#include <functional>
#include <string>

class Player;

constexpr char HYJAL_VOICE_PREFIX[] = "HYJALV";

// set by the voice script at startup; called in the world thread with the sender and the addon message text
TC_GAME_API extern std::function<void(Player*, std::string const&)> HyjalVoiceAddonHook;

#endif
