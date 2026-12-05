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

#ifndef HyjalAccountSettings_h__
#define HyjalAccountSettings_h__

#include "Define.h"
#include "ObjectGuid.h"

class Player;
class Group;

// Hyjal: game settings players choose on hyjal.gg, for the whole account (auth.hyjal_account_settings) or for one character
// (auth.hyjal_character_settings, which can be locked for good at level 1). Every rate can only be lowered below the server
// rate. Read when a character logs in; a change on the website applies at the next login.
namespace HyjalAccountSettings
{
    enum class Skill : uint8
    {
        Crafting,
        Gathering,
        Weapon,
        Defense
    };

    // Admission is serialized with website enrollment, before the login holder loads.
    TC_GAME_API bool Admit(ObjectGuid guid);
    TC_GAME_API bool LoneWolfGuid(ObjectGuid guid);
    TC_GAME_API bool Compatible(Group const* group, Player const* player);
    TC_GAME_API void EarnedLevel(Player* player, uint8 level);
    TC_GAME_API void LevelChanged(Player* player, uint8 level);
    TC_GAME_API void SaveProgress(Player* player);
    TC_GAME_API void Heartbeat();
    TC_GAME_API void Disqualify(Player const* player);
    TC_GAME_API void Load(Player* player);
    TC_GAME_API void Unload(Player* player);

    // multipliers of the server rate, at most 1
    TC_GAME_API float XpFactor(Player const* player);
    // the rates of Game settings on hyjal.gg, in the order of the website
    enum class Rate : uint8
    {
        Xp,
        Gold,
        Reputation,
        Crafting,
        Gathering,
        Weapon,
        Defense,
        Loot,
        Yield,
        Rested      // the only rate players raise: 1x (normal) up to 5x
    };
    // the highest choice (the server rate): 3 for loot, 5 for the others
    TC_GAME_API uint8 RateMax(Rate rate);
    // what the character uses now: 1 up to RateMax (experience: 0 = no XP)
    TC_GAME_API uint8 CurrentRate(Player const* player, Rate rate);
    // the Hyjal Pacekeeper NPC: sets one of the character's own rates and applies it at once. A character that follows the
    // account first gets its own copy of the account's settings. False for a Lone Wolf or a locked character.
    TC_GAME_API bool SetRate(Player* player, Rate rate, uint8 value);
    TC_GAME_API bool SettingsLocked(Player const* player);
    TC_GAME_API float GoldFactor(Player const* player);
    TC_GAME_API float ReputationFactor(Player const* player);
    // item drops from creatures; in a group the leader's setting counts (one loot for everyone)
    TC_GAME_API float LootFactor(Player const* looter);
    // amounts from ore, herbs and skinning
    TC_GAME_API float YieldFactor(Player const* player);
    // rested experience earned (resting, logged out, rest items): 1 to 5, always 1 for a Lone Wolf
    TC_GAME_API float RestedFactor(Player const* player);
    // a server skill-gain step (SkillGain.*) scaled to the player's rate for that kind of skill, at least 1
    TC_GAME_API uint32 SkillGain(Player const* player, Skill skill, uint32 serverGain);

    TC_GAME_API bool FreeMount(Player const* player);
    // the in-game shop; also checked for a character at the character screen (no Player loaded)
    TC_GAME_API bool ShopEnabled(Player const* player);
    TC_GAME_API bool ShopEnabled(uint32 battlenetAccountId, ObjectGuid character);
    // `.teleport` and the Wayfinder (players who turn it off do not see Wayfinders), `.bot` companions, mail, trading, the auction house
    TC_GAME_API bool TeleportEnabled(Player const* player);
    TC_GAME_API bool BotsEnabled(Player const* player);
    TC_GAME_API bool MailEnabled(Player const* player);
    TC_GAME_API bool TradeEnabled(Player const* player);
    TC_GAME_API bool AuctionEnabled(Player const* player);
    // every flight path of the faction from the start (Classic 1.60); off (and always for a Lone Wolf): each one is discovered
    TC_GAME_API bool AllFlightPaths(Player const* player);
    // Hearthstone without its cast time (never for a Lone Wolf)
    TC_GAME_API bool QuickHearthstone(Player const* player);
    // Lone Wolves wear the "Lone Wolf" title (CharTitles 1400, hotfix) from the start
    constexpr uint32 LoneWolfTitle = 1400;
    TC_GAME_API void GrantLoneWolfTitle(Player* player);
    // the trainer option "Reset my Legacy perks": refunds every point of the Legacy trees; false when nothing was spent
    TC_GAME_API bool ResetLegacyPerks(Player* player);
    // gossip options 990001-990999 on class trainer menus run ResetLegacyPerks
    constexpr int32 LegacyResetGossipFirst = 990001;
    constexpr int32 LegacyResetGossipLast = 990999;

    // the Lone Wolf challenge (auth.hyjal_lone_wolf, started on hyjal.gg before the character first enters the world):
    // the character wears the Lone Wolf shirt, which can never be taken off
    constexpr uint32 LoneWolfShirt = 900003;
    TC_GAME_API bool LoneWolf(Player const* player);
    // equips the shirt on a Lone Wolf that does not have it (the shirt it wore goes to its bags)
    TC_GAME_API void GrantLoneWolfShirt(Player* player);
}

#endif // HyjalAccountSettings_h__
