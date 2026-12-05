#include "HyjalAccountSettings.h"
#include "HyjalVip.h"
#include "hyjal_family.h"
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

// Classic 1.60: ports of VMaNGOS scripts. Script names carry a "classic_" prefix (world DB ScriptName) so they never
// collide with TC's own scripts; sql/custom/world assigns them to the vanilla creatures / gameobjects / instances.

void AddSC_classic_elwynn_forest();
void AddSC_classic_npc_sandstalker();
void AddSC_classic_boss_ossirian();
void AddSC_classic_boss_moam();
void AddSC_classic_boss_buru();
void AddSC_classic_boss_ayamiss();
void AddSC_classic_boss_kurinnaxx();
void AddSC_classic_ruins_of_ahnqiraj();
void AddSC_classic_instance_ruins_of_ahnqiraj();
void AddSC_classic_boss_kelthuzad();
void AddSC_classic_boss_sapphiron();
void AddSC_classic_boss_thaddius();
void AddSC_classic_boss_gluth();
void AddSC_classic_boss_grobbulus();
void AddSC_classic_boss_patchwerk();
void AddSC_classic_boss_four_horsemen();
void AddSC_classic_boss_gothik();
void AddSC_classic_boss_razuvious();
void AddSC_classic_boss_loatheb();
void AddSC_classic_boss_heigan();
void AddSC_classic_boss_noth();
void AddSC_classic_boss_maexxna();
void AddSC_classic_boss_faerlina();
void AddSC_classic_boss_anubrekhan();
void AddSC_classic_instance_naxxramas();
void AddSC_classic_boss_victor_nefarius();
void AddSC_classic_boss_nefarian();
void AddSC_classic_boss_flamegor();
void AddSC_classic_boss_firemaw();
void AddSC_classic_boss_ebonroc();
void AddSC_classic_boss_chromaggus();
void AddSC_classic_boss_broodlord_lashlayer();
void AddSC_classic_boss_vaelastrasz();
void AddSC_classic_boss_razorgore();
void AddSC_classic_instance_blackwing_lair();
void AddSC_classic_boss_ouro();
void AddSC_classic_boss_viscidus();
void AddSC_classic_boss_twinemperors();
void AddSC_classic_boss_cthun();
void AddSC_classic_zulgurub_trash();
void AddSC_classic_instance_zulgurub();
void AddSC_classic_boss_venoxis();
void AddSC_classic_boss_renataki();
void AddSC_classic_boss_marli();
void AddSC_classic_boss_mandokir();
void AddSC_classic_boss_jindo();
void AddSC_classic_boss_jeklik();
void AddSC_classic_boss_hakkar();
void AddSC_classic_boss_gahzranka();
void AddSC_classic_boss_arlokk();
void AddSC_classic_boss_huhuran();
void AddSC_classic_boss_fankriss();
void AddSC_classic_boss_sartura();
void AddSC_classic_boss_bug_trio();
void AddSC_classic_boss_skeram();
void AddSC_classic_mob_anubisath_sentinel();
void AddSC_classic_instance_temple_of_ahnqiraj();
void AddSC_classic_boss_sulfuron_harbinger();
void AddSC_classic_boss_shazzrah();
void AddSC_classic_boss_ragnaros();
void AddSC_classic_boss_majordomo_executus();
void AddSC_classic_boss_lucifron();
void AddSC_classic_boss_golemagg();
void AddSC_classic_boss_gehennas();
void AddSC_classic_boss_garr();
void AddSC_classic_boss_baron_geddon();
void AddSC_classic_molten_core();
void AddSC_classic_instance_molten_core();
void AddSC_classic_boss_onyxia();
void AddSC_classic_instance_onyxia_lair();
void AddSC_classic_boss_tomb_of_seven();
void AddSC_classic_boss_magmus();
void AddSC_classic_boss_high_interrogator_gerstahn();
void AddSC_classic_boss_grizzle();
void AddSC_classic_boss_gorosh_the_dervish();
void AddSC_classic_boss_general_angerforge();
void AddSC_classic_boss_emperor_dagran_thaurissan();
void AddSC_classic_boss_anubshiah();
void AddSC_classic_arena_challenge_ai();
void AddSC_classic_blackrock_depths();
void AddSC_classic_instance_blackrock_depths();
void AddSC_classic_dreadsteed_ritual();
void AddSC_classic_boss_zevrim();
void AddSC_classic_boss_tendris_warpwood();
void AddSC_classic_boss_immol_thar();
void AddSC_classic_boss_gordok_king();
void AddSC_classic_instance_dire_maul();
void AddSC_classic_boss_archaedas();
void AddSC_classic_boss_ironaya();
void AddSC_classic_uldaman();
void AddSC_classic_instance_uldaman();
void AddSC_classic_boss_thermaplugg();
void AddSC_classic_gnomeregan();
void AddSC_classic_instance_gnomeregan();
void AddSC_classic_razorfen_downs();
void AddSC_classic_instance_razorfen_downs();
void AddSC_classic_razorfen_kraul();
void AddSC_classic_instance_razorfen_kraul();
void AddSC_classic_boss_noxxion();
void AddSC_classic_boss_landslide();
void AddSC_classic_boss_celebras_the_cursed();
void AddSC_classic_instance_maraudon();
void AddSC_classic_zulfarrak();
void AddSC_classic_instance_zulfarrak();
void AddSC_classic_sunken_temple();
void AddSC_classic_instance_sunken_temple();
void AddSC_classic_boss_interrogator_vishas();
void AddSC_classic_boss_houndmaster_loksey();
void AddSC_classic_boss_high_inquisitor_fairbanks();
void AddSC_classic_boss_herod();
void AddSC_classic_boss_arcanist_doan();
void AddSC_classic_instance_scarlet_monastery();
void AddSC_classic_ubrs_trash();
void AddSC_classic_boss_warmaster_voone();
void AddSC_classic_boss_urok();
void AddSC_classic_boss_the_beast();
void AddSC_classic_boss_shadow_hunter_voshgajin();
void AddSC_classic_boss_overlord_wyrmthalak();
void AddSC_classic_boss_highlord_omokk();
void AddSC_classic_boss_halycon();
void AddSC_classic_instance_blackrock_spire();
void AddSC_classic_scholo_trash();
void AddSC_classic_boss_vectus();
void AddSC_classic_boss_the_ravenian();
void AddSC_classic_boss_ras_frostwhisper();
void AddSC_classic_boss_lorekeeper_polkelt();
void AddSC_classic_boss_lord_alexei_barov();
void AddSC_classic_boss_jandice_barov();
void AddSC_classic_boss_instructor_malicia();
void AddSC_classic_boss_illucia_barov();
void AddSC_classic_boss_doctor_theolen_krastinov();
void AddSC_classic_instance_scholomance();
void AddSC_classic_boss_timmy_the_cruel();
void AddSC_classic_boss_ramstein_the_gorger();
void AddSC_classic_boss_postmaster_malown();
void AddSC_classic_boss_order_of_silver_hand();
void AddSC_classic_boss_nerubenkan();
void AddSC_classic_boss_maleki_the_pallid();
void AddSC_classic_boss_magistrate_barthilas();
void AddSC_classic_boss_dathrohan_balnazzar();
void AddSC_classic_boss_cannon_master_willey();
void AddSC_classic_boss_baroness_anastari();
void AddSC_classic_stratholme();
void AddSC_classic_instance_stratholme();
void AddSC_classic_wailing_caverns();
void AddSC_classic_instance_wailing_caverns();
void AddSC_classic_instance_blackfathom_deeps();
void AddSC_classic_instance_shadowfang_keep();
void AddSC_classic_boss_mr_smite();
void AddSC_classic_deadmines();
void AddSC_classic_instance_deadmines();
void AddSC_classic_instance_ragefire_chasm();
void AddSC_classic_instance_ruins_of_lordaeron();
void AddSC_classic_instance_hall_of_thanes();
void AddSC_classic_instance_excavation_site_wetlands();
void AddSC_classic_instance_city_of_dalaran();
void AddSC_classic_instance_the_drowned_city();
void AddSC_classic_instance_kroldok_stronghold();
void AddSC_classic_instance_alcaz_prison();
void AddSC_classic_instance_blackmaw_hold();
void AddSC_classic_instance_shapers_terrace();
void AddSC_classic_instance_the_stockade();
void AddSC_classic_moonglade();
void AddSC_classic_feralas();
void AddSC_classic_felwood();
void AddSC_classic_dustwallow_marsh();
void AddSC_classic_desolace();
void AddSC_classic_darkshore();
void AddSC_classic_ashenvale();
void AddSC_classic_hillsbrad_foothills();
void AddSC_classic_eastern_plaguelands();
void AddSC_classic_duskwood();
void AddSC_classic_dun_morogh();
void AddSC_classic_burning_steppes();
void AddSC_classic_blasted_lands();
void AddSC_classic_arathi_highlands();
void AddSC_classic_winterspring();
void AddSC_classic_ungoro_crater();
void AddSC_classic_thousand_needles();
void AddSC_classic_the_barrens();
void AddSC_classic_tanaris();
void AddSC_classic_stonetalon_mountains();
void AddSC_classic_silithus();
void AddSC_classic_world_event_wareffort();
void AddSC_classic_world_event_dragons_of_nightmare();
void AddSC_classic_world_event_scourge_invasion();
void AddSC_classic_npcs_special();
void AddSC_classic_go_scripts();
void AddSC_classic_rogue_dead_drop();
void AddSC_classic_spell_scripts();
void AddSC_classic_dbscript_spells();
void AddSC_classic_talents_mage_shaman();
void AddSC_classic_talents_warrior_rogue_hunter();
void AddSC_classic_rogue_abilities();
void AddSC_classic_talents_priest_paladin();
void AddSC_classic_talents_warlock_druid();
void AddSC_classic_armory_commands();
void AddSC_classic_legacy_commands();
void AddSC_classic_discord_commands();
void AddSC_classic_shop_commands();
void AddSC_hyjal_system_auction_house();
#include "HyjalBugSnapshot.h"
void AddSC_hyjal_voice();
void AddSC_classic_wetlands();
void AddSC_classic_westfall();
void AddSC_classic_western_plaguelands();
void AddSC_classic_swamp_of_sorrows();
void AddSC_classic_stranglethorn_vale();
void AddSC_classic_stormwind_rendezvous();
void AddSC_classic_stormwind_city();
void AddSC_classic_silverpine_forest();
void AddSC_classic_searing_gorge();
void AddSC_classic_loch_modan();
void AddSC_classic_hinterlands();


