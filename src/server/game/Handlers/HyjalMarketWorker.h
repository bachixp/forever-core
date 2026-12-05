#ifndef HYJAL_MARKET_WORKER_H
#define HYJAL_MARKET_WORKER_H
#include "CharacterCache.h"
#include "ObjectAccessor.h"
#include "GuildMgr.h"
#include "ArenaTeamMgr.h"
#include "WorldSession.h"
namespace HyjalMarket
{
inline void Metadata(uint64 guid)
{
 auto exportNames=[&](char const* kind,char const* table,char const* column,char const* guidColumn="guid")
 {
  if(auto result=CharacterDatabase.PQuery("SELECT `{}` FROM `{}` WHERE `{}`={}",column,table,guidColumn,guid))
  do
  {
   uint32 id=(*result)[0].GetUInt32();std::string name;
   if(std::string(kind)=="skill"){if(auto e=sSkillLineStore.LookupEntry(id))name=e->DisplayName[LOCALE_enUS];}
   else if(std::string(kind)=="achievement"){if(auto e=sAchievementStore.LookupEntry(id))name=e->Title[LOCALE_enUS];}
   else if(std::string(kind)=="spell"){if(auto e=sSpellNameStore.LookupEntry(id))name=e->Name[LOCALE_enUS];}
   else if(std::string(kind)=="talent"){if(auto e=sTalentStore.LookupEntry(id)){if(auto spell=sSpellNameStore.LookupEntry(e->SpellID?e->SpellID:e->SpellRank[0]))name=spell->Name[LOCALE_enUS];}}
   else if(std::string(kind)=="currency"){if(auto e=sCurrencyTypesStore.LookupEntry(id))name=e->Name[LOCALE_enUS];}
   else if(std::string(kind)=="faction"){if(auto e=sFactionStore.LookupEntry(id))name=e->Name[LOCALE_enUS];}
   if(!name.empty()){CharacterDatabase.EscapeString(name);CharacterDatabase.PExecute("REPLACE INTO hyjal_market_meta(kind,id,name) VALUES('{}',{},'{}')",kind,id,name);}
  }while(result->NextRow());
 };
 exportNames("currency","character_currency","Currency","CharacterGuid");
 exportNames("talent","character_talent","talentId");
 if(auto items=CharacterDatabase.PQuery("SELECT DISTINCT ii.itemEntry FROM item_instance ii LEFT JOIN hyjal_item_meta m ON m.entry=ii.itemEntry WHERE ii.owner_guid={} AND m.entry IS NULL LIMIT 1000",guid))
 do{uint32 entry=(*items)[0].GetUInt32();if(std::unique_ptr<Item> item{Item::CreateItem(entry,1,ItemContext::NONE)}){std::string data=HyjalArmory::ItemJson(item.get());CharacterDatabase.EscapeString(data);CharacterDatabase.PExecute("REPLACE INTO hyjal_item_meta(entry,data,updated_at) VALUES({},'{}',UNIX_TIMESTAMP())",entry,data);}}while(items->NextRow());
 exportNames("skill","character_skills","skill");exportNames("achievement","character_achievement","achievement");exportNames("spell","character_spell","spell");exportNames("faction","character_reputation","faction");
}
inline bool Busy(uint32 account,ObjectGuid guid)
{
 if(ObjectAccessor::FindPlayer(guid))return true;
 for(auto const& [id,session]:sWorld->GetAllSessions())if(session->GetAccountId()==account && session->PlayerLoading())return true;
 return false;
}
inline void Reject(uint64 id,char const* reason)
{
 CharacterDatabaseTransaction trans=CharacterDatabase.BeginTransaction();
 trans->PAppend("DELETE FROM hyjal_market_lock WHERE listing_id={}",id);
 trans->PAppend("UPDATE hyjal_market SET state='failed',message='{}' WHERE id={} AND state='pending'",reason,id);
 CharacterDatabase.DirectCommitTransaction(trans);
}
inline void Tick()
{
 CharacterDatabase.DirectExecute("UPDATE hyjal_market_service SET heartbeat=UNIX_TIMESTAMP() WHERE id=1");
 if(auto result=CharacterDatabase.Query("SELECT id,character_guid,seller_game,state,buyer_game FROM hyjal_market WHERE state IN('pending','cancel_pending','buy_pending') OR (state='sold' AND cache_synced=0) ORDER BY id LIMIT 10"))
 do
 {
  auto f=result->Fetch();uint64 id=f[0].GetUInt64(),low=f[1].GetUInt64();uint32 account=f[2].GetUInt32();std::string state=f[3].GetString();ObjectGuid guid=ObjectGuid::Create<HighGuid::Player>(low);
  if(state=="pending")
  {
   if(Busy(account,guid)){Reject(id,"Log out completely before listing this character.");continue;}
   if(sGuildMgr->GetGuildByLeader(guid)||sArenaTeamMgr->GetArenaTeamByCaptain(guid)){Reject(id,"Transfer guild or arena-team leadership before listing.");continue;}
   auto valid=CharacterDatabase.PQuery("SELECT 1 FROM characters c JOIN auth.account a ON a.id=c.account JOIN hyjal_market m ON m.character_guid=c.guid WHERE m.id={} AND c.account={} AND a.battlenet_account=m.seller_bnet AND c.online=0 AND c.deleteDate IS NULL",id,account);
   if(!valid){Reject(id,"Character ownership or offline status changed.");continue;}
   Metadata(low);
   CharacterDatabase.PExecute("UPDATE hyjal_market SET state='active',message='' WHERE id={} AND state='pending'",id);
  }
  else if(state=="cancel_pending")
  {
   CharacterDatabaseTransaction trans=CharacterDatabase.BeginTransaction();
   trans->PAppend("UPDATE hyjal_market SET state='cancelled',message='' WHERE id={} AND state='cancel_pending'",id);
   trans->PAppend("DELETE FROM hyjal_market_lock WHERE listing_id={}",id);CharacterDatabase.DirectCommitTransaction(trans);
  }
  else if(state=="buy_pending")
  {
   // Unrelated characters loading on either account must not reserve the sale indefinitely.
   if(ObjectAccessor::FindPlayer(guid))
   {
    CharacterDatabase.PExecute("UPDATE hyjal_market SET state='active',message='Character is busy; no tokens were charged.' WHERE id={} AND state='buy_pending'",id);
    continue;
   }
   CharacterDatabase.DirectExecute(Trinity::StringFormat("CALL hyjal_market_buy_v1({}, {})",id,sWorld->getIntConfig(CONFIG_CHARACTERS_PER_REALM)).c_str());
  }
  else if(state=="sold")
  {
   // Keep login locked until both DB ownership and the in-memory character cache agree.
   sCharacterCache->UpdateCharacterAccountId(guid,f[4].GetUInt32());
   CharacterDatabaseTransaction trans=CharacterDatabase.BeginTransaction();
   trans->PAppend("UPDATE hyjal_market SET cache_synced=1 WHERE id={} AND state='sold'",id);
   trans->PAppend("DELETE FROM hyjal_market_lock WHERE listing_id={}",id);CharacterDatabase.DirectCommitTransaction(trans);
  }
 }while(result->NextRow());
}
}
#endif
