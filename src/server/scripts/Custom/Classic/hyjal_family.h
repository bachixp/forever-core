#pragma once
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "Creature.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "Log.h"
#include <cmath>
#include <vector>
namespace HyjalPond {
constexpr float X = -8636.296828215f, Y = 763.686061386f, Z = 97.240400000f, Radius = 9.252414034f, Start = 1.912235667f;
constexpr float Pi = 3.14159265358979323846f;
}

class hyjal_family_child : public CreatureScript {
public:
 hyjal_family_child() : CreatureScript("hyjal_family_child") { }
 struct AI : ScriptedAI {
  explicit AI(Creature* c) : ScriptedAI(c) { }
  bool launched=false;
  void GroundRun() {
   me->SetCanFly(false);
   me->SetDisableGravity(false);
   me->SetHover(false);
   me->SetFall(false);
   me->SetSwim(false);
   me->SetWalk(false);
   me->SetAnimTier(AnimTier::Ground);
  }
  void Reset() override {
   bool ava=me->GetEntry()==900201;
   launched=false;
   me->SetReactState(REACT_PASSIVE); me->SetImmuneToAll(true);
   me->SetUninteractible(false);
   me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE); me->SetUnitFlag(UNIT_FLAG_IMMUNE);
   GroundRun();
   me->SetLevel(ava?2:1); me->SetObjectScale(ava?0.85f:0.75f);
   me->SetEmoteState(EMOTE_ONESHOT_NONE); me->GetMotionMaster()->MoveIdle();
  }
  void DamageTaken(Unit*, uint32& damage, DamageEffectType, SpellInfo const*) override { damage=0; }
  void RunLoop() {
   using namespace HyjalPond;
   GroundRun();
   float start=std::atan2(me->GetPositionY()-Y,me->GetPositionX()-X);
   std::vector<G3D::Vector3> points;
   // Match native cyclic-path layout: the initial position is removed after entering the cycle.
   points.emplace_back(me->GetPositionX(),me->GetPositionY(),Z);
   for(unsigned k=0;k<96;++k) {
    float a=start+2*Pi*float(k)/96.0f;
    points.emplace_back(X+Radius*std::cos(a),Y+Radius*std::sin(a),Z);
   }
   Movement::MoveSplineInit init(me); init.MovebyPath(points); init.SetSmooth();
   init.SetCyclic(); init.SetUncompressed(); init.SetWalk(false); init.SetVelocity(7.0f);
   int32 duration=init.Launch(); launched=true;
   TC_LOG_INFO("server.loading","Hyjal pond run: {} level {} targetable, cyclic ground run at ({}, {}, {}), duration {}ms",me->GetName(),uint32(me->GetLevel()),me->GetPositionX(),me->GetPositionY(),me->GetPositionZ(),duration);
  }
  void UpdateAI(uint32) override {
   if(!launched || me->movespline->Finalized()) RunLoop();
  }
 };
 CreatureAI* GetAI(Creature* c) const override { return new AI(c); }
};
inline void AddSC_hyjal_family() { new hyjal_family_child(); }
