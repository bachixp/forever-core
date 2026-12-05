/*
 * Hyjal 2026-11-18: chat in every player's own language (see GlobalTranslate.h).
 *
 * Global, say, yell, party, raid and guild. The speaker sees their line at once. Listeners whose game client is in the
 * speaker's language (and bots) get it at once as well; the others get it in their own language when the Discord bot has
 * translated it (characters.hyjal_global_i18n), or the original after 6 seconds. Nobody waits when everyone shares a language.
 */
#include "GlobalTranslate.h"
#include "AsyncCallbackProcessor.h"
#include "Channel.h"
#include "ChannelMgr.h"
#include "ChatPackets.h"
#include "Config.h"
#include "DatabaseEnv.h"
#include "DiscordChannel.h"
#include "GameTime.h"
#include "Group.h"
#include "Guild.h"
#include "Log.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "QueryCallback.h"
#include "QueryResult.h"
#include "SocialMgr.h"
#include "StringFormat.h"
#include "Timer.h"
#include "World.h"
#include "WorldSession.h"
#include <atomic>
#include <cctype>
#include <mutex>
#include <shared_mutex>
#include <unordered_map>

namespace
{
    constexpr uint32 PollInterval = 300;            // ms between checks for finished translations
    constexpr uint32 Timeout = 6 * IN_MILLISECONDS; // then the original is sent
    char const* const Columns = "t_en, t_es, t_fr, t_de, t_pt";

    struct Pending
    {
        bool Global = false;                        // Global channel, else the Recipients below
        ChatMsg Type = CHAT_MSG_SAY;
        ObjectGuid Sender;
        std::string SenderName;
        uint32 Lang = 0;
        std::string Original;
        std::vector<ObjectGuid> Recipients;
        uint32 CreatedMs = 0;
        // 2026-11-19: a detect-only row. Everyone already got the line; the translator only says which language it was written
        // in. Listeners in another language then get the translation too (once), and the speaker's language is learned.
        bool Detect = false;
        size_t SpeakerLang = 0;
    };

    constexpr uint32 DetectTimeout = 20 * IN_MILLISECONDS;

    // 2026-11-19: the language each player actually writes in, learned from the translator's answers. Most Spanish speakers run
    // an English client and never pick a language, so a Spanish line counted as English and English readers got it untranslated.
    struct Learned { uint8 Lang; uint32 SeenMs; };
    std::unordered_map<uint64, Learned> learned;         // player guid counter -> language they last wrote in
    std::shared_mutex learnedLock;

    int LanguageIndex(std::string const& code)
    {
        static char const* const codes[] = { "en", "es", "fr", "de", "pt" };
        for (int i = 0; i < 5; ++i)
            if (code == codes[i])
                return i;
        return -1;
    }

    std::unordered_map<uint64, Pending> pending;    // guarded by pendingLock (chat can arrive from map threads)
    std::recursive_mutex pendingLock;
    QueryCallbackProcessor queries;
    bool queryInFlight = false;
    uint32 sinceCheck = 0;
    std::atomic<uint32> counter{ 0 };

    // 2026-11-18: the language each account chose (launcher setup / website), auth.hyjal_account_language. Most players run
    // an English client whatever they speak, so the client locale is only the fallback.
    std::unordered_map<uint32, uint8> accountLanguage;   // battle.net account id -> 0 en, 1 es, 2 fr, 3 de, 4 pt
    std::shared_mutex accountLanguageLock;
    uint32 sinceLanguageLoad = 60 * IN_MILLISECONDS;
    bool languageQueryInFlight = false;

    template <class F>
    void ForEachGlobal(F&& f)
    {
        ChannelMgr* done = nullptr;
        for (Team team : { ALLIANCE, HORDE })
        {
            ChannelMgr* mgr = ChannelMgr::ForTeam(team);
            if (!mgr || mgr == done)
                continue;
            done = mgr;
            if (Channel* channel = DiscordChannel::GetOrCreate(mgr))
                f(channel);
        }
    }

