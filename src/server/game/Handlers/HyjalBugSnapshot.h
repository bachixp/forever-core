/*
 * Hyjal: a full character snapshot with every in-game bug report, so staff can clone the reporter's character onto
 * the DEV realm and test from exactly the same state and spot.
 *
 * The snapshot is the core's own character dump (.pdump format: the character row with its position, equipment, bags,
 * bank, spells, talents, quests, auras such as a mount, pets, reputation, currencies...), taken right after the
 * character is saved, plus a small JSON summary (mount, pet, quests, auras, gear) for the website.
 * Stored in hyjal_web.bug_character_snapshots (realm id + bug id + report time).
 *
 * Cloning: the website queues hyjal_web.dev_clone_requests; the DEV realm (99) loads the dump onto the requester's
 * game account as a new character (same name when free) and marks the request done. The live realm never loads.
 */
#ifndef HYJAL_BUG_SNAPSHOT_H
#define HYJAL_BUG_SNAPSHOT_H

#include "CharacterCache.h"
#include "DatabaseEnv.h"
#include "GameTime.h"
#include "Item.h"
#include "Log.h"
#include "ObjectMgr.h"
#include "Pet.h"
#include "Player.h"
#include "PlayerDump.h"
#include "RealmList.h"
#include "ScriptMgr.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "StringFormat.h"
#include "World.h"
#include <mutex>
#include <string>

namespace HyjalBugSnapshot
{
    constexpr uint32 DevRealm = 99;

    inline uint32 RealmId() { return sRealmList->GetCurrentRealmId().Realm; }

    inline void EnsureTables()
    {
        static std::once_flag once;
        std::call_once(once, []
        {
            CharacterDatabase.DirectExecute("CREATE TABLE IF NOT EXISTS hyjal_web.bug_character_snapshots("
                "realm_id INT UNSIGNED NOT NULL, bug_id INT UNSIGNED NOT NULL, report_time BIGINT NOT NULL, "
                "character_guid BIGINT UNSIGNED NOT NULL, account_id INT UNSIGNED NOT NULL, character_name VARCHAR(48) NOT NULL, "
                "state MEDIUMTEXT NOT NULL, dump LONGTEXT NOT NULL, created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP, "
                "PRIMARY KEY(realm_id, bug_id, report_time))");
            CharacterDatabase.DirectExecute("CREATE TABLE IF NOT EXISTS hyjal_web.dev_clone_requests("
                "id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY, realm_id INT UNSIGNED NOT NULL, bug_id INT UNSIGNED NOT NULL, "
                "report_time BIGINT NOT NULL, game_account_id INT UNSIGNED NOT NULL, requested_by INT UNSIGNED NOT NULL, "
                "state VARCHAR(16) NOT NULL DEFAULT 'queued', result VARCHAR(255) NOT NULL DEFAULT '', character_name VARCHAR(48) NULL, "
                "created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP, done_at DATETIME NULL, INDEX(state))");
        });
    }

    inline std::string Json(std::string const& text)
    {
        std::string out = "\"";
        for (char ch : text)
        {
            if (ch == '"' || ch == '\\')
                out += '\\';
            if (static_cast<unsigned char>(ch) >= 0x20)
                out += ch;
        }
        return out + "\"";
    }

