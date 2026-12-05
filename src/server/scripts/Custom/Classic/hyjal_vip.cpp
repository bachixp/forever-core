/*
 * Hyjal VIP (2026-11-28), see HyjalVip.h. Cosmetic only: the supporter shirt and its effects, and the companion pets.
 *   .vip                  (players) VIP status; gives the Royal Golden Supporter's Shirt when this character has none
 *   vipsync <bnet id>     (console / website SOAP) re-read the account's VIP time and apply it to its online character
 */
#include "ScriptMgr.h"
#include "Chat.h"
#include "ChatCommand.h"
#include "GameTime.h"
#include "HyjalVip.h"
#include "HyjalAccountSettings.h"
#include "Player.h"
#include "RBAC.h"
#include "StringFormat.h"
#include "World.h"
#include "WorldSession.h"



namespace
{
    void Watch(Player* player, bool wasVip)
    {
        // VIP can end while playing: re-checked every minute from the cached time (no database work)
        player->m_Events.AddEventAtOffset([player, wasVip]
        {
            bool vip = HyjalVip::IsVip(player->GetSession());
            if (vip != wasVip)
                HyjalVip::Sync(player);
            Watch(player, vip);
        }, 60s);
    }
}

class hyjal_vip_player : public PlayerScript
{
public:
    hyjal_vip_player() : PlayerScript("hyjal_vip_player") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        HyjalVip::Load(player->GetSession()->GetBattlenetAccountId());
        HyjalVip::Sync(player);
        Watch(player, HyjalVip::IsVip(player->GetSession()));
    }
};

class hyjal_vip_commands : public CommandScript
{
public:
    hyjal_vip_commands() : CommandScript("hyjal_vip_commands") { }

    std::span<Trinity::ChatCommands::ChatCommandBuilder const> GetCommands() const override
    {
        static Trinity::ChatCommands::ChatCommandTable commands =
        {
            { "vip", HandleVip, rbac::RBAC_PERM_JOIN_NORMAL_BG, Trinity::ChatCommands::Console::No },
            { "vipsync", HandleVipSync, rbac::RBAC_PERM_COMMAND_RELOAD, Trinity::ChatCommands::Console::Yes },
        };
        return commands;
    }

    static bool HandleVip(ChatHandler* handler)
    {
        Player* player = handler->GetPlayer();
        if (!player)
            return false;
        time_t until = HyjalVip::Until(player->GetSession()->GetBattlenetAccountId());
        if (until <= GameTime::GetGameTime())
        {
            handler->SendSysMessage("|cffe9c46a[Hyjal VIP]|r You are not a VIP. VIP helps pay for Hyjal's server and says thanks with a few cosmetics: "
                "the Royal Golden Supporter's Shirt and its effects, and every companion pet while it lasts. It never gives an in-game advantage. "
                "Learn more at |cffffffffhyjal.gg/vip|r");
            return true;
        }
        if (HyjalAccountSettings::LoneWolf(player))
        {
            handler->SendSysMessage(Trinity::StringFormat("|cffe9c46a[Hyjal VIP]|r The Royal Golden Supporter's Shirt does not work on Lone Wolf characters. "
                "Your other characters can type |cffffffff.vip|r for it. VIP active until {}.", HyjalVip::UntilText(until)).c_str());
            return true;
        }
        std::string message;
        HyjalVip::GiveShirt(player, message);
        handler->SendSysMessage(Trinity::StringFormat("|cffe9c46a[Hyjal VIP]|r {} VIP active until {}.", message, HyjalVip::UntilText(until)).c_str());
        return true;
    }

    static bool HandleVipSync(ChatHandler* handler, uint32 battlenetAccountId)
    {
        HyjalVip::Load(battlenetAccountId);
        time_t until = HyjalVip::Until(battlenetAccountId);
        uint32 online = 0;
        for (auto const& [id, session] : sWorld->GetAllSessions())
        {
            if (!session || session->GetBattlenetAccountId() != battlenetAccountId)
                continue;
            if (Player* player = session->GetPlayer(); player && player->IsInWorld())
            {
                ++online;
                bool vip = until > GameTime::GetGameTime();
                player->m_Events.AddEventAtOffset([player, vip, until]
                {
                    if (vip)
                        ChatHandler(player->GetSession()).SendSysMessage(Trinity::StringFormat(
                            "|cffe9c46a[Hyjal VIP]|r Thank you for supporting Hyjal! VIP is active until {}.", HyjalVip::UntilText(until)).c_str());
                    HyjalVip::Sync(player);
                }, 1ms);
            }
        }
        handler->PSendSysMessage("vipsync %u: vip_until=%lld online=%u", battlenetAccountId, (long long)until, online);
        return true;
    }
};

void AddSC_hyjal_vip()
{
    new hyjal_vip_player();
    new hyjal_vip_commands();
}