    char const* Code(size_t index)
    {
        static char const* const codes[] = { "en", "es", "fr", "de", "pt" };
        return codes[index < GlobalTranslate::LanguageCount ? index : 0];
    }

    void SendLine(Player* listener, Player* sender, ChatMsg type, uint32 lang, std::string const& text)
    {
        if (!listener || !listener->GetSession() || text.empty())
            return;
        if (listener->GetSocial() && listener->GetSocial()->HasIgnore(sender->GetGUID(), sender->GetSession()->GetAccountGUID()))
            return;
        WorldPackets::Chat::Chat packet;
        if (type == CHAT_MSG_WHISPER)
        {
            packet.Initialize(type, Language(lang), sender, sender, text);
            packet.SenderName = sender->GetName();
            packet.TargetName = sender->GetName();
        }
        else
            packet.Initialize(type, Language(lang), sender, nullptr, text);
        listener->SendDirectMessage(packet.Write());
    }

    void Deliver(Pending const& p, GlobalTranslate::Texts const* texts)
    {
        auto textOf = [&](Player const* listener) -> std::string const&
        {
            if (texts)
            {
                std::string const& t = (*texts)[GlobalTranslate::LanguageOf(listener)];
                if (!t.empty())
                    return t;
            }
            return p.Original;
        };

        if (p.Global)
        {
            static std::string const empty;
            auto textFor = [&](Player const* listener) -> std::string const&
            {
                // the speaker and those who already got it in the speaker's language
                if (std::find(p.Recipients.begin(), p.Recipients.end(), listener->GetGUID()) == p.Recipients.end())
                    return empty;
                return textOf(listener);
            };
            ForEachGlobal([&](Channel* channel)
            {
                if (channel->CanSpeak(p.Sender))
                    channel->Say(p.Sender, p.Lang, textFor);
                else
                    channel->SayAs(p.SenderName, textFor);   // logged out (or left) meanwhile: still delivered under the name
            });
            return;
        }

        Player* sender = ObjectAccessor::FindConnectedPlayer(p.Sender);
        if (!sender || !sender->GetSession())
            return;
        for (ObjectGuid const& guid : p.Recipients)
            if (Player* listener = ObjectAccessor::FindConnectedPlayer(guid))
                SendLine(listener, sender, p.Type, p.Lang, textOf(listener));
    }

    void Poll()
    {
        if (queryInFlight || pending.empty())
            return;
        std::string keys;
        for (auto const& [key, p] : pending)
        {
            if (!keys.empty())
                keys += ',';
            keys += std::to_string(key);
        }
        queryInFlight = true;
        std::string sql = Trinity::StringFormat("SELECT msg_key, src_lang, {} FROM hyjal_global_i18n WHERE state IN (1, 4) AND msg_key IN ({})", Columns, keys);
        queries.AddCallback(CharacterDatabase.AsyncQuery(sql.c_str()).WithCallback([](QueryResult result)
        {
            std::lock_guard<std::recursive_mutex> guard(pendingLock);
            queryInFlight = false;
            if (!result)
                return;
            do
            {
                Field* fields = result->Fetch();
                auto itr = pending.find(fields[0].GetUInt64());
                if (itr == pending.end())
                    continue;
                Pending& p = itr->second;
                int const src = LanguageIndex(fields[1].GetString());
                if (src >= 0)
                {
                    std::unique_lock<std::shared_mutex> lock(learnedLock);
                    learned[p.Sender.GetCounter()] = { uint8(src), getMSTime() };
                }
                GlobalTranslate::Texts texts;
                for (size_t i = 0; i < GlobalTranslate::LanguageCount; ++i)
                    texts[i] = fields[2 + i].GetString();
                if (!p.Detect)
                    Deliver(p, &texts);
                else if (src >= 0 && size_t(src) != p.SpeakerLang)
                {
                    // the line was written in another language than we thought: those who read another language get it
                    // translated as well (only this once; the speaker's next lines wait for the translation)
                    std::vector<ObjectGuid> others;
                    for (ObjectGuid const& guid : p.Recipients)
                        if (Player* listener = ObjectAccessor::FindConnectedPlayer(guid))
                        {
                            size_t const l = GlobalTranslate::LanguageOf(listener);
                            if (l != size_t(src) && !texts[l].empty() && texts[l] != p.Original)
                                others.push_back(guid);
                        }
                    if (!others.empty())
                    {
                        p.Recipients = std::move(others);
                        Deliver(p, &texts);
                    }
                }
                pending.erase(itr);
            } while (result->NextRow());
        }));
    }

