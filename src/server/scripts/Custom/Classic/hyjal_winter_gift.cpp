/*
 * Hyjal: Winter Veil gift hunt (2026-11-07, DEV first).
 *
 * At every Hyjal.WinterGift.IntervalMinutes slot on the clock (default 6 h: 12 AM/6 AM/12 PM/6 PM, UtcOffsetHours -6) one large gift (gameobject 900010) appears on open ground in a random
 * starting zone (not the same zone twice in a row, never within 150 yards of the last 12 spots in that zone). The zone is
 * announced to everyone. The first player to open it fills it (for their level): the ring (item 900010), 1-10 gold, and the best
 * healing/mana potions, elixirs, food, water and bag they can use. It is a normal chest after that: items left behind stay
 * for the next player, only one player can have it open at a time, and it disappears once everything is taken. Whoever
 * takes the ring is the winner (announced). If nobody opens it within Hyjal.WinterGift.RelocateMinutes (default 60) the spot is treated as bad (never
 * used again) and the gift moves to another spot in the same zone. When the next gift is due, an unopened gift is removed.
 *
 * Spot rules: near a real creature spawn of that zone (so it is somewhere players walk), on the terrain itself (nothing
 * built or grown on top of it: vmap height == terrain height), flat, dry, open sky above and nothing within 4 yards around.
 *
 * Everything that happens is written to characters.hyjal_gift_event; the Discord bot (winter_gifts.py) reads it to post in
 * #general, the in-game Global channel and the tracker channel. State survives restarts (hyjal_gift_state).
 * Off unless Hyjal.WinterGift.Enable = 1 (DEV only for now).
 */
#include "Chat.h"
#include "GlobalTranslate.h"
#include "WorldSession.h"
#include "ChatCommand.h"
#include "Containers.h"
#include "Config.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "DBCEnums.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "Loot.h"
#include "LootMgr.h"
#include "ObjectMgr.h"
#include "GameTime.h"
#include "Log.h"
#include "Map.h"
#include "MapManager.h"
#include "ObjectAccessor.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "RBAC.h"
#include "Random.h"
#include "ScriptMgr.h"
#include "World.h"
#include "WorldSession.h"
#include <cmath>
#include <mutex>
#include <vector>

namespace HyjalWinterGift
{
    constexpr uint32 GIFT_ENTRY = 900010;
    constexpr uint32 RING_ITEM = 900010;

    struct Zone { uint32 id; uint32 map; char const* name; float x1, y1, x2, y2; };
    // world bounds of each zone's UI map (rough boxes; the real zone is checked per spot)
    Zone const ZONES[] =
    {
        { 12,  0, "Elwynn Forest",    -10254.f, -1935.f,  -7940.f,  1535.f },
        { 1,   0, "Dun Morogh",        -7160.f, -3123.f,  -3877.f,  1802.f },
        { 85,  0, "Tirisfal Glades",     825.f, -1485.f,   3837.f,  3033.f },
        { 141, 1, "Teldrassil",         8438.f, -1277.f,  11831.f,  3815.f },
        { 14,  1, "Durotar",           -1717.f, -7250.f,   1808.f, -1962.f },
        { 215, 1, "Mulgore",           -3835.f, -3675.f,    267.f,  2479.f },
    };

    struct Spot { uint32 zone = 0; uint32 map = 0; float x = 0, y = 0, z = 0, o = 0; uint32 area = 0; };

    struct State
    {
        std::mutex lock;
        bool loaded = false;
        bool active = false;
        uint32 giftNo = 0;
        time_t nextSpawn = 0;
        time_t spotSince = 0;
        Spot spot;
        ObjectGuid goGuid;                         // the gift in the world (kept after the ring is taken, until emptied)
        bool lootFilled = false;                   // filled for the first player who opened this gift object
        ObjectGuid openerGuid;                     // last player who opened it (only one may have it open at a time)
        std::vector<Spot> bad;
        std::vector<Spot> history;                 // recent spots, newest last
        std::unordered_map<uint32, std::vector<Position>> seeds;   // zone -> creature positions inside its box
    };

    State& S() { static State s; return s; }

    bool Enabled() { return sConfigMgr->GetBoolDefault("Hyjal.WinterGift.Enable", false); }
    uint32 IntervalSec() { return uint32(std::max(5, sConfigMgr->GetIntDefault("Hyjal.WinterGift.IntervalMinutes", 360))) * 60; }
    // gifts appear on the clock: every interval from local midnight (Hyjal.WinterGift.UtcOffsetHours, default -6 = US Central,
    // so 12 AM / 6 AM / 12 PM / 6 PM with the default 6 h interval)
    time_t NextSlot(time_t now)
    {
        int64 offset = int64(sConfigMgr->GetIntDefault("Hyjal.WinterGift.UtcOffsetHours", -6)) * 3600;
        int64 step = IntervalSec();
        int64 local = int64(now) + offset;
        return time_t((local / step + 1) * step - offset);
    }
    uint32 RelocateSec() { return uint32(std::max(2, sConfigMgr->GetIntDefault("Hyjal.WinterGift.RelocateMinutes", 60))) * 60; }

