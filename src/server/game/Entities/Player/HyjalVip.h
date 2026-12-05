/*
 * Hyjal VIP (2026-11-28): a monthly supporter rank sold on hyjal.gg (PayPal). Cosmetic only, never a gameplay advantage.
 *  - auth.hyjal_vip(account_id = battlenet account, vip_until) is written by the website; the worldserver caches it per account
 *    (at login and on the console command "vipsync <battlenet account>" the website sends after every payment).
 *  - every character of a VIP receives the Royal Golden Supporter's Shirt (900020) once (auth.hyjal_vip_shirt); ".vip" gives it
 *    again. The shirt is soulbound, has no sell value and unlocks the Supporter effects menu while VIP lasts.
 *  - a VIP gets every journal companion pet it does not own yet. Those copies are listed in auth.hyjal_vip_pets and are taken
 *    back when VIP ends; pets the account collected itself are never listed there and are never touched. VIP copies can't be caged.
 */
#ifndef HyjalVip_h__
#define HyjalVip_h__

#include "Define.h"
#include <ctime>
#include <string>

class Player;
class WorldSession;

namespace HyjalVip
{
    constexpr uint32 Shirt = 900020;

    TC_GAME_API void Load(uint32 battlenetAccountId);            // (re)read VIP time and the VIP pet list from the auth database
    TC_GAME_API time_t Until(uint32 battlenetAccountId);
    TC_GAME_API bool IsVip(WorldSession const* session);
    TC_GAME_API bool IsVipPet(uint32 battlenetAccountId, uint64 battlePetGuid);
    TC_GAME_API void KeepPet(uint32 battlenetAccountId, uint64 battlePetGuid);   // a VIP copy becomes the account's own
    TC_GAME_API void Sync(Player* player);                        // shirt once per character, pets granted or taken back
    TC_GAME_API bool GiveShirt(Player* player, std::string& message);
    TC_GAME_API void Forget(uint32 battlenetAccountId);
    TC_GAME_API std::string UntilText(time_t until);
}

#endif
