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

#include "HyjalAccountSettings.h"
#include "DatabaseEnv.h"
#include "Chat.h"
#include "Group.h"
#include "DB2Stores.h"
#include "TraitPacketsCommon.h"
#include "UpdateFields.h"
#include "GameTime.h"
#include "Item.h"
#include "Log.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "RealmList.h"
#include "World.h"
#include "WorldSession.h"
#include <algorithm>
#include <shared_mutex>
#include <unordered_map>

namespace
{
struct Settings
{
    // 1-5 (loot: 1 up to the server loot rate), 0 = server rate
    uint8 Xp = 0;
    uint8 Gold = 0;
    uint8 Reputation = 0;
    uint8 Crafting = 0;
    uint8 Gathering = 0;
    uint8 Weapon = 0;
    uint8 Defense = 0;
    uint8 Loot = 0;
    uint8 Yield = 0;
    uint8 Rested = 0;          // 0 or 1 = normal rested XP, up to 5 (players raise this one)
    bool FreeMount = true;
    bool Shop = true;
    bool Teleport = true;
    bool Bots = true;
    bool Mail = true;
    bool Trade = true;
    bool Auction = true;
    bool FlightPaths = true;
    bool QuickHearthstone = false;
    bool LoneWolf = false;
};

constexpr char const* Columns = "xp_rate, gold_rate, rep_rate, craft_rate, gather_rate, weapon_rate, defense_rate, loot_rate, yield_rate, free_mount, shop_enabled, "
    "teleport_enabled, bots_enabled, mail_enabled, trade_enabled, auction_enabled, flight_paths, quick_hearthstone, rest_rate";

std::unordered_map<ObjectGuid::LowType, Settings> Store;
std::shared_mutex StoreLock;
thread_local Player* EarnedLevelPlayer = nullptr;

Settings Read(Field* fields)
{
    Settings s;
    s.Xp = fields[0].GetUInt8();
    s.Gold = fields[1].GetUInt8();
    s.Reputation = fields[2].GetUInt8();
    s.Crafting = fields[3].GetUInt8();
    s.Gathering = fields[4].GetUInt8();
    s.Weapon = fields[5].GetUInt8();
    s.Defense = fields[6].GetUInt8();
    s.Loot = fields[7].GetUInt8();
    s.Yield = fields[8].GetUInt8();
    s.FreeMount = fields[9].GetUInt8() != 0;
    s.Shop = fields[10].GetUInt8() != 0;
    s.Teleport = fields[11].GetUInt8() != 0;
    s.Bots = fields[12].GetUInt8() != 0;
    s.Mail = fields[13].GetUInt8() != 0;
    s.Trade = fields[14].GetUInt8() != 0;
    s.Auction = fields[15].GetUInt8() != 0;
    s.FlightPaths = fields[16].GetUInt8() != 0;
    s.QuickHearthstone = fields[17].GetUInt8() != 0;
    s.Rested = fields[18].GetUInt8();
    return s;
}

// a character's own settings when it has them (or is locked), otherwise the account's
Settings Query(uint32 accountId, ObjectGuid::LowType guid)
{
    if (QueryResult result = LoginDatabase.PQuery("SELECT {} FROM hyjal_character_settings WHERE realm_id = {} AND guid = {} AND (use_account = 0 OR locked = 1)",
        Columns, sRealmList->GetCurrentRealmId().Realm, guid))
        return Read(result->Fetch());

    if (accountId)
        if (QueryResult result = LoginDatabase.PQuery("SELECT {} FROM hyjal_account_settings WHERE battlenet_account = {}", Columns, accountId))
            return Read(result->Fetch());

    return {};
}

Settings Get(Player const* player)
{
    if (!player)
        return {};

    std::shared_lock lock(StoreLock);
    auto itr = Store.find(player->GetGUID().GetCounter());
    return itr != Store.end() ? itr->second : Settings{};
}

// the chosen rate as a share of the server rate; a player can only lower it
float Factor(uint8 chosen, float serverRate)
{
    if (!chosen || serverRate <= 1.0f)
        return 1.0f;

    return std::min(1.0f, float(chosen) / serverRate);
}
}