    /// stores the line for the translator and keeps it until the translation (or the timeout)
    void Queue(Pending&& p, Player const* sender)
    {
        uint64 const key = (uint64(GameTime::GetGameTime()) << 20) | (++counter & 0xFFFFF);
        std::string body = p.Original;
        if (body.size() > 500)
            body.resize(500);
        CharacterDatabase.EscapeString(body);
        p.SpeakerLang = GlobalTranslate::SpeakerLanguageOf(sender);
        CharacterDatabase.Execute(Trinity::StringFormat(
            "INSERT IGNORE INTO hyjal_global_i18n (msg_key, sender_guid, lang_hint, body, state) VALUES ({}, {}, '{}', '{}', {})",
            key, p.Sender.GetCounter(), Code(p.SpeakerLang), body, p.Detect ? 3 : 0).c_str());
        p.CreatedMs = getMSTime();
        std::lock_guard<std::recursive_mutex> guard(pendingLock);
        pending[key] = std::move(p);
    }
}

bool GlobalTranslate::IsEnabled()
{
    static bool const enabled = sConfigMgr->GetBoolDefault("Hyjal.GlobalTranslate.Enable", false);
    return enabled;
}

size_t GlobalTranslate::LanguageOf(Player const* listener)
{
    if (!listener || !listener->GetSession())
        return 0;
    {
        std::shared_lock<std::shared_mutex> lock(accountLanguageLock);
        auto itr = accountLanguage.find(listener->GetSession()->GetBattlenetAccountId());
        if (itr != accountLanguage.end())
            return itr->second;
    }
    switch (listener->GetSession()->GetSessionDbcLocale())
    {
        case LOCALE_esES: case LOCALE_esMX: return 1;
        case LOCALE_frFR: return 2;
        case LOCALE_deDE: return 3;
        case LOCALE_ptBR: return 4;
        default: return 0;
    }
}

size_t GlobalTranslate::SpeakerLanguageOf(Player const* sender)
{
    if (sender)
    {
        std::shared_lock<std::shared_mutex> lock(learnedLock);
        auto itr = learned.find(sender->GetGUID().GetCounter());
        if (itr != learned.end())
            return itr->second.Lang;
    }
    return LanguageOf(sender);
}

bool GlobalTranslate::NeedsTranslation(Player const* sender, Player const* listener)
{
    if (!IsEnabled() || !listener || !listener->GetSession() || listener->GetSession()->IsBot() || listener == sender)
        return false;
    return LanguageOf(listener) != SpeakerLanguageOf(sender);
}

void GlobalTranslate::Observe(Player* sender, ChatMsg type, uint32 lang, std::string const& text, std::vector<ObjectGuid>&& listeners, bool global)
{
    if (!IsEnabled() || !sender || !sender->GetSession() || sender->GetSession()->IsBot() || listeners.empty() || text.empty())
        return;
    // nothing to learn from links, numbers and punctuation alone
    bool letters = false;
    for (size_t i = 0; i < text.size() && !letters; ++i)
    {
        if (text[i] == '|')
            break;
        unsigned char const ch = text[i];
        letters = std::isalpha(ch) || ch >= 0x80;
    }
    if (!letters || text[0] == '.' || text[0] == ',')
        return;
    Pending p;
    p.Global = global;
    p.Type = type;
    p.Sender = sender->GetGUID();
    p.SenderName = sender->GetName();
    p.Lang = lang;
    p.Original = text;
    p.Recipients = std::move(listeners);
    p.Detect = true;
    Queue(std::move(p), sender);
}

