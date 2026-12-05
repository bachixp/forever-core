#include "HyjalVip.h"
#include "HyjalAccountSettings.h"
#include "BattlePetMgr.h"
#include "Chat.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "GameTime.h"
#include "Item.h"
#include "Log.h"
#include "Player.h"
#include "RealmList.h"
#include "StringFormat.h"
#include "WorldSession.h"
#include <mutex>
#include <shared_mutex>
#include <unordered_map>
#include <unordered_set>

namespace
{
    struct VipState
    {
        time_t Until = 0;
        std::unordered_set<uint64> Pets;   // battle pet guids granted by VIP
        bool PetsGranted = false;          // this session already ran the grant pass
    };

    std::shared_mutex Lock;
    std::unordered_map<uint32, VipState> States;

    constexpr char const* Tag = "|cffe9c46a[Hyjal VIP]|r ";
}

std::string HyjalVip::UntilText(time_t until)
{
    std::tm tm{};
    gmtime_r(&until, &tm);
    char buf[32];
    strftime(buf, sizeof(buf), "%b %d, %Y", &tm);
    return buf;
}

void HyjalVip::Load(uint32 bnet)
{
    if (!bnet)
        return;
    time_t until = 0;
    if (QueryResult r = LoginDatabase.PQuery("SELECT UNIX_TIMESTAMP(vip_until) FROM hyjal_vip WHERE account_id={}", bnet))
        until = time_t((*r)[0].GetUInt64());

    std::unordered_set<uint64> pets;
    if (QueryResult r = LoginDatabase.PQuery("SELECT v.guid FROM hyjal_vip_pets v JOIN battle_pets b ON b.guid=v.guid AND b.battlenetAccountId=v.account_id AND b.species=v.species WHERE v.account_id={}", bnet))
        do pets.insert((*r)[0].GetUInt64()); while (r->NextRow());

    std::unique_lock guard(Lock);
    VipState& s = States[bnet];
    s.Until = until;
    s.PetsGranted = false;
    for (uint64 g : pets)
        s.Pets.insert(g);
}

void HyjalVip::Forget(uint32 bnet)
{
    std::unique_lock guard(Lock);
    States.erase(bnet);
}

time_t HyjalVip::Until(uint32 bnet)
{
    std::shared_lock guard(Lock);
    auto it = States.find(bnet);
    return it == States.end() ? 0 : it->second.Until;
}

bool HyjalVip::IsVip(WorldSession const* session)
{
    return session && Until(session->GetBattlenetAccountId()) > GameTime::GetGameTime();
}

bool HyjalVip::IsVipPet(uint32 bnet, uint64 guid)
{
    std::shared_lock guard(Lock);
    auto it = States.find(bnet);
    return it != States.end() && it->second.Pets.contains(guid);
}

void HyjalVip::KeepPet(uint32 bnet, uint64 guid)
{
    {
        std::unique_lock guard(Lock);
        auto it = States.find(bnet);
        if (it != States.end())
            it->second.Pets.erase(guid);
    }
    LoginDatabase.PExecute("DELETE FROM hyjal_vip_pets WHERE guid={}", guid);
}

bool HyjalVip::GiveShirt(Player* player, std::string& message)
{
    if (player->HasItemCount(Shirt, 1, true))
    {
        message = "You already have the |cffa335ee[Royal Golden Supporter's Shirt]|r on this character.";
        return false;
    }
    ItemPosCountVec dest;
    if (player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, Shirt, 1) != EQUIP_ERR_OK)
    {
        message = "Your bags are full. Make room for the |cffa335ee[Royal Golden Supporter's Shirt]|r and type |cffffffff.vip|r again.";
        return false;
    }
    Item* item = player->StoreNewItem(dest, Shirt, true);
    if (!item)
    {
        message = "The shirt could not be given right now. Try |cffffffff.vip|r again.";
        return false;
    }
    item->SetBinding(true);
    player->SendNewItem(item, 1, true, false);
    message = "Thank you for supporting Hyjal! The |cffa335ee[Royal Golden Supporter's Shirt]|r is in your bags.";
    return true;
}