    Zone const* FindZone(uint32 id)
    {
        for (Zone const& z : ZONES)
            if (z.id == id)
                return &z;
        return nullptr;
    }

    std::string AreaName(uint32 area)
    {
        if (AreaTableEntry const* a = sAreaTableStore.LookupEntry(area))
            return a->AreaName[sWorld->GetDefaultDbcLocale()];
        return "";
    }

    void SaveState(State& s)
    {
        CharacterDatabase.PExecute("REPLACE INTO hyjal_gift_state(id,gift_no,active,next_spawn,spot_since,zone,map,x,y,z,o,area) "
            "VALUES(1,{},{},{},{},{},{},{},{},{},{},{})", s.giftNo, s.active ? 1 : 0, uint64(s.nextSpawn), uint64(s.spotSince),
            s.spot.zone, s.spot.map, s.spot.x, s.spot.y, s.spot.z, s.spot.o, s.spot.area);
    }

    void LogEvent(State& s, char const* type, Player* player = nullptr)
    {
        std::string name = player ? player->GetName() : "";
        CharacterDatabase.EscapeString(name);
        std::string area = AreaName(s.spot.area);
        CharacterDatabase.EscapeString(area);
        CharacterDatabase.PExecute("INSERT INTO hyjal_gift_event(gift_no,type,zone,area,area_name,map,x,y,z,player_guid,player_name,next_spawn,created_at) "
            "VALUES({},'{}',{},{},'{}',{},{},{},{},{},'{}',{},UNIX_TIMESTAMP())", s.giftNo, type, s.spot.zone, s.spot.area, area,
            s.spot.map, s.spot.x, s.spot.y, s.spot.z, player ? player->GetGUID().GetCounter() : 0, name, uint64(s.nextSpawn));
    }

    void Announce(std::string const& text)
    {
        sWorld->SendServerMessage(SERVER_MSG_STRING, text);
    }

    // Hyjal 2026-11-18: the gift news in each player's own language (en, es, fr, de, pt like GlobalTranslate), zone names from the
    // game data in the client's language. kind 0 = appeared, 1 = relocated, 2 = found
    char const* const GiftNews[3][5] =
    {
        {
            "|cffff2020[Winter Veil]|r A Hyjal Winter Veil Gift has appeared somewhere in |cff00ff00{zone}|r! The first to find and open it wins Greatfather Winter's Twinkling Band, gold and more!",
            "|cffff2020[Festival de Invierno]|r ¡Un Regalo del Festival de Invierno de Hyjal ha aparecido en algún lugar de |cff00ff00{zone}|r! ¡El primero en encontrarlo y abrirlo gana Greatfather Winter's Twinkling Band, oro y más!",
            "|cffff2020[Voile d'hiver]|r Un cadeau du Voile d'hiver de Hyjal est apparu quelque part en |cff00ff00{zone}|r ! Le premier à le trouver et l'ouvrir gagne Greatfather Winter's Twinkling Band, de l'or et plus encore !",
            "|cffff2020[Winterhauch]|r Ein Hyjal-Winterhauchgeschenk ist irgendwo in |cff00ff00{zone}|r aufgetaucht! Wer es zuerst findet und öffnet, gewinnt Greatfather Winter's Twinkling Band, Gold und mehr!",
            "|cffff2020[Véu de Inverno]|r Um Presente do Véu de Inverno de Hyjal apareceu em algum lugar de |cff00ff00{zone}|r! O primeiro a encontrá-lo e abri-lo ganha Greatfather Winter's Twinkling Band, ouro e mais!",
        },
        {
            "|cffff2020[Winter Veil]|r Nobody has opened the Hyjal Winter Veil Gift yet, so it has been relocated somewhere else in |cff00ff00{zone}|r! First to open it wins Greatfather Winter's Twinkling Band!",
            "|cffff2020[Festival de Invierno]|r Nadie ha abierto aún el Regalo del Festival de Invierno de Hyjal, ¡así que se ha movido a otro lugar de |cff00ff00{zone}|r! ¡El primero en abrirlo gana Greatfather Winter's Twinkling Band!",
            "|cffff2020[Voile d'hiver]|r Personne n'a encore ouvert le cadeau du Voile d'hiver de Hyjal, il a donc été déplacé ailleurs en |cff00ff00{zone}|r ! Le premier à l'ouvrir gagne Greatfather Winter's Twinkling Band !",
            "|cffff2020[Winterhauch]|r Noch niemand hat das Hyjal-Winterhauchgeschenk geöffnet, also wurde es an einen anderen Ort in |cff00ff00{zone}|r verlegt! Wer es zuerst öffnet, gewinnt Greatfather Winter's Twinkling Band!",
            "|cffff2020[Véu de Inverno]|r Ninguém abriu o Presente do Véu de Inverno de Hyjal ainda, então ele foi levado para outro lugar de |cff00ff00{zone}|r! O primeiro a abri-lo ganha Greatfather Winter's Twinkling Band!",
        },
        {
            "|cffff2020[Winter Veil]|r |cffffd100{name}|r found the Hyjal Winter Veil Gift in |cff00ff00{zone}|r and won Greatfather Winter's Twinkling Band! The next gift appears in {hours} hours.",
            "|cffff2020[Festival de Invierno]|r ¡|cffffd100{name}|r encontró el Regalo del Festival de Invierno de Hyjal en |cff00ff00{zone}|r y ganó Greatfather Winter's Twinkling Band! El próximo regalo aparece en {hours} horas.",
            "|cffff2020[Voile d'hiver]|r |cffffd100{name}|r a trouvé le cadeau du Voile d'hiver de Hyjal en |cff00ff00{zone}|r et a gagné Greatfather Winter's Twinkling Band ! Le prochain cadeau apparaît dans {hours} heures.",
            "|cffff2020[Winterhauch]|r |cffffd100{name}|r hat das Hyjal-Winterhauchgeschenk in |cff00ff00{zone}|r gefunden und Greatfather Winter's Twinkling Band gewonnen! Das nächste Geschenk erscheint in {hours} Stunden.",
            "|cffff2020[Véu de Inverno]|r |cffffd100{name}|r encontrou o Presente do Véu de Inverno de Hyjal em |cff00ff00{zone}|r e ganhou Greatfather Winter's Twinkling Band! O próximo presente aparece em {hours} horas.",
        },
    };