// ---------------------------------------------------------------------------------------------------------------
// Hyjal fun server
//  - hyjal_starter_mount: at each login every character gets the Spectral Bear and riding 150 (from level 1),
//    every flight path of its faction (classic continents and Zephras Isle) and the whole map explored.
//  - hyjal_teleporter: the Wayfinder NPC (creature ScriptName hyjal_teleporter) in the cities and starting zones,
//    a menu of capital cities, starting zones, neutral towns, dungeons and raids for the player's faction.
//  - hyjal_teleport_command: `.hyjal`, every player: a Wayfinder steps up next to the player anywhere and opens that menu.
#include "Chat.h"
#include "ChatCommand.h"
#include "DB2Stores.h"
#include "Map.h"
#include "MapManager.h"
#include "PhasingHandler.h"
#include <cmath>
#include "RBAC.h"
#include "TemporarySummon.h"
#include "Log.h"
#include "Player.h"
#include "ScriptMgr.h"
#include <mutex>
#include <unordered_map>
#include "Item.h"
#include "SpellAuras.h"
#include <set>
#include "ObjectAccessor.h"
#include <algorithm>
#include "WorldSession.h"
#include "ChannelMgr.h"
#include "Channel.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SharedDefines.h"

class hyjal_starter_mount : public PlayerScript
{
public:
    hyjal_starter_mount() : PlayerScript("hyjal_starter_mount") { }

    static constexpr uint32 SPELL_SPECTRAL_BEAR = 1302661;
    static constexpr uint32 SPELL_APPRENTICE_RIDING = 33388;
    static constexpr uint32 SPELL_JOURNEYMAN_RIDING = 33391;
    static constexpr uint16 RIDING_SKILL = 150;

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        // the account's game settings from hyjal.gg (rates, free mount)
        HyjalAccountSettings::Load(player);
        // a Lone Wolf (started on hyjal.gg) wears the Lone Wolf shirt from its first step into the world
        HyjalAccountSettings::GrantLoneWolfShirt(player);
        HyjalAccountSettings::GrantLoneWolfTitle(player);
        // Skyborne (races 95 Alliance, 96 Horde): the racial skill line 2980 is never granted by the 1.60 data, so
        // Read Ley Line and Skysight are taught here
        if (player->GetRace() == 95 || player->GetRace() == 96)
            for (uint32 spell : { 1259705u, 1259686u })
                if (!player->HasSpell(spell))
                    player->LearnSpell(spell, false);
        // (Global chat is a built-in channel now: hotfix ChatChannels 900, the client joins it by itself like General)
        // round 17 put the visible Regicide aura (1231436) on warriors for Execute; a hotfix does that job now, take it off again
        player->RemoveAurasDueToSpell(1231436);
        // human hunters' WoW Forever taming chain teaches Call Pet but not Feed Pet and Revive Pet (game-302)
        if (player->GetClass() == CLASS_HUNTER && player->HasSpell(883))
            for (uint32 spell : { 6991u, 982u })
                if (!player->HasSpell(spell))
                    player->LearnSpell(spell, false);
        if (HyjalAccountSettings::LoneWolf(player))
            return; // no free riding, taxi network or exploration rewards

        for (uint32 spell : { SPELL_APPRENTICE_RIDING, SPELL_JOURNEYMAN_RIDING })
            if (!player->HasSpell(spell))
                player->LearnSpell(spell, false);

        // the free level 1 mount can be turned off on hyjal.gg; it comes back when turned on again
        if (HyjalAccountSettings::FreeMount(player))
        {
            if (!player->HasSpell(SPELL_SPECTRAL_BEAR))
                player->LearnSpell(SPELL_SPECTRAL_BEAR, false);
        }
        else if (player->HasSpell(SPELL_SPECTRAL_BEAR))
            player->RemoveSpell(SPELL_SPECTRAL_BEAR);

        if (player->GetSkillValue(SKILL_RIDING) < RIDING_SKILL)
            player->SetSkill(SKILL_RIDING, 2, RIDING_SKILL, RIDING_SKILL);

        // all flight paths of the player's faction, unless turned off in the game settings on hyjal.gg
        TaxiNodeFlags const factionFlag = player->GetTeam() == ALLIANCE ? TaxiNodeFlags::ShowOnAllianceMap : TaxiNodeFlags::ShowOnHordeMap;
        for (TaxiNodesEntry const* node : sTaxiNodesStore)
        {
            if (node->ContinentID != 0 && node->ContinentID != 1 && node->ContinentID != 2991)
                continue;
            if (!node->IsPartOfTaxiNetwork() || !node->GetFlags().HasFlag(factionFlag) || node->GetFlags().HasFlag(TaxiNodeFlags::EndPointOnly))
                continue;
            if (HyjalAccountSettings::AllFlightPaths(player))
                player->m_taxi.SetTaximaskNode(node->ID);
        }

        // the whole map discovered
        for (uint16 i = 0; i < PLAYER_EXPLORED_ZONES_SIZE; ++i)
            player->AddExploredZones(i, 0xFFFFFFFFFFFFFFFF);
    }

    void OnLogout(Player* player) override
    {
        HyjalAccountSettings::SaveProgress(player);
        HyjalAccountSettings::Unload(player);
    }
};

namespace HyjalWinterGift
{
    bool OutdoorLanding(Player* player, uint32 zoneId, WorldLocation& landing);
    bool ActiveGiftLanding(Player* player, WorldLocation& landing, char const** zoneName = nullptr);
}

namespace HyjalSupporter
{
constexpr uint32 Shirt = 900020;
constexpr uint32 Menu = 7000;
constexpr uint32 Choose = 7100;
struct Effect { char const* Name; uint32 Spell; };
Effect const Effects[] =
{
    { "Royal gold", 1230940 },
    { "Golden glow", 22580 },
    { "Sapphire blue", 22576 },
    { "Emerald green", 22577 },
    { "Royal violet", 22581 },
    { "Crimson red", 22518 },
    { "Amber glow", 22579 },
    { "No effect", 0 },
};

std::mutex ChoicesLock;
std::unordered_map<uint64, uint32> Choices;

bool Allowed(Player const* player)
{
    // Hyjal VIP (hyjal.gg/vip, 2026-11-28) or staff
    return player->GetSession()->GetSecurity() >= SEC_GAMEMASTER || HyjalVip::IsVip(player->GetSession());
}

uint32 Selected(Player const* player)
{
    std::lock_guard lock(ChoicesLock);
    auto choice = Choices.find(player->GetGUID().GetCounter());
    return choice == Choices.end() ? 0 : choice->second;
}

void Apply(Player* player)
{
    if (!player->IsInWorld())
        return;
    Item* shirt = player->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_BODY);
    uint32 chosen = Selected(player);
    uint32 spell = Allowed(player) && player->IsAlive() && shirt && shirt->GetEntry() == Shirt
        && chosen < std::size(Effects) ? Effects[chosen].Spell : 0;
    for (Effect const& effect : Effects)
        if (effect.Spell && effect.Spell != spell)
            if (Aura* aura = player->GetAura(effect.Spell); aura && aura->GetCastItemId() == Shirt)
                aura->Remove();
    if (spell && !player->HasAura(spell))
        player->CastSpell(player, spell, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetCastItem(shirt));
}

void Tick(Player* player)
{
    {
        std::lock_guard lock(ChoicesLock);
        if (!Choices.contains(player->GetGUID().GetCounter()))
            return;
    }
    Apply(player);
    player->m_Events.AddEventAtOffset([player] { Tick(player); }, 1s);
}

void Set(Player* player, uint32 choice)
{
    {
        std::lock_guard lock(ChoicesLock);
        Choices[player->GetGUID().GetCounter()] = choice;
    }
    CharacterDatabase.PExecute("REPLACE INTO hyjal_supporter_cosmetics(guid,effect) VALUES({},{})",
        player->GetGUID().GetCounter(), choice);
    Apply(player);
}
}

class hyjal_supporter_cosmetics : public PlayerScript
{
public:
    hyjal_supporter_cosmetics() : PlayerScript("hyjal_supporter_cosmetics") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        uint32 choice = 0;
        if (QueryResult row = CharacterDatabase.PQuery("SELECT effect FROM hyjal_supporter_cosmetics WHERE guid={}",
            player->GetGUID().GetCounter()))
            choice = (*row)[0].GetUInt32();
        if (choice >= std::size(HyjalSupporter::Effects))
            choice = 0;
        {
            std::lock_guard lock(HyjalSupporter::ChoicesLock);
            HyjalSupporter::Choices[player->GetGUID().GetCounter()] = choice;
        }
        HyjalSupporter::Tick(player);
    }

    void OnLogout(Player* player) override
    {
        std::lock_guard lock(HyjalSupporter::ChoicesLock);
        HyjalSupporter::Choices.erase(player->GetGUID().GetCounter());
    }
};

