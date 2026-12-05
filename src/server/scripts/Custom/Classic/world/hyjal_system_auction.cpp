/*
 * Hyjal: System Auction House.
 *
 * Keeps the auction house stocked with listings sold by the character "System" (AuctionHouseBot.Account must be the
 * account that owns it, so sales and expiries send it no mail). Every RefreshHours the unsold System listings that
 * have no bid expire (their items are deleted by the normal expiry) and a fresh batch is posted, then everyone online
 * gets an on-screen notice and a chat line. Listings someone has bid on are left to finish normally.
 *
 * Stock: bags (all sizes), bind-on-equip / unbound weapons and armor (green, blue, epic, up to level 60), trade
 * goods in stacks and every profession recipe (RecipeListings copies of each in every faction's house). Prices are deliberately high: the item's vendor value times a GM-set multiplier, and the starting
 * bid BidDiscount percent below the buyout.
 *
 * Settings live in auth.system_ah_config (Name, Value), edited by GMs on the website and reread every minute.
 * The server writes LastRefresh, NextRefresh and Listings there too; RefreshNow = 1 asks for a refresh.
 */

#include "ScriptMgr.h"
#include "HyjalWebShop.h"
#include "AuctionHouseMgr.h"
#include "CharacterCache.h"
#include "ChatPackets.h"
#include "DatabaseEnv.h"
#include "GameTime.h"
#include "Item.h"
#include "ItemEnchantmentMgr.h"
#include "ItemTemplate.h"
#include "Log.h"
#include "ObjectMgr.h"
#include "RealmList.h"
#include "Random.h"
#include "StringConvert.h"
#include "World.h"
#include <algorithm>
#include <map>
#include <string>
#include <vector>

namespace
{
enum class SysAhCategory : uint8 { Bag, Gear, Trade, Recipe, Consumable, Max };
char const* const CategoryNames[] = { "Bag", "Gear", "Trade", "Recipe", "Consumable" };

struct SysAhSettings
{
    bool Enabled = true;
    uint32 RefreshHours = 8;
    float Multiplier[uint8(SysAhCategory::Max)] = { 3.0f, 3.0f, 3.0f, 3.0f, 3.0f };
    uint32 Listings[uint8(SysAhCategory::Max)] = { 400, 3000, 1600, 5, 1200 };   // Recipe: copies of each recipe per house
    uint32 BidDiscount = 20;            // percent below the buyout
    uint32 MaxRequiredLevel = 60;
    std::string Seller = "System";
    std::string Message = "The System Auction House has been restocked! Fresh bags, gear and trade goods await.";
};

struct PendingListing
{
    uint32 ItemId;
    SysAhCategory Category;
    int32 House = -1;                   // index in Houses(), -1 = any
};

class SystemAuctionHouse
{
public:
    void Update(uint32 diff)
    {
        _settingsTimer += diff;
        if (_settingsTimer >= 60 * IN_MILLISECONDS || !_loaded)
        {
            _settingsTimer = 0;
            LoadSettings();
            _loaded = true;
            CheckSchedule();
        }

        // post the queued listings a batch at a time so the world never stalls
        if (!_queue.empty())
            PostBatch(500);
    }

private:
    SysAhSettings _s;
    bool _loaded = false;
    uint32 _settingsTimer = 0;
    std::vector<PendingListing> _queue;
    std::vector<uint32> _pools[uint8(SysAhCategory::Max)];
    std::vector<uint32> _scrolls;          // locked mage scrolls: ScrollCopies of each in every house per restock
    bool _announcePending = false;
    uint32 _posted = 0;
    SystemTimePoint _cycleEnd;

    // auth.system_ah_config is shared by every realm. Settings are common, but the refresh state is per realm: the
    // live realm (70) keeps the plain names the website shows, other realms (DEV) use "<name>@<realm>". Sharing it
    // made one realm skip its restock after the other one refreshed, and its shelves ran empty.
    static std::string StateKey(char const* name)
    {
        uint32 const realmId = sRealmList->GetCurrentRealmId().Realm;
        return realmId == 70 ? std::string(name) : std::string(name) + "@" + std::to_string(realmId);
    }

    static std::map<std::string, std::string> ReadConfig()
    {
        std::map<std::string, std::string> values;
        if (QueryResult result = LoginDatabase.Query("SELECT Name, Value FROM system_ah_config"))
        {
            do
                values[(*result)[0].GetString()] = (*result)[1].GetString();
            while (result->NextRow());
        }
        return values;
    }