void HyjalAccountSettings::Load(Player* player)
{
    Settings settings = Query(player->GetSession() ? player->GetSession()->GetBattlenetAccountId() : 0, player->GetGUID().GetCounter());
    settings.LoneWolf = LoginDatabase.PQuery("SELECT 1 FROM hyjal_lone_wolf WHERE realm_id = {} AND guid = {}",
        sRealmList->GetCurrentRealmId().Realm, player->GetGUID().GetCounter()) != nullptr;

    if (settings.LoneWolf)
    {
        // Restrictions survive disqualification, level 60 and account-default changes.
        settings.Xp = settings.Gold = settings.Reputation = settings.Crafting = settings.Gathering =
            settings.Weapon = settings.Defense = settings.Loot = settings.Yield = settings.Rested = 1;
        settings.FreeMount = settings.Shop = settings.Teleport = settings.Bots = settings.Mail =
            settings.Trade = settings.Auction = settings.FlightPaths = settings.QuickHearthstone = false;
    }
    if (settings.LoneWolf && player->IsInWorld())
        if (QueryResult progress = LoginDatabase.PQuery("SELECT played_seconds FROM hyjal_lone_wolf WHERE realm_id={} AND guid={}",
            sRealmList->GetCurrentRealmId().Realm, player->GetGUID().GetCounter()))
            player->m_Played_time[PLAYED_TIME_TOTAL] = std::max(player->m_Played_time[PLAYED_TIME_TOTAL], progress->Fetch()[0].GetUInt32());
    std::unique_lock lock(StoreLock);
    Store[player->GetGUID().GetCounter()] = settings;
}

void HyjalAccountSettings::Unload(Player* player)
{
    std::unique_lock lock(StoreLock);
    Store.erase(player->GetGUID().GetCounter());
}

float HyjalAccountSettings::XpFactor(Player const* player)
{
    uint8 chosen = Get(player).Xp;
    return chosen == 255 ? 0.0f : Factor(chosen, sWorld->getRate(RATE_XP_KILL));
}

namespace
{
char const* const RateColumns[] = { "xp_rate", "gold_rate", "rep_rate", "craft_rate", "gather_rate", "weapon_rate", "defense_rate", "loot_rate", "yield_rate", "rest_rate" };

uint8 Stored(Settings const& s, HyjalAccountSettings::Rate rate)
{
    using HyjalAccountSettings::Rate;
    switch (rate)
    {
        case Rate::Xp: return s.Xp;
        case Rate::Gold: return s.Gold;
        case Rate::Reputation: return s.Reputation;
        case Rate::Crafting: return s.Crafting;
        case Rate::Gathering: return s.Gathering;
        case Rate::Weapon: return s.Weapon;
        case Rate::Defense: return s.Defense;
        case Rate::Loot: return s.Loot;
        case Rate::Yield: return s.Yield;
        case Rate::Rested: return s.Rested;
    }
    return 0;
}
}

uint8 HyjalAccountSettings::RateMax(Rate rate)
{
    return rate == Rate::Loot ? 3 : 5;
}

uint8 HyjalAccountSettings::CurrentRate(Player const* player, Rate rate)
{
    uint8 const chosen = Stored(Get(player), rate);
    if (rate == Rate::Xp && chosen == 255)
        return 0;
    if (rate == Rate::Rested)
        return std::clamp<uint8>(chosen, 1, RateMax(rate));
    return chosen ? std::min(chosen, RateMax(rate)) : RateMax(rate);
}

bool HyjalAccountSettings::SettingsLocked(Player const* player)
{
    if (LoneWolf(player))
        return true;
    return LoginDatabase.PQuery("SELECT 1 FROM hyjal_character_settings WHERE realm_id = {} AND guid = {} AND locked = 1",
        sRealmList->GetCurrentRealmId().Realm, player->GetGUID().GetCounter()) != nullptr;
}