namespace HyjalTeleporter
{
enum Category : uint32 { CAT_CITIES = 1, CAT_STARTS = 2, CAT_NEUTRAL = 3, CAT_DUNGEONS = 4, CAT_RAIDS = 5, CAT_HOSTILE = 6 };
enum Side : uint8 { BOTH = 0, ALLY = 1, HORDE = 2 };

struct Destination
{
    char const* Name;
    uint32 Category;
    uint8 Side;
    uint32 Map;
    float X, Y, Z, O;
};

Destination const Destinations[] =
{
    { "Stormwind City",                        CAT_CITIES,  ALLY,  0,    -8833.38f,   628.62f,   94.01f, 1.06f },
    { "Ironforge",                             CAT_CITIES,  ALLY,  0,    -4918.88f,  -940.41f,  501.56f, 5.42f },
    { "Darnassus",                             CAT_CITIES,  ALLY,  1,     9949.56f,  2284.21f, 1341.40f, 1.60f },
    { "Orgrimmar",                             CAT_CITIES,  HORDE, 1,     1629.36f, -4373.39f,   31.26f, 3.54f },
    { "Thunder Bluff",                         CAT_CITIES,  HORDE, 1,    -1277.37f,   124.80f,  131.29f, 5.22f },
    { "Undercity",                             CAT_CITIES,  HORDE, 0,     1584.07f,   241.99f,  -52.15f, 0.05f },
    { "Northshire Valley (Human)",             CAT_STARTS,  ALLY,  0,    -8949.95f,  -132.49f,   83.53f, 0.00f },
    { "Coldridge Valley (Dwarf & Gnome)",      CAT_STARTS,  ALLY,  0,    -6240.32f,   331.03f,  382.76f, 0.00f },
    { "Shadowglen (Night Elf)",                CAT_STARTS,  ALLY,  1,    10311.30f,   831.46f, 1326.41f, 5.48f },
    { "Valley of Trials (Orc & Troll)",        CAT_STARTS,  HORDE, 1,     -618.52f, -4251.67f,   38.72f, 0.00f },
    { "Deathknell (Undead)",                   CAT_STARTS,  HORDE, 0,     1676.35f,  1677.45f,  121.67f, 2.71f },
    { "Camp Narache (Tauren)",                 CAT_STARTS,  HORDE, 1,    -2917.58f,  -257.98f,   53.00f, 0.00f },
    { "Zephras Isle (Skyborne)",               CAT_STARTS,  BOTH,  2991,  4098.12f,  1849.69f,  975.55f, 2.53f },
    { "Booty Bay",                             CAT_NEUTRAL, BOTH,  0,   -14297.20f,   530.99f,    8.78f, 3.98f },
    { "Gadgetzan",                             CAT_NEUTRAL, BOTH,  1,    -7177.15f, -3785.34f,    8.37f, 6.10f },
    { "Ratchet",                               CAT_NEUTRAL, BOTH,  1,     -956.66f, -3754.71f,    5.33f, 0.99f },
    // dungeons: inside, at the instance entrance (Zul'Farrak and Scholomance: outside the gate)
    { "Ragefire Chasm (13-18)",                CAT_DUNGEONS, BOTH, 389,      3.81f,   -14.82f,  -17.84f, 4.24f },
    { "Wailing Caverns (17-24)",               CAT_DUNGEONS, BOTH, 43,    -163.49f,   132.90f,  -73.66f, 5.83f },
    { "The Deadmines (17-26)",                 CAT_DUNGEONS, BOTH, 36,     -16.40f,  -383.07f,   61.78f, 2.53f },
    { "Shadowfang Keep (22-30)",               CAT_DUNGEONS, BOTH, 33,    -229.13f,  2109.18f,   76.89f, 1.27f },
    { "Blackfathom Deeps (24-32)",             CAT_DUNGEONS, BOTH, 48,    -151.89f,   106.96f,  -39.87f, 4.53f },
    { "The Stockade (24-32)",                  CAT_DUNGEONS, BOTH, 34,      48.98f,     0.48f,  -16.39f, 0.00f },
    { "Gnomeregan (29-38)",                    CAT_DUNGEONS, BOTH, 90,    -332.22f,    -2.28f, -150.86f, 2.77f },
    { "Razorfen Kraul (29-38)",                CAT_DUNGEONS, BOTH, 47,    1943.00f,  1544.63f,   82.00f, 1.38f },
    { "Scarlet Monastery: Graveyard (26-36)",  CAT_DUNGEONS, BOTH, 189,   1687.27f,  1050.09f,   18.68f, 1.57f },
    { "Scarlet Monastery: Library (29-39)",    CAT_DUNGEONS, BOTH, 189,    253.67f,  -206.62f,   18.68f, 4.71f },
    { "Scarlet Monastery: Armory (32-42)",     CAT_DUNGEONS, BOTH, 189,   1608.10f,  -318.92f,   18.67f, 4.71f },
    { "Scarlet Monastery: Cathedral (35-45)",  CAT_DUNGEONS, BOTH, 189,    853.18f,  1319.18f,   18.67f, 1.57f },
    { "Razorfen Downs (37-46)",                CAT_DUNGEONS, BOTH, 129,   2592.55f,  1107.50f,   51.29f, 4.74f },
    { "Uldaman (41-51)",                       CAT_DUNGEONS, BOTH, 70,    -226.80f,    49.09f,  -46.03f, 1.39f },
    { "Zul'Farrak (42-46)",                    CAT_DUNGEONS, BOTH, 1,    -6801.19f, -2893.02f,    9.00f, 0.16f },
    { "Maraudon (46-55)",                      CAT_DUNGEONS, BOTH, 349,   1019.69f,  -458.31f,  -43.43f, 0.31f },
    { "Sunken Temple (50-56)",                 CAT_DUNGEONS, BOTH, 109,   -319.24f,    99.90f, -131.85f, 3.19f },
    { "Blackrock Depths (52-60)",              CAT_DUNGEONS, BOTH, 230,    458.32f,    26.52f,  -70.67f, 4.95f },
    { "Lower Blackrock Spire (55-60)",         CAT_DUNGEONS, BOTH, 229,     78.24f,  -239.34f,   55.34f, 4.78f },
    { "Upper Blackrock Spire (55-60)",         CAT_DUNGEONS, BOTH, 229,    138.73f,  -318.18f,   70.96f, 0.12f },
    { "Dire Maul: East (55-60)",               CAT_DUNGEONS, BOTH, 429,   -201.11f,  -328.66f,   -2.72f, 5.22f },
    { "Dire Maul: West (57-60)",               CAT_DUNGEONS, BOTH, 429,    -67.36f,   163.34f,   -3.46f, 2.14f },
    { "Dire Maul: North (57-60)",              CAT_DUNGEONS, BOTH, 429,    255.25f,   -16.06f,   -2.59f, 4.70f },
    { "Scholomance (58-60)",                   CAT_DUNGEONS, BOTH, 0,     1269.64f, -2556.21f,   93.61f, 0.62f },
    { "Stratholme (58-60)",                    CAT_DUNGEONS, BOTH, 329,   3387.95f, -3380.34f,  142.76f, 0.01f },
    { "Ruins of Lordaeron (WoW Forever)",      CAT_DUNGEONS, BOTH, 2999,  1804.20f,   149.20f,   70.40f, 4.70f },
    { "The Hall of Thanes (WoW Forever)",      CAT_DUNGEONS, BOTH, 3065,   -95.60f,    -0.20f,  510.90f, 0.00f },
    // raids: inside at the entrance (Zul'Gurub: outside the gate)
    { "Zul'Gurub",                             CAT_RAIDS,   BOTH,  0,   -11916.70f, -1215.72f,   92.29f, 4.72f },
    { "Molten Core",                           CAT_RAIDS,   BOTH,  409,   1091.89f,  -466.98f, -105.08f, 3.14f },
    { "Onyxia's Lair",                         CAT_RAIDS,   BOTH,  249,     29.16f,   -71.34f,   -8.18f, 4.44f },
    { "Blackwing Lair",                        CAT_RAIDS,   BOTH,  469,  -7672.32f, -1107.05f,  396.65f, 0.79f },
    { "Ruins of Ahn'Qiraj",                    CAT_RAIDS,   BOTH,  509,  -8437.74f,  1516.91f,   31.91f, 2.73f },
    { "Temple of Ahn'Qiraj",                   CAT_RAIDS,   BOTH,  531,  -8213.48f,  2016.00f,  129.07f, 1.28f },
    { "Naxxramas",                             CAT_RAIDS,   BOTH,  533,   3005.87f, -3435.01f,  293.88f, 0.00f },
};

// a greeting text the client knows ("Greetings, $n."): an unknown text id keeps the client from opening the window
uint32 const GREETING_TEXT = 68;
uint32 const ACTION_MAIN = 100;
// players who typed `.hyjal teleport`: their next Wayfinder menu opens on the Teleport list
std::mutex OpenTeleportLock;
std::set<ObjectGuid> OpenTeleportSet;
void MarkTeleportList(ObjectGuid guid) { std::lock_guard lock(OpenTeleportLock); OpenTeleportSet.insert(guid); }
bool TakeTeleportList(ObjectGuid guid) { std::lock_guard lock(OpenTeleportLock); return OpenTeleportSet.erase(guid) != 0; }
uint32 const ACTION_TELEPORT = 105;
uint32 const ACTION_GIFT = 106;
uint32 const ACTION_TRAIN = 102;
uint32 const ACTION_RESET_TALENTS = 103;
uint32 const ACTION_RESET_LEGACY = 104;
uint32 const ACTION_VENDOR = 101;   // sell loot and repair anywhere (bag space in dungeons)
uint32 const ACTION_DESTINATION = 1000;   // + index in Destinations
uint32 const ACTION_HOSTILE_DESTINATION = 2000; // + index; separate from own/neutral destinations
uint32 const WAYFINDER_ENTRY = 900100;

// Reuse actual class trainers, preserving prices, level/skill prerequisites and native purchase checks.
uint32 ClassTrainerId(Player const* player)
{
    switch (player->GetClass())
    {
        case CLASS_WARRIOR: return 23;
        case CLASS_PALADIN: return 29;
        case CLASS_HUNTER: return 20;
        case CLASS_ROGUE: return 26;
        case CLASS_PRIEST: return 8;
        case CLASS_SHAMAN: return 10;
        case CLASS_MAGE: return 1;
        case CLASS_WARLOCK: return 14;
        case CLASS_DRUID: return 17;
        default: return 0;
    }
}

bool IsCategory(uint32 action)
{
    return action >= CAT_CITIES && action <= CAT_HOSTILE;
}

bool Allowed(Player const* player, Destination const& d)
{
    return d.Side == BOTH || (d.Side == ALLY) == (player->GetTeam() == ALLIANCE);
}

bool IsHostileDestination(Player const* player, Destination const& d)
{
    return d.Side != BOTH && !Allowed(player, d) && (d.Category == CAT_CITIES || d.Category == CAT_STARTS);
}
}