    void AnnounceNews(int kind, Zone const* zone, std::string const& name = "", int64 hours = 0)
    {
        for (auto const& [id, session] : sWorld->GetAllSessions())
        {
            Player* player = session ? session->GetPlayer() : nullptr;
            if (!player || !player->IsInWorld())
                continue;
            std::string zoneName = zone ? zone->name : "the world";
            if (zone)
                if (AreaTableEntry const* area = sAreaTableStore.LookupEntry(zone->id))
                    if (char const* local = area->AreaName[session->GetSessionDbcLocale()]; local && *local)
                        zoneName = local;
            std::string text = GiftNews[kind][GlobalTranslate::LanguageOf(player)];
            for (auto [key, value] : { std::pair<std::string, std::string>{ "{zone}", zoneName }, { "{name}", name }, { "{hours}", std::to_string(hours) } })
                for (size_t at = text.find(key); at != std::string::npos; at = text.find(key, at + value.size()))
                    text.replace(at, key.size(), value);
            sWorld->SendServerMessage(SERVER_MSG_STRING, text, player);
        }
    }

    void LoadOnce(State& s)
    {
        if (s.loaded)
            return;
        s.loaded = true;
        CharacterDatabase.DirectExecute("CREATE TABLE IF NOT EXISTS hyjal_gift_state (id TINYINT UNSIGNED PRIMARY KEY, gift_no INT UNSIGNED NOT NULL DEFAULT 0, "
            "active TINYINT NOT NULL DEFAULT 0, next_spawn BIGINT UNSIGNED NOT NULL DEFAULT 0, spot_since BIGINT UNSIGNED NOT NULL DEFAULT 0, "
            "zone INT UNSIGNED NOT NULL DEFAULT 0, map INT UNSIGNED NOT NULL DEFAULT 0, x FLOAT NOT NULL DEFAULT 0, y FLOAT NOT NULL DEFAULT 0, "
            "z FLOAT NOT NULL DEFAULT 0, o FLOAT NOT NULL DEFAULT 0, area INT UNSIGNED NOT NULL DEFAULT 0)");
        CharacterDatabase.DirectExecute("CREATE TABLE IF NOT EXISTS hyjal_gift_event (id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY, gift_no INT UNSIGNED NOT NULL, "
            "type VARCHAR(12) NOT NULL, zone INT UNSIGNED NOT NULL, area INT UNSIGNED NOT NULL DEFAULT 0, area_name VARCHAR(100) NOT NULL DEFAULT '', "
            "map INT UNSIGNED NOT NULL, x FLOAT NOT NULL, y FLOAT NOT NULL, z FLOAT NOT NULL, player_guid BIGINT UNSIGNED NOT NULL DEFAULT 0, "
            "player_name VARCHAR(24) NOT NULL DEFAULT '', next_spawn BIGINT UNSIGNED NOT NULL DEFAULT 0, created_at BIGINT UNSIGNED NOT NULL, INDEX(gift_no))");
        CharacterDatabase.DirectExecute("CREATE TABLE IF NOT EXISTS hyjal_gift_badspot (id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY, zone INT UNSIGNED NOT NULL, "
            "map INT UNSIGNED NOT NULL, x FLOAT NOT NULL, y FLOAT NOT NULL, z FLOAT NOT NULL, created_at BIGINT UNSIGNED NOT NULL)");

        if (QueryResult r = CharacterDatabase.Query("SELECT gift_no,active,next_spawn,spot_since,zone,map,x,y,z,o,area FROM hyjal_gift_state WHERE id=1"))
        {
            Field* f = r->Fetch();
            s.giftNo = f[0].GetUInt32();
            s.active = f[1].GetInt8() != 0;
            s.nextSpawn = time_t(f[2].GetUInt64());
            s.spotSince = time_t(f[3].GetUInt64());
            s.spot = { f[4].GetUInt32(), f[5].GetUInt32(), f[6].GetFloat(), f[7].GetFloat(), f[8].GetFloat(), f[9].GetFloat(), f[10].GetUInt32() };
        }
        if (QueryResult r = CharacterDatabase.Query("SELECT zone,map,x,y,z FROM hyjal_gift_badspot"))
            do { Field* f = r->Fetch(); s.bad.push_back({ f[0].GetUInt32(), f[1].GetUInt32(), f[2].GetFloat(), f[3].GetFloat(), f[4].GetFloat() }); } while (r->NextRow());
        if (QueryResult r = CharacterDatabase.Query("SELECT zone,map,x,y,z FROM (SELECT * FROM hyjal_gift_event WHERE type IN ('spawned','relocated') ORDER BY id DESC LIMIT 60) t ORDER BY id"))
            do { Field* f = r->Fetch(); s.history.push_back({ f[0].GetUInt32(), f[1].GetUInt32(), f[2].GetFloat(), f[3].GetFloat(), f[4].GetFloat() }); } while (r->NextRow());

        for (Zone const& z : ZONES)
            if (QueryResult r = WorldDatabase.PQuery("SELECT position_x,position_y,position_z FROM creature WHERE map={} AND position_x BETWEEN {} AND {} "
                "AND position_y BETWEEN {} AND {}", z.map, z.x1, z.x2, z.y1, z.y2))
                do { Field* f = r->Fetch(); s.seeds[z.id].emplace_back(f[0].GetFloat(), f[1].GetFloat(), f[2].GetFloat()); } while (r->NextRow());

        if (!s.nextSpawn)
            s.nextSpawn = NextSlot(GameTime::GetGameTime());   // first gift at the next slot on the clock
        TC_LOG_INFO("server.loading", "Hyjal winter gift: gift #{} active={} next spawn in {}s, {} bad spots", s.giftNo, s.active,
            int64(s.nextSpawn - GameTime::GetGameTime()), s.bad.size());
    }