    // what the website shows next to the report; the dump itself holds the complete character
    inline std::string State(Player* player)
    {
        std::string gear, quests, auras, mount = "0", pet = "null";
        for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
            if (Item* item = player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                gear += Trinity::StringFormat("{}{{\"slot\":{},\"item\":{}}}", gear.empty() ? "" : ",", slot, item->GetEntry());
        for (uint16 i = 0; i < MAX_QUEST_LOG_SIZE; ++i)
            if (uint32 quest = player->GetQuestSlotQuestId(i))
                quests += Trinity::StringFormat("{}{{\"id\":{},\"status\":{}}}", quests.empty() ? "" : ",", quest, uint32(player->GetQuestStatus(quest)));
        for (auto const& [spellId, application] : player->GetAppliedAuras())
            if (!application->GetBase()->IsPassive())
                auras += Trinity::StringFormat("{}{}", auras.empty() ? "" : ",", spellId);
        if (player->IsMounted())
        {
            Unit::AuraEffectList const& mounts = player->GetAuraEffectsByType(SPELL_AURA_MOUNTED);
            mount = mounts.empty() ? "1" : std::to_string(mounts.front()->GetId());
        }
        if (Pet* active = player->GetPet())
            pet = Trinity::StringFormat("{{\"entry\":{},\"name\":{},\"level\":{}}}", active->GetEntry(), Json(active->GetName()), active->GetLevel());
        return Trinity::StringFormat("{{\"realm\":{},\"map\":{},\"zone\":{},\"area\":{},\"x\":{:.2f},\"y\":{:.2f},\"z\":{:.2f},\"o\":{:.2f},"
            "\"level\":{},\"race\":{},\"class\":{},\"health\":{},\"max_health\":{},\"power\":{},\"max_power\":{},\"money\":{},"
            "\"dead\":{},\"in_combat\":{},\"flying\":{},\"swimming\":{},\"in_instance\":{},\"mount\":{},\"pet\":{},"
            "\"gear\":[{}],\"quests\":[{}],\"auras\":[{}]}}",
            RealmId(), player->GetMapId(), player->GetZoneId(), player->GetAreaId(), player->GetPositionX(), player->GetPositionY(),
            player->GetPositionZ(), player->GetOrientation(), player->GetLevel(), uint32(player->GetRace()), uint32(player->GetClass()),
            player->GetHealth(), player->GetMaxHealth(), player->GetPower(player->GetPowerType()), player->GetMaxPower(player->GetPowerType()),
            player->GetMoney(), player->isDead() ? "true" : "false", player->IsInCombat() ? "true" : "false",
            player->IsFlying() ? "true" : "false", player->IsInWater() ? "true" : "false", player->GetMap()->Instanceable() ? "true" : "false",
            mount, pet, gear, quests, auras);
    }

    // right after a bug ticket is created (TicketHandler)
    inline void Capture(Player* player, uint32 bugId)
    {
        if (!player)
            return;
        EnsureTables();

        // Save the character first so the dump is the character as it is at the moment of the report. The save goes through
        // the async connection like every character save: its statements are only prepared there, and committing them on the
        // sync connection (DirectCommitTransaction) hit the m_mStmt assert and crashed the server on every bug report.
        std::string state = State(player), name = player->GetName();
        uint64 const guidLow = player->GetGUID().GetCounter();
        uint32 const accountId = player->GetSession()->GetAccountId();
        int64 const reportTime = int64(GameTime::GetGameTime());

        LoginDatabaseTransaction loginTrans = LoginDatabase.BeginTransaction();
        CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
        player->SaveToDB(loginTrans, trans);
        LoginDatabase.CommitTransaction(loginTrans);
        player->GetSession()->AddTransactionCallback(CharacterDatabase.AsyncCommitTransaction(trans)).AfterComplete(
            [bugId, guidLow, accountId, reportTime, state = std::move(state), name = std::move(name)](bool success) mutable
        {
            std::string dump;
            if (!success || PlayerDumpWriter().WriteDumpToString(dump, guidLow) != DUMP_SUCCESS)
            {
                TC_LOG_ERROR("misc", "Bug snapshot: dump of {} for bug {} failed", name, bugId);
                return;
            }

            size_t const size = dump.size();
            CharacterDatabase.EscapeString(dump);
            CharacterDatabase.EscapeString(state);
            CharacterDatabase.EscapeString(name);
            CharacterDatabase.Execute(Trinity::StringFormat("INSERT INTO hyjal_web.bug_character_snapshots(realm_id,bug_id,report_time,"
                "character_guid,account_id,character_name,state,dump) VALUES({},{},{},{},{},'{}','{}','{}') ON DUPLICATE KEY UPDATE "
                "character_guid=VALUES(character_guid),account_id=VALUES(account_id),character_name=VALUES(character_name),state=VALUES(state),dump=VALUES(dump)",
                RealmId(), bugId, reportTime, guidLow, accountId, name, state, dump).c_str());
            TC_LOG_INFO("misc", "Bug snapshot: bug {} saved {} ({} bytes)", bugId, name, size);
        });
    }

    // a free character name based on the original (Yuna, Yunaa, Yunab, ...)
    inline std::string FreeName(std::string name)
    {
        auto usable = [](std::string const& candidate)
        {
            return ObjectMgr::CheckPlayerName(candidate, sWorld->GetDefaultDbcLocale(), true) == CHAR_NAME_SUCCESS
                && sCharacterCache->GetCharacterGuidByName(candidate).IsEmpty();
        };
        if (usable(name))
            return name;
        std::string base = name.substr(0, 10);
        for (char a = 'a'; a <= 'z'; ++a)
            for (char b = 'a'; b <= 'z'; ++b)
                for (std::string candidate : { base + a, base + a + b })
                    if (usable(candidate))
                        return candidate;
        return {};
    }

    // DEV realm only: load queued clones
    class DevCloneWorker : public WorldScript
    {
        uint32 _timer = 0;
    public:
        DevCloneWorker() : WorldScript("hyjal_dev_clone_worker") { }

        void OnUpdate(uint32 diff) override
        {
            _timer += diff;
            if (_timer < 5 * IN_MILLISECONDS || RealmId() != DevRealm)
                return;
            _timer = 0;
            EnsureTables();

            QueryResult result = CharacterDatabase.Query("SELECT r.id, r.game_account_id, s.character_name, s.dump FROM hyjal_web.dev_clone_requests r "
                "JOIN hyjal_web.bug_character_snapshots s ON s.realm_id = r.realm_id AND s.bug_id = r.bug_id AND s.report_time = r.report_time "
                "WHERE r.state = 'queued' ORDER BY r.id LIMIT 3");
            if (!result)
                return;
            do
            {
                Field* fields = result->Fetch();
                uint32 requestId = fields[0].GetUInt32();
                uint32 account = fields[1].GetUInt32();
                std::string name = FreeName(fields[2].GetString());
                std::string message;
                bool done = false;
                if (name.empty())
                    message = "No free character name";
                else
                {
                    switch (PlayerDumpReader().LoadDumpFromString(fields[3].GetString(), account, name, 0))
                    {
                        case DUMP_SUCCESS: done = true; message = "Cloned as " + name + "; log in on the DEV realm"; break;
                        case DUMP_TOO_MANY_CHARS: message = "Your account has too many characters on DEV; delete one first"; break;
                        case DUMP_CHARACTER_DELETED: message = "The reported character was deleted"; break;
                        default: message = "The snapshot could not be loaded"; break;
                    }
                }
                std::string escapedName = name, escapedMessage = message;
                CharacterDatabase.EscapeString(escapedName);
                CharacterDatabase.EscapeString(escapedMessage);
                CharacterDatabase.Execute(Trinity::StringFormat("UPDATE hyjal_web.dev_clone_requests SET state='{}', result='{}', "
                    "character_name={}, done_at=UTC_TIMESTAMP() WHERE id={}", done ? "done" : "failed", escapedMessage,
                    done ? "'" + escapedName + "'" : std::string("NULL"), requestId).c_str());
                TC_LOG_INFO("misc", "DEV clone request {}: {}", requestId, message);
            } while (result->NextRow());
        }
    };
}

inline void AddSC_hyjal_dev_clone_worker()
{
    new HyjalBugSnapshot::DevCloneWorker();
}

#endif