// Character-specific progression menus, shared by the Hyjal utility.
namespace HyjalPacekeeper
{
using HyjalAccountSettings::Rate;

struct RateMenu
{
    Rate Kind;
    char const* Name;
    char const* Help;
};

RateMenu const Menus[] =
{
    { Rate::Xp,         "Experience",     "kills, quests and exploring" },
    { Rate::Loot,       "Drop rate",      "items from creatures; in a group the leader's rate counts" },
    { Rate::Weapon,     "Weapon skills",  "weapon skill gains" },
    { Rate::Defense,    "Defense",        "defense skill gains" },
    { Rate::Gathering,  "Gathering",      "mining, herbalism and skinning skill gains" },
    { Rate::Yield,      "Gathering yield", "ore, herbs and leather from each node or skin" },
    { Rate::Crafting,   "Professions",    "crafting skill gains" },
    { Rate::Gold,       "Gold",           "gold from looting and quest rewards" },
    { Rate::Reputation, "Reputation",     "reputation gains" },
    { Rate::Rested,     "Rested XP",      "rested experience earned in inns, cities and while logged out" },
};

uint32 const ACTION_MAIN = 5000;
uint32 const ACTION_MENU = 5100;     // + index in Menus
uint32 const ACTION_SET = 6000;     // + index in Menus * 16 + rate
}

class hyjal_teleporter : public CreatureScript
{
public:
    hyjal_teleporter() : CreatureScript("hyjal_teleporter") { }

    struct hyjal_teleporterAI : public ScriptedAI
    {
        hyjal_teleporterAI(Creature* creature) : ScriptedAI(creature) { }

        void ShowPaceMenu(Player* player)
        {
            ClearGossipMenuFor(player);
            uint32 index = 0;
            for (HyjalPacekeeper::RateMenu const& m : HyjalPacekeeper::Menus)
            {
                uint8 const current = HyjalAccountSettings::CurrentRate(player, m.Kind);
                AddGossipItemFor(player, GossipOptionNpc::None, Trinity::StringFormat("|cff7a1f00{}|r - {}x", m.Name, current),
                    GOSSIP_SENDER_MAIN, HyjalPacekeeper::ACTION_MENU + index++);
            }
            AddGossipItemFor(player, GossipOptionNpc::None, "<- Back to Hyjal", GOSSIP_SENDER_MAIN, HyjalTeleporter::ACTION_MAIN);
            SendGossipMenuFor(player, HyjalTeleporter::GREETING_TEXT, me->GetGUID());
        }

        void ShowPaceRates(Player* player, uint32 index)
        {
            HyjalPacekeeper::RateMenu const& m = HyjalPacekeeper::Menus[index];
            uint8 const current = HyjalAccountSettings::CurrentRate(player, m.Kind);
            uint8 const max = HyjalAccountSettings::RateMax(m.Kind);
            ClearGossipMenuFor(player);
            for (uint8 rate = m.Kind == HyjalAccountSettings::Rate::Xp ? 0 : 1; rate <= max; ++rate)
            {
                std::string text = std::to_string(rate) + "x " + m.Name;
                if (rate == 0)
                    text = "0x Experience - stop earning XP (keep your level)";
                else if (rate == 1)
                    text += " - Classic";
                else if (m.Kind == HyjalAccountSettings::Rate::Rested)
                    text += " - faster";
                else if (rate == max)
                    text += " - server rate";
                if (rate == current)
                    text = "|cff1f6f00" + text + " (current)|r";
                AddGossipItemFor(player, GossipOptionNpc::None, text, GOSSIP_SENDER_MAIN, HyjalPacekeeper::ACTION_SET + index * 16 + rate);
            }
            AddGossipItemFor(player, GossipOptionNpc::None, Trinity::StringFormat("<- Back ({})", m.Help), GOSSIP_SENDER_MAIN, HyjalPacekeeper::ACTION_MAIN);
            SendGossipMenuFor(player, HyjalTeleporter::GREETING_TEXT, me->GetGUID());
        }


        void ShowTeleportMenu(Player* player)
        {
            ClearGossipMenuFor(player);
            AddGossipItemFor(player, GossipOptionNpc::None, "|cff0070ddFaction capitals|r", GOSSIP_SENDER_MAIN, HyjalTeleporter::CAT_CITIES);
            AddGossipItemFor(player, GossipOptionNpc::None, "|cff0070ddStarting zones|r", GOSSIP_SENDER_MAIN, HyjalTeleporter::CAT_STARTS);
            AddGossipItemFor(player, GossipOptionNpc::None, "|cff0070ddNeutral towns|r", GOSSIP_SENDER_MAIN, HyjalTeleporter::CAT_NEUTRAL);
            AddGossipItemFor(player, GossipOptionNpc::None, "|cff0070ddDungeons|r", GOSSIP_SENDER_MAIN, HyjalTeleporter::CAT_DUNGEONS);
            AddGossipItemFor(player, GossipOptionNpc::None, "|cff0070ddRaids|r", GOSSIP_SENDER_MAIN, HyjalTeleporter::CAT_RAIDS);
            AddGossipItemFor(player, GossipOptionNpc::None, "|cff920c0cHostile territory|r - enemy capitals and starting zones", GOSSIP_SENDER_MAIN, HyjalTeleporter::CAT_HOSTILE);
            AddGossipItemFor(player, GossipOptionNpc::None, "<- Back to Hyjal", GOSSIP_SENDER_MAIN, HyjalTeleporter::ACTION_MAIN);
            SendGossipMenuFor(player, HyjalTeleporter::GREETING_TEXT, me->GetGUID());
        }

        void ShowSupporter(Player* player)
        {
            ClearGossipMenuFor(player);
            if (!HyjalSupporter::Allowed(player))
            {
                CloseGossipMenuFor(player);
                return;
            }
            uint32 chosen = HyjalSupporter::Selected(player);
            for (uint32 index = 0; index < std::size(HyjalSupporter::Effects); ++index)
            {
                std::string label = HyjalSupporter::Effects[index].Name;
                if (index == chosen)
                    label += " (selected)";
                AddGossipItemFor(player, GossipOptionNpc::None, label,
                    GOSSIP_SENDER_MAIN, HyjalSupporter::Choose + index);
            }
            AddGossipItemFor(player, GossipOptionNpc::None, "<- Back to Hyjal",
                GOSSIP_SENDER_MAIN, HyjalTeleporter::ACTION_MAIN);
            SendGossipMenuFor(player, HyjalTeleporter::GREETING_TEXT, me->GetGUID());
        }

        void ShowMain(Player* player)
        {
            ClearGossipMenuFor(player);
            if (HyjalSupporter::Allowed(player))
                AddGossipItemFor(player, GossipOptionNpc::None,
                    "|TInterface\\Icons\\INV_Shirt_08:18|t Supporter effects",
                    GOSSIP_SENDER_MAIN, HyjalSupporter::Menu);
            if (HyjalAccountSettings::TeleportEnabled(player))
            {
                WorldLocation landing;
                char const* zone = nullptr;
                if (HyjalWinterGift::ActiveGiftLanding(player, landing, &zone))
                    AddGossipItemFor(player, GossipOptionNpc::None,
                        Trinity::StringFormat("|TInterface\\Icons\\INV_Holiday_Christmas_Present_01:18|t Winter Veil Gift - {}", zone),
                        GOSSIP_SENDER_MAIN, HyjalTeleporter::ACTION_GIFT);
            }
            if (HyjalAccountSettings::TeleportEnabled(player))
                AddGossipItemFor(player, GossipOptionNpc::None, "|cff0070ddTeleport|r", GOSSIP_SENDER_MAIN, HyjalTeleporter::ACTION_TELEPORT);
            AddGossipItemFor(player, GossipOptionNpc::None, "Leveling options - this character", GOSSIP_SENDER_MAIN, HyjalPacekeeper::ACTION_MAIN);
            if (HyjalAccountSettings::TeleportEnabled(player))
            {
                if (HyjalTeleporter::ClassTrainerId(player))
                {
                    AddGossipItemFor(player, GossipOptionNpc::Trainer, "Train my class abilities", GOSSIP_SENDER_MAIN, HyjalTeleporter::ACTION_TRAIN);
                    AddGossipItemFor(player, GossipOptionNpc::TalentMaster, "Reset my talents", GOSSIP_SENDER_MAIN, HyjalTeleporter::ACTION_RESET_TALENTS);
                    AddGossipItemFor(player, GossipOptionNpc::None, "Reset my Legacy perks", GOSSIP_SENDER_MAIN, HyjalTeleporter::ACTION_RESET_LEGACY);
                }
                AddGossipItemFor(player, GossipOptionNpc::Vendor, "Sell your loot and repair your gear", GOSSIP_SENDER_MAIN, HyjalTeleporter::ACTION_VENDOR);
            }
            SendGossipMenuFor(player, HyjalTeleporter::GREETING_TEXT, me->GetGUID());
        }

        bool OnGossipHello(Player* player) override
        {
            TC_LOG_INFO("scripts", "Hyjal: menu for {}", player->GetName());
            if (HyjalTeleporter::TakeTeleportList(player->GetGUID()) && HyjalAccountSettings::TeleportEnabled(player))
            {
                ShowTeleportMenu(player);
                return true;
            }
            ShowMain(player);
            return true;
        }

        bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 listId) override
        {
            uint32 const action = GetGossipActionFor(player, listId);
            if (action == HyjalSupporter::Menu ||
                (action >= HyjalSupporter::Choose && action < HyjalSupporter::Choose + std::size(HyjalSupporter::Effects)))
            {
                if (!HyjalSupporter::Allowed(player) || !player->IsAlive() || player->IsInCombat()
                    || !player->IsWithinDistInMap(me, INTERACTION_DISTANCE))
                {
                    CloseGossipMenuFor(player);
                    return true;
                }
                if (action != HyjalSupporter::Menu)
                {
                    HyjalSupporter::Set(player, action - HyjalSupporter::Choose);
                    me->Whisper("Effect saved. Equip your Royal Golden Supporter's Shirt to display it.", LANG_UNIVERSAL, player);
                }
                ShowSupporter(player);
                return true;
            }
            bool const paceAction = action == HyjalPacekeeper::ACTION_MAIN
                || (action >= HyjalPacekeeper::ACTION_MENU && action < HyjalPacekeeper::ACTION_MENU + std::size(HyjalPacekeeper::Menus))
                || (action >= HyjalPacekeeper::ACTION_SET && action < HyjalPacekeeper::ACTION_SET + std::size(HyjalPacekeeper::Menus) * 16);
            if (paceAction)
            {
                if (!player->IsAlive() || player->IsInCombat() || player->IsInFlight()
                    || !player->IsWithinDistInMap(me, INTERACTION_DISTANCE) || HyjalAccountSettings::SettingsLocked(player))
                {
                    CloseGossipMenuFor(player);
                    me->Whisper(HyjalAccountSettings::SettingsLocked(player)
                        ? "This character's leveling options are locked. Lone Wolf characters stay at their locked rates."
                        : "You cannot change leveling options right now.", LANG_UNIVERSAL, player);
                    return true;
                }
                uint32 const menus = std::size(HyjalPacekeeper::Menus);
                if (action == HyjalPacekeeper::ACTION_MAIN)
                {
                    ShowPaceMenu(player);
                    return true;
                }
                if (action >= HyjalPacekeeper::ACTION_MENU && action < HyjalPacekeeper::ACTION_MENU + menus)
                {
                    ShowPaceRates(player, action - HyjalPacekeeper::ACTION_MENU);
                    return true;
                }
                if (action < HyjalPacekeeper::ACTION_SET || action >= HyjalPacekeeper::ACTION_SET + menus * 16)
                {
                    CloseGossipMenuFor(player);
                    return true;
                }
                uint32 const index = (action - HyjalPacekeeper::ACTION_SET) / 16;
                uint8 const rate = uint8((action - HyjalPacekeeper::ACTION_SET) % 16);
                HyjalPacekeeper::RateMenu const& m = HyjalPacekeeper::Menus[index];
                if (!HyjalAccountSettings::SetRate(player, m.Kind, rate))
                {
                    CloseGossipMenuFor(player);
                    me->Whisper("Your pace can't be changed.", LANG_UNIVERSAL, player);
                    return true;
                }
                ChatHandler(player->GetSession()).PSendSysMessage(m.Kind == HyjalAccountSettings::Rate::Xp && rate == 0
                    ? "|cffe9c46a[Hyjal]|r %s no longer earns experience. Use .hyjal > Leveling options to earn XP again."
                    : "|cffe9c46a[Hyjal]|r %s: %s is now %ux, right away, for this character only (hyjal.gg Game settings shows it too).",
                    player->GetName().c_str(), m.Name, uint32(rate));
                ShowPaceMenu(player);
                return true;
            }
            if (action != HyjalTeleporter::ACTION_MAIN && !HyjalAccountSettings::TeleportEnabled(player))
            {
                CloseGossipMenuFor(player);
                return true;
            }
            if (action == HyjalTeleporter::ACTION_TRAIN || action == HyjalTeleporter::ACTION_RESET_TALENTS
                || action == HyjalTeleporter::ACTION_RESET_LEGACY)
            {
                if (!player->IsAlive() || player->IsInCombat() || player->IsInFlight()
                    || !player->IsWithinDistInMap(me, INTERACTION_DISTANCE) || !HyjalTeleporter::ClassTrainerId(player))
                {
                    CloseGossipMenuFor(player);
                    return true;
                }
                CloseGossipMenuFor(player);
                if (action == HyjalTeleporter::ACTION_TRAIN)
                    player->GetSession()->SendTrainerList(me, HyjalTeleporter::ClassTrainerId(player));
                else if (action == HyjalTeleporter::ACTION_RESET_TALENTS)
                    player->SendRespecWipeConfirm(me->GetGUID(), player->GetNextResetTalentsCost(), SPEC_RESET_TALENTS);
                else
                    ChatHandler(player->GetSession()).SendSysMessage(HyjalAccountSettings::ResetLegacyPerks(player)
                        ? "Your Legacy perks are reset. Spend the points again in the Legacy window."
                        : "You have no Legacy perks to reset.");
                return true;
            }
            if (action == HyjalTeleporter::ACTION_GIFT)
            {
                CloseGossipMenuFor(player);
                if (!player->IsAlive() || player->IsInCombat() || player->IsInFlight() || player->InBattleground()
                    || player->InArena() || !player->IsWithinDistInMap(me, INTERACTION_DISTANCE))
                {
                    me->Whisper("You cannot teleport right now.", LANG_UNIVERSAL, player);
                    return true;
                }
                WorldLocation landing;
                if (!HyjalWinterGift::ActiveGiftLanding(player, landing) || !player->TeleportTo(landing))
                    me->Whisper("Gift travel is unavailable right now. Reopen the menu to check for an active gift.", LANG_UNIVERSAL, player);
                else if (me->IsSummon())
                    me->DespawnOrUnsummon(1s);
                return true;
            }
            if (action == HyjalTeleporter::ACTION_TELEPORT)
            {
                ShowTeleportMenu(player);
                return true;
            }
            if (HyjalTeleporter::IsCategory(action))
            {
                ClearGossipMenuFor(player);
                bool const hostile = action == HyjalTeleporter::CAT_HOSTILE;
                uint32 index = 0;
                for (HyjalTeleporter::Destination const& d : HyjalTeleporter::Destinations)
                {
                    if (hostile ? HyjalTeleporter::IsHostileDestination(player, d)
                        : d.Category == action && HyjalTeleporter::Allowed(player, d))
                    {
                        if (hostile)
                            AddGossipItemFor(player, GossipOptionNpc::None, std::string("|cff920c0c") + d.Name + "|r", GOSSIP_SENDER_MAIN,
                                HyjalTeleporter::ACTION_HOSTILE_DESTINATION + index,
                                "Travel to an outdoor landing in enemy territory?", 0, false);
                        else
                            AddGossipItemFor(player, GossipOptionNpc::None, std::string("Teleport to ") + d.Name, GOSSIP_SENDER_MAIN,
                                HyjalTeleporter::ACTION_DESTINATION + index);
                    }
                    ++index;
                }
                AddGossipItemFor(player, GossipOptionNpc::None, "<- Back to Teleport", GOSSIP_SENDER_MAIN, HyjalTeleporter::ACTION_TELEPORT);
                SendGossipMenuFor(player, HyjalTeleporter::GREETING_TEXT, me->GetGUID());
                return true;
            }
            if (action == HyjalTeleporter::ACTION_MAIN)
            {
                ShowMain(player);
                return true;
            }
            if (action == HyjalTeleporter::ACTION_VENDOR)
            {
                CloseGossipMenuFor(player);
                player->GetSession()->SendListInventory(me->GetGUID());
                return true;
            }

            CloseGossipMenuFor(player);
            bool const hostile = action >= HyjalTeleporter::ACTION_HOSTILE_DESTINATION
                && action < HyjalTeleporter::ACTION_HOSTILE_DESTINATION + std::size(HyjalTeleporter::Destinations);
            uint32 const base = hostile ? HyjalTeleporter::ACTION_HOSTILE_DESTINATION : HyjalTeleporter::ACTION_DESTINATION;
            if (action < base || action - base >= std::size(HyjalTeleporter::Destinations))
                return true;
            HyjalTeleporter::Destination const& d = HyjalTeleporter::Destinations[action - base];
            if (hostile ? !HyjalTeleporter::IsHostileDestination(player, d) : !HyjalTeleporter::Allowed(player, d))
                return true;
            if (!player->IsAlive() || player->IsInCombat() || player->IsInFlight() || player->InBattleground() || player->InArena()
                || !player->IsWithinDistInMap(me, INTERACTION_DISTANCE))
            {
                me->Whisper("You cannot teleport right now.", LANG_UNIVERSAL, player);
                return true;
            }
            WorldLocation landing(d.Map, d.X, d.Y, d.Z, d.O);
            if (hostile)
            {
                // The six faction capitals and their six starting zones share outdoor trailheads.
                static constexpr uint32 zones[] = { 12, 1, 141, 14, 215, 85, 12, 1, 141, 14, 85, 215 };
                uint32 const index = action - base;
                if (index >= std::size(zones) || !HyjalWinterGift::OutdoorLanding(player, zones[index], landing))
                {
                    me->Whisper("An outdoor landing is unavailable right now.", LANG_UNIVERSAL, player);
                    return true;
                }
            }
            if (!player->TeleportTo(landing))
            {
                ChatHandler(player->GetSession()).PSendSysMessage("|cffe9c46a[Hyjal]|r You can't enter %s right now. Raids need a raid group, "
                    "and some instances have a level requirement.", d.Name);
                return true;
            }
            // a Wayfinder brought by .hyjal leaves once it has sent the player off
            if (me->IsSummon())
                me->DespawnOrUnsummon(1s);
            return true;
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new hyjal_teleporterAI(creature);
    }
};