void HyjalVip::Sync(Player* player)
{
    if (!player || !player->IsInWorld())
        return;
    WorldSession* session = player->GetSession();
    uint32 bnet = session->GetBattlenetAccountId();
    bool vip = IsVip(session);
    BattlePets::BattlePetMgr* mgr = session->GetBattlePetMgr();
    ChatHandler chat(session);

    if (vip)
    {
        // the shirt: once per character (".vip" gives it again)
        uint32 realm = sRealmList->GetCurrentRealmId().Realm;
        uint64 guid = player->GetGUID().GetCounter();
        // Lone Wolf characters wear their own shirt for good: no supporter shirt for them (owner, 2026-11-28)
        if (!HyjalAccountSettings::LoneWolf(player) && !LoginDatabase.PQuery("SELECT 1 FROM hyjal_vip_shirt WHERE realm_id={} AND guid={}", realm, guid))
        {
            std::string message;
            bool given = GiveShirt(player, message);
            if (given || player->HasItemCount(Shirt, 1, true))
                LoginDatabase.PExecute("INSERT IGNORE INTO hyjal_vip_shirt(realm_id,guid) VALUES({},{})", realm, guid);
            chat.SendSysMessage((Tag + message).c_str());
        }

        // the pets: every journal companion the account doesn't own yet
        bool already;
        {
            std::shared_lock guard(Lock);
            auto it = States.find(bnet);
            already = it != States.end() && it->second.PetsGranted;
        }
        if (!already && mgr)
        {
            std::unordered_set<uint32> owned = mgr->GetOwnedSpecies();
            uint32 added = 0;
            std::vector<uint64> newGuids;
            for (BattlePetSpeciesEntry const* species : sBattlePetSpeciesStore)
            {
                if (!species->GetFlags().HasFlag(BattlePetSpeciesFlags::WellKnown)
                    || species->GetFlags().HasFlag(BattlePetSpeciesFlags::HideFromJournal)
                    || !species->SummonSpellID || owned.contains(species->ID))
                    continue;
                ObjectGuid petGuid = mgr->AddPetGetGuid(species->ID, BattlePets::BattlePetMgr::SelectPetDisplay(species),
                    BattlePets::BattlePetMgr::RollPetBreed(species->ID), BattlePets::BattlePetMgr::GetDefaultPetQuality(species->ID));
                if (petGuid.IsEmpty())
                    continue;
                newGuids.push_back(petGuid.GetCounter());
                ++added;
            }
            {
                std::unique_lock guard(Lock);
                VipState& s = States[bnet];
                s.PetsGranted = true;
                for (uint64 g : newGuids)
                    s.Pets.insert(g);
            }
            if (added)
                chat.SendSysMessage(Trinity::StringFormat("{}{} companion pets were added to your collection for as long as VIP lasts. Pets you collect yourself are always yours.", Tag, added).c_str());
        }
        return;
    }

    // not (or no longer) VIP: take back only the pets VIP granted
    std::vector<uint64> pets;
    {
        std::unique_lock guard(Lock);
        auto it = States.find(bnet);
        if (it == States.end() || it->second.Pets.empty())
            return;
        pets.assign(it->second.Pets.begin(), it->second.Pets.end());
        it->second.Pets.clear();
        it->second.PetsGranted = false;
    }
    if (!mgr)
        return;
    uint32 removed = 0;
    for (uint64 g : pets)
        if (mgr->RemoveVipPet(ObjectGuid::Create<HighGuid::BattlePet>(g)))
            ++removed;
    // the rows go once the removal is saved (Load drops rows whose pet is gone)
    if (removed)
        chat.SendSysMessage(Trinity::StringFormat("{}Your VIP has ended, so the {} VIP companion pets went back. Every pet you collected yourself stays. Thank you for supporting Hyjal!", Tag, removed).c_str());
}
