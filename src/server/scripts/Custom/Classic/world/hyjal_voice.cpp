/*
 * Hyjal Voice: link between the worldserver and the voice brain (container voice-brain, see server/voice in this release).
 *
 * To the brain (UDP 9100), 4 times a second, one line per player in the world:
 *   p <guid> <bnet> <name> <team> <map> <instance> <instanced> <x> <y> <z> <group> <subgroup> <guild> <gm>
 * followed by "f <sequence>" (snapshot complete), and for each addon message with the prefix HYJALV:
 *   a <guid> <bnet> <name> <text>
 * From the brain (UDP 9101):
 *   a <guid> <text>   addon message (prefix HYJALV) to that player
 *   n <guid> <text>   on-screen notification and system message to that player
 * Fields are separated by tabs. Audio never goes through the worldserver: the launcher talks to LiveKit.
 */

#include "ScriptMgr.h"
#include "Chat.h"
#include "ChatPackets.h"
#include "Group.h"
#include "HyjalVoiceHook.h"
#include "Log.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "World.h"
#include "WorldSession.h"
#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cstring>
#include <sstream>
#include <string>

std::function<void(Player*, std::string const&)> HyjalVoiceAddonHook;

namespace
{
constexpr uint32 FEED_INTERVAL = 250;           // ms
constexpr size_t MAX_DATAGRAM = 8000;

class VoiceLink
{
public:
    void Update(uint32 diff)
    {
        if (_out < 0)
            Open();
        Receive();
        _timer += diff;
        if (_timer < FEED_INTERVAL)
            return;
        _timer = 0;
        SendSnapshot();
    }

    void ForwardAddon(Player* player, std::string const& text)
    {
        std::string clean = Clean(text);
        Send("a\t" + std::to_string(player->GetGUID().GetCounter()) + "\t" + std::to_string(player->GetSession()->GetBattlenetAccountId()) +
            "\t" + player->GetName() + "\t" + clean + "\n");
    }

private:
    int _out = -1;
    int _in = -1;
    sockaddr_storage _brain = {};
    socklen_t _brainLen = 0;
    uint32 _timer = 0;
    uint32 _resolveTimer = 0;
    uint64 _sequence = 0;

    static std::string Clean(std::string text)
    {
        for (char& ch : text)
            if (ch == '\t' || ch == '\n' || ch == '\r')
                ch = ' ';
        return text.substr(0, 255);
    }

    void Open()
    {
        if (_resolveTimer)
        {
            --_resolveTimer;
            return;
        }
        addrinfo hints = {};
        hints.ai_family = AF_INET;
        hints.ai_socktype = SOCK_DGRAM;
        addrinfo* found = nullptr;
        if (getaddrinfo("voice-brain", "9100", &hints, &found) != 0 || !found)
        {
            _resolveTimer = 400;                // about 20 s of world updates before trying again
            return;
        }
        std::memcpy(&_brain, found->ai_addr, found->ai_addrlen);
        _brainLen = socklen_t(found->ai_addrlen);
        freeaddrinfo(found);

        _out = socket(AF_INET, SOCK_DGRAM, 0);
        _in = socket(AF_INET, SOCK_DGRAM, 0);
        if (_in >= 0)
        {
            fcntl(_in, F_SETFL, O_NONBLOCK);
            sockaddr_in local = {};
            local.sin_family = AF_INET;
            local.sin_port = htons(9101);
            local.sin_addr.s_addr = htonl(INADDR_ANY);
            if (bind(_in, reinterpret_cast<sockaddr*>(&local), sizeof(local)) != 0)
            {
                TC_LOG_ERROR("server.voice", "Hyjal Voice: cannot listen on UDP 9101");
                close(_in);
                _in = -1;
            }
        }
        TC_LOG_INFO("server.voice", "Hyjal Voice: linked to voice-brain");
    }

    void Send(std::string const& data)
    {
        if (_out >= 0)
            sendto(_out, data.data(), data.size(), 0, reinterpret_cast<sockaddr*>(&_brain), _brainLen);
    }

    void SendSnapshot()
    {
        if (_out < 0)
            return;
        std::string batch;
        for (auto const& [id, session] : sWorld->GetAllSessions())
        {
            Player* player = session->GetPlayer();
            if (!player || !player->IsInWorld())
                continue;
            Map* map = player->GetMap();
            Group const* group = player->GetGroup();
            std::ostringstream line;
            line.setf(std::ios::fixed);
            line.precision(1);
            line << "p\t" << player->GetGUID().GetCounter() << '\t' << session->GetBattlenetAccountId() << '\t' << player->GetName() << '\t'
                 << (player->GetTeam() == HORDE ? 1 : 0) << '\t' << player->GetMapId() << '\t' << (map ? map->GetInstanceId() : 0) << '\t'
                 << (map && map->Instanceable() ? 1 : 0) << '\t' << player->GetPositionX() << '\t' << player->GetPositionY() << '\t'
                 << player->GetPositionZ() << '\t' << (group ? group->GetGUID().GetCounter() : 0) << '\t' << uint32(player->GetSubGroup()) << '\t'
                 << player->GetGuildId() << '\t' << (session->GetSecurity() > SEC_PLAYER ? 1 : 0) << '\n';
            std::string text = line.str();
            if (batch.size() + text.size() > MAX_DATAGRAM)
            {
                Send(batch);
                batch.clear();
            }
            batch += text;
        }
        batch += "f\t" + std::to_string(++_sequence) + "\n";
        Send(batch);
    }

    void Receive()
    {
        if (_in < 0)
            return;
        char buffer[4096];
        for (int i = 0; i < 64; ++i)
        {
            ssize_t n = recv(_in, buffer, sizeof(buffer) - 1, 0);
            if (n <= 0)
                return;
            buffer[n] = 0;
            std::istringstream lines(std::string(buffer, size_t(n)));
            std::string row;
            while (std::getline(lines, row))
                Handle(row);
        }
    }

    void Handle(std::string const& row)
    {
        size_t a = row.find('\t');
        size_t b = a == std::string::npos ? a : row.find('\t', a + 1);
        if (b == std::string::npos)
            return;
        std::string kind = row.substr(0, a);
        uint64 guid = std::strtoull(row.substr(a + 1, b - a - 1).c_str(), nullptr, 10);
        std::string text = row.substr(b + 1);
        Player* player = ObjectAccessor::FindConnectedPlayer(ObjectGuid::Create<HighGuid::Player>(guid));
        if (!player || !player->IsInWorld())
            return;
        if (kind == "a")
        {
            WorldPackets::Chat::Chat packet;
            packet.Initialize(CHAT_MSG_WHISPER, LANG_ADDON, player, player, text.substr(0, 255), 0, "", DEFAULT_LOCALE, HYJAL_VOICE_PREFIX);
            player->SendDirectMessage(packet.Write());
        }
        else if (kind == "n")
        {
            player->SendDirectMessage(WorldPackets::Chat::PrintNotification(text).Write());
            ChatHandler(player->GetSession()).SendSysMessage(text);
        }
    }
};

VoiceLink _link;
}

class hyjal_voice_link : public WorldScript
{
public:
    hyjal_voice_link() : WorldScript("hyjal_voice_link")
    {
        HyjalVoiceAddonHook = [](Player* player, std::string const& text) { _link.ForwardAddon(player, text); };
    }

    void OnUpdate(uint32 diff) override
    {
        _link.Update(diff);
    }
};

void AddSC_hyjal_voice()
{
    new hyjal_voice_link();
}