    static void WriteConfig(std::string const& name, std::string const& value)
    {
        LoginDatabase.PExecute("INSERT INTO system_ah_config (Name, Value) VALUES ('{}', '{}') ON DUPLICATE KEY UPDATE Value = VALUES(Value)",
            name, value);
    }

    static uint32 ReadConfigNumber(char const* name, uint32 fallback)
    {
        std::map<std::string, std::string> v = ReadConfig();
        auto itr = v.find(name);
        return itr == v.end() ? fallback : Trinity::StringTo<uint32>(itr->second).value_or(fallback);
    }

    void LoadSettings()
    {
        std::map<std::string, std::string> v = ReadConfig();
        auto num = [&v](char const* name, auto fallback)
        {
            auto itr = v.find(name);
            if (itr == v.end())
                return fallback;
            return Trinity::StringTo<decltype(fallback)>(itr->second).value_or(fallback);
        };

        SysAhSettings s;
        s.Enabled = num("Enabled", uint32(1)) != 0;
        s.RefreshHours = std::clamp<uint32>(num("RefreshHours", uint32(6)), 1, 168);
        s.BidDiscount = std::min<uint32>(num("BidDiscount", uint32(20)), 90);
        s.MaxRequiredLevel = std::clamp<uint32>(num("MaxRequiredLevel", uint32(60)), 1, 60);
        for (uint8 c = 0; c < uint8(SysAhCategory::Max); ++c)
        {
            std::string name = CategoryNames[c];
            s.Multiplier[c] = std::clamp(num((name + "Multiplier").c_str(), s.Multiplier[c]), 0.1f, 100.0f);
            s.Listings[c] = std::min<uint32>(num((name + "Listings").c_str(), s.Listings[c]), c == uint8(SysAhCategory::Recipe) ? 20 : 10000);
        }
        if (auto itr = v.find("Seller"); itr != v.end() && !itr->second.empty())
            s.Seller = itr->second;
        if (auto itr = v.find("Message"); itr != v.end() && !itr->second.empty())
            s.Message = itr->second.substr(0, 255);

        bool const poolsChanged = s.MaxRequiredLevel != _s.MaxRequiredLevel || !_loaded;
        _s = s;
        if (poolsChanged)
            BuildPools();
    }

    ObjectGuid SellerGuid() const
    {
        return sCharacterCache->GetCharacterGuidByName(_s.Seller);
    }

    // houses the players actually use (one shared house when auctions are cross-faction)
    static std::vector<AuctionHouseObject*> Houses()
    {
        if (sWorld->getBoolConfig(CONFIG_ALLOW_TWO_SIDE_INTERACTION_AUCTION))
            return { sAuctionMgr->GetAuctionsById(1) };
        return { sAuctionMgr->GetAuctionsById(2), sAuctionMgr->GetAuctionsById(6) };
    }

    static bool NameLooksUnused(char const* name)
    {
        if (!name || !*name)
            return true;
        std::string n = name;
        for (char const* bad : { "Monster -", "Deprecated", "DEPRECATED", "[PH]", "PH ", "OLD", "Test", "TEST", "QA", "zz", "Unused", "UNUSED", "(old)", "Placeholder" })
            if (n.find(bad) != std::string::npos)
                return true;
        return false;
    }

    static bool IsLockedMageScroll(uint32 id)
    {
        static uint32 const ids[] = { 211780, 211784, 211785, 211786, 211787, 211853, 211854, 211855, 213543, 213544, 213545,
            213546, 213547, 230946, 231304, 281015, 281016, 281017, 281018 };
        return std::find(std::begin(ids), std::end(ids), id) != std::end(ids);
    }

