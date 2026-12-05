#ifndef HYJAL_SHOP_PROFESSION_H
#define HYJAL_SHOP_PROFESSION_H
#include "Player.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "SpellMgr.h"
#include <algorithm>
namespace HyjalShopProfession
{
inline bool Apply(Player* player, uint32 skill, uint16 value)
{
    if (!player->HasSkill(skill))
        return false;
    if (auto const* abilities = sDB2Manager.GetSkillLineAbilitiesBySkill(skill))
        for (SkillLineAbilityEntry const* ability : *abilities)
        {
            if (ability->ClassMask && !(ability->ClassMask & player->GetClassMask()))
                continue;
            if (!ability->RaceMask.IsEmpty() && !ability->RaceMask.HasRace(player->GetRace()))
                continue;
            if (!sSpellMgr->GetSpellInfo(ability->Spell, DIFFICULTY_NONE) || player->HasSpell(ability->Spell))
                continue;
            player->LearnSpell(ability->Spell, false, skill, true);
        }
    value = std::max<uint16>(value, player->GetPureSkillValue(skill));
    uint16 maximum = std::max<uint16>(value, player->GetPureMaxSkillValue(skill));
    player->SetSkill(skill, std::max<uint16>(player->GetSkillStep(skill), std::max<uint16>(value / 75, 1)), value, maximum);
    // The recipes: Forever files them under the profession's Classic child line (SkillLineAbility.SkillupSkillLineID, e.g. 2938
    // Classic Blacksmithing), so the loop above only finds the ranks and specializations. Teach every recipe a trainer of this
    // profession teaches at the character's level, like a trainer would.
    if (QueryResult recipes = WorldDatabase.PQuery("SELECT SpellId FROM trainer_spell WHERE ReqSkillLine = {} GROUP BY SpellId HAVING MAX(ReqLevel) <= {}", skill, player->GetLevel()))
    {
        do
        {
            uint32 spellId = (*recipes)[0].GetUInt32();
            if (player->HasSpell(spellId) || !sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE))
                continue;
            bool allowed = false;
            SkillLineAbilityMapBounds bounds = sSpellMgr->GetSkillLineAbilityMapBounds(spellId);
            for (auto itr = bounds.first; itr != bounds.second; ++itr)
            {
                SkillLineAbilityEntry const* ability = itr->second;
                if (ability->SkillLine != int32(skill))
                    continue;
                if (ability->ClassMask && !(ability->ClassMask & player->GetClassMask()))
                    continue;
                if (!ability->RaceMask.IsEmpty() && !ability->RaceMask.HasRace(player->GetRace()))
                    continue;
                allowed = true;
                break;
            }
            if (allowed)
                player->LearnSpell(spellId, false);
        } while (recipes->NextRow());
    }
    return true;
}
inline void Deliver(Player* player)
{
    QueryResult rows = CharacterDatabase.PQuery("SELECT skill, value FROM hyjal_shop_profession WHERE guid = {}", player->GetGUID().GetCounter());
    if (!rows)
        return;
    auto trans = CharacterDatabase.BeginTransaction();
    bool changed = false;
    do
    {
        uint32 skill = (*rows)[0].GetUInt32();
        uint16 value = (*rows)[1].GetUInt16();
        if (Apply(player, skill, value))
        {
            trans->PAppend("DELETE FROM hyjal_shop_profession WHERE guid = {} AND skill = {} AND value <= {}", player->GetGUID().GetCounter(), skill, value);
            changed = true;
        }
    } while (rows->NextRow());
    if (!changed)
        return;
    auto login = LoginDatabase.BeginTransaction();
    player->SaveToDB(login, trans);
    LoginDatabase.CommitTransaction(login);
    // Character skills/spells and removal from the delivery queue commit together.
    CharacterDatabase.CommitTransaction(trans);
}
}
#endif