bool HyjalAccountSettings::SetRate(Player* player, Rate rate, uint8 value)
{
    if (!player->GetSession() || SettingsLocked(player) || value > RateMax(rate) || (value == 0 && rate != Rate::Xp))
        return false;

    // stored like the website does: the server rate as 0 (it follows the server), no XP as 255
    // rested XP is stored as chosen (0 and 1 both mean normal)
    uint8 const stored = rate == Rate::Rested ? value : value == 0 ? 255 : (value == RateMax(rate) ? 0 : value);
    uint32 const realm = sRealmList->GetCurrentRealmId().Realm;
    ObjectGuid::LowType const guid = player->GetGUID().GetCounter();
    uint32 const account = player->GetSession()->GetBattlenetAccountId();

    QueryResult own = LoginDatabase.PQuery("SELECT use_account FROM hyjal_character_settings WHERE realm_id = {} AND guid = {}", realm, guid);
    if (!own || own->Fetch()[0].GetUInt8())
    {
        // the character follows the account: it keeps the account's other settings in a row of its own
        LoginDatabase.DirectExecute(Trinity::StringFormat("DELETE FROM hyjal_character_settings WHERE realm_id = {} AND guid = {} AND locked = 0", realm, guid).c_str());
        LoginDatabase.DirectExecute(Trinity::StringFormat("INSERT INTO hyjal_character_settings (realm_id, guid, battlenet_account, use_account, {}) "
            "SELECT {}, {}, {}, 0, {} FROM hyjal_account_settings WHERE battlenet_account = {}", Columns, realm, guid, account, Columns, account).c_str());
        LoginDatabase.DirectExecute(Trinity::StringFormat("INSERT IGNORE INTO hyjal_character_settings (realm_id, guid, battlenet_account, use_account) "
            "VALUES ({}, {}, {}, 0)", realm, guid, account).c_str());
    }
    char const* column = RateColumns[uint8(rate)];
    LoginDatabase.DirectExecute(Trinity::StringFormat("UPDATE hyjal_character_settings SET {} = {} WHERE realm_id = {} AND guid = {} AND locked = 0",
        column, stored, realm, guid).c_str());
    Load(player);
    TC_LOG_INFO("misc", "Hyjal Pacekeeper: {} (account {}) set {} {}x", player->GetName(), account, column, value);
    return true;
}

float HyjalAccountSettings::GoldFactor(Player const* player)
{
    return Factor(Get(player).Gold, sWorld->getRate(RATE_DROP_MONEY));
}

float HyjalAccountSettings::ReputationFactor(Player const* player)
{
    return Factor(Get(player).Reputation, sWorld->getRate(RATE_REPUTATION_GAIN));
}

float HyjalAccountSettings::LootFactor(Player const* looter)
{
    Player const* decider = looter;
    if (looter)
        if (Group const* group = looter->GetGroup())
            if (Player* leader = ObjectAccessor::FindConnectedPlayer(group->GetLeaderGUID()))
                decider = leader;

    return Factor(Get(decider).Loot, sWorld->getRate(RATE_DROP_ITEM_NORMAL));
}

float HyjalAccountSettings::YieldFactor(Player const* player)
{
    return Factor(Get(player).Yield, 5.0f);   // the server's ore amounts are 5x in the world database (hyjal_vein_loot_backup)
}

float HyjalAccountSettings::RestedFactor(Player const* player)
{
    Settings const s = Get(player);
    if (s.LoneWolf)
        return 1.0f;
    return float(std::clamp<uint8>(s.Rested, 1, 5));
}

uint32 HyjalAccountSettings::SkillGain(Player const* player, Skill skill, uint32 serverGain)
{
    if (serverGain <= 1)
        return serverGain;

    Settings s = Get(player);
    uint8 chosen = 0;
    switch (skill)
    {
        case Skill::Crafting:  chosen = s.Crafting; break;
        case Skill::Gathering: chosen = s.Gathering; break;
        case Skill::Weapon:    chosen = s.Weapon; break;
        case Skill::Defense:   chosen = s.Defense; break;
    }

    if (!chosen || chosen >= serverGain)
        return serverGain;

    return chosen;
}

bool HyjalAccountSettings::FreeMount(Player const* player)
{
    return Get(player).FreeMount;
}

bool HyjalAccountSettings::ShopEnabled(Player const* player)
{
    return Get(player).Shop;
}

bool HyjalAccountSettings::ShopEnabled(uint32 battlenetAccountId, ObjectGuid character)
{
    return Query(battlenetAccountId, character.GetCounter()).Shop;
}

bool HyjalAccountSettings::TeleportEnabled(Player const* player)
{
    return Get(player).Teleport;
}

bool HyjalAccountSettings::BotsEnabled(Player const* player)
{
    return Get(player).Bots;
}

bool HyjalAccountSettings::MailEnabled(Player const* player)
{
    return Get(player).Mail;
}

bool HyjalAccountSettings::TradeEnabled(Player const* player)
{
    return Get(player).Trade;
}

bool HyjalAccountSettings::AuctionEnabled(Player const* player)
{
    return Get(player).Auction;
}

bool HyjalAccountSettings::LoneWolf(Player const* player)
{
    return Get(player).LoneWolf;
}