    void BuildPools()
    {
        for (auto& pool : _pools)
            pool.clear();
        _scrolls.clear();

        for (auto const& [id, proto] : sObjectMgr->GetItemTemplateStore())
        {
            if (id >= 900000)                                                   // Hyjal custom items
                continue;
            if (proto.GetRequiredExpansion() > 0 || proto.GetBaseRequiredLevel() > int32(_s.MaxRequiredLevel) || proto.GetBaseItemLevel() > 100)
                continue;
            // Hyjal 2026-11-14: the locked mage scrolls ("Scroll: KWYJIBO" ..., deciphered with Comprehension) are unique
            // single items, so the consumable rule never took them. Every one is listed each restock (see Refresh).
            if (IsLockedMageScroll(id))
            {
                _scrolls.push_back(id);
                continue;
            }
            if (proto.GetBonding() != BIND_NONE && proto.GetBonding() != BIND_ON_EQUIP)
                continue;
            if (proto.HasFlag(ITEM_FLAG_DEPRECATED) || proto.HasFlag(ITEM_FLAG_CONJURED) || proto.HasFlag(ITEM_FLAG_IS_BOUND_TO_ACCOUNT))
                continue;
            if (proto.GetStartQuest() || proto.GetMaxCount() == 1 && proto.GetClass() != ITEM_CLASS_WEAPON && proto.GetClass() != ITEM_CLASS_ARMOR)
                continue;
            if (NameLooksUnused(proto.GetDefaultLocaleName()))
                continue;
            if (!proto.GetBuyPrice() && !proto.GetSellPrice())                  // never meant to be traded
                continue;

            uint32 const quality = proto.GetQuality();
            switch (proto.GetClass())
            {
                case ITEM_CLASS_CONTAINER:
                    if (proto.GetContainerSlots() >= 6 && quality >= ITEM_QUALITY_NORMAL && quality <= ITEM_QUALITY_EPIC)
                        _pools[uint8(SysAhCategory::Bag)].push_back(id);
                    break;
                case ITEM_CLASS_WEAPON:
                case ITEM_CLASS_ARMOR:
                    if (quality >= ITEM_QUALITY_UNCOMMON && quality <= ITEM_QUALITY_EPIC && proto.GetBonding() == BIND_ON_EQUIP
                        && proto.GetInventoryType() != INVTYPE_NON_EQUIP && proto.GetInventoryType() != INVTYPE_AMMO)
                        _pools[uint8(SysAhCategory::Gear)].push_back(id);
                    break;
                case ITEM_CLASS_TRADE_GOODS:
                    if (quality >= ITEM_QUALITY_NORMAL && quality <= ITEM_QUALITY_EPIC)
                        _pools[uint8(SysAhCategory::Trade)].push_back(id);
                    break;
                case ITEM_CLASS_CONSUMABLE:
                    // potion, elixir, flask, scroll, food & drink, item enhancement (armor kits...), bandage
                    if (proto.GetSubClass() >= ITEM_SUBCLASS_POTION && proto.GetSubClass() <= ITEM_SUBCLASS_BANDAGE
                        && quality >= ITEM_QUALITY_NORMAL && quality <= ITEM_QUALITY_EPIC && proto.GetMaxStackSize() > 1)
                        _pools[uint8(SysAhCategory::Consumable)].push_back(id);
                    break;
                case ITEM_CLASS_RECIPE:
                    // Leatherworking, Tailoring, Engineering, Blacksmithing, Cooking, Alchemy, First Aid, Enchanting, Fishing
                    if (proto.GetSubClass() >= ITEM_SUBCLASS_LEATHERWORKING_PATTERN && proto.GetSubClass() <= ITEM_SUBCLASS_FISHING_MANUAL)
                        _pools[uint8(SysAhCategory::Recipe)].push_back(id);
                    break;
                default:
                    break;
            }
        }

        TC_LOG_INFO("server.loading", "System AH: {} bags, {} gear, {} trade goods, {} recipes, {} consumables, {} locked mage scrolls can be listed",
            _pools[0].size(), _pools[1].size(), _pools[2].size(), _pools[3].size(), _pools[4].size(), _scrolls.size());
    }

    void CheckSchedule()
    {
        std::map<std::string, std::string> v = ReadConfig();
        time_t const now = GameTime::GetGameTime();
        time_t const last = Trinity::StringTo<int64>(v[StateKey("LastRefresh")]).value_or(0);
        bool const asked = v[StateKey("RefreshNow")] == "1";

        if (asked)
            WriteConfig(StateKey("RefreshNow"), "0");

        if (!_s.Enabled)
        {
            if (asked)
                Clear();
            return;
        }

        if (!_queue.empty())
            return;

        if (asked || now >= last + time_t(_s.RefreshHours) * HOUR)
            Refresh();
        else
            WriteConfig(StateKey("NextRefresh"), std::to_string(last + time_t(_s.RefreshHours) * HOUR));
    }

    uint32 CountListings() const
    {
        ObjectGuid const seller = SellerGuid();
        uint32 count = 0;
        if (seller.IsEmpty())
            return 0;
        for (AuctionHouseObject* house : Houses())
            for (auto itr = house->GetAuctionsBegin(); itr != house->GetAuctionsEnd(); ++itr)
                if (itr->second.Owner == seller)
                    ++count;
        return count;
    }

