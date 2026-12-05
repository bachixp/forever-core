#ifndef HYJAL_ARMORY_RECOVERY_H
#define HYJAL_ARMORY_RECOVERY_H
#include "Bag.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "ItemEnchantmentMgr.h"
#include "Player.h"
#include "WorldSession.h"
#include "rapidjson/stringbuffer.h"
#include "rapidjson/writer.h"
#include <sstream>

namespace HyjalArmory
{
inline std::string ItemJson(Item const* item, Player const* owner = nullptr, uint32 countOverride = 0)
{
    auto p=item->GetTemplate();
    uint32 level=owner?item->GetItemLevel(owner):p->GetBaseItemLevel();
    uint32 display=0;
    if(owner)display=item->GetDisplayId(owner);
    else if(auto appearance=item->GetItemModifiedAppearance())if(auto visual=sItemAppearanceStore.LookupEntry(appearance->ItemAppearanceID))display=visual->ItemDisplayInfoID;
    rapidjson::StringBuffer buffer; rapidjson::Writer<rapidjson::StringBuffer> w(buffer);
    w.StartObject();
    auto n=[&](char const* key,uint64 value){w.Key(key);w.Uint64(value);};
    auto s=[&](char const* key,char const* value){w.Key(key);w.String(value ? value : "");};
    n("guid",item->GetGUID().GetCounter());n("entry",item->GetEntry());s("name",p->GetName(LOCALE_enUS));
    n("quality",p->GetQuality());n("class",p->GetClass());n("subclass",p->GetSubClass());n("inventory_type",p->GetInventoryType());
    n("icon_id",p->BasicData->IconFileDataID);n("display_id",display);n("count",countOverride ? countOverride : item->GetCount());
    n("durability",*item->m_itemData->Durability);n("max_durability",p->MaxDurability);
    n("item_level",level);n("required_level",std::max(p->GetBaseRequiredLevel(),0));n("bag_slots",p->GetContainerSlots());
    n("sell_price",owner?item->GetSellPrice(owner):p->GetSellPrice());n("bonding",p->GetBonding());n("flags",*item->m_itemData->DynamicFlags);
    s("description",p->ExtendedData->Description[LOCALE_enUS]);
    float lo=0,hi=0;p->GetDamage(level,lo,hi);
    w.Key("damage");w.StartArray();w.Double(lo);w.Double(hi);w.EndArray();n("delay",p->GetDelay());
    w.Key("stats");w.StartArray();
    for(uint32 i=0;i<MAX_ITEM_PROTO_STATS;++i){float value=owner?item->GetItemStatValue(i,owner):float(item->GetBonus()->StatPercentEditor[i])*GetRandomPropertyPoints(level,item->GetQuality(),p->GetInventoryType(),p->GetSubClass())*0.0001f;if(value!=0){w.StartArray();w.Int(item->GetItemStatType(i));w.Double(value);w.EndArray();}}
    w.EndArray();w.Key("enchants");w.StartArray();
    for(uint32 i=0;i<MAX_ENCHANTMENT_SLOT;++i)if(auto id=item->GetEnchantmentId(EnchantmentSlot(i))){w.StartObject();n("id",id);if(auto e=sSpellItemEnchantmentStore.LookupEntry(id))s("name",e->Name[LOCALE_enUS]);w.EndObject();}
    w.EndArray();w.EndObject();return buffer.GetString();
}
// The original item is moved out of inventory into escrow. Nothing is reconstructed from browser input.
inline bool Discard(Player* player,Item* item,uint32 requested)
{
    // Consumable time limits, wrapped gifts and items with loot have special lifecycles; do not pause them in escrow.
    if(item->GetEntry()==6948 || std::string(item->GetTemplate()->GetName(LOCALE_enUS)).find("Hearthstone")!=std::string::npos)return false;
    if(item->GetTemplate()->GetDuration() || item->GetTemplate()->GetArtifactID() || item->ToAzeriteItem() || item->ToAzeriteEmpoweredItem() || item->IsWrapped() || item->GetLootForPlayer(player) || item->IsNotEmptyBag())return false;
    if(item->IsInTrade())return true;
    uint32 count=requested?std::min(requested,item->GetCount()):item->GetCount();
    if(!count)return true;
    CharacterDatabaseTransaction trans=CharacterDatabase.BeginTransaction();
    Item* stored=item;
    bool partial=count<item->GetCount();
    std::string data=ItemJson(item,player,count);
    uint64 sellValue=uint64(item->GetSellPrice(player,true))*count;
    if(partial)
    {
        stored=item->CloneItem(count,player);
        if(!stored)return false;
        item->SetCount(item->GetCount()-count);item->SetState(ITEM_CHANGED,player);
        player->ItemRemovedQuestCheck(item->GetEntry(),count);
        RemoveItemFromUpdateQueueOf(item,player);
        item->SaveToDB(trans);
    }
    else
    {
        player->MoveItemFromInventory(item->GetBagSlot(),item->GetSlot(),true);
        item->DeleteFromInventoryDB(trans);
        item->SetState(ITEM_CHANGED);
    }
    stored->SetOwnerGUID(player->GetGUID());
    CharacterDatabase.EscapeString(data);
    stored->SaveToDB(trans);
    if(partial)
    {
        // Copy every persisted field and auxiliary row from the original instance, overriding only GUID and count.
        trans->PAppend("REPLACE INTO `character_gifts` (`guid`,`item_guid`,`entry`,`flags`) SELECT `guid`,{},`entry`,`flags` FROM `character_gifts` WHERE `item_guid`={}",stored->GetGUID().GetCounter(),item->GetGUID().GetCounter());
        trans->PAppend("UPDATE item_instance n JOIN item_instance o ON o.guid={} SET n.`itemEntry`=o.`itemEntry`,n.`owner_guid`=o.`owner_guid`,n.`creatorGuid`=o.`creatorGuid`,n.`giftCreatorGuid`=o.`giftCreatorGuid`,n.`duration`=o.`duration`,n.`charges`=o.`charges`,n.`flags`=o.`flags`,n.`enchantments`=o.`enchantments`,n.`randomBonusListId`=o.`randomBonusListId`,n.`durability`=o.`durability`,n.`playedTime`=o.`playedTime`,n.`createTime`=o.`createTime`,n.`text`=o.`text`,n.`battlePetSpeciesId`=o.`battlePetSpeciesId`,n.`battlePetBreedData`=o.`battlePetBreedData`,n.`battlePetLevel`=o.`battlePetLevel`,n.`battlePetDisplayId`=o.`battlePetDisplayId`,n.`context`=o.`context`,n.`bonusListIDs`=o.`bonusListIDs` WHERE n.guid={}",item->GetGUID().GetCounter(),stored->GetGUID().GetCounter());
        trans->PAppend("REPLACE INTO `item_instance_artifact` (`itemGuid`,`xp`,`artifactAppearanceId`,`artifactTierId`) SELECT {},`xp`,`artifactAppearanceId`,`artifactTierId` FROM `item_instance_artifact` WHERE `itemGuid`={}",stored->GetGUID().GetCounter(),item->GetGUID().GetCounter());
        trans->PAppend("REPLACE INTO `item_instance_artifact_powers` (`itemGuid`,`artifactPowerId`,`purchasedRank`) SELECT {},`artifactPowerId`,`purchasedRank` FROM `item_instance_artifact_powers` WHERE `itemGuid`={}",stored->GetGUID().GetCounter(),item->GetGUID().GetCounter());
        trans->PAppend("REPLACE INTO `item_instance_azerite` (`itemGuid`,`xp`,`level`,`knowledgeLevel`,`selectedAzeriteEssences1specId`,`selectedAzeriteEssences1azeriteEssenceId1`,`selectedAzeriteEssences1azeriteEssenceId2`,`selectedAzeriteEssences1azeriteEssenceId3`,`selectedAzeriteEssences1azeriteEssenceId4`,`selectedAzeriteEssences2specId`,`selectedAzeriteEssences2azeriteEssenceId1`,`selectedAzeriteEssences2azeriteEssenceId2`,`selectedAzeriteEssences2azeriteEssenceId3`,`selectedAzeriteEssences2azeriteEssenceId4`,`selectedAzeriteEssences3specId`,`selectedAzeriteEssences3azeriteEssenceId1`,`selectedAzeriteEssences3azeriteEssenceId2`,`selectedAzeriteEssences3azeriteEssenceId3`,`selectedAzeriteEssences3azeriteEssenceId4`,`selectedAzeriteEssences4specId`,`selectedAzeriteEssences4azeriteEssenceId1`,`selectedAzeriteEssences4azeriteEssenceId2`,`selectedAzeriteEssences4azeriteEssenceId3`,`selectedAzeriteEssences4azeriteEssenceId4`) SELECT {},`xp`,`level`,`knowledgeLevel`,`selectedAzeriteEssences1specId`,`selectedAzeriteEssences1azeriteEssenceId1`,`selectedAzeriteEssences1azeriteEssenceId2`,`selectedAzeriteEssences1azeriteEssenceId3`,`selectedAzeriteEssences1azeriteEssenceId4`,`selectedAzeriteEssences2specId`,`selectedAzeriteEssences2azeriteEssenceId1`,`selectedAzeriteEssences2azeriteEssenceId2`,`selectedAzeriteEssences2azeriteEssenceId3`,`selectedAzeriteEssences2azeriteEssenceId4`,`selectedAzeriteEssences3specId`,`selectedAzeriteEssences3azeriteEssenceId1`,`selectedAzeriteEssences3azeriteEssenceId2`,`selectedAzeriteEssences3azeriteEssenceId3`,`selectedAzeriteEssences3azeriteEssenceId4`,`selectedAzeriteEssences4specId`,`selectedAzeriteEssences4azeriteEssenceId1`,`selectedAzeriteEssences4azeriteEssenceId2`,`selectedAzeriteEssences4azeriteEssenceId3`,`selectedAzeriteEssences4azeriteEssenceId4` FROM `item_instance_azerite` WHERE `itemGuid`={}",stored->GetGUID().GetCounter(),item->GetGUID().GetCounter());
        trans->PAppend("REPLACE INTO `item_instance_azerite_empowered` (`itemGuid`,`azeritePowerId1`,`azeritePowerId2`,`azeritePowerId3`,`azeritePowerId4`,`azeritePowerId5`) SELECT {},`azeritePowerId1`,`azeritePowerId2`,`azeritePowerId3`,`azeritePowerId4`,`azeritePowerId5` FROM `item_instance_azerite_empowered` WHERE `itemGuid`={}",stored->GetGUID().GetCounter(),item->GetGUID().GetCounter());
        trans->PAppend("REPLACE INTO `item_instance_azerite_milestone_power` (`itemGuid`,`azeriteItemMilestonePowerId`) SELECT {},`azeriteItemMilestonePowerId` FROM `item_instance_azerite_milestone_power` WHERE `itemGuid`={}",stored->GetGUID().GetCounter(),item->GetGUID().GetCounter());
        trans->PAppend("REPLACE INTO `item_instance_azerite_unlocked_essence` (`itemGuid`,`azeriteEssenceId`,`rank`) SELECT {},`azeriteEssenceId`,`rank` FROM `item_instance_azerite_unlocked_essence` WHERE `itemGuid`={}",stored->GetGUID().GetCounter(),item->GetGUID().GetCounter());
        trans->PAppend("REPLACE INTO `item_instance_gems` (`itemGuid`,`gemItemId1`,`gemBonuses1`,`gemContext1`,`gemScalingLevel1`,`gemItemId2`,`gemBonuses2`,`gemContext2`,`gemScalingLevel2`,`gemItemId3`,`gemBonuses3`,`gemContext3`,`gemScalingLevel3`) SELECT {},`gemItemId1`,`gemBonuses1`,`gemContext1`,`gemScalingLevel1`,`gemItemId2`,`gemBonuses2`,`gemContext2`,`gemScalingLevel2`,`gemItemId3`,`gemBonuses3`,`gemContext3`,`gemScalingLevel3` FROM `item_instance_gems` WHERE `itemGuid`={}",stored->GetGUID().GetCounter(),item->GetGUID().GetCounter());
        trans->PAppend("REPLACE INTO `item_instance_modifiers` (`itemGuid`,`fixedScalingLevel`,`artifactKnowledgeLevel`) SELECT {},`fixedScalingLevel`,`artifactKnowledgeLevel` FROM `item_instance_modifiers` WHERE `itemGuid`={}",stored->GetGUID().GetCounter(),item->GetGUID().GetCounter());
        trans->PAppend("REPLACE INTO `item_instance_transmog` (`itemGuid`,`itemModifiedAppearanceAllSpecs`,`itemModifiedAppearanceSpec1`,`itemModifiedAppearanceSpec2`,`itemModifiedAppearanceSpec3`,`itemModifiedAppearanceSpec4`,`itemModifiedAppearanceSpec5`,`spellItemEnchantmentAllSpecs`,`spellItemEnchantmentSpec1`,`spellItemEnchantmentSpec2`,`spellItemEnchantmentSpec3`,`spellItemEnchantmentSpec4`,`spellItemEnchantmentSpec5`,`secondaryItemModifiedAppearanceAllSpecs`,`secondaryItemModifiedAppearanceSpec1`,`secondaryItemModifiedAppearanceSpec2`,`secondaryItemModifiedAppearanceSpec3`,`secondaryItemModifiedAppearanceSpec4`,`secondaryItemModifiedAppearanceSpec5`) SELECT {},`itemModifiedAppearanceAllSpecs`,`itemModifiedAppearanceSpec1`,`itemModifiedAppearanceSpec2`,`itemModifiedAppearanceSpec3`,`itemModifiedAppearanceSpec4`,`itemModifiedAppearanceSpec5`,`spellItemEnchantmentAllSpecs`,`spellItemEnchantmentSpec1`,`spellItemEnchantmentSpec2`,`spellItemEnchantmentSpec3`,`spellItemEnchantmentSpec4`,`spellItemEnchantmentSpec5`,`secondaryItemModifiedAppearanceAllSpecs`,`secondaryItemModifiedAppearanceSpec1`,`secondaryItemModifiedAppearanceSpec2`,`secondaryItemModifiedAppearanceSpec3`,`secondaryItemModifiedAppearanceSpec4`,`secondaryItemModifiedAppearanceSpec5` FROM `item_instance_transmog` WHERE `itemGuid`={}",stored->GetGUID().GetCounter(),item->GetGUID().GetCounter());
    }
    trans->PAppend("DELETE FROM hyjal_recovery WHERE item_guid={} AND state<>'pending'",stored->GetGUID().GetCounter());
    trans->PAppend("INSERT INTO hyjal_discarded (item_guid,character_guid,game_account,bnet_account,entry,item_count,sell_value,item_data,discarded_at,state) VALUES ({},{},{},{},{},{},{},'{}',UNIX_TIMESTAMP(),'available') ON DUPLICATE KEY UPDATE character_guid=VALUES(character_guid),game_account=VALUES(game_account),bnet_account=VALUES(bnet_account),entry=VALUES(entry),item_count=VALUES(item_count),sell_value=VALUES(sell_value),item_data=VALUES(item_data),discarded_at=VALUES(discarded_at),state='available'",
       stored->GetGUID().GetCounter(),player->GetGUID().GetCounter(),player->GetSession()->GetAccountId(),player->GetSession()->GetBattlenetAccountId(),stored->GetEntry(),count,sellValue,data);
    CharacterDatabase.DirectCommitTransaction(trans);
    delete stored;
    return true;
}
}
#endif