// `.hyjal`: every player (same permission as the `.bot` commands). The Wayfinder standing next to the player is used, or one
// steps up for two minutes, and its menu opens.
// `.buff` / `.debuff`: the owner's fun command, only for the owner character (set OwnerGuid below to your character guid; GM level 3).
// `.buff` gives the selected unit (player or creature; no selection = yourself) every positive buff for one hour: the class and
// world buffs below plus every buff of a usable consumable in the item data (potions, elixirs, flasks, scrolls, food, drinks,
// jujus...), each at its highest rank, every bonus multiplied by the power (`.buff` = 5x, `.buff 10` ... `.buff 50`). Shapeshifts, transforms, mounts, stealth/invisibility, flying and anything harmful are
// left out. `.debuff` removes exactly those auras again.
#include "ItemTemplate.h"
#include "ObjectMgr.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include <unordered_set>
namespace HyjalBuffs
{
uint32 const Listed[] =
{
    // priest
    21564, 27681, 27683, 10952, 10901, 6346, 10060, 25315,
    // mage
    23028, 10170, 22783, 13033, 10193,
    // druid
    21850, 9910, 29166, 9858,
    // paladin
    25898, 25916, 25918, 25890, 25899, 25895, 20914,
    // shaman, warlock, hunter, warrior
    10432, 546, 131, 11735, 5697, 2970, 20906, 25296, 25289,
    // world buffs, Darkmoon Faire, holidays
    22888, 15366, 24425, 16609, 22817, 22818, 22820, 23768, 23735, 23737, 23738, 23766, 23767, 23769, 26393,
    // flasks, elixirs, jujus, Zanza, food, protection potions
    17628, 17626, 17627, 17629, 11405, 17538, 17539, 11474, 26276, 21920, 24363, 11348, 3593, 24382, 24383,
    16323, 16329, 25661, 18125, 15852, 11371, 17549, 17543, 17544, 17545, 17546, 17548
};
ObjectGuid::LowType const OwnerGuid = 7;     // the owner character (change to yours)
uint32 const OwnerAccount = 5;
Milliseconds const Duration = 1h;

bool Harmful(SpellInfo const* info)
{
    static AuraType const banned[] =
    {
        SPELL_AURA_MOD_SHAPESHIFT, SPELL_AURA_TRANSFORM, SPELL_AURA_MOUNTED, SPELL_AURA_MOD_STEALTH, SPELL_AURA_MOD_INVISIBILITY,
        SPELL_AURA_FLY, SPELL_AURA_PERIODIC_DAMAGE, SPELL_AURA_MOD_FEAR, SPELL_AURA_MOD_CONFUSE, SPELL_AURA_MOD_STUN,
        SPELL_AURA_MOD_ROOT, SPELL_AURA_MOD_PACIFY, SPELL_AURA_MOD_SILENCE, SPELL_AURA_MOD_POSSESS, SPELL_AURA_CONTROL_VEHICLE,
        SPELL_AURA_PHASE, SPELL_AURA_MOD_FACTION, SPELL_AURA_MOD_SCALE, SPELL_AURA_PERIODIC_TRIGGER_SPELL
    };
    for (AuraType type : banned)
        if (info->HasAura(type))
            return true;
    return info->IsPassive() || info->IsChanneled() || !info->IsPositive();
}

// Apply only the non-movement effects of each buff. Mixed stat/world buffs keep
// stamina, health and combat haste; pure movement and feather-fall spells have an empty mask.
uint32 AllowedEffects(SpellInfo const* info)
{
    uint32 mask = 0;
    for (SpellEffectInfo const& effect : info->GetEffects())
    {
        if (!effect.IsAura() || effect.EffectIndex >= 32)
            continue;
        switch (effect.ApplyAuraName)
        {
            case SPELL_AURA_MOD_INCREASE_SPEED:
            case SPELL_AURA_MOD_INCREASE_MOUNTED_SPEED:
            case SPELL_AURA_MOD_DECREASE_SPEED:
            case SPELL_AURA_MOD_INCREASE_SWIM_SPEED:
            case SPELL_AURA_MOD_SPEED_ALWAYS:
            case SPELL_AURA_MOD_MOUNTED_SPEED_ALWAYS:
            case SPELL_AURA_MOD_SPEED_NOT_STACK:
            case SPELL_AURA_MOD_MOUNTED_SPEED_NOT_STACK:
            case SPELL_AURA_USE_NORMAL_MOVEMENT_SPEED:
            case SPELL_AURA_MOD_INCREASE_VEHICLE_FLIGHT_SPEED:
            case SPELL_AURA_MOD_INCREASE_MOUNTED_FLIGHT_SPEED:
            case SPELL_AURA_MOD_INCREASE_FLIGHT_SPEED:
            case SPELL_AURA_MOD_MOUNTED_FLIGHT_SPEED_ALWAYS:
            case SPELL_AURA_MOD_VEHICLE_SPEED_ALWAYS:
            case SPELL_AURA_MOD_FLIGHT_SPEED_NOT_STACK:
            case SPELL_AURA_MOD_SPEED_SLOW_ALL:
            case SPELL_AURA_MOD_MINIMUM_SPEED:
            case SPELL_AURA_MOD_SPEED_NO_CONTROL:
            case SPELL_AURA_MOD_TAXI_FLIGHT_SPEED:
            case SPELL_AURA_MOD_MINIMUM_SPEED_RATE:
            case SPELL_AURA_FEATHER_FALL:
                break;
            default:
                mask |= 1u << effect.EffectIndex;
                break;
        }
    }
    return mask;
}

bool Boosts(SpellInfo const* info)
{
    static std::unordered_set<uint32> const good =
    {
        SPELL_AURA_MOD_STAT, SPELL_AURA_MOD_TOTAL_STAT_PERCENTAGE, SPELL_AURA_MOD_PERCENT_STAT, SPELL_AURA_MOD_RESISTANCE,
        SPELL_AURA_MOD_RESISTANCE_PCT, SPELL_AURA_MOD_BASE_RESISTANCE_PCT, SPELL_AURA_MOD_ATTACK_POWER, SPELL_AURA_MOD_ATTACK_POWER_PCT,
        SPELL_AURA_MOD_RANGED_ATTACK_POWER, SPELL_AURA_MOD_RANGED_ATTACK_POWER_PCT, SPELL_AURA_MOD_DAMAGE_DONE,
        SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, SPELL_AURA_MOD_HEALING_DONE, SPELL_AURA_MOD_HEALING_DONE_PERCENT,
        SPELL_AURA_MOD_SPELL_DAMAGE_OF_STAT_PERCENT, SPELL_AURA_MOD_INCREASE_HEALTH, SPELL_AURA_MOD_INCREASE_HEALTH_2,
        SPELL_AURA_MOD_INCREASE_HEALTH_PERCENT, SPELL_AURA_MOD_INCREASE_ENERGY, SPELL_AURA_MOD_INCREASE_ENERGY_PERCENT,
        SPELL_AURA_MOD_POWER_REGEN, SPELL_AURA_MOD_POWER_REGEN_PERCENT, SPELL_AURA_MOD_REGEN, SPELL_AURA_MOD_MANA_REGEN_INTERRUPT,
        SPELL_AURA_PERIODIC_HEAL, SPELL_AURA_OBS_MOD_HEALTH, SPELL_AURA_OBS_MOD_POWER, SPELL_AURA_MOD_INCREASE_SPEED,
        SPELL_AURA_MOD_SPEED_ALWAYS, SPELL_AURA_MOD_INCREASE_SWIM_SPEED, SPELL_AURA_MOD_MELEE_HASTE, SPELL_AURA_MOD_RANGED_HASTE,
        SPELL_AURA_MOD_ATTACKSPEED, SPELL_AURA_MELEE_SLOW, SPELL_AURA_HASTE_SPELLS, SPELL_AURA_MOD_CASTING_SPEED_NOT_STACK,
        SPELL_AURA_MOD_CRIT_PCT, SPELL_AURA_MOD_SPELL_CRIT_CHANCE, SPELL_AURA_MOD_HIT_CHANCE, SPELL_AURA_MOD_SPELL_HIT_CHANCE,
        SPELL_AURA_MOD_DODGE_PERCENT, SPELL_AURA_MOD_PARRY_PERCENT, SPELL_AURA_MOD_BLOCK_PERCENT, SPELL_AURA_SCHOOL_ABSORB,
        SPELL_AURA_DAMAGE_SHIELD, SPELL_AURA_MOD_RATING, SPELL_AURA_MOD_SKILL, SPELL_AURA_WATER_BREATHING, SPELL_AURA_WATER_WALK,
        SPELL_AURA_FEATHER_FALL, SPELL_AURA_MOD_POWER_COST_SCHOOL_PCT
    };
    for (SpellEffectInfo const& effect : info->GetEffects())
        if (effect.IsAura() && good.count(effect.ApplyAuraName) && info->IsPositiveEffect(effect.EffectIndex))
            return true;
    return false;
}

// Keep the full legacy candidate list for cleanup, even when AllowedEffects now excludes a spell.
// Built once: listed buffs plus every consumable buff, highest rank, no duplicates.
std::vector<uint32> const& All()
{
    static std::vector<uint32> const all = []
    {
        std::vector<uint32> list;
        std::unordered_set<uint32> seen;
        auto add = [&](uint32 spellId, bool checkBoost)
        {
            SpellInfo const* info = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
            if (!info)
                return;
            if (info->IsRanked())
                if (SpellInfo const* last = info->GetLastRankSpell())
                    info = last;
            if (Harmful(info) || (checkBoost && !Boosts(info)) || !seen.insert(info->Id).second)
                return;
            list.push_back(info->Id);
        };
        for (uint32 spellId : Listed)
            add(spellId, false);
        for (auto const& [itemId, item] : sObjectMgr->GetItemTemplateStore())
        {
            if (item.GetClass() != ITEM_CLASS_CONSUMABLE)
                continue;
            for (ItemEffectEntry const* effect : item.Effects)
                if (effect && effect->TriggerType == ITEM_SPELLTRIGGER_ON_USE && effect->SpellID > 0)
                    add(uint32(effect->SpellID), true);
        }
        TC_LOG_INFO("misc", "Hyjal .buff: {} legacy candidates ({} listed, the rest from consumables)", list.size(), std::size(Listed));
        return list;
    }();
    return all;
}

bool IsOwner(ChatHandler* handler)
{
    Player* player = handler->GetPlayer();
    WorldSession* session = handler->GetSession();
    if (player && session && player->GetGUID().GetCounter() == OwnerGuid && session->GetAccountId() == OwnerAccount
        && session->GetSecurity() >= SEC_ADMINISTRATOR)
        return true;
    handler->SendSysMessage("This command is not available.");
    handler->SetSentErrorMessage(true);
    return false;
}
}

class hyjal_buff_command : public CommandScript
{
public:
    hyjal_buff_command() : CommandScript("hyjal_buff_command") { }

    std::span<Trinity::ChatCommands::ChatCommandBuilder const> GetCommands() const override
    {
        static Trinity::ChatCommands::ChatCommandTable commands =
        {
            { "buff", HandleBuff, rbac::RBAC_PERM_COMMAND_AURA, Trinity::ChatCommands::Console::No },
            { "debuff", HandleDebuff, rbac::RBAC_PERM_COMMAND_AURA, Trinity::ChatCommands::Console::No },
        };
        return commands;
    }