    // unsold, unbid System listings end now; the auction house removes them (and deletes their items) on its next update
    void Clear()
    {
        ObjectGuid const seller = SellerGuid();
        if (seller.IsEmpty())
            return;
        SystemTimePoint const now = GameTime::GetSystemTime();
        CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
        uint32 ended = 0;
        for (AuctionHouseObject* house : Houses())
        {
            for (auto itr = house->GetAuctionsBegin(); itr != house->GetAuctionsEnd(); ++itr)
            {
                AuctionPosting& auction = itr->second;
                if (auction.Owner != seller || !auction.Bidder.IsEmpty())
                    continue;
                auction.EndTime = now;
                CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_AUCTION_EXPIRATION);
                stmt->setUInt32(0, uint32(GameTime::GetGameTime()));
                stmt->setUInt32(1, auction.Id);
                trans->Append(stmt);
                ++ended;
            }
        }
        CharacterDatabase.CommitTransaction(trans);
        TC_LOG_INFO("misc", "System AH: {} old listings ended", ended);
    }

    void Refresh()
    {
        if (SellerGuid().IsEmpty())
        {
            TC_LOG_ERROR("misc", "System AH: no character named {} (it sells the System listings); nothing listed", _s.Seller);
            return;
        }

        Clear();
        // Settle expired bids through the native auction mail/payment path before restocking.
        for (AuctionHouseObject* house : Houses())
            house->Update();

        _queue.clear();
        for (uint8 c = 0; c < uint8(SysAhCategory::Max); ++c)
        {
            std::vector<uint32> pool = _pools[c];
            if (pool.empty())
                continue;
            // recipes: a fixed number of copies of every recipe in every faction's house
            if (c == uint8(SysAhCategory::Recipe))
            {
                uint32 const houseCount = uint32(Houses().size());
                for (uint32 h = 0; h < houseCount; ++h)
                    for (uint32 id : pool)
                        for (uint32 copy = 0; copy < _s.Listings[c]; ++copy)
                            _queue.push_back({ id, SysAhCategory(c), int32(h) });
                continue;
            }
            // every item of the pool once (shuffled), then again until the wanted count: as much variety as possible
            for (uint32 n = 0; n < _s.Listings[c];)
            {
                Trinity::Containers::RandomShuffle(pool);
                for (uint32 id : pool)
                {
                    if (n++ >= _s.Listings[c])
                        break;
                    _queue.push_back({ id, SysAhCategory(c) });
                }
            }
        }
        // locked mage scrolls: every one, ScrollCopies (default 3) of each in every house
        uint32 const scrollCopies = std::min<uint32>(ReadConfigNumber("ScrollCopies", 3), 20);
        for (uint32 h = 0; h < uint32(Houses().size()); ++h)
            for (uint32 id : _scrolls)
                for (uint32 copy = 0; copy < scrollCopies; ++copy)
                    _queue.push_back({ id, SysAhCategory::Consumable, int32(h) });
        Trinity::Containers::RandomShuffle(_queue);
        _posted = 0;
        _announcePending = true;

        time_t const now = GameTime::GetGameTime();
        _cycleEnd = std::chrono::system_clock::from_time_t(now + time_t(_s.RefreshHours) * HOUR);
        WriteConfig(StateKey("LastRefresh"), std::to_string(now));
        WriteConfig(StateKey("NextRefresh"), std::to_string(now + time_t(_s.RefreshHours) * HOUR));
        TC_LOG_INFO("misc", "System AH: refreshing, {} listings queued", _queue.size());
    }

    uint64 UnitPrice(ItemTemplate const* proto, SysAhCategory category) const
    {
        // the real vendor prices (Forever items store placeholders: Darkmist Dirk 6 copper, worth 1g 28s 71c to a vendor)
        bool standardPrice = false;
        uint64 base = std::max<uint64>(Item::GetBuyPrice(proto, proto->GetQuality(), proto->GetBaseItemLevel(), standardPrice),
            uint64(Item::GetSellPrice(proto, proto->GetQuality(), proto->GetBaseItemLevel())) * 4);
        if (!base)
            base = uint64(proto->GetBaseItemLevel()) * 100 * (proto->GetQuality() + 1);
        uint64 price = uint64(double(base) * _s.Multiplier[uint8(category)]);
        return std::max<uint64>(price, 100);                                    // at least 1 silver
    }

