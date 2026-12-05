/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

// ".discord say <name> <text>": the Discord bot (contrib/discord_bot) posts a Discord message into the in-game Discord channel
// (DiscordChannel.h), shown as [Discord] [<name>]: <text>. Used from the console / Remote Access.

#include "ScriptMgr.h"
#include "Chat.h"
#include "ChatCommand.h"
#include "DiscordChannel.h"
#include "GlobalTranslate.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include <shared_mutex>
#include "GroupFinderListings.h"
#include "RBAC.h"

using namespace Trinity::ChatCommands;

class classic_discord_commandscript : public CommandScript
{
public:
    classic_discord_commandscript() : CommandScript("classic_discord_commandscript") { }

    std::span<ChatCommandBuilder const> GetCommands() const override
    {
        static ChatCommandTable discordCommandTable =
        {
            { "say", HandleSayCommand, rbac::RBAC_PERM_COMMAND_ANNOUNCE, Console::Yes },
            { "sayl", HandleSayLanguagesCommand, rbac::RBAC_PERM_COMMAND_ANNOUNCE, Console::Yes },
            { "testwhisper", HandleTestWhisperCommand, rbac::RBAC_PERM_COMMAND_ANNOUNCE, Console::Yes },
        };
        static ChatCommandTable commandTable =
        {
            { "discord", discordCommandTable },
        };
        return commandTable;
    }

    static bool HandleSayCommand(ChatHandler* handler, std::string sender, Tail text)
    {
        if (!DiscordChannel::IsEnabled())
        {
            handler->SendSysMessage("Discord channel is off (worldserver.conf Discord.Channel.Enable = 1)");
            handler->SetSentErrorMessage(true);
            return false;
        }
        if (text.empty())
            return false;

        uint32 players = DiscordChannel::Relay(sender, std::string(text));
        handler->PSendSysMessage("Discord message sent to %u players", players);
        return true;
    }

    // Hyjal 2026-11-18: ".discord testwhisper <player> <text>": a whisper from another online character (a bot if one is online)
    // that always goes through the translation queue, so the player sees it in their own language (GlobalTranslate test)
    static bool HandleTestWhisperCommand(ChatHandler* handler, std::string target, Tail text)
    {
        Player* receiver = ObjectAccessor::FindConnectedPlayerByName(target);
        if (!receiver || text.empty())
        {
            handler->SendSysMessage("Player not online.");
            handler->SetSentErrorMessage(true);
            return false;
        }
        Player* sender = nullptr;
        {
            std::shared_lock<std::shared_mutex> lock(*HashMapHolder<Player>::GetLock());
            for (auto const& [guid, p] : ObjectAccessor::GetPlayers())
                if (p && p != receiver && p->IsInWorld())
                {
                    sender = p;
                    break;
                }
        }
        if (!sender)
            sender = receiver;
        GlobalTranslate::QueueDirect(sender, CHAT_MSG_WHISPER, LANG_UNIVERSAL, std::string(text), { receiver->GetGUID() });
        handler->PSendSysMessage("Test whisper from %s queued for translation", sender->GetName().c_str());
        return true;
    }

    // Hyjal 2026-11-18: ".discord sayl <name> <en> <<>> <es> <<>> <fr> <<>> <de> <<>> <pt>": a Discord message the bot translated;
    // every player gets it in the language of their game client (GlobalTranslate.h)
    static bool HandleSayLanguagesCommand(ChatHandler* handler, std::string sender, Tail text)
    {
        if (!DiscordChannel::IsEnabled() || text.empty())
            return false;
        GlobalTranslate::Texts texts;
        std::string all(text);
        size_t start = 0;
        for (size_t i = 0; i < GlobalTranslate::LanguageCount; ++i)
        {
            size_t end = all.find(" <<>> ", start);
            std::string part = all.substr(start, end == std::string::npos ? std::string::npos : end - start);
            for (char& c : part)
                if (c == '|' || c == '\r' || c == '\n' || c == '\t')
                    c = c == '|' ? '/' : ' ';
            if (part.size() > 255)
                part.resize(255);
            texts[i] = part;
            if (end == std::string::npos)
                break;
            start = end + 6;
        }
        std::string cleanSender = sender.substr(0, 24);
        for (char& c : cleanSender)
            if (c == '|')
                c = '/';
        uint32 players = GlobalTranslate::RelayFromDiscord(cleanSender, texts);
        handler->PSendSysMessage("Discord message sent to %u players", players);
        return true;
    }
};

// Group Finder listings for the Discord LFG channels (GroupFinderListings.h): a member joining or leaving updates the post,
// the leader logging out removes it
class classic_discord_group_finder_groups : public GroupScript
{
public:
    classic_discord_group_finder_groups() : GroupScript("classic_discord_group_finder_groups") { }

    void OnAddMember(Group* group, ObjectGuid /*guid*/) override { GroupFinderListings::OnGroupChanged(group); }
    void OnRemoveMember(Group* group, ObjectGuid /*guid*/, RemoveMethod /*method*/, ObjectGuid /*kicker*/, char const* /*reason*/) override
    {
        GroupFinderListings::OnGroupChanged(group);
    }
};

class classic_discord_group_finder_players : public PlayerScript
{
public:
    classic_discord_group_finder_players() : PlayerScript("classic_discord_group_finder_players") { }

    void OnLogout(Player* player) override { GroupFinderListings::OnLogout(player); }
};

// Hyjal 2026-11-18: sends the translated Global lines (GlobalTranslate.h)
class classic_global_translate_world : public WorldScript
{
public:
    classic_global_translate_world() : WorldScript("classic_global_translate_world") { }
    void OnUpdate(uint32 diff) override { GlobalTranslate::Update(diff); }
};

void AddSC_classic_discord_commands()
{
    new classic_global_translate_world();
    new classic_discord_commandscript();
    new classic_discord_group_finder_groups();
    new classic_discord_group_finder_players();
}