    static bool HandleBuff(ChatHandler* handler, Optional<uint32> power)
    {
        if (!HyjalBuffs::IsOwner(handler))
            return false;
        int32 const factor = int32(std::clamp<uint32>(power.value_or(5), 1, 50));
        Unit* target = handler->getSelectedUnit();   // the player itself when nothing is selected
        if (!target || !target->IsAlive())
        {
            handler->SendSysMessage("Select a living player or creature (or nothing, for yourself).");
            handler->SetSentErrorMessage(true);
            return false;
        }
        Player* caster = handler->GetPlayer();
        uint32 applied = 0;
        for (uint32 spellId : HyjalBuffs::All())
        {
            // Also clear movement/slow-fall effects left by an older .buff invocation.
            target->RemoveAurasDueToSpell(spellId);
            SpellInfo const* info = sSpellMgr->GetSpellInfo(spellId, caster->GetMap()->GetDifficultyID());
            uint32 const effectMask = info ? HyjalBuffs::AllowedEffects(info) : 0;
            if (!effectMask)
                continue;
            if (Aura* aura = caster->AddAura(info, effectMask, target))
            {
                aura->SetMaxDuration(int32(HyjalBuffs::Duration.count()));
                aura->SetDuration(int32(HyjalBuffs::Duration.count()));
                // every bonus times the power; only positive amounts, so drawbacks and percentages below 0 are not made worse
                if (factor > 1)
                    for (AuraEffect* effect : aura->GetAuraEffects())
                        if (effect && effect->GetAmount() > 0)
                            effect->ChangeAmount(effect->GetAmount() * factor);
                ++applied;
            }
        }
        target->SetFullHealth();
        if (target->GetPowerType() == POWER_MANA)
            target->SetFullPower(POWER_MANA);
        handler->PSendSysMessage("|cffe9c46a[Hyjal]|r %s got %u buffs at %dx power for one hour.", target->GetName().c_str(), applied, factor);
        if (Player* buffed = target->ToPlayer(); buffed && buffed != caster)
            ChatHandler(buffed->GetSession()).PSendSysMessage("|cffe9c46a[Hyjal]|r %s blessed you with %u buffs at %dx power for one hour. Go wild!",
                caster->GetName().c_str(), applied, factor);
        return true;
    }

    static bool HandleDebuff(ChatHandler* handler)
    {
        if (!HyjalBuffs::IsOwner(handler))
            return false;
        Unit* target = handler->getSelectedUnit();
        if (!target)
            return false;
        uint32 removed = 0;
        for (uint32 spellId : HyjalBuffs::All())
            if (target->HasAura(spellId))
            {
                target->RemoveAurasDueToSpell(spellId);
                ++removed;
            }
        handler->PSendSysMessage("|cffe9c46a[Hyjal]|r Removed %u buffs from %s.", removed, target->GetName().c_str());
        return true;
    }
};

class hyjal_teleport_command : public CommandScript
{
public:
    hyjal_teleport_command() : CommandScript("hyjal_teleport_command") { }

    std::span<Trinity::ChatCommands::ChatCommandBuilder const> GetCommands() const override
    {
        // .hyjal opens the Hyjal menu; .hyjal teleport opens its Teleport list
        static Trinity::ChatCommands::ChatCommandTable hyjalCommands =
        {
            { "teleport", HandleTeleportList, rbac::RBAC_PERM_JOIN_NORMAL_BG, Trinity::ChatCommands::Console::No },
            { "", HandleTeleport, rbac::RBAC_PERM_JOIN_NORMAL_BG, Trinity::ChatCommands::Console::No },
        };
        static Trinity::ChatCommands::ChatCommandTable commands =
        {
            { "hyjal", hyjalCommands },
            // .teleport does the same as .hyjal (opens the Hyjal menu)
            { "teleport", HandleTeleport, rbac::RBAC_PERM_JOIN_NORMAL_BG, Trinity::ChatCommands::Console::No },
            { "hyjalheight", HandleHeight, rbac::RBAC_PERM_COMMAND_GO, Trinity::ChatCommands::Console::Yes },
            { "hyjalterrain", HandleTerrain, rbac::RBAC_PERM_COMMAND_GO, Trinity::ChatCommands::Console::Yes },
        };
        return commands;
    }

    static bool HandleTeleportList(ChatHandler* handler)
    {
        Player* player = handler->GetPlayer();
        if (!player)
            return false;
        if (!HyjalAccountSettings::TeleportEnabled(player))
        {
            handler->SendSysMessage("|cffe9c46a[Hyjal]|r The teleporter is turned off for this character (hyjal.gg Game settings).");
            handler->SetSentErrorMessage(true);
            return false;
        }
        HyjalTeleporter::MarkTeleportList(player->GetGUID());
        if (!HandleTeleport(handler))
        {
            HyjalTeleporter::TakeTeleportList(player->GetGUID());
            return false;
        }
        return true;
    }

    // Console-only bounded terrain probe: never moves a player or changes a spawn.
    static bool HandleTerrain(ChatHandler* handler, uint32 mapId, float x, float y, float z, float radius, uint32 divisions)
    {
        if (handler->GetPlayer() || !sMapStore.LookupEntry(mapId) || !std::isfinite(x) || !std::isfinite(y)
            || !std::isfinite(z) || !std::isfinite(radius) || radius < 0.0f || radius > 80.0f
            || divisions > 5 || (radius > 0.0f && !divisions) || !Trinity::IsValidMapCoord(x, y, z))
            return false;
        Map* map = sMapMgr->FindMap(mapId, 0);
        if (!map) return false;
        int const n = radius > 0.0f ? int(divisions) : 0;
        float const step = n ? radius / n : 0.0f;
        for (int ix = -n; ix <= n; ++ix)
            for (int iy = -n; iy <= n; ++iy)
            {
                float const px = x + ix * step, py = y + iy * step;
                if (!Trinity::IsValidMapCoord(px, py, z)) continue;
                map->LoadGrid(px, py);
                auto const& phase = PhasingHandler::GetEmptyPhaseShift();
                float const floor = map->GetHeight(phase, px, py, z, true, 1000.0f);
                PositionFullTerrainStatus terrain;
                map->GetFullTerrainStatusForPosition(phase, px, py, floor + 0.5f, terrain);
                handler->PSendSysMessage("terrain map=%u x=%.3f y=%.3f floor=%.3f grid=%.3f water=%.3f liquid=%u outdoors=%u area=%u wmo=%u",
                    mapId, px, py, floor, map->GetGridHeight(phase, px, py),
                    terrain.liquidInfo ? terrain.liquidInfo->level : INVALID_HEIGHT, uint32(terrain.liquidStatus),
                    uint32(terrain.outdoors), terrain.areaId, terrain.wmoLocation ? terrain.wmoLocation->RootId : 0);
            }
        return true;
    }

    static bool HandleHeight(ChatHandler* handler, uint32 mapId, float x, float y, float z)
    {
        if (!sMapStore.LookupEntry(mapId) || !std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)
            || !Trinity::IsValidMapCoord(x, y, z))
            return false;
        if (handler->GetPlayer()) return false; // Diagnostic is console-only.
        Map* map = sMapMgr->FindMap(mapId, 0);
        if (!map) return false;
        map->LoadGrid(x, y);
        float const height = map->GetHeight(PhasingHandler::GetEmptyPhaseShift(), x, y, z, true, 100.0f);
        handler->PSendSysMessage("height=%.6f map=%u x=%.6f y=%.6f", height, mapId, x, y);
        return true;
    }

    static bool HandleTeleport(ChatHandler* handler)
    {
        Player* player = handler->GetPlayer();
        if (!player)
            return false;
        if (!player->IsAlive() || player->IsInCombat() || player->IsInFlight() || player->InBattleground() || player->InArena())
        {
            handler->SendSysMessage("|cffe9c46a[Hyjal]|r You can't use the teleporter right now (dead, in combat, on a flight or in a battleground).");
            handler->SetSentErrorMessage(true);
            return false;
        }

        Creature* wayfinder = player->FindNearestCreature(HyjalTeleporter::WAYFINDER_ENTRY, INTERACTION_DISTANCE);
        bool const summoned = !wayfinder;
        if (summoned)
        {
            wayfinder = player->SummonCreature(HyjalTeleporter::WAYFINDER_ENTRY, player->GetNearPosition(2.0f, 0.0f), TEMPSUMMON_TIMED_DESPAWN, 2min);
            if (wayfinder)
                wayfinder->SetFacingToObject(player);
        }
        if (!wayfinder || !wayfinder->AI())
        {
            handler->SendSysMessage("|cffe9c46a[Hyjal]|r Hyjal can't reach you here.");
            handler->SetSentErrorMessage(true);
            return false;
        }

        // A Wayfinder summoned just now is not on the player's client yet (it is sent with the next map update), and the
        // client drops a gossip menu from a creature it does not know: open the menu a moment later.
        ObjectGuid const wayfinderGuid = wayfinder->GetGUID();
        auto open = [player, wayfinderGuid]()
        {
            Creature* npc = ObjectAccessor::GetCreature(*player, wayfinderGuid);
            if (!npc || !npc->AI() || !player->IsWithinDistInMap(npc, INTERACTION_DISTANCE))
                return;
            // the gossip select handler drops menus whose script id it did not see on gossip hello
            npc->LastUsedScriptID = npc->GetScriptId();
            player->PlayerTalkClass->ClearMenus();
            npc->AI()->OnGossipHello(player);
        };
        if (summoned)
            player->m_Events.AddEventAtOffset(decltype(open)(open), 750ms);
        else
            open();
        return true;
    }
};

class hyjal_lone_wolf_readiness : public WorldScript
{
public:
    hyjal_lone_wolf_readiness() : WorldScript("hyjal_lone_wolf_readiness") { }
    void OnUpdate(uint32 diff) override
    {
        if (diff < _remaining) { _remaining -= diff; return; }
        _remaining = 30000;
        HyjalAccountSettings::Heartbeat();
    }
private:
    uint32 _remaining = 1000;
};

void AddSC_hyjal_starter_mount()
{
    new hyjal_starter_mount();
    new hyjal_lone_wolf_readiness();
    new hyjal_teleporter();
    new hyjal_teleport_command();
    new hyjal_buff_command();
}