    static uint32 StackSize(ItemTemplate const* proto)
    {
        uint32 const maxStack = std::max<uint32>(proto->GetMaxStackSize(), 1);
        if (maxStack == 1)
            return 1;
        static uint32 const sizes[] = { 1, 5, 10, 20 };
        uint32 size = sizes[urand(0, 3)];
        return std::min(size, maxStack);
    }

    void PostBatch(uint32 batch)
    {
        ObjectGuid const seller = SellerGuid();
        std::vector<AuctionHouseObject*> houses = Houses();
        if (seller.IsEmpty() || houses.empty() || !houses[0])
        {
            _queue.clear();
            return;
        }

        CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
        uint32 done = 0;
        while (!_queue.empty() && done < batch)
        {
            PendingListing const listing = _queue.back();
            _queue.pop_back();
            ++done;

            ItemTemplate const* proto = sObjectMgr->GetItemTemplate(listing.ItemId);
            if (!proto)
                continue;

            uint32 const stack = StackSize(proto);
            Item* item = Item::CreateItem(listing.ItemId, stack, ItemContext::NONE);
            if (!item)
                continue;
            item->SetItemRandomBonusList(GenerateItemRandomBonusListId(listing.ItemId));   // "of the Bear" style suffixes

            uint64 const unit = UnitPrice(proto, listing.Category);
            uint64 const buyout = unit * stack;

            AuctionPosting auction;
            auction.Id = sObjectMgr->GenerateAuctionID();
            auction.Items.push_back(item);
            auction.Owner = seller;
            if (!auction.IsCommodity())
                auction.MinBid = std::max<uint64>(buyout * (100 - _s.BidDiscount) / 100, 1);
            auction.BuyoutOrUnitPrice = auction.IsCommodity() ? unit : buyout;
            auction.StartTime = GameTime::GetSystemTime();
            // One shared boundary, including listings posted in later batches. Bids settle normally.
            auction.EndTime = _cycleEnd;

            // AddAuction persists only auction rows; save the exact item in the same transaction.
            item->SetOwnerGUID(seller);
            item->SaveToDB(trans);
            AuctionHouseObject* house = listing.House >= 0 && uint32(listing.House) < houses.size() ? houses[listing.House]
                : houses.size() == 1 ? houses[0] : houses[urand(0, uint32(houses.size()) - 1)];
            house->AddAuction(trans, std::move(auction));
            ++_posted;
        }
        CharacterDatabase.CommitTransaction(trans);

        if (_queue.empty() && _announcePending)
        {
            _announcePending = false;
            WriteConfig(StateKey("Listings"), std::to_string(CountListings()));
            sWorld->SendGlobalMessage(WorldPackets::Chat::PrintNotification(_s.Message).Write());
            sWorld->SendServerMessage(SERVER_MSG_STRING, _s.Message);
            TC_LOG_INFO("misc", "System AH: refreshed, {} listings posted", _posted);
        }
    }
};

SystemAuctionHouse _systemAuctionHouse;
}

class hyjal_system_auction_house : public WorldScript
{
public:
    hyjal_system_auction_house() : WorldScript("hyjal_system_auction_house") { }

    void OnUpdate(uint32 diff) override
    {
        _systemAuctionHouse.Update(diff);
    }
};

// Hyjal character snapshots and retained original-item recovery.
#define HyjalSelectOriginalItem "ii.guid, ii.itemEntry, ii.creatorGuid, ii.giftCreatorGuid, ii.count, ii.duration, ii.charges, ii.flags, ii.enchantments, ii.randomBonusListId, " \
        "ii.durability, ii.playedTime, ii.createTime, ii.text, ii.battlePetSpeciesId, ii.battlePetBreedData, ii.battlePetLevel, ii.battlePetDisplayId, ii.context, ii.bonusListIDs, " \
        "iit.itemModifiedAppearanceAllSpecs, iit.itemModifiedAppearanceSpec1, iit.itemModifiedAppearanceSpec2, iit.itemModifiedAppearanceSpec3, iit.itemModifiedAppearanceSpec4, iit.itemModifiedAppearanceSpec5, " \
        "iit.spellItemEnchantmentAllSpecs, iit.spellItemEnchantmentSpec1, iit.spellItemEnchantmentSpec2, iit.spellItemEnchantmentSpec3, iit.spellItemEnchantmentSpec4, iit.spellItemEnchantmentSpec5, " \
        "iit.secondaryItemModifiedAppearanceAllSpecs, iit.secondaryItemModifiedAppearanceSpec1, iit.secondaryItemModifiedAppearanceSpec2, iit.secondaryItemModifiedAppearanceSpec3, iit.secondaryItemModifiedAppearanceSpec4, iit.secondaryItemModifiedAppearanceSpec5, " \
        "ig.gemItemId1, ig.gemBonuses1, ig.gemContext1, ig.gemScalingLevel1, ig.gemItemId2, ig.gemBonuses2, ig.gemContext2, ig.gemScalingLevel2, ig.gemItemId3, ig.gemBonuses3, ig.gemContext3, ig.gemScalingLevel3, " \
        "im.fixedScalingLevel, im.artifactKnowledgeLevel"