bool GlobalTranslate::OnPlayerSay(Player* sender, Channel* channel, std::string const& text, uint32 lang)
{
    if (!IsEnabled() || !DiscordChannel::IsEnabled() || !sender || !channel || text.empty() || !DiscordChannel::IsDiscordChannel(channel->GetName()))
        return false;
    if (!channel->CanSpeak(sender->GetGUID()))
        return false;   // the normal path answers "not a member" / "muted"

    // who gets it now (speaker, same language, bots) and who in their own language later
    std::vector<ObjectGuid> later, everyone;
    ForEachGlobal([&](Channel* c)
    {
        c->ForEachMember([&](Player const* listener)
        {
            if (NeedsTranslation(sender, listener))
                later.push_back(listener->GetGUID());
            else if (listener != sender && listener->GetSession() && !listener->GetSession()->IsBot())
                everyone.push_back(listener->GetGUID());
        });
    });
    if (later.empty())
    {
        Observe(sender, CHAT_MSG_CHANNEL, lang, text, std::move(everyone), true);
        return false;
    }

    static std::string const empty;
    channel->Say(sender->GetGUID(), lang, [&](Player const* listener) -> std::string const&
    {
        return std::find(later.begin(), later.end(), listener->GetGUID()) == later.end() ? text : empty;
    });

    Pending p;
    p.Global = true;
    p.Sender = sender->GetGUID();
    p.SenderName = sender->GetName();
    p.Lang = lang;
    p.Original = text;
    p.Recipients = std::move(later);
    Queue(std::move(p), sender);
    return true;
}

void GlobalTranslate::QueueDirect(Player* sender, ChatMsg type, uint32 lang, std::string const& text, std::vector<ObjectGuid>&& recipients)
{
    if (!sender || recipients.empty() || text.empty())
        return;
    Pending p;
    p.Type = type;
    p.Sender = sender->GetGUID();
    p.SenderName = sender->GetName();
    p.Lang = lang;
    p.Original = text;
    p.Recipients = std::move(recipients);
    Queue(std::move(p), sender);
}

bool GlobalTranslate::OnGroupChat(Player* sender, Group* group, ChatMsg type, uint32 lang, std::string const& text, int subgroup)
{
    if (!IsEnabled() || !sender || !group || text.empty() || lang == LANG_ADDON)
        return false;
    std::vector<ObjectGuid> later, everyone;
    for (GroupReference const& itr : group->GetMembers())
    {
        if (subgroup != -1 && itr.getSubGroup() != subgroup)
            continue;
        Player const* member = itr.GetSource();
        if (NeedsTranslation(sender, member))
            later.push_back(member->GetGUID());
        else if (member != sender && member->GetSession() && !member->GetSession()->IsBot())
            everyone.push_back(member->GetGUID());
    }
    if (later.empty())
    {
        Observe(sender, type, lang, text, std::move(everyone), false);
        return false;
    }

    WorldPackets::Chat::Chat packet;
    packet.Initialize(type, Language(lang), sender, nullptr, text);
    WorldPacket const* raw = packet.Write();
    for (GroupReference const& itr : group->GetMembers())
        if ((subgroup == -1 || itr.getSubGroup() == subgroup) && std::find(later.begin(), later.end(), itr.GetSource()->GetGUID()) == later.end())
            itr.GetSource()->SendDirectMessage(raw);
    QueueDirect(sender, type, lang, text, std::move(later));
    return true;
}

