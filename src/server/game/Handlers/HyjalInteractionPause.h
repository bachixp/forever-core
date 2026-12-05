// Release only movement pauses started by gossip, after the last visitor leaves/closes.
#ifndef HYJAL_INTERACTION_PAUSE_H
#define HYJAL_INTERACTION_PAUSE_H
#include "Creature.h"
#include "Player.h"
#include "GossipDef.h"
#include "ObjectAccessor.h"
#include "MapManager.h"
#include "Map.h"
#include <map>
#include <set>
namespace HyjalInteraction
{
struct Visit { uint32 map; uint32 instance; std::set<ObjectGuid> visitors; };
inline std::map<ObjectGuid,Visit> visits;
inline void Begin(Player* p,Creature* c)
{
 auto& v=visits[c->GetGUID()];v.map=c->GetMapId();v.instance=c->GetInstanceId();v.visitors.insert(p->GetGUID());
}
inline void Update()
{
 for(auto it=visits.begin();it!=visits.end();)
 {
  Map* map=sMapMgr->FindMap(it->second.map,it->second.instance);
  Creature* c=map?map->GetCreature(it->first):nullptr;
  if(!c){it=visits.erase(it);continue;}
  auto& visitors=it->second.visitors;
  for(auto v=visitors.begin();v!=visitors.end();)
  {
   Player* p=ObjectAccessor::FindConnectedPlayer(*v);
   if(!p || !p->IsInWorld() || p->GetMap()!=map || !p->IsWithinDistInMap(c,10.0f) || p->PlayerTalkClass->GetInteractionData().SourceGuid!=it->first)
    v=visitors.erase(v);
   else ++v;
  }
  if(visitors.empty()){c->ResumeMovement(1);it=visits.erase(it);}else ++it;
 }
}
}
#endif