void HyjalAccountSettings::GrantLoneWolfShirt(Player* player)
{
    if (!LoneWolf(player) || player->HasItemCount(LoneWolfShirt, 1, true))
        return;

    // the shirt from the starting outfit makes room: into the bags, or gone when they are full
    if (Item* worn = player->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_BODY))
    {
        ItemPosCountVec dest;
        if (player->CanStoreItem(NULL_BAG, NULL_SLOT, dest, worn, false) == EQUIP_ERR_OK)
        {
            player->RemoveItem(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_BODY, true);
            player->StoreItem(dest, worn, true);
        }
        else
            player->DestroyItem(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_BODY, true);
    }

    uint16 dest;
    if (player->CanEquipNewItem(EQUIPMENT_SLOT_BODY, dest, LoneWolfShirt, false) != EQUIP_ERR_OK)
        return;

    if (Item* shirt = player->EquipNewItem(dest, LoneWolfShirt, ItemContext::NONE, true))
    {
        shirt->SetBinding(true);
        ChatHandler(player->GetSession()).SendSysMessage("|cffe9c46a[Hyjal]|r You walk alone now. The |cffe6cc80[Lone Wolf]|r shirt is yours, and it will never come off.");
    }
}


bool HyjalAccountSettings::Admit(ObjectGuid guid)
{
    uint32 realm = sRealmList->GetCurrentRealmId().Realm;
    if (realm != 99 && realm != 70)
        return true;
    // Synchronous autocommit: waits for an enrollment holding this row, then
    // completes before the login holder reads character/settings data.
    LoginDatabase.DirectExecute(Trinity::StringFormat(
        "INSERT INTO hyjal_character_admission(realm_id,guid,login_started) VALUES({},{},1) "
        "ON DUPLICATE KEY UPDATE login_started=1", realm, guid.GetCounter()).c_str());
    QueryResult result = LoginDatabase.PQuery("SELECT login_started FROM hyjal_character_admission WHERE realm_id={} AND guid={}", realm, guid.GetCounter());
    return result && result->Fetch()[0].GetBool();
}

bool HyjalAccountSettings::LoneWolfGuid(ObjectGuid guid)
{
    if (!guid)
        return false;
    return LoginDatabase.PQuery("SELECT 1 FROM hyjal_lone_wolf WHERE realm_id={} AND guid={}",
        sRealmList->GetCurrentRealmId().Realm, guid.GetCounter()) != nullptr;
}

bool HyjalAccountSettings::Compatible(Group const* group, Player const* player)
{
    if (!group || !player)
        return true;
    bool lone = LoneWolf(player);
    if (!group->GetLeaderGUID().IsEmpty() && group->GetLeaderGUID() != player->GetGUID() && LoneWolfGuid(group->GetLeaderGUID()) != lone)
        return false;
    for (auto const& member : group->GetMemberSlots())
        if (member.guid != player->GetGUID() && LoneWolfGuid(member.guid) != lone)
            return false;
    return true;
}

void HyjalAccountSettings::EarnedLevel(Player* player, uint8 level)
{
    Player* previous = EarnedLevelPlayer;
    EarnedLevelPlayer = player;
    player->GiveLevel(level);
    EarnedLevelPlayer = previous;
}

void HyjalAccountSettings::SaveProgress(Player* player)
{
    if (!LoneWolf(player))
        return;
    uint64 played = player->GetTotalPlayedTime();
    if (player->IsInWorld() && GameTime::GetGameTime() > player->m_Last_tick)
        played += uint64(GameTime::GetGameTime() - player->m_Last_tick);
    LoginDatabase.DirectExecute(Trinity::StringFormat(
        "UPDATE hyjal_lone_wolf SET played_seconds=GREATEST(played_seconds,{}) WHERE realm_id={} AND guid={}",
        played, sRealmList->GetCurrentRealmId().Realm, player->GetGUID().GetCounter()).c_str());
}

void HyjalAccountSettings::LevelChanged(Player* player, uint8 level)
{
    if (!LoneWolf(player))
        return;
    SaveProgress(player);
    uint32 realm = sRealmList->GetCurrentRealmId().Realm;
    if (EarnedLevelPlayer != player)
    {
        LoginDatabase.DirectExecute(Trinity::StringFormat(
            "UPDATE hyjal_lone_wolf SET disqualification_reason=IF(disqualified_at IS NULL,'Level changed outside earned XP',disqualification_reason),"
            "disqualified_at=COALESCE(disqualified_at,UTC_TIMESTAMP()) WHERE realm_id={} AND guid={}", realm, player->GetGUID().GetCounter()).c_str());
        return;
    }
    if (player->GetLevel() < 60 && level >= 60)
    {
        if (player->IsGameMaster())
            Disqualify(player);
        // Certification is an earned event from the enforcing LIVE core, with
        // unchanged ownership and a persisted first-admission marker. Never poll
        // current level to backfill a badge or certify DEV test runs.
        LoginDatabase.DirectExecute(Trinity::StringFormat(
            "UPDATE hyjal_lone_wolf lw JOIN hyjal_character_admission a ON a.realm_id=lw.realm_id AND a.guid=lw.guid "
            "SET lw.level60_played_seconds=lw.played_seconds,lw.level60_at=UTC_TIMESTAMP(),lw.verified=IF(lw.realm_id=70,1,0) "
            "WHERE lw.realm_id={} AND lw.guid={} AND lw.level60_at IS NULL AND lw.disqualified_at IS NULL "
            "AND lw.rules_version='lone-wolf-v1' AND lw.battlenet_account={} AND a.login_started=1",
            realm, player->GetGUID().GetCounter(), player->GetSession()->GetBattlenetAccountId()).c_str());
    }
}