    bool NearAny(std::vector<Spot> const& list, Spot const& c, float radius, size_t lastN = 0)
    {
        size_t start = lastN && list.size() > lastN ? list.size() - lastN : 0;
        for (size_t i = start; i < list.size(); ++i)
            if (list[i].zone == c.zone && std::hypot(list[i].x - c.x, list[i].y - c.y) < radius)
                return true;
        return false;
    }

    // one candidate spot: returns true when every rule holds
    bool CheckSpot(Map* map, Spot& c)
    {
        if (!map)
            return false;
        PhaseShift const& ps = PhasingHandler::GetEmptyPhaseShift();
        float ground = map->GetGridHeight(ps, c.x, c.y);              // terrain only
        if (ground <= INVALID_HEIGHT + 1.0f)
            return false;
        if (map->GetZoneId(ps, c.x, c.y, ground + 1.0f) != c.zone)
            return false;
        if (map->GetLiquidStatus(ps, c.x, c.y, ground, {}) != LIQUID_MAP_NO_WATER)
            return false;
        // flat: terrain within 1.2 yards in a 4-yard ring
        for (int i = 0; i < 8; ++i)
        {
            float a = float(M_PI) * i / 4.0f;
            float h = map->GetGridHeight(ps, c.x + 4.0f * std::cos(a), c.y + 4.0f * std::sin(a));
            if (std::fabs(h - ground) > 1.2f)
                return false;
        }
        map->LoadGrid(c.x, c.y);                                       // vmaps for the checks below
        float top = map->GetStaticHeight(ps, c.x, c.y, ground + 30.0f, true, 60.0f);
        if (std::fabs(top - ground) > 0.35f)                           // something (roof, tree, rock, bridge) above the terrain
            return false;
        float z = ground + 0.05f;
        if (!map->isInLineOfSight(ps, c.x, c.y, z + 1.5f, c.x, c.y, z + 45.0f, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing))
            return false;                                              // no open sky
        for (int i = 0; i < 8; ++i)
        {
            float a = float(M_PI) * i / 4.0f;
            if (!map->isInLineOfSight(ps, c.x, c.y, z + 1.0f, c.x + 4.0f * std::cos(a), c.y + 4.0f * std::sin(a), z + 1.0f,
                LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing))
                return false;                                          // tree trunk, wall or rock right next to it
        }
        if (c.zone == 141)
            for (uint32 step = 0; step < 16; ++step)
            {
                float angle = step * float(M_PI) / 8.f;
                float x = c.x + 8.f * std::cos(angle), y = c.y + 8.f * std::sin(angle);
                float terrain = map->GetGridHeight(ps, x, y);
                if (std::fabs(terrain - ground) > 2.f ||
                    std::fabs(map->GetStaticHeight(ps, x, y, terrain + 30.f, true, 60.f) - terrain) > .35f)
                    return false;
                for (float height : { .35f, 1.5f, 3.f })
                    if (!map->isInLineOfSight(ps, c.x, c.y, z + height, x, y, z + height,
                        LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing))
                        return false;
            }
        c.z = z;
        c.o = frand(0.0f, 2.0f * float(M_PI));
        c.area = map->GetAreaId(ps, c.x, c.y, z + 1.0f);
        return true;
    }

