#ifndef HYJAL_BOOST_TRAINING_H
#define HYJAL_BOOST_TRAINING_H
#include "HyjalAccountSettings.h"
#include "Player.h"
#include "ObjectMgr.h"
#include "SpellMgr.h"
#include "SpellInfo.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "Log.h"
#include <array>
#include <map>
#include <vector>
namespace HyjalBoostTraining
{
struct Lesson {uint32 spell,level,skill,rank,faction;std::array<uint32,3> required;};
inline std::vector<Lesson> const& Lessons(uint32 classId)
{
 static std::map<uint32,std::vector<Lesson>> cache;
 auto [it,added]=cache.try_emplace(classId);if(!added)return it->second;
 QueryResult rows=WorldDatabase.PQuery("SELECT DISTINCT ts.SpellId,ts.ReqLevel,ts.ReqSkillLine,ts.ReqSkillRank,ct.faction,ts.ReqAbility1,ts.ReqAbility2,ts.ReqAbility3 FROM trainer_spell ts JOIN creature_trainer link ON link.TrainerId=ts.TrainerId JOIN trainer t ON t.Id=ts.TrainerId JOIN creature_template ct ON ct.entry=link.CreatureID WHERE ct.trainer_class={} AND t.Type<>3 AND ts.ReqLevel<=60 AND EXISTS (SELECT 1 FROM creature cr WHERE cr.id=ct.entry AND cr.map IN (0,1,2991)) ORDER BY ts.ReqLevel,ts.SpellId,ct.faction",classId);
 if(rows)do{auto* f=rows->Fetch();it->second.push_back({f[0].GetUInt32(),f[1].GetUInt32(),f[2].GetUInt32(),f[3].GetUInt32(),f[4].GetUInt32(),{f[5].GetUInt32(),f[6].GetUInt32(),f[7].GetUInt32()}});}while(rows->NextRow());
 return it->second;
}
inline bool Learn(Player* player,uint32 id)
{
 SpellInfo const* spell=sSpellMgr->GetSpellInfo(id,DIFFICULTY_NONE);
 if(!spell || spell->SpellLevel>60 || player->HasSpell(id) || !player->IsSpellFitByClassAndRace(id) || !SpellMgr::IsSpellValid(spell,player,false))return false;
 player->LearnSpell(id,false,0,true);return player->HasSpell(id);
}
inline void Train(Player* player)
{
 player->LearnDefaultSkills();player->UpdateSkillsForLevel();
 // Base class-quest abilities, not talent choices or unrelated professions.
 // Learning these first allows their trainer ranks to satisfy prerequisite checks.
 switch(player->GetClass()){
 case CLASS_WARRIOR:for(uint32 id:{71u,355u,2458u,20252u})Learn(player,id);break;
 case CLASS_PALADIN:for(uint32 id:{7328u,13819u,23214u})Learn(player,id);break;
 case CLASS_HUNTER:for(uint32 id:{1515u,883u,982u,2641u,699u,5149u})Learn(player,id);break;
 case CLASS_ROGUE:
  for(uint32 id:{1804u,2842u})Learn(player,id);
  for(uint32 skill:{633u /* Classic Lockpicking */,40u /* Classic Poisons */})if(player->HasSkill(skill))player->SetSkill(skill,player->GetSkillStep(skill),300,300);
  break;
 case CLASS_DRUID:for(uint32 id:{5487u,1066u,768u,783u,9634u})Learn(player,id);break;
 case CLASS_WARLOCK:for(uint32 id:{688u,697u,712u,691u,5784u,23161u})Learn(player,id);break;
 default:break;
 }
 FactionTemplateEntry const* own=sFactionTemplateStore.LookupEntry(player->GetFaction());
 uint32 learned=0;
 // Repeat because some trainer entries refer to a prerequisite rank with a higher spell ID.
 for(uint32 pass=0;pass<20;++pass){
  uint32 changed=0;
  for(Lesson const& lesson:Lessons(player->GetClass())){
   if(lesson.level>player->GetLevel() || (lesson.skill && player->GetBaseSkillValue(lesson.skill)<lesson.rank))continue;
   FactionTemplateEntry const* trainer=sFactionTemplateStore.LookupEntry(lesson.faction);
   bool hostileTrainer=own && trainer && (own->IsHostileTo(trainer) || trainer->IsHostileTo(own));
   bool ready=true;for(uint32 req:lesson.required)if(req && !player->HasSpell(req))ready=false;if(!ready)continue;
   SpellInfo const* spell=sSpellMgr->GetSpellInfo(lesson.spell,DIFFICULTY_NONE);
   if(!spell || spell->SpellLevel>60 || !player->IsSpellFitByClassAndRace(lesson.spell))continue;
   // Custom race/class combinations may have no friendly trainer. Class lessons still apply; city travel remains faction-specific.
   if(player->GetClass()==CLASS_MAGE && hostileTrainer && (spell->HasEffect(SPELL_EFFECT_TELEPORT_UNITS) || spell->HasEffect(SPELL_EFFECT_SUMMON_OBJECT_WILD)))continue;
   if(spell->HasEffect(SPELL_EFFECT_LEARN_SPELL)){
    for(SpellEffectInfo const& effect:spell->GetEffects())if(effect.IsEffect(SPELL_EFFECT_LEARN_SPELL))changed+=Learn(player,effect.TriggerSpell)?1:0;
   }else changed+=Learn(player,lesson.spell)?1:0;
  }
  learned+=changed;if(!changed)break;
 }
 for(uint32 id:{33388u,33391u,1302661u})if(sSpellMgr->GetSpellInfo(id,DIFFICULTY_NONE) && !player->HasSpell(id) && (id!=1302661u || HyjalAccountSettings::FreeMount(player)))player->LearnSpell(id,false,0,true);
 if(player->GetSkillValue(SKILL_RIDING)<150)player->SetSkill(SKILL_RIDING,2,150,150);
 TC_LOG_INFO("server", "Hyjal fresh-60 training: character {} class {} learned {} trainer spells; riding {}",player->GetGUID().GetCounter(),uint32(player->GetClass()),learned,player->GetSkillValue(SKILL_RIDING));
}
inline void Mark(CharacterDatabaseTransaction& trans,uint64 guid,std::string const& order)
{
 trans->PAppend("INSERT IGNORE INTO hyjal_boost_training(guid,order_id) VALUES({},'{}')",guid,order);
}
}
#endif
