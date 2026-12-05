#ifndef HYJAL_WEB_SHOP_H
#define HYJAL_WEB_SHOP_H
#include "Player.h"
#include "WorldSession.h"
#include "DatabaseEnv.h"
#include "ObjectAccessor.h"
#include "Chat.h"
#include "Mail.h"
#include "Item.h"
#include "ObjectMgr.h"
#include "HyjalShopProfession.h"
#include "HyjalFresh60.h"
#include "HyjalBoostTraining.h"
#include "World.h"
#include "AsyncCallbackProcessor.h"
#include "Transaction.h"
#include "Log.h"
#include <unordered_set>
namespace HyjalWebShop
{
inline void Schema()
{
 CharacterDatabase.DirectExecute("CREATE TABLE IF NOT EXISTS hyjal_webshop_order(id CHAR(32) PRIMARY KEY,account_id INT UNSIGNED NOT NULL,game_account_id INT UNSIGNED NOT NULL,guid BIGINT UNSIGNED NOT NULL,product_id INT UNSIGNED NOT NULL,kind VARCHAR(20) NOT NULL,param1 INT UNSIGNED NOT NULL,param2 INT UNSIGNED NOT NULL DEFAULT 0,price INT UNSIGNED NOT NULL,name VARCHAR(100) NOT NULL,state VARCHAR(20) NOT NULL DEFAULT 'queued',error VARCHAR(160) NOT NULL DEFAULT '',created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,delivered_at DATETIME NULL,INDEX(guid,state),INDEX(account_id,created_at))");
 CharacterDatabase.DirectExecute("CREATE TABLE IF NOT EXISTS hyjal_boost_training(guid BIGINT UNSIGNED PRIMARY KEY,order_id CHAR(32) NOT NULL,trained_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP)");
 CharacterDatabase.DirectExecute("CREATE TABLE IF NOT EXISTS hyjal_webshop_service(id TINYINT PRIMARY KEY,heartbeat BIGINT UNSIGNED NOT NULL)");
}
inline AsyncCallbackProcessor<TransactionCallback>& Callbacks(){static AsyncCallbackProcessor<TransactionCallback> callbacks;return callbacks;}
inline std::unordered_set<uint64>& InFlight(){static std::unordered_set<uint64> guids;return guids;}
inline uint32 ProfessionSpell(uint32 skill)
{
 switch(skill){case 171:return 2259;case 164:return 2018;case 333:return 7411;case 202:return 4036;case 182:return 2366;case 165:return 2108;case 186:return 2575;case 393:return 8613;case 197:return 3908;case 185:return 2550;case 129:return 3273;case 356:return 7620;default:return 0;}
}
inline bool Primary(uint32 skill){return skill!=185 && skill!=129 && skill!=356;}
inline void Deliver(Player* player)
{
 if(!player || !player->IsInWorld() || player->IsInCombat() || !player->IsAlive() || InFlight().contains(player->GetGUID().GetCounter()))return;
 QueryResult rows=CharacterDatabase.PQuery("SELECT id,game_account_id,kind,param1,param2,name FROM hyjal_webshop_order WHERE guid={} AND state='queued' ORDER BY created_at,id LIMIT 10",player->GetGUID().GetCounter());
 if(!rows)return;
 do{
  auto* f=rows->Fetch();std::string id=f[0].GetString(),kind=f[2].GetString();uint32 value=f[3].GetUInt32(),value2=f[4].GetUInt32();std::string error;
  if(id.size()!=32 || id.find_first_not_of("0123456789abcdef")!=std::string::npos)continue;
  if(player->GetSession()->GetAccountId()!=f[1].GetUInt32())error="Character account changed before delivery";
  if(QueryResult locked=CharacterDatabase.PQuery("SELECT guid FROM hyjal_market_lock WHERE guid={}",player->GetGUID().GetCounter()))error="Character is listed on the marketplace";
  if(kind=="gold" && (value==0 || value>100000000 || player->GetMoney()>MAX_MONEY_AMOUNT-value))error="This character cannot hold that much gold";
  if(kind=="level" && (value==0 || value>60 || player->GetLevel()>=(value2==1?std::min<uint32>(60,sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL)):value)))error="Character already meets the requested level";
  if(kind=="service" && (value<1 || value>4 || (value>=3 && player->GetLevel()<10)))error="This service is unavailable for this character";
  uint32 flag=kind=="service"?(value==1?AT_LOGIN_RENAME:value==2?AT_LOGIN_CUSTOMIZE:value==3?AT_LOGIN_CHANGE_RACE:AT_LOGIN_CHANGE_FACTION):0;
  if(flag && player->HasAtLoginFlag(AtLoginFlags(flag)))error="This character already has this service pending";
  if(kind=="profession"){
   if(!ProfessionSpell(value) || value2!=300)error="Unsupported profession";
   else if(!player->HasSkill(value) && Primary(value) && player->GetFreePrimaryProfessionPoints()==0)error="Both primary profession slots are occupied";
  }
  if(kind!="gold" && kind!="level" && kind!="service" && kind!="profession" && kind!="item")error="Unsupported shop delivery";
  if(kind=="item" && (!sObjectMgr->GetItemTemplate(value) || value2<1 || value2>20))error="Unsupported item delivery";
  std::vector<std::unique_ptr<Item>> boostItems;
  bool fullBoost=kind=="level" && value==60 && value2==0;
  if(error.empty() && fullBoost)HyjalFresh60::Prepare(player,boostItems,error);
  if(!error.empty()){
   // Error strings above are server constants, never client input.
   CharacterDatabase.DirectPExecute("UPDATE hyjal_webshop_order SET state='failed',error='{}' WHERE id='{}' AND state='queued'",error,id);continue;
  }
  auto trans=CharacterDatabase.BeginTransaction();
  if(kind=="gold")player->ModifyMoney(value);
  else if(kind=="level"){
   player->GiveLevel(uint8(value2==1?std::min<uint32>(player->GetLevel()+value,std::min<uint32>(60,sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL))):value));
   player->SetXP(0);player->InitTalentForLevel();
   if(fullBoost){HyjalFresh60::Proficiencies(player,boostItems);HyjalBoostTraining::Train(player);HyjalBoostTraining::Mark(trans,player->GetGUID().GetCounter(),id);HyjalFresh60::Mail(player,boostItems,trans);}
  }
  else if(kind=="service")player->SetAtLoginFlag(AtLoginFlags(flag));
  else if(kind=="profession"){
   if(!player->HasSkill(value))player->LearnSpell(ProfessionSpell(value),false);
   if(!player->HasSkill(value)){
    CharacterDatabase.DirectPExecute("UPDATE hyjal_webshop_order SET state='failed',error='Profession could not be learned' WHERE id='{}' AND state='queued'",id);continue;
   }
   HyjalShopProfession::Apply(player,value,uint16(value2));
  }
  else if(kind=="item"){
   Item* item=Item::CreateItem(value,value2,ItemContext::NONE,player);
   if(!item){CharacterDatabase.DirectPExecute("UPDATE hyjal_webshop_order SET state='failed',error='Item could not be created' WHERE id='{}' AND state='queued'",id);continue;}
   item->SaveToDB(trans);MailDraft draft("Hyjal shop delivery","Your purchase is enclosed. Enjoy your adventure!");draft.AddItem(item);draft.SendMailTo(trans,MailReceiver(player),MailSender(MAIL_NORMAL,UI64LIT(0),MAIL_STATIONERY_GM),MAIL_CHECK_MASK_NOT_RETURNABLE);
  }
  trans->PAppend("UPDATE hyjal_webshop_order SET state='delivered',delivered_at=UTC_TIMESTAMP() WHERE id='{}' AND state='queued'",id);
  auto login=LoginDatabase.BeginTransaction();player->SaveToDB(login,trans);LoginDatabase.CommitTransaction(login);
  // Queue completion and character changes commit together; a crash cannot duplicate a saved purchase.
  uint64 guid=player->GetGUID().GetCounter();InFlight().insert(guid);
  Callbacks().AddCallback(CharacterDatabase.AsyncCommitTransaction(trans)).AfterComplete([guid,id](bool success){
   if(!success){
    CharacterDatabase.DirectPExecute("UPDATE hyjal_webshop_order SET state='review',error='Delivery save failed; staff review required' WHERE id='{}' AND state='queued'",id);
    TC_LOG_ERROR("server", "Hyjal shop: transaction failed for order {}, character {}; held for review",id,guid);
   }
   else if(Player* online=ObjectAccessor::FindConnectedPlayer(ObjectGuid::Create<HighGuid::Player>(guid)))
    ChatHandler(online->GetSession()).SendSysMessage("Your Hyjal website shop purchase has been delivered.");
   InFlight().erase(guid);
  });
  return; // one character save at a time; repeat ticks cannot duplicate an in-flight order.
 }while(rows->NextRow());
}
inline void CatchUpTraining(Player* player,std::string const& id)
{
 if(!player || !player->IsInWorld() || !player->IsAlive() || player->IsInCombat() || player->GetLevel()<60 || InFlight().contains(player->GetGUID().GetCounter()))return;
 if(id.size()!=32 || id.find_first_not_of("0123456789abcdef")!=std::string::npos)return;
 uint64 guid=player->GetGUID().GetCounter();InFlight().insert(guid);
 HyjalBoostTraining::Train(player);
 auto trans=CharacterDatabase.BeginTransaction();auto login=LoginDatabase.BeginTransaction();
 HyjalBoostTraining::Mark(trans,guid,id);player->SaveToDB(login,trans);LoginDatabase.CommitTransaction(login);
 Callbacks().AddCallback(CharacterDatabase.AsyncCommitTransaction(trans)).AfterComplete([guid](bool success){
  if(success){if(Player* online=ObjectAccessor::FindConnectedPlayer(ObjectGuid::Create<HighGuid::Player>(guid)))ChatHandler(online->GetSession()).SendSysMessage("Your level-60 boost now includes class trainer spells and riding. Training is complete.");}
  else TC_LOG_ERROR("server","Hyjal fresh-60 training save failed for character {}",guid);
  InFlight().erase(guid);
 });
}
inline void Tick()
{
 Callbacks().ProcessReadyCallbacks();
 static bool ready=false;if(!ready){Schema();ready=true;}
 CharacterDatabase.DirectExecute("INSERT INTO hyjal_webshop_service VALUES(1,UNIX_TIMESTAMP()) ON DUPLICATE KEY UPDATE heartbeat=UNIX_TIMESTAMP()");
 QueryResult rows=CharacterDatabase.Query("SELECT DISTINCT o.guid FROM hyjal_webshop_order o JOIN characters ch ON ch.guid=o.guid WHERE o.state='queued' AND ch.online=1 LIMIT 100");
 if(rows)do{if(Player* p=ObjectAccessor::FindConnectedPlayer(ObjectGuid::Create<HighGuid::Player>((*rows)[0].GetUInt64())))Deliver(p);}while(rows->NextRow());
 QueryResult previous=CharacterDatabase.Query("SELECT o.id,o.guid FROM hyjal_webshop_order o JOIN characters ch ON ch.guid=o.guid LEFT JOIN hyjal_boost_training t ON t.guid=o.guid WHERE o.kind='level' AND o.param1=60 AND o.param2=0 AND o.state='delivered' AND ch.online=1 AND ch.level>=60 AND t.guid IS NULL ORDER BY o.created_at LIMIT 50");
 if(previous)do{auto* f=previous->Fetch();if(Player* p=ObjectAccessor::FindConnectedPlayer(ObjectGuid::Create<HighGuid::Player>(f[1].GetUInt64())))CatchUpTraining(p,f[0].GetString());}while(previous->NextRow());
}
}
#endif