    struct Trailhead { uint32 zone; float x, y; };
    static Trailhead const trailheads[] =
        {
            { 12, -9340.f, 80.f },     // Elwynn, east of Goldshire
            { 1, -5400.f, -850.f },   // Dun Morogh, south of Ironforge
            { 85, 2110.f, 530.f },    // Tirisfal, north of the ruins
            { 141, 10170.f, 1240.f }, // Teldrassil, outside Shadowglen
            { 14, 950.f, -4230.f },
            { 14, 620.f, -3920.f },   // Durotar, southwest of Orgrimmar
            { 215, -1910.f, 70.f },   // Mulgore, south of Thunder Bluff
        };
    bool NearTrailhead(Spot const& spot)
    {
        for (Trailhead const& trail : trailheads)
            if (trail.zone == spot.zone && std::hypot(spot.x - trail.x, spot.y - trail.y) < 520.f)
                return true;
        return false;
    }

    bool OutdoorLanding(Player* player, uint32 zoneId, WorldLocation& landing)
    {
        for (Trailhead const& trail : trailheads)
        {
            if (trail.zone != zoneId)
                continue;
            Zone const* zone = FindZone(zoneId);
            Map* map = sMapMgr->CreateMap(zone->map, player);
            if (!map)
                return false;
            QueryResult nearby = WorldDatabase.PQuery(
                "SELECT 0 AS has_spawn,0 AS spawn_x,0 AS spawn_y UNION ALL SELECT 1,position_x,position_y FROM creature WHERE map={} "
                "AND position_x BETWEEN {} AND {} AND position_y BETWEEN {} AND {}",
                zone->map, trail.x - 480.f, trail.x + 480.f, trail.y - 480.f, trail.y + 480.f);
            if (!nearby)
                return false;
            std::vector<Position> creatures;
            do
            {
                Field* fields = nearby->Fetch();
                if (fields[0].GetUInt32())
                    creatures.emplace_back(fields[1].GetFloat(), fields[2].GetFloat());
            } while (nearby->NextRow());
            for (float radius : { 0.f, 20.f, 40.f, 65.f, 95.f, 130.f, 175.f, 225.f, 280.f, 340.f, 400.f })
                for (uint32 step = 0; step < 12; ++step)
                {
                    float angle = step * float(M_PI) / 6.f;
                    Spot spot{zoneId, zone->map, trail.x + radius * std::cos(angle), trail.y + radius * std::sin(angle)};
                    if (std::any_of(creatures.begin(), creatures.end(), [&spot](Position const& pos)
                        { return std::hypot(spot.x - pos.GetPositionX(), spot.y - pos.GetPositionY()) < 65.f; }))
                        continue;
                    auto const& phase = PhasingHandler::GetEmptyPhaseShift();
                    float terrain = map->GetGridHeight(phase, spot.x, spot.y);
                    if (!std::isfinite(terrain) || terrain <= INVALID_HEIGHT + 1.f)
                        continue;
                    map->LoadGrid(spot.x, spot.y);
                    float ground = map->GetStaticHeight(phase, spot.x, spot.y, terrain + 2.f, true, 4.f);
                    if (!std::isfinite(ground) || std::fabs(ground - terrain) > 1.5f ||
                        map->GetZoneId(phase, spot.x, spot.y, ground + 1.f) != zoneId ||
                        map->GetLiquidStatus(phase, spot.x, spot.y, ground + .5f, {}) != LIQUID_MAP_NO_WATER)
                        continue;
                    spot.z = ground + .2f;
                    if (map->isInLineOfSight(phase, spot.x, spot.y, ground + .5f, spot.x, spot.y, ground + 5.f,
                        LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing))
                    {
                        landing = WorldLocation(spot.map, spot.x, spot.y, spot.z, 0.f);
                        return true;
                    }
                }
        }
        return false;
    }

    bool ActiveGiftLanding(Player* player, WorldLocation& landing, char const** zoneName = nullptr)
    {
        State& s = S();
        uint32 zoneId;
        {
            std::lock_guard<std::mutex> guard(s.lock);
            if (!Enabled() || !s.active || s.goGuid.IsEmpty())
                return false;
            zoneId = s.spot.zone;
            if (NearTrailhead(s.spot))
                return false;
        }
        if (!OutdoorLanding(player, zoneId, landing))
            return false;
        if (zoneName)
            *zoneName = FindZone(zoneId)->name;
        return true;
    }