#include "HyjalArmoryRecovery.h"
#include "HyjalInteractionPause.h"
#include "HyjalMarketWorker.h"
#include "rapidjson/document.h"
#include "ObjectAccessor.h"
#include "Mail.h"
#include "Map.h"
#include "WorldSession.h"
#include <memory>
namespace HyjalArmory
{
inline void Schema()
{
 CharacterDatabase.DirectExecute("CREATE TABLE IF NOT EXISTS hyjal_discarded(item_guid BIGINT UNSIGNED PRIMARY KEY,character_guid BIGINT UNSIGNED NOT NULL,game_account INT UNSIGNED NOT NULL,bnet_account INT UNSIGNED NOT NULL,entry INT UNSIGNED NOT NULL,item_count INT UNSIGNED NOT NULL,sell_value BIGINT UNSIGNED NOT NULL,item_data MEDIUMTEXT NOT NULL,discarded_at BIGINT NOT NULL,state VARCHAR(20) NOT NULL DEFAULT 'available',INDEX(bnet_account,discarded_at))");
 CharacterDatabase.DirectExecute("CREATE TABLE IF NOT EXISTS hyjal_recovery(item_guid BIGINT UNSIGNED PRIMARY KEY,character_guid BIGINT UNSIGNED NOT NULL,bnet_account INT UNSIGNED NOT NULL,game_account INT UNSIGNED NOT NULL,payment VARCHAR(12) NOT NULL,token_paid TINYINT NOT NULL DEFAULT 0,cod BIGINT UNSIGNED NOT NULL DEFAULT 0,created_at BIGINT NOT NULL,state VARCHAR(20) NOT NULL DEFAULT 'pending',message VARCHAR(240) NOT NULL DEFAULT '')");
 CharacterDatabase.DirectExecute("CREATE TABLE IF NOT EXISTS hyjal_armory(guid BIGINT UNSIGNED PRIMARY KEY,data MEDIUMTEXT NOT NULL,updated_at BIGINT NOT NULL)");
 CharacterDatabase.DirectExecute("CREATE TABLE IF NOT EXISTS hyjal_item_meta(entry INT UNSIGNED PRIMARY KEY,data MEDIUMTEXT NOT NULL,updated_at BIGINT NOT NULL)");
}
inline void Snapshot(Player* p)
{
 rapidjson::StringBuffer b;rapidjson::Writer<rapidjson::StringBuffer>w(b);w.StartObject();
 auto n=[&](char const* key,uint64 v){w.Key(key);w.Uint64(v);};
 n("public_visible",p->isGMVisible()?1:0);n("staff",p->GetSession()->GetSecurity()>SEC_PLAYER?1:0);n("team",p->GetTeamId());
 n("health",p->GetHealth());n("max_health",p->GetMaxHealth());n("power",p->GetPower(p->GetPowerType()));n("max_power",p->GetMaxPower(p->GetPowerType()));n("power_type",p->GetPowerType());n("money",p->GetMoney());n("level",p->GetLevel());n("xp",p->GetXP());n("map",p->GetMapId());n("zone",p->GetZoneId());n("race",p->GetRace());n("gender",p->GetGender());
 w.Key("location");if(auto a=sAreaTableStore.LookupEntry(p->GetZoneId()))w.String(a->AreaName[LOCALE_enUS]);else w.String(p->GetMap()->GetMapName());
 w.Key("coords");w.StartArray();w.Double(p->GetPositionX());w.Double(p->GetPositionY());w.Double(p->GetPositionZ());w.EndArray();
 w.Key("items");w.StartArray();
 p->ForEachItem(ItemSearchLocation::Equipment|ItemSearchLocation::Inventory,[&](Item* i){std::string json=ItemJson(i,p);rapidjson::Document d;d.Parse(json.c_str());d.AddMember("bag",i->GetBagSlot()==INVENTORY_SLOT_BAG_0?0u:uint32(i->GetBagSlot()),d.GetAllocator());d.AddMember("slot",uint32(i->GetSlot()),d.GetAllocator());d.Accept(w);return ItemSearchCallbackResult::Continue;});
 w.EndArray();w.EndObject();std::string data=b.GetString();CharacterDatabase.EscapeString(data);
 CharacterDatabase.PExecute("REPLACE INTO hyjal_armory(guid,data,updated_at) VALUES ({},'{}',UNIX_TIMESTAMP())",p->GetGUID().GetCounter(),data);
}
inline void ExportMissingMeta()
{
 if(QueryResult result=CharacterDatabase.Query("SELECT DISTINCT ii.itemEntry FROM character_inventory ci JOIN item_instance ii ON ii.guid=ci.item LEFT JOIN hyjal_item_meta m ON m.entry=ii.itemEntry WHERE m.entry IS NULL LIMIT 100"))
 do{uint32 entry=(*result)[0].GetUInt32();if(std::unique_ptr<Item> item{Item::CreateItem(entry,1,ItemContext::NONE)}){std::string data=ItemJson(item.get());CharacterDatabase.EscapeString(data);CharacterDatabase.PExecute("REPLACE INTO hyjal_item_meta(entry,data,updated_at) VALUES ({},'{}',UNIX_TIMESTAMP())",entry,data);}}while(result->NextRow());
}
inline void Fail(uint64 id,char const* reason)
{
 // Refund a reserved token exactly once, in the same DB transaction as marking the request failed.
 CharacterDatabaseTransaction trans=CharacterDatabase.BeginTransaction();
 trans->PAppend("INSERT INTO hyjal_web.credit_ledger(account_id,game_account_id,delta,balance_after,reason) SELECT r.bnet_account,r.game_account,1,p.Points+1,'Item recovery refund' FROM hyjal_recovery r JOIN auth.account_shop_points p ON p.AccountID=r.game_account WHERE r.item_guid={} AND r.state='pending' AND r.token_paid=1",id);
 trans->PAppend("UPDATE auth.account_shop_points p JOIN hyjal_recovery r ON r.game_account=p.AccountID SET p.Points=p.Points+1 WHERE r.item_guid={} AND r.state='pending' AND r.token_paid=1",id);
 trans->PAppend("UPDATE hyjal_recovery SET state='failed',message='{}' WHERE item_guid={} AND state='pending'",reason,id);
 trans->PAppend("UPDATE hyjal_discarded SET state='available' WHERE item_guid={}",id);
 CharacterDatabase.DirectCommitTransaction(trans);
}
inline void Recover()
{
 QueryResult result=CharacterDatabase.Query("SELECT r.item_guid,r.character_guid,r.bnet_account,r.game_account,r.payment,r.token_paid,r.cod,d.discarded_at,d.state,d.entry,c.account,a.battlenet_account,d.item_count,d.sell_value FROM hyjal_recovery r JOIN hyjal_discarded d ON d.item_guid=r.item_guid LEFT JOIN characters c ON c.guid=r.character_guid LEFT JOIN auth.account a ON a.id=c.account WHERE r.state='pending' ORDER BY r.created_at LIMIT 5");
 if(!result)return;
 do
 {
  auto f=result->Fetch();uint64 id=f[0].GetUInt64(),guid=f[1].GetUInt64(),age=uint64(GameTime::GetGameTime())-f[7].GetUInt64();
  if(age>=48*HOUR || f[8].GetString()!="queued" || f[10].GetUInt32()!=f[3].GetUInt32() || f[11].GetUInt32()!=f[2].GetUInt32()){Fail(id,"Expired or character ownership changed.");continue;}
  if(age>=6*HOUR && !f[5].GetBool() && (f[4].GetString()!="gold" || f[6].GetUInt64()!=(f[13].GetUInt64()?f[13].GetUInt64()*200:100000))){Fail(id,"Payment authorization is invalid.");continue;}
  auto recoveryTemplate=sObjectMgr->GetItemTemplate(f[9].GetUInt32());
  if(!recoveryTemplate || f[9].GetUInt32()==6948 || std::string(recoveryTemplate->GetName(LOCALE_enUS)).find("Hearthstone")!=std::string::npos){Fail(id,"This item is excluded from recovery.");continue;}
  // Escrow instances cannot simultaneously exist in inventories, mail, auctions, or guild banks.
  if(QueryResult conflict=CharacterDatabase.PQuery("SELECT item FROM character_inventory WHERE item={} UNION ALL SELECT item_guid FROM mail_items WHERE item_guid={} UNION ALL SELECT itemGuid FROM auction_items WHERE itemGuid={} UNION ALL SELECT item_guid FROM guild_bank_item WHERE item_guid={} LIMIT 1",id,id,id,id)){Fail(id,"Item is no longer in recovery escrow.");continue;}
  QueryResult loaded=CharacterDatabase.PQuery("SELECT " HyjalSelectOriginalItem " FROM item_instance ii LEFT JOIN item_instance_gems ig ON ii.guid=ig.itemGuid LEFT JOIN item_instance_transmog iit ON ii.guid=iit.itemGuid LEFT JOIN item_instance_modifiers im ON ii.guid=im.itemGuid WHERE ii.guid={} AND ii.owner_guid={}",id,guid);
  if(!loaded){Fail(id,"Original item could not be loaded.");continue;}
  std::unique_ptr<Item> item{NewItemOrBag(sObjectMgr->GetItemTemplate(f[9].GetUInt32()))};
  ObjectGuid owner=ObjectGuid::Create<HighGuid::Player>(guid);
  if(!item || !item->LoadFromDB(id,owner,loaded->Fetch(),f[9].GetUInt32()) || item->GetCount()!=f[12].GetUInt32()){Fail(id,"Original item failed validation.");continue;}
  CharacterDatabaseTransaction trans=CharacterDatabase.BeginTransaction();
  trans->PAppend("UPDATE hyjal_recovery SET state='mailed',message='Original item sent by in-game mail.' WHERE item_guid={}",id);
  trans->PAppend("UPDATE hyjal_discarded SET state='recovered' WHERE item_guid={}",id);
  MailDraft draft("Recovered item","Your original discarded item has been returned, with its saved durability and enhancements. Any gold recovery fee is collected when you take this attachment.");
  draft.AddItem(item.release());if(f[6].GetUInt64())draft.AddCOD(f[6].GetUInt64());
  draft.SendMailTo(trans,MailReceiver(ObjectAccessor::FindConnectedPlayer(owner),guid),MailSender(MAIL_CREATURE,990003),MAIL_CHECK_MASK_NOT_RETURNABLE,0);
  CharacterDatabase.DirectCommitTransaction(trans);
 }while(result->NextRow());
}
inline void Purge()
{
 // Delete only expired escrow, never returned items now living in player mail or inventory.
 if(QueryResult result=CharacterDatabase.Query("SELECT item_guid,state FROM hyjal_discarded WHERE discarded_at<=UNIX_TIMESTAMP()-172800 AND state<>'queued' LIMIT 100"))
 {
  CharacterDatabaseTransaction trans=CharacterDatabase.BeginTransaction();
  do{uint64 id=(*result)[0].GetUInt64();if((*result)[1].GetString()=="available")Item::DeleteFromDB(trans,id);trans->PAppend("DELETE FROM hyjal_recovery WHERE item_guid={}",id);trans->PAppend("DELETE FROM hyjal_discarded WHERE item_guid={}",id);}while(result->NextRow());
  CharacterDatabase.DirectCommitTransaction(trans);
 }
}
}
class hyjal_armory_world : public WorldScript
{
 uint32 timer=0,interactionTimer=0,marketTimer=0;bool ready=false;
public:
 hyjal_armory_world():WorldScript("hyjal_armory_world"){}
 void OnUpdate(uint32 diff) override
 {
  marketTimer+=diff;if(marketTimer>=1000){marketTimer=0;HyjalMarket::Tick();HyjalWebShop::Tick();}
  interactionTimer+=diff;if(interactionTimer>=200){interactionTimer=0;HyjalInteraction::Update();}
  if(!ready){HyjalArmory::Schema();ready=true;}
  timer+=diff;if(timer<15000)return;timer=0;
  for(auto const& [id,session]:sWorld->GetAllSessions())if(Player* p=session->GetPlayer();p && p->IsInWorld())HyjalArmory::Snapshot(p);
  HyjalArmory::ExportMissingMeta();HyjalArmory::Recover();HyjalArmory::Purge();
 }
};

void AddSC_hyjal_system_auction_house()
{
    new hyjal_system_auction_house();
    new hyjal_armory_world();
}
