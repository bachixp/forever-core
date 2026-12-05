#ifndef HYJAL_FRESH_60_H
#define HYJAL_FRESH_60_H
#include "Player.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "ObjectMgr.h"
#include "DatabaseEnv.h"
#include "Mail.h"
#include <memory>
#include <vector>
namespace HyjalFresh60
{
constexpr uint32 Gold = 250;
struct Gear { uint32 id, count, bonus; };
inline bool Prepare(Player* player, std::vector<std::unique_ptr<Item>>& items, std::string& error)
{
 QueryResult rows=WorldDatabase.PQuery("SELECT ItemID,Count,RandomPropertyID FROM shop_boost_item WHERE BoostType=61 AND ClassID={}",uint32(player->GetClass()));
 if(!rows){error="No fresh-60 kit is configured for this class";return false;}
 uint32 coverage=0;bool weapon=false;uint32 bags=0;
 do{
  auto* f=rows->Fetch();uint32 id=f[0].GetUInt32(),count=f[1].GetUInt32(),bonus=f[2].GetUInt32();
  // Dwarf and gnome hunters get a gun and matching ammunition instead of a bow.
  if(player->GetClass()==CLASS_HUNTER && (player->GetRace()==RACE_DWARF || player->GetRace()==RACE_GNOME)){
   if(id==15296)id=15325;if(id==11285)id=11284;if(id==8217)id=7372;
  }
  ItemTemplate const* p=sObjectMgr->GetItemTemplate(id);
  if(!p || !count || count>1000 || p->GetBaseRequiredLevel()>60 || !(p->GetAllowableClass()&player->GetClassMask()) || !p->GetAllowableRace().HasRace(player->GetRace())){
   error="A fresh-60 kit item is unavailable for this race or class";return false;
  }
  uint32 slot=p->GetInventoryType();if(slot==INVTYPE_ROBE)slot=INVTYPE_CHEST;
  if(slot<32)coverage|=1u<<slot;
  if(p->IsWeapon() && (slot==INVTYPE_2HWEAPON || slot==INVTYPE_WEAPON || slot==INVTYPE_WEAPONMAINHAND))weapon=true;
  if(id==4500)bags+=count;
  for(uint32 left=count;left;){
   uint32 stack=std::min<uint32>(left,std::max<uint32>(p->GetMaxStackSize(),1));left-=stack;
   std::unique_ptr<Item> item(Item::CreateItem(id,stack,ItemContext::NONE,player));
   if(!item){error="A fresh-60 kit item could not be created";return false;}
   if(bonus)item->SetItemRandomBonusList(bonus);
   items.push_back(std::move(item));
  }
 }while(rows->NextRow());
 uint32 required=(1u<<INVTYPE_HEAD)|(1u<<INVTYPE_NECK)|(1u<<INVTYPE_SHOULDERS)|(1u<<INVTYPE_CHEST)|(1u<<INVTYPE_WAIST)|(1u<<INVTYPE_LEGS)|(1u<<INVTYPE_FEET)|(1u<<INVTYPE_WRISTS)|(1u<<INVTYPE_HANDS)|(1u<<INVTYPE_FINGER)|(1u<<INVTYPE_TRINKET)|(1u<<INVTYPE_CLOAK);
 if((coverage&required)!=required || !weapon || bags!=4){error="The fresh-60 kit is incomplete; no credits will be kept";return false;}
 return true;
}
inline void Proficiencies(Player* player, std::vector<std::unique_ptr<Item>> const& items)
{
 auto learn=[&](uint32 spell){if(!player->HasSpell(spell))player->LearnSpell(spell,false);};
 switch(player->GetClass()){
 case CLASS_WARRIOR:learn(197);learn(750);break;
 case CLASS_PALADIN:learn(199);learn(750);break;
 case CLASS_HUNTER:learn(197);learn(264);learn(266);learn(8737);break;
 case CLASS_ROGUE:learn(201);learn(1180);learn(674);break;
 case CLASS_SHAMAN:learn(227);learn(8737);break;
 case CLASS_PRIEST:case CLASS_MAGE:case CLASS_WARLOCK:learn(227);learn(5009);break;
 case CLASS_DRUID:learn(227);break;
 default:break;
 }
 for(auto const& item:items)if(item->GetTemplate()->IsWeapon())
  if(uint32 skill=item->GetTemplate()->GetSkill();skill && player->HasSkill(skill))player->SetSkill(skill,player->GetSkillStep(skill),300,300);
}
inline void Mail(Player* player, std::vector<std::unique_ptr<Item>>& items, CharacterDatabaseTransaction& trans)
{
 for(size_t i=0;i<items.size();i+=MAX_MAIL_ITEMS){
  MailDraft draft("Hyjal Fresh 60 Kit", "Welcome to level 60! Enclosed: your class gear and weapons, four 16-slot backpacks, supplies and 250 gold for your next adventure. Class trainer skills through level 60 and riding have already been taught. Equip these items yourself; your existing gear is unchanged. Extra attachments arrive in additional letters.");
  if(i==0)draft.AddMoney(uint64(Gold)*GOLD);
  for(size_t j=i;j<std::min(items.size(),i+MAX_MAIL_ITEMS);++j){items[j]->SaveToDB(trans);draft.AddItem(items[j].release());}
  draft.SendMailTo(trans,MailReceiver(player),MailSender(MAIL_NORMAL,UI64LIT(0),MAIL_STATIONERY_GM),MAIL_CHECK_MASK_NOT_RETURNABLE);
 }
}
}
#endif