    bool PickSpot(State& s, Zone const& zone, Spot& out)
    {
        Map* map = sMapMgr->FindMap(zone.map, 0);
        auto const& seeds = s.seeds[zone.id];
        if (!map || seeds.empty())
            return false;
        for (int tries = 0; tries < 600; ++tries)
        {
            Position const& seed = Trinity::Containers::SelectRandomContainerElement(seeds);
            float a = frand(0.0f, 2.0f * float(M_PI)), d = frand(6.0f, 30.0f);
            Spot c;
            c.zone = zone.id;
            c.map = zone.map;
            c.x = seed.GetPositionX() + d * std::cos(a);
            c.y = seed.GetPositionY() + d * std::sin(a);
            if (NearTrailhead(c) || NearAny(s.bad, c, 40.0f) || NearAny(s.history, c, 150.0f, 12))
                continue;
            if (CheckSpot(map, c))
            {
                out = c;
                return true;
            }
        }
        return false;
    }

    void Despawn(State& s)
    {
        if (s.goGuid.IsEmpty())
            return;
        if (Map* map = sMapMgr->FindMap(s.spot.map, 0))
            if (GameObject* go = map->GetGameObject(s.goGuid))
                go->DespawnOrUnsummon();
        s.goGuid.Clear();
    }

    bool SpawnAt(State& s)
    {
        Map* map = sMapMgr->FindMap(s.spot.map, 0);
        if (!map)
            return false;
        map->LoadGrid(s.spot.x, s.spot.y);
        Position pos(s.spot.x, s.spot.y, s.spot.z, s.spot.o);
        GameObject* go = GameObject::CreateGameObject(GIFT_ENTRY, map, pos, QuaternionData::fromEulerAnglesZYX(s.spot.o, 0.f, 0.f), 255, GO_STATE_READY);
        if (!go)
            return false;
        PhasingHandler::InitDbPhaseShift(go->GetPhaseShift(), PHASE_USE_FLAGS_ALWAYS_VISIBLE, 0, 0);   // seen in every phase (starting zones are phased)
        // a temporary object counts as "spawned" (visible to players, not only GMs) only while it has a respawn timer:
        // 7 h is longer than any gift lives (a new one replaces it after 6 h; restarts place it again)
        go->SetRespawnTime(7 * HOUR);
        go->SetSpawnedByDefault(false);
        go->setActive(true);          // keeps its grid loaded while it waits
        go->SetFarVisible(true);
        if (!map->AddToMap(go))
        {
            delete go;
            return false;
        }
        s.goGuid = go->GetGUID();
        s.lootFilled = false;
        s.openerGuid.Clear();
        return true;
    }

    // new gift (relocate == false) or move the current one inside its zone (relocate == true)
    bool Place(State& s, bool relocate)
    {
        std::vector<Zone const*> zones;
        if (relocate)
            zones.push_back(FindZone(s.spot.zone));
        else
        {
            for (Zone const& z : ZONES)
                if (z.id != s.spot.zone || !s.giftNo)
                    zones.push_back(&z);
            Trinity::Containers::RandomShuffle(zones.begin(), zones.end());
        }
        for (Zone const* zone : zones)
        {
            Spot spot;
            if (!zone || !PickSpot(s, *zone, spot))
                continue;
            Despawn(s);
            Spot old = s.spot;
            s.spot = spot;
            if (!SpawnAt(s))
            {
                s.spot = old;
                continue;
            }
            s.history.push_back(spot);
            if (s.history.size() > 200)
                s.history.erase(s.history.begin());
            s.spotSince = GameTime::GetGameTime();
            s.active = true;
            if (!relocate)
            {
                ++s.giftNo;
                s.nextSpawn = NextSlot(GameTime::GetGameTime());
            }
            SaveState(s);
            LogEvent(s, relocate ? "relocated" : "spawned");
            AnnounceNews(relocate ? 1 : 0, zone);
            TC_LOG_INFO("misc", "Hyjal winter gift #{} {} in zone {} at map {} {:.1f} {:.1f} {:.1f}", s.giftNo, relocate ? "relocated" : "spawned",
                zone->id, spot.map, spot.x, spot.y, spot.z);
            return true;
        }
        return false;
    }

