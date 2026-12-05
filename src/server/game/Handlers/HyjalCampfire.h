/*
 * Hyjal: WoW Forever "The Great Outdoors" tutorial quests ask the player to /sit near a camp's campfire while having the
 * Welcoming Campfire aura (normally applied by a server-side area trigger this database does not have), so the objective
 * never completed. Sitting (/sit or the sit key) within 8 yards of a campfire spell focus applies the aura and counts the sit.
 */
#ifndef HYJAL_CAMPFIRE_H
#define HYJAL_CAMPFIRE_H

#include "CriteriaHandler.h"
#include "ObjectMgr.h"
#include "QuestDef.h"
#include "GameObject.h"
#include "Player.h"
#include "SharedDefines.h"

namespace HyjalQuestCredit
{
    // Hyjal 2026-11-15: credit one quest objective directly. Used for WoW Forever criteria-tree objectives (type 14) whose client
    // criteria (with aura modifiers) the server does not always see complete: on LIVE 75 characters were stuck on Reading the
    // Leylines and The Great Outdoors kept getting reports, although the player did what the objective asks.
    inline void Objective(Player* player, uint32 questId, uint32 objectiveId)
    {
        if (!player || player->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
            return;
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return;
        uint16 slot = player->FindQuestSlot(questId);
        if (slot >= MAX_QUEST_LOG_SIZE)
            return;
        for (QuestObjective const& obj : quest->GetObjectives())
        {
            if (obj.ID != objectiveId)
                continue;
            if (!player->IsQuestObjectiveComplete(slot, quest, obj))
            {
                player->SetQuestObjectiveData(obj, std::max<int32>(obj.Amount, 1));
                player->SendQuestUpdateAddCreditSimple(obj);
            }
            break;
        }
        if (player->CanCompleteQuest(questId))
            player->CompleteQuest(questId);
    }
}

namespace HyjalCampfire
{
    // The Great Outdoors: { quest, "sit near the campfire" objective, "gain the Boosted Rest buff" objective }
    struct OutdoorsQuest { uint32 Quest; uint32 SitObjective; uint32 BoostedObjective; };
    constexpr OutdoorsQuest OutdoorsQuests[] =
    {
        { 95998, 471841, 471934 }, { 96101, 472272, 472273 }, { 96604, 473689, 473690 }, { 96605, 473693, 473694 },
        { 96606, 473697, 473698 }, { 96607, 473701, 473702 }, { 96608, 473705, 473706 },
    };

    inline void CreditSit(Player* player)
    {
        for (OutdoorsQuest const& q : OutdoorsQuests)
            HyjalQuestCredit::Objective(player, q.Quest, q.SitObjective);
    }

    inline void CreditBoostedRest(Player* player)
    {
        for (OutdoorsQuest const& q : OutdoorsQuests)
            HyjalQuestCredit::Objective(player, q.Quest, q.BoostedObjective);
    }

    constexpr uint32 SpellWelcomingCampfire = 1289723;
    constexpr uint32 SpellFocusCampfire = 4;
    constexpr float Range = 8.0f;
    constexpr uint32 Quests[] = { 95998, 96101, 96604, 96605, 96606, 96607, 96608 };

    inline void OnSit(Player* player, bool fromStandState)
    {
        if (!player || !player->IsAlive())
            return;

        bool onQuest = false;
        for (uint32 quest : Quests)
            if (player->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE)
                onQuest = true;
        if (!onQuest)
            return;

        GameObject* fire = player->FindNearestGameObjectOfType(GAMEOBJECT_TYPE_SPELL_FOCUS, Range);
        TC_LOG_INFO("misc", "Campfire: {} sits (key {}), nearest spell focus {} type {}", player->GetName(), fromStandState,
            fire ? fire->GetEntry() : 0, fire ? fire->GetGOInfo()->spellFocus.spellFocusType : 0);
        if (!fire || fire->GetGOInfo()->spellFocus.spellFocusType != SpellFocusCampfire)
            return;

        if (!player->HasAura(SpellWelcomingCampfire))
        {
            Aura* aura = player->AddAura(SpellWelcomingCampfire, player);
            TC_LOG_INFO("misc", "Campfire: Welcoming Campfire {} on {}", aura ? "applied" : "FAILED", player->GetName());
        }

        // count the sit like the /sit emote the objective listens for (the sit key only changes the stand state)
        player->UpdateCriteria(CriteriaType::DoEmote, TEXT_EMOTE_SIT, 0, 0, nullptr);
        if (player->HasAura(SpellWelcomingCampfire))
            CreditSit(player);
    }
}

#endif