bool GlobalTranslate::OnGuildChat(Player* sender, Guild* guild, uint32 lang, std::string const& text)
{
    if (!IsEnabled() || !sender || !guild || text.empty() || lang == LANG_ADDON)
        return false;
    std::vector<Player*> members;
    std::vector<ObjectGuid> later, everyone;
    {
        std::shared_lock<std::shared_mutex> lock(*HashMapHolder<Player>::GetLock());
        for (auto const& [guid, player] : ObjectAccessor::GetPlayers())
        {
            if (!player || !player->IsInWorld() || player->GetGuildId() != guild->GetId())
                continue;
            members.push_back(player);
            if (NeedsTranslation(sender, player))
                later.push_back(player->GetGUID());
            else if (player != sender && player->GetSession() && !player->GetSession()->IsBot())
                everyone.push_back(player->GetGUID());
        }
    }
    if (later.empty())
    {
        Observe(sender, CHAT_MSG_GUILD, LANG_UNIVERSAL, text, std::move(everyone), false);
        return false;
    }

    for (Player* member : members)
        if (std::find(later.begin(), later.end(), member->GetGUID()) == later.end())
            SendLine(member, sender, CHAT_MSG_GUILD, LANG_UNIVERSAL, text);
    QueueDirect(sender, CHAT_MSG_GUILD, LANG_UNIVERSAL, text, std::move(later));
    return true;
}

uint32 GlobalTranslate::RelayFromDiscord(std::string const& sender, Texts const& texts)
{
    uint32 count = 0;
    ForEachGlobal([&](Channel* channel)
    {
        channel->SayAs(sender, [&](Player const* listener) -> std::string const&
        {
            std::string const& t = texts[LanguageOf(listener)];
            return t.empty() ? texts[0] : t;
        });
        count += channel->GetNumPlayers();
    });
    return count;
}

void GlobalTranslate::Update(uint32 diff)
{
    queries.ProcessReadyCallbacks();

    sinceLanguageLoad += diff;
    if (IsEnabled() && !languageQueryInFlight && sinceLanguageLoad >= 60 * IN_MILLISECONDS)
    {
        sinceLanguageLoad = 0;
        {
            // forget languages not seen for 6 hours
            uint32 const nowMs = getMSTime();
            std::unique_lock<std::shared_mutex> lock(learnedLock);
            for (auto itr = learned.begin(); itr != learned.end();)
                itr = getMSTimeDiff(itr->second.SeenMs, nowMs) > 6 * HOUR * IN_MILLISECONDS ? learned.erase(itr) : std::next(itr);
        }
        languageQueryInFlight = true;
        queries.AddCallback(LoginDatabase.AsyncQuery("SELECT bnet_account_id, lang FROM hyjal_account_language").WithCallback([](QueryResult result)
        {
            languageQueryInFlight = false;
            std::unordered_map<uint32, uint8> loaded;
            if (result)
            {
                do
                {
                    Field* f = result->Fetch();
                    std::string const lang = f[1].GetString();
                    uint8 index = lang == "es" ? 1 : lang == "fr" ? 2 : lang == "de" ? 3 : lang == "pt" ? 4 : lang == "en" ? 0 : 255;
                    if (index != 255)
                        loaded[f[0].GetUInt32()] = index;
                } while (result->NextRow());
            }
            std::unique_lock<std::shared_mutex> lock(accountLanguageLock);
            accountLanguage.swap(loaded);
        }));
    }

    std::lock_guard<std::recursive_mutex> guard(pendingLock);
    if (pending.empty())
        return;

    sinceCheck += diff;
    if (sinceCheck < PollInterval)
        return;
    sinceCheck = 0;

    // late translations: the original goes out
    uint32 const now = getMSTime();
    for (auto itr = pending.begin(); itr != pending.end();)
    {
        if (itr->second.Detect ? getMSTimeDiff(itr->second.CreatedMs, now) >= DetectTimeout
                               : getMSTimeDiff(itr->second.CreatedMs, now) >= Timeout)
        {
            if (!itr->second.Detect)    // a detect-only line was delivered already
                Deliver(itr->second, nullptr);
            itr = pending.erase(itr);
        }
        else
            ++itr;
    }
    Poll();
}