    void Update()
    {
        State& s = S();
        std::lock_guard<std::mutex> guard(s.lock);
        LoadOnce(s);
        time_t now = GameTime::GetGameTime();
        if (!s.goGuid.IsEmpty())
            if (Map* map = sMapMgr->FindMap(s.spot.map, 0))
                if (!map->GetGameObject(s.goGuid))
                {
                    s.goGuid.Clear();                      // everything was taken (or it vanished: an active gift is put back below)
                    if (!s.active)
                        LogEvent(s, "emptied");
                }
        if (s.active && s.goGuid.IsEmpty())
        {
            // after a restart: put the waiting gift back where it was
            if (NearTrailhead(s.spot) || !CheckSpot(sMapMgr->FindMap(s.spot.map, 0), s.spot))
            {
                Place(s, true);
                return;
            }
            if (SpawnAt(s))
                s.spotSince = std::max(s.spotSince, now - time_t(RelocateSec()) + 600);   // give it at least 10 more minutes
            return;
        }
        if (now >= s.nextSpawn)
        {
            if (s.active)
            {
                Despawn(s);
                s.active = false;
                LogEvent(s, "expired");
            }
            if (!Place(s, false))
                s.nextSpawn = now + 120;           // no continent loaded or no spot found: try again in 2 minutes
            SaveState(s);
            return;
        }
        if (s.active && now - s.spotSince >= time_t(RelocateSec()))
        {
            if (!s.lootFilled)                      // nobody even opened it: treat the spot as bad
            {
                Spot bad = s.spot;
                s.bad.push_back(bad);
                CharacterDatabase.PExecute("INSERT INTO hyjal_gift_badspot(zone,map,x,y,z,created_at) VALUES({},{},{},{},{},UNIX_TIMESTAMP())",
                    bad.zone, bad.map, bad.x, bad.y, bad.z);
            }
            if (!Place(s, true))
                s.spotSince = now - time_t(RelocateSec()) + 300;   // retry in 5 minutes
            SaveState(s);
        }
    }

    // best item of a list (weakest first) the player can use
    uint32 Best(Player* player, std::initializer_list<uint32> items)
    {
        uint32 best = 0;
        for (uint32 item : items)
            if (ItemTemplate const* proto = sObjectMgr->GetItemTemplate(item))
                if (proto->GetBaseRequiredLevel() <= int32(player->GetLevel()))
                    best = item;
        return best;
    }

    // the gift's contents, chosen for the first player who opens it
    void FillGift(Player* player, GameObject* go)
    {
        Loot* loot = new Loot(go->GetMap(), go->GetGUID(), LOOT_CHEST, nullptr);
        auto add = [&](uint32 item, uint8 count)
        {
            if (item && sObjectMgr->GetItemTemplate(item))
                loot->AddItem(LootStoreItem(item, LootStoreItem::Type::Item, 100.0f, false, LOOT_MODE_DEFAULT, 0, count, count));
        };
        uint8 level = player->GetLevel();
        bool mana = player->GetClass() != CLASS_WARRIOR && player->GetClass() != CLASS_ROGUE;
        add(RING_ITEM, 1);
        add(Best(player, { 118, 858, 929, 1710, 3928, 13446 }), 5);                   // healing potions
        if (mana)
            add(Best(player, { 2455, 3385, 3827, 6149, 13443, 13444 }), 5);           // mana potions
        add(Best(player, { 2458, 8949, 9187, 13452 }), 2);                            // elixirs
        add(Best(player, { 4540, 4541, 4542, 4544, 4601, 8950 }), 10);                // food
        if (mana)
            add(Best(player, { 159, 1179, 1205, 1708, 1645, 8766 }), 10);             // water
        add(level < 15 ? 4238 : level < 25 ? 4240 : level < 35 ? 4245 : level < 45 ? 10050 : 14046, 1);   // bag
        loot->gold = urand(1 * GOLD, 10 * GOLD);
        loot->FillNotNormalLootFor(player);
        go->m_loot.reset(loot);
    }

    // true = this use is blocked (error set); false = open it as a normal chest
    bool Open(Player* player, GameObject* go, std::string& error)
    {
        State& s = S();
        std::lock_guard<std::mutex> guard(s.lock);
        if (go->GetGUID() != s.goGuid)
            return false;
        if (!s.openerGuid.IsEmpty() && s.openerGuid != player->GetGUID())
            if (Player* other = ObjectAccessor::FindConnectedPlayer(s.openerGuid))
                if (other->GetLootByWorldObjectGUID(go->GetGUID()))
                {
                    error = Trinity::StringFormat("{} is opening the gift right now. Wait until they close it!", other->GetName());
                    return true;
                }
        s.openerGuid = player->GetGUID();
        if (!s.lootFilled)
        {
            FillGift(player, go);
            s.lootFilled = true;
            LogEvent(s, "opened", player);
        }
        return false;
    }

    // the ring was taken from the gift: that player is the winner
    void RingLooted(Player* player)
    {
        State& s = S();
        std::lock_guard<std::mutex> guard(s.lock);
        if (!s.active || s.goGuid.IsEmpty() || !player->GetLootByWorldObjectGUID(s.goGuid))
            return;
        s.active = false;                         // no more relocations; leftovers stay until taken or the next gift
        SaveState(s);
        LogEvent(s, "collected", player);
        Zone const* zone = FindZone(s.spot.zone);
        AnnounceNews(2, zone, player->GetName(), std::max<int64>(0, int64(s.nextSpawn - GameTime::GetGameTime()) / 3600));
        TC_LOG_INFO("misc", "Hyjal winter gift #{} ring taken by {} ({})", s.giftNo, player->GetName(), player->GetGUID().ToString());
    }
}

