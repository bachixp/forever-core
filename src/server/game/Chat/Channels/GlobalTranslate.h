/*
 * Hyjal 2026-11-18: chat in every player's own language.
 *
 * Global, say, yell, party, raid and guild: the speaker and listeners in the speaker's language (and bots) get the line at
 * once; listeners whose game client is in another of English, Spanish, French, German and Portuguese get it in their own
 * language once the Discord bot (global_translate.py) has translated it through characters.hyjal_global_i18n, or the original
 * after 6 seconds. Discord messages arrive the same way through ".discord sayl". worldserver.conf: Hyjal.GlobalTranslate.Enable.
 */
#ifndef HYJAL_GLOBAL_TRANSLATE_H
#define HYJAL_GLOBAL_TRANSLATE_H

#include "Define.h"
#include "ObjectGuid.h"
#include "SharedDefines.h"
#include <array>
#include <string>
#include <vector>

class Channel;
class Group;
class Guild;
class Player;

namespace GlobalTranslate
{
    constexpr size_t LanguageCount = 5;     // en, es, fr, de, pt
    using Texts = std::array<std::string, LanguageCount>;

    TC_GAME_API bool IsEnabled();
    /// index into Texts for the player's client language (English for languages we do not translate to)
    TC_GAME_API size_t LanguageOf(Player const* player);
    /// the listener reads another language than the speaker (bots never: they get the original at once)
    TC_GAME_API bool NeedsTranslation(Player const* sender, Player const* listener);
    /// the language the player writes in: learned from the translator's answers (2026-11-19), else LanguageOf
    TC_GAME_API size_t SpeakerLanguageOf(Player const* sender);
    /// a line everyone already got: the translator checks its language (detect-only row); if it was not the language we
    /// thought, those who read another language get it translated too and the speaker's next lines wait for translation
    TC_GAME_API void Observe(Player* sender, ChatMsg type, uint32 lang, std::string const& text, std::vector<ObjectGuid>&& listeners, bool global);

    /// Global: true when taken over (sent now to those in the speaker's language, later to the others)
    TC_GAME_API bool OnPlayerSay(Player* sender, Channel* channel, std::string const& text, uint32 lang);
    /// party / raid (subgroup -1 = everyone) and guild: true when taken over
    TC_GAME_API bool OnGroupChat(Player* sender, Group* group, ChatMsg type, uint32 lang, std::string const& text, int subgroup);
    TC_GAME_API bool OnGuildChat(Player* sender, Guild* guild, uint32 lang, std::string const& text);
    /// say / yell: the listeners that were left out of the immediate send
    TC_GAME_API void QueueDirect(Player* sender, ChatMsg type, uint32 lang, std::string const& text, std::vector<ObjectGuid>&& recipients);

    /// a Discord message already translated by the bot; returns how many players got it
    TC_GAME_API uint32 RelayFromDiscord(std::string const& sender, Texts const& texts);
    /// world update: sends finished translations, and the original of late ones
    TC_GAME_API void Update(uint32 diff);
}

#endif