void AddSC_hyjal_winter_gift();
void AddSC_hyjal_vip();
void AddClassicScripts()
{
    AddSC_hyjal_vip();
    AddSC_hyjal_winter_gift();
    new hyjal_supporter_cosmetics();
    AddSC_hyjal_starter_mount();
    AddSC_hyjal_family();
    AddSC_classic_elwynn_forest();
    AddSC_classic_npc_sandstalker();
    AddSC_classic_boss_ossirian();
    AddSC_classic_boss_moam();
    AddSC_classic_boss_buru();
    AddSC_classic_boss_ayamiss();
    AddSC_classic_boss_kurinnaxx();
    AddSC_classic_ruins_of_ahnqiraj();
    AddSC_classic_instance_ruins_of_ahnqiraj();
    AddSC_classic_boss_kelthuzad();
    AddSC_classic_boss_sapphiron();
    AddSC_classic_boss_thaddius();
    AddSC_classic_boss_gluth();
    AddSC_classic_boss_grobbulus();
    AddSC_classic_boss_patchwerk();
    AddSC_classic_boss_four_horsemen();
    AddSC_classic_boss_gothik();
    AddSC_classic_boss_razuvious();
    AddSC_classic_boss_loatheb();
    AddSC_classic_boss_heigan();
    AddSC_classic_boss_noth();
    AddSC_classic_boss_maexxna();
    AddSC_classic_boss_faerlina();
    AddSC_classic_boss_anubrekhan();
    AddSC_classic_instance_naxxramas();
    AddSC_classic_boss_victor_nefarius();
    AddSC_classic_boss_nefarian();
    AddSC_classic_boss_flamegor();
    AddSC_classic_boss_firemaw();
    AddSC_classic_boss_ebonroc();
    AddSC_classic_boss_chromaggus();
    AddSC_classic_boss_broodlord_lashlayer();
    AddSC_classic_boss_vaelastrasz();
    AddSC_classic_boss_razorgore();
    AddSC_classic_instance_blackwing_lair();
    AddSC_classic_boss_ouro();
    AddSC_classic_boss_viscidus();
    AddSC_classic_boss_twinemperors();
    AddSC_classic_boss_cthun();
    AddSC_classic_zulgurub_trash();
    AddSC_classic_instance_zulgurub();
    AddSC_classic_boss_venoxis();
    AddSC_classic_boss_renataki();
    AddSC_classic_boss_marli();
    AddSC_classic_boss_mandokir();
    AddSC_classic_boss_jindo();
    AddSC_classic_boss_jeklik();
    AddSC_classic_boss_hakkar();
    AddSC_classic_boss_gahzranka();
    AddSC_classic_boss_arlokk();
    AddSC_classic_boss_huhuran();
    AddSC_classic_boss_fankriss();
    AddSC_classic_boss_sartura();
    AddSC_classic_boss_bug_trio();
    AddSC_classic_boss_skeram();
    AddSC_classic_mob_anubisath_sentinel();
    AddSC_classic_instance_temple_of_ahnqiraj();
    AddSC_classic_boss_sulfuron_harbinger();
    AddSC_classic_boss_shazzrah();
    AddSC_classic_boss_ragnaros();
    AddSC_classic_boss_majordomo_executus();
    AddSC_classic_boss_lucifron();
    AddSC_classic_boss_golemagg();
    AddSC_classic_boss_gehennas();
    AddSC_classic_boss_garr();
    AddSC_classic_boss_baron_geddon();
    AddSC_classic_molten_core();
    AddSC_classic_instance_molten_core();
    AddSC_classic_boss_onyxia();
    AddSC_classic_instance_onyxia_lair();
    AddSC_classic_boss_tomb_of_seven();
    AddSC_classic_boss_magmus();
    AddSC_classic_boss_high_interrogator_gerstahn();
    AddSC_classic_boss_grizzle();
    AddSC_classic_boss_gorosh_the_dervish();
    AddSC_classic_boss_general_angerforge();
    AddSC_classic_boss_emperor_dagran_thaurissan();
    AddSC_classic_boss_anubshiah();
    AddSC_classic_arena_challenge_ai();
    AddSC_classic_blackrock_depths();
    AddSC_classic_instance_blackrock_depths();
    AddSC_classic_dreadsteed_ritual();
    AddSC_classic_boss_zevrim();
    AddSC_classic_boss_tendris_warpwood();
    AddSC_classic_boss_immol_thar();
    AddSC_classic_boss_gordok_king();
    AddSC_classic_instance_dire_maul();
    AddSC_classic_boss_archaedas();
    AddSC_classic_boss_ironaya();
    AddSC_classic_uldaman();
    AddSC_classic_instance_uldaman();
    AddSC_classic_boss_thermaplugg();
    AddSC_classic_gnomeregan();
    AddSC_classic_instance_gnomeregan();
    AddSC_classic_razorfen_downs();
    AddSC_classic_instance_razorfen_downs();
    AddSC_classic_razorfen_kraul();
    AddSC_classic_instance_razorfen_kraul();
    AddSC_classic_boss_noxxion();
    AddSC_classic_boss_landslide();
    AddSC_classic_boss_celebras_the_cursed();
    AddSC_classic_instance_maraudon();
    AddSC_classic_zulfarrak();
    AddSC_classic_instance_zulfarrak();
    AddSC_classic_sunken_temple();
    AddSC_classic_instance_sunken_temple();
    AddSC_classic_boss_interrogator_vishas();
    AddSC_classic_boss_houndmaster_loksey();
    AddSC_classic_boss_high_inquisitor_fairbanks();
    AddSC_classic_boss_herod();
    AddSC_classic_boss_arcanist_doan();
    AddSC_classic_instance_scarlet_monastery();
    AddSC_classic_ubrs_trash();
    AddSC_classic_boss_warmaster_voone();
    AddSC_classic_boss_urok();
    AddSC_classic_boss_the_beast();
    AddSC_classic_boss_shadow_hunter_voshgajin();
    AddSC_classic_boss_overlord_wyrmthalak();
    AddSC_classic_boss_highlord_omokk();
    AddSC_classic_boss_halycon();
    AddSC_classic_instance_blackrock_spire();
    AddSC_classic_scholo_trash();
    AddSC_classic_boss_vectus();
    AddSC_classic_boss_the_ravenian();
    AddSC_classic_boss_ras_frostwhisper();
    AddSC_classic_boss_lorekeeper_polkelt();
    AddSC_classic_boss_lord_alexei_barov();
    AddSC_classic_boss_jandice_barov();
    AddSC_classic_boss_instructor_malicia();
    AddSC_classic_boss_illucia_barov();
    AddSC_classic_boss_doctor_theolen_krastinov();
    AddSC_classic_instance_scholomance();
    AddSC_classic_boss_timmy_the_cruel();
    AddSC_classic_boss_ramstein_the_gorger();
    AddSC_classic_boss_postmaster_malown();
    AddSC_classic_boss_order_of_silver_hand();
    AddSC_classic_boss_nerubenkan();
    AddSC_classic_boss_maleki_the_pallid();
    AddSC_classic_boss_magistrate_barthilas();
    AddSC_classic_boss_dathrohan_balnazzar();
    AddSC_classic_boss_cannon_master_willey();
    AddSC_classic_boss_baroness_anastari();
    AddSC_classic_stratholme();
    AddSC_classic_instance_stratholme();
    AddSC_classic_wailing_caverns();
    AddSC_classic_instance_wailing_caverns();
    AddSC_classic_instance_blackfathom_deeps();
    AddSC_classic_instance_shadowfang_keep();
    AddSC_classic_boss_mr_smite();
    AddSC_classic_deadmines();
    AddSC_classic_instance_deadmines();
    AddSC_classic_instance_ragefire_chasm();
    AddSC_classic_instance_ruins_of_lordaeron();
    AddSC_classic_instance_hall_of_thanes();
    AddSC_classic_instance_excavation_site_wetlands();
    AddSC_classic_instance_city_of_dalaran();
    AddSC_classic_instance_the_drowned_city();
    AddSC_classic_instance_kroldok_stronghold();
    AddSC_classic_instance_alcaz_prison();
    AddSC_classic_instance_blackmaw_hold();
    AddSC_classic_instance_shapers_terrace();
    AddSC_classic_instance_the_stockade();
    AddSC_classic_moonglade();
    AddSC_classic_feralas();
    AddSC_classic_felwood();
    AddSC_classic_dustwallow_marsh();
    AddSC_classic_desolace();
    AddSC_classic_darkshore();
    AddSC_classic_ashenvale();
    AddSC_classic_hillsbrad_foothills();
    AddSC_classic_eastern_plaguelands();
    AddSC_classic_duskwood();
    AddSC_classic_dun_morogh();
    AddSC_classic_burning_steppes();
    AddSC_classic_blasted_lands();
    AddSC_classic_arathi_highlands();
    AddSC_classic_winterspring();
    AddSC_classic_ungoro_crater();
    AddSC_classic_thousand_needles();
    AddSC_classic_the_barrens();
    AddSC_classic_tanaris();
    AddSC_classic_stonetalon_mountains();
    AddSC_classic_silithus();
    AddSC_classic_world_event_wareffort();
    AddSC_classic_world_event_dragons_of_nightmare();
    AddSC_classic_world_event_scourge_invasion();
    AddSC_classic_npcs_special();
    AddSC_classic_go_scripts();
    AddSC_classic_rogue_dead_drop();
    AddSC_classic_spell_scripts();
    AddSC_classic_dbscript_spells();
    AddSC_classic_talents_mage_shaman();
    AddSC_classic_talents_warrior_rogue_hunter();
    AddSC_classic_rogue_abilities();
    AddSC_classic_talents_priest_paladin();
    AddSC_classic_talents_warlock_druid();
    AddSC_classic_armory_commands();
    AddSC_classic_legacy_commands();
    AddSC_classic_discord_commands();
    AddSC_classic_shop_commands();
    AddSC_hyjal_system_auction_house();
    AddSC_hyjal_dev_clone_worker();
    AddSC_hyjal_voice();
    AddSC_classic_wetlands();
    AddSC_classic_westfall();
    AddSC_classic_western_plaguelands();
    AddSC_classic_swamp_of_sorrows();
    AddSC_classic_stranglethorn_vale();
    AddSC_classic_stormwind_rendezvous();
    AddSC_classic_stormwind_city();
    AddSC_classic_silverpine_forest();
    AddSC_classic_searing_gorge();
    AddSC_classic_loch_modan();
    AddSC_classic_hinterlands();
}