class hyjal_winter_gift_world : public WorldScript
{
public:
    hyjal_winter_gift_world() : WorldScript("hyjal_winter_gift_world") { }
    void OnUpdate(uint32 diff) override
    {
        if (diff < _remaining) { _remaining -= diff; return; }
        _remaining = 5000;
        if (HyjalWinterGift::Enabled())
            HyjalWinterGift::Update();
    }
private:
    uint32 _remaining = 15000;
};

struct go_hyjal_winter_gift : public GameObjectAI
{
    go_hyjal_winter_gift(GameObject* go) : GameObjectAI(go) { }
    bool OnGossipHello(Player* player) override
    {
        std::string error;
        if (!HyjalWinterGift::Open(player, me, error))
            return false;                         // normal chest: loot window
        ChatHandler(player->GetSession()).SendSysMessage(error);
        return true;
    }
};

class hyjal_winter_gift_player : public PlayerScript
{
public:
    hyjal_winter_gift_player() : PlayerScript("hyjal_winter_gift_player") { }
    void OnLootItem(Player* player, Item* item) override
    {
        if (item && item->GetEntry() == HyjalWinterGift::RING_ITEM && HyjalWinterGift::Enabled())
            HyjalWinterGift::RingLooted(player);
    }
};

class hyjal_winter_gift_command : public CommandScript
{
public:
    hyjal_winter_gift_command() : CommandScript("hyjal_winter_gift_command") { }
    std::span<Trinity::ChatCommands::ChatCommandBuilder const> GetCommands() const override
    {
        static Trinity::ChatCommands::ChatCommandTable sub =
        {
            { "status", HandleStatus, rbac::RBAC_PERM_COMMAND_GOBJECT_ADD, Trinity::ChatCommands::Console::Yes },
            { "spawn",  HandleSpawn,  rbac::RBAC_PERM_COMMAND_GOBJECT_ADD, Trinity::ChatCommands::Console::Yes },
            { "move",   HandleMove,   rbac::RBAC_PERM_COMMAND_GOBJECT_ADD, Trinity::ChatCommands::Console::Yes },
            { "go",     HandleGo,     rbac::RBAC_PERM_COMMAND_GOBJECT_ADD, Trinity::ChatCommands::Console::No },
        };
        static Trinity::ChatCommands::ChatCommandTable commands = { { "wintergift", sub } };
        return commands;
    }
    static bool HandleStatus(ChatHandler* handler)
    {
        auto& s = HyjalWinterGift::S();
        std::lock_guard<std::mutex> guard(s.lock);
        HyjalWinterGift::Zone const* zone = HyjalWinterGift::FindZone(s.spot.zone);
        handler->SendSysMessage(Trinity::StringFormat("Winter gift: enabled={} gift #{} active={} zone={} at {} {:.1f} {:.1f} {:.1f}, next new gift in {} min, bad spots {}",
            HyjalWinterGift::Enabled(), s.giftNo, s.active, zone ? zone->name : "-", s.spot.map, s.spot.x, s.spot.y, s.spot.z,
            int64(s.nextSpawn - GameTime::GetGameTime()) / 60, s.bad.size()));
        return true;
    }
    static bool HandleSpawn(ChatHandler* handler)   // next gift now (removes an unopened one)
    {
        {
            auto& s = HyjalWinterGift::S();
            std::lock_guard<std::mutex> guard(s.lock);
            HyjalWinterGift::LoadOnce(s);
            s.nextSpawn = GameTime::GetGameTime();
        }
        handler->SendSysMessage("A new gift will be placed within 5 seconds (an unopened gift is removed).");
        return true;
    }
    static bool HandleMove(ChatHandler* handler)    // pretend an hour passed: relocate inside the zone
    {
        {
            auto& s = HyjalWinterGift::S();
            std::lock_guard<std::mutex> guard(s.lock);
            if (!s.active) { handler->SendSysMessage("No gift is waiting."); return true; }
            s.spotSince = 0;
        }
        handler->SendSysMessage("The gift will be relocated within 5 seconds.");
        return true;
    }
    static bool HandleGo(ChatHandler* handler)      // GM: teleport next to the gift
    {
        auto& s = HyjalWinterGift::S();
        HyjalWinterGift::Spot spot;
        {
            std::lock_guard<std::mutex> guard(s.lock);
            if (!s.active) { handler->SendSysMessage("No gift is waiting."); return true; }
            spot = s.spot;
        }
        handler->GetPlayer()->TeleportTo(spot.map, spot.x + 3.0f, spot.y, spot.z + 1.0f, 0.0f);
        return true;
    }
};

void AddSC_hyjal_winter_gift()
{
    new hyjal_winter_gift_world();
    RegisterGameObjectAI(go_hyjal_winter_gift);
    new hyjal_winter_gift_command();
    new hyjal_winter_gift_player();
}