void HyjalAccountSettings::Heartbeat()
{
    LoginDatabase.DirectExecute(Trinity::StringFormat(
        "INSERT INTO hyjal_xp_zero_service(realm_id,heartbeat) VALUES({},UNIX_TIMESTAMP()) ON DUPLICATE KEY UPDATE heartbeat=UNIX_TIMESTAMP()",
        sRealmList->GetCurrentRealmId().Realm).c_str());
    uint32 realm = sRealmList->GetCurrentRealmId().Realm;
    if (realm != 99 && realm != 70)
        return;
    LoginDatabase.DirectExecute(Trinity::StringFormat(
        "INSERT INTO hyjal_lone_wolf_service(realm_id,rules_version,enabled,heartbeat) "
        "VALUES({},'lone-wolf-v1',1,UNIX_TIMESTAMP()) ON DUPLICATE KEY UPDATE rules_version='lone-wolf-v1',enabled=1,heartbeat=UNIX_TIMESTAMP()", realm).c_str());
}


void HyjalAccountSettings::Disqualify(Player const* player)
{
    if (!LoneWolf(player))
        return;
    LoginDatabase.DirectExecute(Trinity::StringFormat(
        "UPDATE hyjal_lone_wolf SET disqualification_reason=IF(disqualified_at IS NULL,'Privileged gameplay intervention',disqualification_reason),"
        "disqualified_at=COALESCE(disqualified_at,UTC_TIMESTAMP()) WHERE realm_id={} AND guid={}",
        sRealmList->GetCurrentRealmId().Realm, player->GetGUID().GetCounter()).c_str());
}

bool HyjalAccountSettings::AllFlightPaths(Player const* player)
{
    if (!player)
        return true;

    {
        std::shared_lock lock(StoreLock);
        auto itr = Store.find(player->GetGUID().GetCounter());
        if (itr != Store.end())
            return itr->second.FlightPaths;
    }

    // not logged in yet (character creation, loading from the database): straight from the settings tables
    if (LoneWolfGuid(player->GetGUID()))
        return false;

    return Query(player->GetSession() ? player->GetSession()->GetBattlenetAccountId() : 0, player->GetGUID().GetCounter()).FlightPaths;
}

bool HyjalAccountSettings::QuickHearthstone(Player const* player)
{
    return Get(player).QuickHearthstone;
}

void HyjalAccountSettings::GrantLoneWolfTitle(Player* player)
{
    if (!LoneWolf(player))
        return;

    if (CharTitlesEntry const* title = sCharTitlesStore.LookupEntry(LoneWolfTitle))
        if (!player->HasTitle(title))
            player->SetTitle(title);
}

bool HyjalAccountSettings::ResetLegacyPerks(Player* player)
{
    // the Legacy trees (trait system 45) live in one generic trait config, whose id is a large generated number
    QueryResult result = CharacterDatabase.PQuery("SELECT traitConfigId FROM character_trait_config WHERE guid = {} AND traitSystemId = 45",
        player->GetGUID().GetCounter());
    if (!result)
        return false;

    UF::TraitConfig const* config = player->GetTraitConfig(result->Fetch()[0].GetInt32());
    if (!config)
        return false;

    // every bought rank goes back to the Legacy points; ranks the game grants for free stay
    WorldPackets::Traits::TraitConfig newConfig(*config);
    bool spent = false;
    for (auto itr = newConfig.Entries.begin(); itr != newConfig.Entries.end();)
    {
        spent |= itr->Rank > 0;
        if (itr->GrantedRanks > 0)
        {
            itr->Rank = 0;
            ++itr;
        }
        else
            itr = newConfig.Entries.erase(itr);
    }
    if (!spent)
        return false;

    player->UpdateTraitConfig(std::move(newConfig), 0, false);
    return true;
}
