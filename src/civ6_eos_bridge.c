#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>
#include <fcntl.h>
#include <dlfcn.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <libproc.h>
#include <spawn.h>
#include <limits.h>
#include <mach-o/dyld.h>
#include <CoreFoundation/CoreFoundation.h>
#include "enet/enet.h"

// ==================== Steam Flat C API ====================
typedef uint64_t SteamAPICall_t;
typedef int (*fn_SteamAPI_Init)(void);
typedef void (*fn_SteamAPI_Shutdown)(void);
typedef void (*fn_SteamAPI_RunCallbacks)(void);
typedef void* (*fn_SteamAPI_SteamUser_v021)(void);
typedef void* (*fn_SteamAPI_SteamUtils_v010)(void);
typedef uint64_t (*fn_SteamAPI_ISteamUser_GetSteamID)(void*);
typedef SteamAPICall_t (*fn_SteamAPI_ISteamUser_RequestEncryptedAppTicket)(void*, void*, int);
typedef int (*fn_SteamAPI_ISteamUser_GetEncryptedAppTicket)(void*, void*, int, uint32_t*);
typedef int (*fn_SteamAPI_ISteamUtils_IsAPICallCompleted)(void*, SteamAPICall_t, int*);

// ==================== EOS SDK 1.10.1 C ABI ====================
typedef int32_t EOS_EResult;
typedef int32_t EOS_Bool;
typedef uint64_t EOS_NotificationId;
typedef void* EOS_HPlatform;
typedef void* EOS_HConnect;
typedef void* EOS_HLobby;
typedef void* EOS_HLobbySearch;
typedef void* EOS_HLobbyDetails;
typedef void* EOS_HP2P;
typedef void* EOS_ProductUserId;
typedef void* EOS_ContinuanceToken;

typedef struct {
    int32_t ApiVersion;
    void* AllocateMemoryFunction;
    void* ReallocateMemoryFunction;
    void* ReleaseMemoryFunction;
    const char* ProductName;
    const char* ProductVersion;
    void* Reserved;
    void* SystemInitializeOptions;
    void* OverrideThreadAffinity;
} EOS_InitializeOptions;

typedef struct {
    const char* ClientId;
    const char* ClientSecret;
} EOS_Platform_ClientCredentials;

typedef struct {
    int32_t ApiVersion;
    void* Reserved;
    const char* ProductId;
    const char* SandboxId;
    EOS_Platform_ClientCredentials ClientCredentials;
    EOS_Bool bIsServer;
    const char* EncryptionKey;
    const char* OverrideCountryCode;
    const char* OverrideLocaleCode;
    const char* DeploymentId;
    uint64_t Flags;
    const char* CacheDirectory;
    uint32_t TickBudgetInMilliseconds;
} EOS_Platform_Options;

typedef struct {
    int32_t ApiVersion;
    const char* Token;
    int32_t Type;
} EOS_Connect_Credentials;

typedef struct {
    int32_t ApiVersion;
    const EOS_Connect_Credentials* Credentials;
    const void* UserLoginInfo;
} EOS_Connect_LoginOptions;

typedef struct {
    EOS_EResult ResultCode;
    void* ClientData;
    EOS_ProductUserId LocalUserId;
    EOS_ContinuanceToken ContinuanceToken;
} EOS_Connect_LoginCallbackInfo;

typedef struct {
    int32_t ApiVersion;
    EOS_ContinuanceToken ContinuanceToken;
} EOS_Connect_CreateUserOptions;

typedef struct {
    EOS_EResult ResultCode;
    void* ClientData;
    EOS_ProductUserId LocalUserId;
} EOS_Connect_CreateUserCallbackInfo;

typedef struct {
    const char* Category;
    const char* Message;
    int32_t Level;
} EOS_LogMessage;

typedef struct {
    int32_t ApiVersion;
    uint32_t MaxResults;
} EOS_Lobby_CreateLobbySearchOptions;

typedef struct {
    int32_t ApiVersion;
    const char* Key;
    union {
        int64_t AsInt64;
        double AsDouble;
        EOS_Bool AsBool;
        const char* AsUtf8;
    } Value;
    int32_t ValueType;
} EOS_Lobby_AttributeData;

typedef struct {
    int32_t ApiVersion;
    const EOS_Lobby_AttributeData* Parameter;
    int32_t ComparisonOp;
} EOS_LobbySearch_SetParameterOptions;

typedef struct {
    int32_t ApiVersion;
    EOS_ProductUserId LocalUserId;
} EOS_LobbySearch_FindOptions;

typedef struct {
    EOS_EResult ResultCode;
    void* ClientData;
} EOS_LobbySearch_FindCallbackInfo;

typedef struct { int32_t ApiVersion; } EOS_LobbySearch_GetSearchResultCountOptions;
typedef struct { int32_t ApiVersion; uint32_t LobbyIndex; } EOS_LobbySearch_CopySearchResultByIndexOptions;
typedef struct { int32_t ApiVersion; } EOS_LobbyDetails_CopyInfoOptions;

typedef struct {
    int32_t ApiVersion;
    const char* LobbyId;
    EOS_ProductUserId LobbyOwnerUserId;
    int32_t PermissionLevel;
    uint32_t AvailableSlots;
    uint32_t MaxMembers;
    EOS_Bool bAllowInvites;
} EOS_LobbyDetails_Info;

typedef struct { int32_t ApiVersion; } EOS_LobbyDetails_GetAttributeCountOptions;
typedef struct { int32_t ApiVersion; uint32_t AttrIndex; } EOS_LobbyDetails_CopyAttributeByIndexOptions;

typedef struct {
    int32_t ApiVersion;
    EOS_Lobby_AttributeData* Data;
    int32_t Visibility;
} EOS_Lobby_Attribute;

typedef struct {
    int32_t ApiVersion; // 2
    EOS_HLobbyDetails LobbyDetailsHandle;
    EOS_ProductUserId LocalUserId;
    EOS_Bool bPresenceEnabled;
} EOS_Lobby_JoinLobbyOptions;

typedef struct {
    EOS_EResult ResultCode;
    void* ClientData;
    const char* LobbyId;
} EOS_Lobby_JoinLobbyCallbackInfo;

typedef struct {
    int32_t ApiVersion; // 1
    EOS_ProductUserId LocalUserId;
    const char* LobbyId;
} EOS_Lobby_LeaveLobbyOptions;

typedef struct {
    EOS_EResult ResultCode;
    void* ClientData;
    const char* LobbyId;
} EOS_Lobby_LeaveLobbyCallbackInfo;

typedef struct {
    int32_t ApiVersion; // 1
    char SocketName[33];
} EOS_P2P_SocketId;

typedef struct {
    int32_t ApiVersion; // 2
    EOS_ProductUserId LocalUserId;
    EOS_ProductUserId RemoteUserId;
    const EOS_P2P_SocketId* SocketId;
    uint8_t Channel;
    uint32_t DataLengthBytes;
    const void* Data;
    EOS_Bool bAllowDelayedDelivery;
    int32_t Reliability; // 2 = EOS_PR_ReliableOrdered
} EOS_P2P_SendPacketOptions;

typedef struct {
    int32_t ApiVersion; // 2
    EOS_ProductUserId LocalUserId;
    const uint8_t* RequestedChannel;
} EOS_P2P_GetNextReceivedPacketSizeOptions;

typedef struct {
    int32_t ApiVersion; // 2
    EOS_ProductUserId LocalUserId;
    uint32_t MaxDataSizeBytes;
    const uint8_t* RequestedChannel;
} EOS_P2P_ReceivePacketOptions;

typedef struct {
    int32_t ApiVersion; // 1
    EOS_ProductUserId LocalUserId;
    EOS_ProductUserId RemoteUserId;
    const EOS_P2P_SocketId* SocketId;
} EOS_P2P_AcceptConnectionOptions;

typedef struct {
    int32_t ApiVersion; // 1
    EOS_ProductUserId LocalUserId;
    const EOS_P2P_SocketId* SocketId;
} EOS_P2P_AddNotifyPeerConnectionRequestOptions;

typedef struct {
    void* ClientData;
    EOS_ProductUserId LocalUserId;
    EOS_ProductUserId RemoteUserId;
    const EOS_P2P_SocketId* SocketId;
} EOS_P2P_OnIncomingConnectionRequestInfo;

typedef struct {
    int32_t ApiVersion; // 1
    EOS_ProductUserId LocalUserId;
    const EOS_P2P_SocketId* SocketId;
} EOS_P2P_AddNotifyPeerConnectionClosedOptions;

typedef struct {
    void* ClientData;
    EOS_ProductUserId LocalUserId;
    EOS_ProductUserId RemoteUserId;
    const EOS_P2P_SocketId* SocketId;
    int32_t Reason;
} EOS_P2P_OnRemoteConnectionClosedInfo;

typedef struct {
    int32_t ApiVersion; // 1
    EOS_ProductUserId LocalUserId;
    EOS_ProductUserId RemoteUserId;
    const EOS_P2P_SocketId* SocketId;
} EOS_P2P_CloseConnectionOptions;

typedef struct { int32_t ApiVersion; } EOS_Connect_AddNotifyAuthExpirationOptions;
typedef struct { void* ClientData; EOS_ProductUserId LocalUserId; } EOS_Connect_AuthExpirationCallbackInfo;
typedef struct { int32_t ApiVersion; } EOS_Connect_AddNotifyLoginStatusChangedOptions;
typedef struct {
    void* ClientData;
    EOS_ProductUserId LocalUserId;
    int32_t PreviousStatus;   // EOS_ELoginStatus: 0 NotLoggedIn, 1 UsingLocalProfile, 2 LoggedIn
    int32_t CurrentStatus;
} EOS_Connect_LoginStatusChangedCallbackInfo;

#define EOS_RESULT_INVALID_AUTH 4  // EOS_InvalidAuth

// EOS function pointers
static const char* (*pEOS_EResult_ToString)(EOS_EResult);
static EOS_EResult (*pEOS_Initialize)(const EOS_InitializeOptions*);
static EOS_EResult (*pEOS_Shutdown)(void);
static EOS_EResult (*pEOS_Logging_SetCallback)(void (*)(const EOS_LogMessage*));
static EOS_EResult (*pEOS_Logging_SetLogLevel)(int32_t, int32_t);
static EOS_HPlatform (*pEOS_Platform_Create)(const EOS_Platform_Options*);
static void (*pEOS_Platform_Release)(EOS_HPlatform);
static void (*pEOS_Platform_Tick)(EOS_HPlatform);
static EOS_HConnect (*pEOS_Platform_GetConnectInterface)(EOS_HPlatform);
static EOS_HLobby (*pEOS_Platform_GetLobbyInterface)(EOS_HPlatform);
static EOS_HP2P (*pEOS_Platform_GetP2PInterface)(EOS_HPlatform);
static EOS_EResult (*pEOS_ByteArray_ToString)(const uint8_t*, uint32_t, char*, uint32_t*);
static EOS_EResult (*pEOS_ProductUserId_ToString)(EOS_ProductUserId, char*, int32_t*);
static EOS_ProductUserId (*pEOS_ProductUserId_FromString)(const char*);
static void (*pEOS_Connect_Login)(EOS_HConnect, const EOS_Connect_LoginOptions*, void*, void (*)(const EOS_Connect_LoginCallbackInfo*));
static void (*pEOS_Connect_CreateUser)(EOS_HConnect, const EOS_Connect_CreateUserOptions*, void*, void (*)(const EOS_Connect_CreateUserCallbackInfo*));
static EOS_EResult (*pEOS_Lobby_CreateLobbySearch)(EOS_HLobby, const EOS_Lobby_CreateLobbySearchOptions*, EOS_HLobbySearch*);
static EOS_EResult (*pEOS_LobbySearch_SetParameter)(EOS_HLobbySearch, const EOS_LobbySearch_SetParameterOptions*);
static void (*pEOS_LobbySearch_Find)(EOS_HLobbySearch, const EOS_LobbySearch_FindOptions*, void*, void (*)(const EOS_LobbySearch_FindCallbackInfo*));
static uint32_t (*pEOS_LobbySearch_GetSearchResultCount)(EOS_HLobbySearch, const EOS_LobbySearch_GetSearchResultCountOptions*);
static EOS_EResult (*pEOS_LobbySearch_CopySearchResultByIndex)(EOS_HLobbySearch, const EOS_LobbySearch_CopySearchResultByIndexOptions*, EOS_HLobbyDetails*);
static void (*pEOS_LobbySearch_Release)(EOS_HLobbySearch);
static EOS_EResult (*pEOS_LobbyDetails_CopyInfo)(EOS_HLobbyDetails, const EOS_LobbyDetails_CopyInfoOptions*, EOS_LobbyDetails_Info**);
static void (*pEOS_LobbyDetails_Info_Release)(EOS_LobbyDetails_Info*);
static uint32_t (*pEOS_LobbyDetails_GetAttributeCount)(EOS_HLobbyDetails, const EOS_LobbyDetails_GetAttributeCountOptions*);
static EOS_EResult (*pEOS_LobbyDetails_CopyAttributeByIndex)(EOS_HLobbyDetails, const EOS_LobbyDetails_CopyAttributeByIndexOptions*, EOS_Lobby_Attribute**);
static void (*pEOS_Lobby_Attribute_Release)(EOS_Lobby_Attribute*);
static void (*pEOS_LobbyDetails_Release)(EOS_HLobbyDetails);
static void (*pEOS_Lobby_JoinLobby)(EOS_HLobby, const EOS_Lobby_JoinLobbyOptions*, void*, void (*)(const EOS_Lobby_JoinLobbyCallbackInfo*));
static void (*pEOS_Lobby_LeaveLobby)(EOS_HLobby, const EOS_Lobby_LeaveLobbyOptions*, void*, void (*)(const EOS_Lobby_LeaveLobbyCallbackInfo*));
static EOS_EResult (*pEOS_P2P_SendPacket)(EOS_HP2P, const EOS_P2P_SendPacketOptions*);
static EOS_EResult (*pEOS_P2P_GetNextReceivedPacketSize)(EOS_HP2P, const EOS_P2P_GetNextReceivedPacketSizeOptions*, uint32_t*);
static EOS_EResult (*pEOS_P2P_ReceivePacket)(EOS_HP2P, const EOS_P2P_ReceivePacketOptions*, EOS_ProductUserId*, EOS_P2P_SocketId*, uint8_t*, void*, uint32_t*);
static EOS_EResult (*pEOS_P2P_AcceptConnection)(EOS_HP2P, const EOS_P2P_AcceptConnectionOptions*);
static EOS_NotificationId (*pEOS_P2P_AddNotifyPeerConnectionRequest)(EOS_HP2P, const EOS_P2P_AddNotifyPeerConnectionRequestOptions*, void*, void (*)(const EOS_P2P_OnIncomingConnectionRequestInfo*));
static EOS_NotificationId (*pEOS_P2P_AddNotifyPeerConnectionClosed)(EOS_HP2P, const EOS_P2P_AddNotifyPeerConnectionClosedOptions*, void*, void (*)(const EOS_P2P_OnRemoteConnectionClosedInfo*));
static EOS_EResult (*pEOS_P2P_CloseConnection)(EOS_HP2P, const EOS_P2P_CloseConnectionOptions*);
static EOS_NotificationId (*pEOS_Connect_AddNotifyAuthExpiration)(EOS_HConnect, const EOS_Connect_AddNotifyAuthExpirationOptions*, void*, void (*)(const EOS_Connect_AuthExpirationCallbackInfo*));
static EOS_NotificationId (*pEOS_Connect_AddNotifyLoginStatusChanged)(EOS_HConnect, const EOS_Connect_AddNotifyLoginStatusChangedOptions*, void*, void (*)(const EOS_Connect_LoginStatusChangedCallbackInfo*));

// ==================== FireWire / FLANLobby Constants ====================
#define LAN_DISCOVERY_PORT 62900   // 0xF5B4
#define LAN_ENET_PORT      62056   // 0xF268
#define BRIDGE_LOOPBACK_IP "127.0.0.2"
#define LAN_QUERY_MAGIC    0x70FCE88Du
#define LAN_REPLY_MAGIC    0x9B696059u
#define LAN_REPLY_VERSION  3u
#define STEAM_APP_ID       289070ULL
#define LAN_CHUNK_PAYLOAD  0x3AA   // 938 bytes

#define MSG_NET_PEER_INFO         0x4B1u
#define MSG_NET_INTRODUCTION      0x4B6u
#define MSG_NET_PEER_INFO_EOS     0x4BFu
#define MSG_NET_INTRODUCTION_EOS  0x4C0u

typedef struct __attribute__((packed)) {
    uint32_t currentPlayers;
    uint32_t maxPlayers;
    char     gameName[128];
    uint32_t keyCount;
    uint32_t numChunks;
    uint32_t chunkID;
    uint8_t  kvData[LAN_CHUNK_PAYLOAD];
    uint8_t  _pad[2];
} LANReplyChunk; // 0x440 = 1088 bytes

typedef struct __attribute__((packed)) {
    uint32_t magic;       // 0x9B696059
    uint64_t platformTag; // 289070
    uint32_t version;     // 3
    LANReplyChunk chunk;
} LANReplyPacket; // 1104 bytes

typedef struct __attribute__((packed)) {
    int32_t playerID;
    char    puid[64];
} FNetEOSPlayer; // 68 bytes

// ==================== Global State ====================
static volatile int g_running = 1;
static int g_verbose = 0;
static EOS_HPlatform g_plat = NULL;
static EOS_HConnect g_connect = NULL;
static EOS_HLobby g_lobby = NULL;
static EOS_HP2P g_p2p = NULL;
static EOS_ProductUserId g_my_puid = NULL;
static char g_my_puid_str[128] = {0};

static int g_login_done = 0;
static int g_search_done = 0;
static int g_join_done = 0;
static int g_leave_done = 0;
static EOS_HLobbySearch g_search = NULL;
static EOS_HLobbyDetails g_target_details = NULL;

static char g_lobby_id[128] = {0};
static uint64_t g_room_id = 0;
static EOS_ProductUserId g_host_puid = NULL;
static char g_host_puid_str[128] = {0};
static char g_game_name[128] = {0};
static uint32_t g_cur_players = 1;
static uint32_t g_max_players = 8;

// Reassembled lobby KV attributes for FLANLobby reply
typedef struct { char* key; char* val; } KV;
static KV g_kvs[128];
static int g_kv_count = 0;
static LANReplyPacket* g_lan_chunks = NULL;
static uint32_t g_lan_num_chunks = 0;

#define MAX_PEERS 4
static const char* k_peer_ips[MAX_PEERS] = {
    "127.0.0.2", "127.0.0.3", "127.0.0.4", "127.0.0.5"
};

// Queue for Mac -> EOS packets sent before YLPReriF arrives
typedef struct QueuedPkt {
    uint8_t* data;
    size_t len;
    struct QueuedPkt* next;
} QueuedPkt;

typedef struct {
    int used;
    int is_host;
    const char* local_ip;
    EOS_ProductUserId puid;
    char puid_str[128];
    ENetHost* enet_host;
    ENetPeer* mac_peer;
    int eos_connected;
    int eos_connecting;
    double last_ping_time;
    QueuedPkt* q_head;
    QueuedPkt* q_tail;
} PeerSlot;

static PeerSlot g_peers[MAX_PEERS];
static int g_civ_has_62056 = 0;
static pid_t g_civ_pid = -1;

static void clear_peer_queue(PeerSlot* s) {
    while (s->q_head) {
        QueuedPkt* q = s->q_head;
        s->q_head = q->next;
        free(q->data);
        free(q);
    }
    s->q_tail = NULL;
}

static void queue_mac_pkt(PeerSlot* s, const uint8_t* data, size_t len) {
    QueuedPkt* q = calloc(1, sizeof(QueuedPkt));
    q->data = malloc(len);
    memcpy(q->data, data, len);
    q->len = len;
    if (!s->q_tail) { s->q_head = s->q_tail = q; }
    else { s->q_tail->next = q; s->q_tail = q; }
}

static int ensure_peer_enet_host(PeerSlot* s) {
    if (!g_civ_has_62056 || !s->used) return 0;
    if (s->enet_host) return 1;
    ENetAddress eaddr = { .host = inet_addr(s->local_ip), .port = LAN_ENET_PORT };
    s->enet_host = enet_host_create(&eaddr, 32, 0, 0);
    if (!s->enet_host) {
        fprintf(stderr, "[ENet] enet_host_create on %s:%d failed (errno=%d: %s)\n",
                s->local_ip, LAN_ENET_PORT, errno, strerror(errno));
        return 0;
    }
    printf("[ENet] Bound %s:%d for %s peer %s\n",
           s->local_ip, LAN_ENET_PORT, s->is_host ? "HOST" : "REMOTE", s->puid_str);
    return 1;
}

static void destroy_all_enet_hosts(void) {
    for (int i = 0; i < MAX_PEERS; i++) {
        PeerSlot* s = &g_peers[i];
        if (s->enet_host) {
            printf("[ENet] Releasing %s:%d (Civ VI closed UDP 62056)\n", s->local_ip, LAN_ENET_PORT);
            enet_host_destroy(s->enet_host);
            s->enet_host = NULL;
        }
        if (s->used && (s->eos_connected || s->eos_connecting) && s->puid) {
            EOS_P2P_SocketId sock = { .ApiVersion = 1 };
            strncpy(sock.SocketName, "DATA", sizeof(sock.SocketName) - 1);
            EOS_P2P_CloseConnectionOptions cOpts = {
                .ApiVersion = 1, .LocalUserId = g_my_puid, .RemoteUserId = s->puid, .SocketId = &sock
            };
            pEOS_P2P_CloseConnection(g_p2p, &cOpts);
        }
        s->mac_peer = NULL;
        s->eos_connected = 0;
        s->eos_connecting = 0;
        clear_peer_queue(s);
    }
}

static PeerSlot* find_or_alloc_peer_by_str(const char* puid_str) {
    for (int i = 0; i < MAX_PEERS; i++) {
        if (g_peers[i].used && strcmp(g_peers[i].puid_str, puid_str) == 0)
            return &g_peers[i];
    }
    for (int i = 0; i < MAX_PEERS; i++) {
        if (!g_peers[i].used) {
            PeerSlot* s = &g_peers[i];
            memset(s, 0, sizeof(*s));
            s->used = 1;
            s->is_host = (i == 0);
            s->local_ip = k_peer_ips[i];
            strncpy(s->puid_str, puid_str, sizeof(s->puid_str) - 1);
            s->puid = pEOS_ProductUserId_FromString(puid_str);
            printf("[PEER] Allocated slot %d (%s:%d) for PUID %s\n", i, s->local_ip, LAN_ENET_PORT, s->puid_str);
            if (s->puid) {
                EOS_P2P_SocketId sock = { .ApiVersion = 1 };
                strncpy(sock.SocketName, "DATA", sizeof(sock.SocketName) - 1);
                EOS_P2P_AcceptConnectionOptions aOpts = {
                    .ApiVersion = 1, .LocalUserId = g_my_puid, .RemoteUserId = s->puid, .SocketId = &sock
                };
                pEOS_P2P_AcceptConnection(g_p2p, &aOpts);
            }
            if (g_civ_has_62056) ensure_peer_enet_host(s);
            return s;
        }
    }
    return &g_peers[0];
}

static PeerSlot* find_peer_by_puid(EOS_ProductUserId puid) {
    char pstr[128] = {0}; int32_t plen = sizeof(pstr);
    if (!puid || pEOS_ProductUserId_ToString(puid, pstr, &plen) != 0) return NULL;
    return find_or_alloc_peer_by_str(pstr);
}

static pid_t find_civ6_pid(void) {
    if (g_civ_pid > 0) {
        char name[256] = {0};
        if (proc_name(g_civ_pid, name, sizeof(name)) > 0 && strcmp(name, "Civ6_Exe_Child") == 0)
            return g_civ_pid;
        g_civ_pid = -1;
    }
    int n = proc_listallpids(NULL, 0);
    if (n <= 0) return -1;
    pid_t* pids = calloc((size_t)n + 32, sizeof(pid_t));
    if (!pids) return -1;
    int got = proc_listallpids(pids, (int)((n + 32) * sizeof(pid_t)));
    for (int i = 0; i < got; i++) {
        char name[256] = {0};
        if (proc_name(pids[i], name, sizeof(name)) > 0 && strcmp(name, "Civ6_Exe_Child") == 0) {
            g_civ_pid = pids[i];
            break;
        }
    }
    free(pids);
    return g_civ_pid;
}

static int civ6_holds_udp_62056(void) {
    pid_t pid = find_civ6_pid();
    if (pid <= 0) return 0;
    int sz = proc_pidinfo(pid, PROC_PIDLISTFDS, 0, NULL, 0);
    if (sz <= 0) return 0;
    struct proc_fdinfo* fds = malloc((size_t)sz + 1024);
    if (!fds) return 0;
    int got = proc_pidinfo(pid, PROC_PIDLISTFDS, 0, fds, sz + 1024);
    int found = 0;
    int count = got / (int)sizeof(struct proc_fdinfo);
    for (int i = 0; i < count; i++) {
        if (fds[i].proc_fdtype != PROX_FDTYPE_SOCKET) continue;
        struct socket_fdinfo si;
        if (proc_pidfdinfo(pid, fds[i].proc_fd, PROC_PIDFDSOCKETINFO, &si, sizeof(si)) == sizeof(si)) {
            if (si.psi.soi_kind == SOCKINFO_IN &&
                si.psi.soi_protocol == IPPROTO_UDP &&
                ntohs((uint16_t)si.psi.soi_proto.pri_in.insi_lport) == LAN_ENET_PORT) {
                found = 1;
                break;
            }
        }
    }
    free(fds);
    return found;
}

static double now_sec(void) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return tv.tv_sec + tv.tv_usec * 1e-6;
}

static void dump_hex(const char* label, const uint8_t* data, size_t len) {
    printf("%s (%zu bytes):", label, len);
    size_t show = len < 128 ? len : 128;
    for (size_t i = 0; i < show; i++) {
        if (i % 16 == 0) printf("\n  %04zx: ", i);
        printf("%02x ", data[i]);
    }
    if (len > show) printf("\n  ... (%zu more bytes)", len - show);
    printf("\n");
}

static uint32_t crc32_fxs(const char* s) {
    // Firaxis CRC32 (0x1407ee600 -> 0x140799d50): init 0xFFFFFFFF, poly 0xEDB88320, NO final ~crc!
    uint32_t crc = 0xFFFFFFFFu;
    for (const unsigned char* p = (const unsigned char*)s; *p; p++) {
        crc ^= *p;
        for (int b = 0; b < 8; b++)
            crc = (crc >> 1) ^ (0xEDB88320u & (-(crc & 1u)));
    }
    return crc;
}

static void on_sig(int sig) { (void)sig; g_running = 0; }

static void on_eos_log(const EOS_LogMessage* msg) {
    // EOS repeats the same error every tick when something is wrong (e.g. an expired
    // session), which used to flood the terminal. Collapse identical consecutive lines.
    static char last[512] = {0};
    static unsigned long repeats = 0;
    static double last_summary = 0.0;
    if (msg->Level > 300) return;
    char line[512];
    snprintf(line, sizeof(line), "[EOS:%d:%s] %s", msg->Level, msg->Category ? msg->Category : "?", msg->Message ? msg->Message : "?");
    double now = now_sec();
    if (strcmp(line, last) == 0) {
        repeats++;
        if (now - last_summary >= 10.0) {
            fprintf(stderr, "%s (repeated %lu times)\n", last, repeats);
            repeats = 0;
            last_summary = now;
        }
        return;
    }
    if (repeats) fprintf(stderr, "%s (repeated %lu times)\n", last, repeats);
    repeats = 0;
    last_summary = now;
    strncpy(last, line, sizeof(last) - 1);
    fprintf(stderr, "%s\n", line);
}

static void on_create_user(const EOS_Connect_CreateUserCallbackInfo* info) {
    printf("[EOS] Connect_CreateUser: %s (%d)\n", pEOS_EResult_ToString(info->ResultCode), info->ResultCode);
    if (info->ResultCode == 0) g_my_puid = info->LocalUserId;
    g_login_done = (info->ResultCode == 0) ? 1 : -1;
}

// ==================== EOS Connect session refresh ====================
// EOS Connect ID tokens expire after ~1 hour. Without a refresh every P2P call starts
// failing with EOS_InvalidAuth and the game drops. EOS warns ~10 minutes before expiry
// (AuthExpiration); we then fetch a fresh Steam EncryptedAppTicket in a helper process
// and call EOS_Connect_Login again, which keeps the same ProductUserId.
static char g_steam_path[1024] = {0};
static int g_auth_ok = 1;              // 0 once EOS reports our session as invalid
static int g_relogin_wanted = 0;
static int g_relogin_inflight = 0;
static double g_relogin_started = 0.0;
static double g_relogin_next_try = 0.0;
static pid_t g_ticket_pid = 0;
static int g_ticket_fd = -1;
static uint8_t g_ticket_buf[4 + 1024];
static size_t g_ticket_got = 0;
static char g_hex_ticket[2049] = {0};

static void request_relogin(const char* why) {
    if (g_relogin_wanted || g_relogin_inflight) return;
    printf("[EOS] %s -> refreshing login with a new Steam ticket\n", why);
    g_relogin_wanted = 1;
}

static void on_connect_login(const EOS_Connect_LoginCallbackInfo* info) {
    int relogin = info->ClientData != NULL;
    printf("[EOS] Connect_Login%s: %s (%d)\n", relogin ? " (refresh)" : "",
           pEOS_EResult_ToString(info->ResultCode), info->ResultCode);
    if (info->ResultCode == 0) {
        g_my_puid = info->LocalUserId;
        g_login_done = 1;
        if (relogin) {
            char pstr[128] = {0}; int32_t plen = sizeof(pstr);
            pEOS_ProductUserId_ToString(g_my_puid, pstr, &plen);
            if (g_my_puid_str[0] && strcmp(pstr, g_my_puid_str) != 0)
                printf("[EOS] WARNING: ProductUserId changed %s -> %s\n", g_my_puid_str, pstr);
            g_auth_ok = 1;
            g_relogin_inflight = 0;
            printf("[EOS] Session refreshed; P2P traffic continues\n");
        }
    } else if (!relogin && info->ResultCode == 3 && info->ContinuanceToken) {
        EOS_Connect_CreateUserOptions opts = { .ApiVersion = 1, .ContinuanceToken = info->ContinuanceToken };
        pEOS_Connect_CreateUser(g_connect, &opts, NULL, on_create_user);
    } else if (relogin) {
        g_relogin_inflight = 0;
        g_relogin_wanted = 1;
        g_relogin_next_try = now_sec() + 15.0;
        printf("[EOS] Login refresh failed; retrying in 15s\n");
    } else {
        g_login_done = -1;
    }
}

static void on_auth_expiration(const EOS_Connect_AuthExpirationCallbackInfo* info) {
    (void)info;
    request_relogin("Connect auth token expiring soon");
}

static void on_login_status_changed(const EOS_Connect_LoginStatusChangedCallbackInfo* info) {
    printf("[EOS] Login status changed %d -> %d\n", info->PreviousStatus, info->CurrentStatus);
    if (info->CurrentStatus != 2) {
        g_auth_ok = 0;
        request_relogin("Logged out of EOS Connect");
    }
}

static void eos_login_with_ticket(const uint8_t* ticket, uint32_t len, void* client_data) {
    uint32_t hexLen = sizeof(g_hex_ticket);
    memset(g_hex_ticket, 0, sizeof(g_hex_ticket));
    pEOS_ByteArray_ToString(ticket, len, g_hex_ticket, &hexLen);
    EOS_Connect_Credentials creds = { .ApiVersion = 1, .Token = g_hex_ticket, .Type = 1 }; // EOS_ECT_STEAM_APP_TICKET
    EOS_Connect_LoginOptions loginOpts = { .ApiVersion = 2, .Credentials = &creds };
    pEOS_Connect_Login(g_connect, &loginOpts, client_data, on_connect_login);
}

// Gets a Steam EncryptedAppTicket and writes [uint32 len][bytes] to outfd.
// Runs in a short-lived process so Steam sees AppID 289070 exit right away.
static int steam_ticket_child(const char* steam_path, int outfd) {
    setenv("SteamAppId", "289070", 1);
    void* hSteam = dlopen(steam_path, RTLD_NOW);
    if (!hSteam) { fprintf(stderr, "dlopen steam failed: %s\n", dlerror()); return 1; }
    fn_SteamAPI_Init SteamAPI_Init = dlsym(hSteam, "SteamAPI_Init");
    fn_SteamAPI_Shutdown SteamAPI_Shutdown = dlsym(hSteam, "SteamAPI_Shutdown");
    fn_SteamAPI_RunCallbacks SteamAPI_RunCallbacks = dlsym(hSteam, "SteamAPI_RunCallbacks");
    fn_SteamAPI_SteamUser_v021 SteamUser = dlsym(hSteam, "SteamAPI_SteamUser_v021");
    fn_SteamAPI_SteamUtils_v010 SteamUtils = dlsym(hSteam, "SteamAPI_SteamUtils_v010");
    fn_SteamAPI_ISteamUser_GetSteamID GetSteamID = dlsym(hSteam, "SteamAPI_ISteamUser_GetSteamID");
    fn_SteamAPI_ISteamUser_RequestEncryptedAppTicket ReqTicket = dlsym(hSteam, "SteamAPI_ISteamUser_RequestEncryptedAppTicket");
    fn_SteamAPI_ISteamUser_GetEncryptedAppTicket GetTicket = dlsym(hSteam, "SteamAPI_ISteamUser_GetEncryptedAppTicket");
    fn_SteamAPI_ISteamUtils_IsAPICallCompleted IsAPICallCompleted = dlsym(hSteam, "SteamAPI_ISteamUtils_IsAPICallCompleted");
    if (!SteamAPI_Init()) { fprintf(stderr, "SteamAPI_Init failed! Is Steam running?\n"); return 1; }
    void* user = SteamUser();
    void* utils = SteamUtils();
    printf("[STEAM] Initialized in helper (SteamID=%llu)\n", (unsigned long long)GetSteamID(user));
    fflush(stdout);
    SteamAPICall_t call = ReqTicket(user, NULL, 0);
    int failed = 0;
    for (int i = 0; i < 200; i++) {
        SteamAPI_RunCallbacks();
        if (IsAPICallCompleted(utils, call, &failed)) break;
        usleep(50000);
    }
    uint8_t tbuf[1024]; uint32_t tlen = 0;
    if (!GetTicket(user, tbuf, sizeof(tbuf), &tlen)) {
        fprintf(stderr, "[STEAM] Failed to get EncryptedAppTicket\n");
        SteamAPI_Shutdown();
        return 1;
    }
    SteamAPI_Shutdown();
    ssize_t w1 = write(outfd, &tlen, sizeof(tlen));
    ssize_t w2 = write(outfd, tbuf, tlen);
    (void)w1; (void)w2;
    close(outfd);
    return 0;
}

extern char** environ;

// Re-exec ourselves as a ticket helper. posix_spawn (not fork) because the EOS SDK
// has its own threads by now, and fork+dlopen in a threaded process can deadlock.
static int start_ticket_helper(void) {
    char self[PATH_MAX]; uint32_t sz = sizeof(self);
    if (_NSGetExecutablePath(self, &sz) != 0) return -1;
    int pfd[2];
    if (pipe(pfd) != 0) return -1;
    posix_spawn_file_actions_t fa;
    posix_spawn_file_actions_init(&fa);
    posix_spawn_file_actions_adddup2(&fa, pfd[1], 3);
    posix_spawn_file_actions_addinherit_np(&fa, STDIN_FILENO);
    posix_spawn_file_actions_addinherit_np(&fa, STDOUT_FILENO);
    posix_spawn_file_actions_addinherit_np(&fa, STDERR_FILENO);
    posix_spawnattr_t attr;
    posix_spawnattr_init(&attr);
    posix_spawnattr_setflags(&attr, POSIX_SPAWN_CLOEXEC_DEFAULT); // don't leak our sockets
    char* args[] = { self, "--steam-ticket-helper", g_steam_path, NULL };
    pid_t pid = 0;
    int rc = posix_spawn(&pid, self, &fa, &attr, args, environ);
    posix_spawn_file_actions_destroy(&fa);
    posix_spawnattr_destroy(&attr);
    close(pfd[1]);
    if (rc != 0) { close(pfd[0]); return -1; }
    fcntl(pfd[0], F_SETFL, O_NONBLOCK);
    g_ticket_pid = pid;
    g_ticket_fd = pfd[0];
    g_ticket_got = 0;
    return 0;
}

static void relogin_failed(double now, const char* why) {
    fprintf(stderr, "[EOS] Login refresh failed: %s; retrying in 15s\n", why);
    g_relogin_inflight = 0;
    g_relogin_wanted = 1;
    g_relogin_next_try = now + 15.0;
}

// Called every main-loop iteration; never blocks.
static void pump_relogin(double now) {
    if (g_ticket_fd >= 0) {
        int done = 0;
        for (;;) {
            if (g_ticket_got == sizeof(g_ticket_buf)) { done = 1; break; }
            ssize_t n = read(g_ticket_fd, g_ticket_buf + g_ticket_got, sizeof(g_ticket_buf) - g_ticket_got);
            if (n > 0) { g_ticket_got += (size_t)n; continue; }
            if (n == 0) { done = 1; break; }
            if (errno == EINTR) continue;
            if (errno == EAGAIN || errno == EWOULDBLOCK) break;
            done = 1; break;
        }
        if (!done && now - g_relogin_started < 30.0) return;  // still waiting on Steam
        if (!done) kill(g_ticket_pid, SIGKILL);
        close(g_ticket_fd);
        g_ticket_fd = -1;
        int st = 0;
        waitpid(g_ticket_pid, &st, 0);
        g_ticket_pid = 0;
        uint32_t tlen = 0;
        if (g_ticket_got >= 4) memcpy(&tlen, g_ticket_buf, 4);
        if (!done) { relogin_failed(now, "Steam ticket helper timed out"); return; }
        if (tlen == 0 || tlen > 1024 || g_ticket_got < 4 + (size_t)tlen) {
            relogin_failed(now, "no Steam ticket (is Steam still running?)");
            return;
        }
        printf("[STEAM] Got fresh %u-byte EncryptedAppTicket\n", tlen);
        eos_login_with_ticket(g_ticket_buf + 4, tlen, (void*)1);
        return;
    }
    if (g_relogin_inflight && now - g_relogin_started > 60.0) {
        relogin_failed(now, "no answer from EOS");
        return;
    }
    if (g_relogin_wanted && !g_relogin_inflight && now >= g_relogin_next_try) {
        g_relogin_wanted = 0;
        g_relogin_inflight = 1;
        g_relogin_started = now;
        if (start_ticket_helper() != 0) relogin_failed(now, "could not start Steam ticket helper");
    }
}

static void on_lobby_find(const EOS_LobbySearch_FindCallbackInfo* info) {
    printf("[EOS] LobbySearch_Find: %s (%d)\n", pEOS_EResult_ToString(info->ResultCode), info->ResultCode);
    g_search_done = (info->ResultCode == 0) ? 1 : -1;
}

static void on_lobby_join(const EOS_Lobby_JoinLobbyCallbackInfo* info) {
    printf("[EOS] Lobby_JoinLobby: %s (%d) lobby=%s\n",
           pEOS_EResult_ToString(info->ResultCode), info->ResultCode, info->LobbyId ? info->LobbyId : "(null)");
    g_join_done = (info->ResultCode == 0) ? 1 : -1;
}

static void on_lobby_leave(const EOS_Lobby_LeaveLobbyCallbackInfo* info) {
    printf("[EOS] Lobby_LeaveLobby: %s (%d)\n", pEOS_EResult_ToString(info->ResultCode), info->ResultCode);
    g_leave_done = 1;
}

static void on_p2p_conn_req(const EOS_P2P_OnIncomingConnectionRequestInfo* info) {
    char rstr[128] = {0}; int32_t rlen = sizeof(rstr);
    pEOS_ProductUserId_ToString(info->RemoteUserId, rstr, &rlen);
    printf("[EOS P2P] Incoming connection request from %s (socket=%s) -> ACCEPTING\n", rstr, info->SocketId->SocketName);
    EOS_P2P_AcceptConnectionOptions aOpts = {
        .ApiVersion = 1,
        .LocalUserId = g_my_puid,
        .RemoteUserId = info->RemoteUserId,
        .SocketId = info->SocketId,
    };
    EOS_EResult r = pEOS_P2P_AcceptConnection(g_p2p, &aOpts);
    printf("[EOS P2P] AcceptConnection: %s\n", pEOS_EResult_ToString(r));
}

static void on_p2p_conn_closed(const EOS_P2P_OnRemoteConnectionClosedInfo* info) {
    char rstr[128] = {0}; int32_t rlen = sizeof(rstr);
    pEOS_ProductUserId_ToString(info->RemoteUserId, rstr, &rlen);
    printf("[EOS P2P] Connection closed with %s (reason=%d)\n", rstr, info->Reason);
    for (int i = 0; i < MAX_PEERS; i++) {
        if (g_peers[i].used && strcmp(g_peers[i].puid_str, rstr) == 0) {
            g_peers[i].eos_connected = 0;
            g_peers[i].eos_connecting = 0;
            clear_peer_queue(&g_peers[i]);
            if (g_peers[i].mac_peer) enet_peer_disconnect(g_peers[i].mac_peer, 0);
        }
    }
}

static EOS_EResult eos_send_raw(EOS_ProductUserId remote, const void* data, uint32_t len) {
    EOS_P2P_SocketId sock = { .ApiVersion = 1 };
    strncpy(sock.SocketName, "DATA", sizeof(sock.SocketName) - 1);
    EOS_P2P_SendPacketOptions opts = {
        .ApiVersion = 2,
        .LocalUserId = g_my_puid,
        .RemoteUserId = remote,
        .SocketId = &sock,
        .Channel = 0,
        .DataLengthBytes = len,
        .Data = data,
        .bAllowDelayedDelivery = 1,
        .Reliability = 2, // EOS_PR_ReliableOrdered
    };
    return pEOS_P2P_SendPacket(g_p2p, &opts);
}

static void eos_send_firewire(EOS_ProductUserId remote, const uint8_t* payload, size_t len) {
    // Prefix with 'F' (0x46) per FNetEOSTransportThread
    uint8_t* buf = malloc(len + 1);
    buf[0] = 'F';
    memcpy(buf + 1, payload, len);
    EOS_EResult r = eos_send_raw(remote, buf, (uint32_t)(len + 1));
    if (r != 0) {
        fprintf(stderr, "[EOS P2P] SendPacket failed: %s (len=%zu)\n", pEOS_EResult_ToString(r), len + 1);
    }
    free(buf);
}

// ==================== FireWire Message Translation ====================
static void write_u32(uint8_t** p, uint32_t v) { memcpy(*p, &v, 4); *p += 4; }
static void write_str(uint8_t** p, const char* s) {
    uint32_t n = (uint32_t)strlen(s);
    write_u32(p, n);
    memcpy(*p, s, n);
    *p += n;
}
static int read_u32(const uint8_t* buf, size_t len, size_t* off, uint32_t* out) {
    if (*off + 4 > len) return 0;
    memcpy(out, buf + *off, 4);
    *off += 4;
    return 1;
}
static int read_str(const uint8_t* buf, size_t len, size_t* off, char* out, size_t outsz) {
    uint32_t n = 0;
    if (!read_u32(buf, len, off, &n) || *off + n > len) return 0;
    size_t cp = n < outsz - 1 ? n : outsz - 1;
    memcpy(out, buf + *off, cp);
    out[cp] = 0;
    *off += n;
    return 1;
}

static void forward_mac_to_eos(PeerSlot* slot, const uint8_t* data, size_t len) {
    if (!slot || !slot->puid || len < 4) return;
    uint32_t msgType = 0;
    memcpy(&msgType, data, 4);

    if (msgType == MSG_NET_INTRODUCTION && len >= 32) {
        // Rewrite NetIntroduction (0x4B6) -> NetIntroductionEOS (0x4C0)
        size_t off = 28;
        uint32_t playerID = 0;
        char oldAddr[256] = {0};
        if (read_u32(data, len, &off, &playerID) && read_str(data, len, &off, oldAddr, sizeof(oldAddr))) {
            int32_t fid_id = -1;
            if (off + 4 <= len) memcpy(&fid_id, data + off, 4);
            printf("[BRIDGE Mac->EOS:%s] Translating NetIntroduction(0x4B6) player=%u addr=\"%s\" -> NetIntroductionEOS(0x4C0) puid=\"%s\"\n",
                   slot->local_ip, playerID, oldAddr, g_my_puid_str);
            uint8_t out[512];
            uint8_t* p = out;
            memcpy(p, data, 28);
            uint32_t newType = MSG_NET_INTRODUCTION_EOS;
            memcpy(p, &newType, 4);
            p += 28;
            write_u32(&p, playerID);
            write_str(&p, g_my_puid_str);
            if (off + sizeof(FNetEOSPlayer) <= len) {
                memcpy(p, data + off, sizeof(FNetEOSPlayer));
            } else {
                FNetEOSPlayer fp;
                memset(&fp, 0, sizeof(fp));
                fp.playerID = fid_id;
                strncpy(fp.puid, g_my_puid_str, sizeof(fp.puid) - 1);
                memcpy(p, &fp, sizeof(fp));
            }
            p += sizeof(FNetEOSPlayer);
            eos_send_firewire(slot->puid, out, (size_t)(p - out));
            return;
        }
    }

    if (g_verbose) printf("[BRIDGE Mac->EOS:%s] FNetMessage type=0x%X (%u) len=%zu\n", slot->local_ip, msgType, msgType, len);
    eos_send_firewire(slot->puid, data, len);
}

static void forward_eos_to_mac(PeerSlot* slot, const uint8_t* data, size_t len) {
    if (!slot || !slot->mac_peer || !slot->enet_host || len < 4) return;
    uint32_t msgType = 0;
    memcpy(&msgType, data, 4);

    if (msgType == MSG_NET_PEER_INFO_EOS && len >= 32) {
        // Rewrite NetPeerInfoEOS (0x4BF) -> NetPeerInfo (0x4B1)
        size_t off = 28;
        uint32_t playerID = 0;
        char puid[128] = {0};
        if (read_u32(data, len, &off, &playerID) && read_str(data, len, &off, puid, sizeof(puid))) {
            FNetEOSPlayer fp;
            memset(&fp, 0, sizeof(fp));
            if (off + sizeof(fp) <= len) memcpy(&fp, data + off, sizeof(fp));
            PeerSlot* target = find_or_alloc_peer_by_str(puid);
            char fakeAddr[64];
            snprintf(fakeAddr, sizeof(fakeAddr), "%s:%d", target->local_ip, LAN_ENET_PORT);
            printf("[BRIDGE EOS->Mac:%s] Translating NetPeerInfoEOS(0x4BF) player=%u puid=\"%s\" -> NetPeerInfo(0x4B1) addr=\"%s\"\n",
                   slot->local_ip, playerID, puid, fakeAddr);
            uint8_t out[512];
            uint8_t* p = out;
            memcpy(p, data, 28);
            uint32_t newType = MSG_NET_PEER_INFO;
            memcpy(p, &newType, 4);
            p += 28;
            write_u32(&p, playerID);
            write_str(&p, fakeAddr); // m_szPublicAddress
            write_str(&p, fakeAddr); // m_szPrivateAddress
            memcpy(p, &fp, sizeof(fp));
            p += sizeof(fp);
            ENetPacket* pkt = enet_packet_create(out, (size_t)(p - out), ENET_PACKET_FLAG_RELIABLE);
            enet_peer_send(slot->mac_peer, 0, pkt);
            enet_host_flush(slot->enet_host);
            return;
        }
    } else if (msgType == MSG_NET_INTRODUCTION_EOS && len >= 32) {
        // Rewrite NetIntroductionEOS (0x4C0) -> NetIntroduction (0x4B6)
        size_t off = 28;
        uint32_t playerID = 0;
        char puid[128] = {0};
        if (read_u32(data, len, &off, &playerID) && read_str(data, len, &off, puid, sizeof(puid))) {
            FNetEOSPlayer fp;
            memset(&fp, 0, sizeof(fp));
            if (off + sizeof(fp) <= len) memcpy(&fp, data + off, sizeof(fp));
            PeerSlot* target = find_or_alloc_peer_by_str(puid);
            char fakeAddr[64];
            snprintf(fakeAddr, sizeof(fakeAddr), "%s:%d", target->local_ip, LAN_ENET_PORT);
            printf("[BRIDGE EOS->Mac:%s] Translating NetIntroductionEOS(0x4C0) player=%u puid=\"%s\" -> NetIntroduction(0x4B6) addr=\"%s\"\n",
                   slot->local_ip, playerID, puid, fakeAddr);
            uint8_t out[512];
            uint8_t* p = out;
            memcpy(p, data, 28);
            uint32_t newType = MSG_NET_INTRODUCTION;
            memcpy(p, &newType, 4);
            p += 28;
            write_u32(&p, playerID);
            write_str(&p, fakeAddr);
            memcpy(p, &fp, sizeof(fp));
            p += sizeof(fp);
            ENetPacket* pkt = enet_packet_create(out, (size_t)(p - out), ENET_PACKET_FLAG_RELIABLE);
            enet_peer_send(slot->mac_peer, 0, pkt);
            enet_host_flush(slot->enet_host);
            return;
        }
    }

    if (g_verbose) printf("[BRIDGE EOS->Mac:%s] FNetMessage type=0x%X (%u) len=%zu\n", slot->local_ip, msgType, msgType, len);
    ENetPacket* pkt = enet_packet_create(data, len, ENET_PACKET_FLAG_RELIABLE);
    enet_peer_send(slot->mac_peer, 0, pkt);
    enet_host_flush(slot->enet_host);
}

// ==================== FLANLobby Chunk Builder ====================
static const char* normalize_lan_key(const char* k) {
    static const struct { const char* upper; const char* lanKey; } map[] = {
        { "PLAYERS",              "Players" },
        { "MAPNAME",              "MapName" },
        { "MAPDISPLAYNAME",       "MapDisplayName" },
        { "MAPSIZE",              "MapSize" },
        { "MAPSIZENAME",          "MapSizeName" },
        { "RULESET",              "RuleSet" },
        { "RULESETNAME",          "RuleSetName" },
        { "ENABLEDMODS",          "EnabledMods" },
        { "ENABLEDGAMEMODENAMES", "EnabledGameModeNames" },
        { "INITIALIZED",          "Initialized" },
        { "GAMEVERSION",          "GameVersion" },
        { "GAMESPEED",            "GameSpeed" },
        { "GAMESPEEDNAME",        "GameSpeedName" },
        { "GAMESTARTED",          "GameStarted" },
        { "SAVEDGAME",            "SavedGame" },
        { "CLOUDTURNPLAYERNAME",  "CloudTurnPlayerName" },
        { "VICTORYNAME",          "VictoryName" },
        { "VICTORYPLAYERNAME",    "VictoryPlayerName" },
    };
    for (size_t i = 0; i < sizeof(map)/sizeof(map[0]); i++) {
        if (strcasecmp(k, map[i].upper) == 0) return map[i].lanKey;
    }
    return k;
}

static void build_lan_reply_chunks(EOS_HLobbyDetails details) {
    // 1) Collect all raw EOS string attributes
    EOS_LobbyDetails_GetAttributeCountOptions acOpts = { .ApiVersion = 1 };
    uint32_t ac = pEOS_LobbyDetails_GetAttributeCount(details, &acOpts);
    KV raw[256];
    int raw_n = 0;
    for (uint32_t a = 0; a < ac && raw_n < 256; a++) {
        EOS_Lobby_Attribute* attr = NULL;
        EOS_LobbyDetails_CopyAttributeByIndexOptions aOpts = { .ApiVersion = 1, .AttrIndex = a };
        if (pEOS_LobbyDetails_CopyAttributeByIndex(details, &aOpts, &attr) == 0 && attr && attr->Data) {
            if (attr->Data->ValueType == 3 && attr->Data->Key && attr->Data->Value.AsUtf8) {
                raw[raw_n].key = strdup(attr->Data->Key);
                raw[raw_n].val = strdup(attr->Data->Value.AsUtf8);
                raw_n++;
            }
            pEOS_Lobby_Attribute_Release(attr);
        }
    }

    // 2) Reassemble CHUNKED_DATA:N attributes, normalize UPPERCASE EOS keys -> PascalCase LAN keys
    g_kv_count = 0;
    int has_initialized = 0;
    for (int i = 0; i < raw_n; i++) {
        const char* k = raw[i].key;
        const char* v = raw[i].val;
        if (strcmp(k, "_LOBBY_NAME_") == 0) {
            strncpy(g_game_name, v, sizeof(g_game_name) - 1);
            continue;
        }
        if (k[0] == '_') continue; // skip _LOBBY_*, _BUCKET_, _GAME_STARTED_
        if (strchr(k, ':') != NULL) continue; // skip chunk pieces KEY:i:N

        const char* norm_k = normalize_lan_key(k);
        if (strcmp(norm_k, "Initialized") == 0) has_initialized = 1;

        if (strncmp(v, "CHUNKED_DATA:", 13) == 0) {
            int nchunks = atoi(v + 13);
            size_t total = 0;
            for (int c = 1; c <= nchunks; c++) {
                char ck[128];
                snprintf(ck, sizeof(ck), "%s:%d:%d", k, c, nchunks);
                for (int j = 0; j < raw_n; j++) {
                    if (strcmp(raw[j].key, ck) == 0) { total += strlen(raw[j].val); break; }
                }
            }
            char* full = calloc(1, total + 1);
            for (int c = 1; c <= nchunks; c++) {
                char ck[128];
                snprintf(ck, sizeof(ck), "%s:%d:%d", k, c, nchunks);
                for (int j = 0; j < raw_n; j++) {
                    if (strcmp(raw[j].key, ck) == 0) { strcat(full, raw[j].val); break; }
                }
            }
            g_kvs[g_kv_count].key = strdup(norm_k);
            g_kvs[g_kv_count].val = full;
            if (g_verbose) printf("[LAN]   KV: %s = (len=%zu)\n", norm_k, strlen(full));
            g_kv_count++;
        } else {
            g_kvs[g_kv_count].key = strdup(norm_k);
            g_kvs[g_kv_count].val = strdup(v);
            if (g_verbose) printf("[LAN]   KV: %s = \"%s\"\n", norm_k, v);
            g_kv_count++;
        }
    }
    if (!has_initialized) {
        g_kvs[g_kv_count].key = strdup("Initialized");
        g_kvs[g_kv_count].val = strdup("1");
        if (g_verbose) printf("[LAN]   KV: Initialized = \"1\" (synthesized)\n");
        g_kv_count++;
    }
    for (int i = 0; i < raw_n; i++) { free(raw[i].key); free(raw[i].val); }

    if (g_game_name[0] == 0) strncpy(g_game_name, "Unified PC Play Game", sizeof(g_game_name) - 1);

    // 3) Serialize KV stream: [uint32 len][bytes] for key, then val
    size_t streamCap = 65536;
    uint8_t* stream = malloc(streamCap);
    size_t streamLen = 0;
    for (int i = 0; i < g_kv_count; i++) {
        uint32_t kl = (uint32_t)strlen(g_kvs[i].key);
        uint32_t vl = (uint32_t)strlen(g_kvs[i].val);
        while (streamLen + 8 + kl + vl > streamCap) {
            streamCap *= 2;
            stream = realloc(stream, streamCap);
        }
        memcpy(stream + streamLen, &kl, 4); streamLen += 4;
        memcpy(stream + streamLen, g_kvs[i].key, kl); streamLen += kl;
        memcpy(stream + streamLen, &vl, 4); streamLen += 4;
        memcpy(stream + streamLen, g_kvs[i].val, vl); streamLen += vl;
    }

    // 4) Slice into LANReplyPackets (0x3AA = 938 bytes per chunk)
    g_lan_num_chunks = (uint32_t)((streamLen + LAN_CHUNK_PAYLOAD - 1) / LAN_CHUNK_PAYLOAD);
    if (g_lan_num_chunks == 0) g_lan_num_chunks = 1;
    g_lan_chunks = calloc(g_lan_num_chunks, sizeof(LANReplyPacket));
    for (uint32_t c = 0; c < g_lan_num_chunks; c++) {
        LANReplyPacket* pkt = &g_lan_chunks[c];
        pkt->magic = LAN_REPLY_MAGIC;
        pkt->platformTag = STEAM_APP_ID;
        pkt->version = LAN_REPLY_VERSION;
        pkt->chunk.currentPlayers = g_cur_players;
        pkt->chunk.maxPlayers = g_max_players;
        strncpy(pkt->chunk.gameName, g_game_name, sizeof(pkt->chunk.gameName) - 1);
        pkt->chunk.keyCount = (uint32_t)g_kv_count;
        pkt->chunk.numChunks = g_lan_num_chunks;
        pkt->chunk.chunkID = c;
        size_t off = (size_t)c * LAN_CHUNK_PAYLOAD;
        size_t copyLen = (off < streamLen) ? (streamLen - off) : 0;
        if (copyLen > LAN_CHUNK_PAYLOAD) copyLen = LAN_CHUNK_PAYLOAD;
        if (copyLen > 0) memcpy(pkt->chunk.kvData, stream + off, copyLen);
    }
    free(stream);
    printf("[LAN] Built %u discovery chunks (%d KV attrs, %zu bytes) for \"%s\" (%u/%u players)\n",
           g_lan_num_chunks, g_kv_count, streamLen, g_game_name, g_cur_players, g_max_players);
}

static void print_usage(const char* prog) {
    printf("civ6-mac-crossplay: Mac Steam <-> Epic/Windows Unified PC Play bridge for Civ VI\n\n");
    printf("Usage:\n");
    printf("  %s [-v] list                    List live Unified PC Play lobbies\n", prog);
    printf("  %s [-v] join <JOIN_CODE>        Bridge a Unified PC Play lobby to Local Network\n\n", prog);
    printf("Options:\n");
    printf("  -v, --verbose                   Log every FireWire packet and connect payload\n");
    printf("  --civ6-dir <PATH>               Path to Civ6.app/Contents/MacOS\n");
    printf("                                  (or set CIV6_MACOS_DIR env var)\n");
}

// ==================== Main ====================
int main(int argc, char** argv) {
    if (argc == 3 && strcmp(argv[1], "--steam-ticket-helper") == 0)
        return steam_ticket_child(argv[2], 3);
    const char* cmd = NULL;
    const char* join_code = NULL;
    const char* cli_civ6_dir = NULL;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--verbose") == 0) {
            g_verbose = 1;
        } else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        } else if (strcmp(argv[i], "--civ6-dir") == 0 && i + 1 < argc) {
            cli_civ6_dir = argv[++i];
        } else if (!cmd) {
            cmd = argv[i];
        } else if (!join_code) {
            join_code = argv[i];
        }
    }
    if (!cmd || (strcmp(cmd, "list") != 0 && strcmp(cmd, "join") != 0)) {
        print_usage(argv[0]);
        return 1;
    }
    int mode_list = (strcmp(cmd, "list") == 0);
    if (!mode_list && !join_code) {
        fprintf(stderr, "Missing <JOIN_CODE>\n");
        print_usage(argv[0]);
        return 1;
    }

    signal(SIGINT, on_sig);
    signal(SIGTERM, on_sig);

    char default_macos_dir[1024] = {0};
    const char* macos_dir = cli_civ6_dir ? cli_civ6_dir : getenv("CIV6_MACOS_DIR");
    if (!macos_dir || !macos_dir[0]) {
        const char* home = getenv("HOME");
        if (!home) { fprintf(stderr, "HOME env var not set; pass --civ6-dir\n"); return 1; }
        snprintf(default_macos_dir, sizeof(default_macos_dir),
                 "%s/Library/Application Support/Steam/steamapps/common/Sid Meier's Civilization VI/Civ6.app/Contents/MacOS",
                 home);
        macos_dir = default_macos_dir;
    }
    char steam_path[1024], eos_path[1024];
    snprintf(steam_path, sizeof(steam_path), "%s/libsteam_api.dylib", macos_dir);
    snprintf(eos_path, sizeof(eos_path), "%s/libEOSSDK-Mac-Shipping.dylib", macos_dir);
    snprintf(g_steam_path, sizeof(g_steam_path), "%s", steam_path);
    if (access(steam_path, R_OK) != 0 || access(eos_path, R_OK) != 0) {
        fprintf(stderr, "Could not find Civ VI dylibs in:\n  %s\n"
                        "Set CIV6_MACOS_DIR or pass --civ6-dir /path/to/Civ6.app/Contents/MacOS\n",
                macos_dir);
        return 1;
    }

    // Fetch Steam EncryptedAppTicket in a short-lived child process so Steam
    // sees the AppID 289070 process exit immediately and lets Civ VI launch normally!
    int pfd[2];
    if (pipe(pfd) != 0) { perror("pipe"); return 1; }
    pid_t pid = fork();
    if (pid < 0) { perror("fork"); return 1; }
    if (pid == 0) {
        close(pfd[0]);
        _exit(steam_ticket_child(steam_path, pfd[1]));
    }
    close(pfd[1]);
    uint8_t ticket[1024]; uint32_t ticketLen = 0;
    ssize_t r1 = read(pfd[0], &ticketLen, sizeof(ticketLen));
    ssize_t r2 = (r1 == sizeof(ticketLen) && ticketLen <= sizeof(ticket)) ? read(pfd[0], ticket, ticketLen) : -1;
    close(pfd[0]);
    int status = 0;
    waitpid(pid, &status, 0);
    if (r2 != (ssize_t)ticketLen || ticketLen == 0) {
        fprintf(stderr, "[STEAM] Helper failed to retrieve EncryptedAppTicket\n");
        return 1;
    }
    printf("[STEAM] Got %u-byte EncryptedAppTicket (helper exited cleanly; Steam is free)\n", ticketLen);

    void* hEOS = dlopen(eos_path, RTLD_NOW);
    if (!hEOS) { fprintf(stderr, "dlopen EOS failed: %s\n", dlerror()); return 1; }

    #define LOAD(name) p##name = dlsym(hEOS, #name); if (!p##name) { fprintf(stderr, "missing %s\n", #name); return 1; }
    LOAD(EOS_EResult_ToString); LOAD(EOS_Initialize); LOAD(EOS_Shutdown);
    LOAD(EOS_Logging_SetCallback); LOAD(EOS_Logging_SetLogLevel);
    LOAD(EOS_Platform_Create); LOAD(EOS_Platform_Release); LOAD(EOS_Platform_Tick);
    LOAD(EOS_Platform_GetConnectInterface); LOAD(EOS_Platform_GetLobbyInterface); LOAD(EOS_Platform_GetP2PInterface);
    LOAD(EOS_ByteArray_ToString); LOAD(EOS_ProductUserId_ToString); LOAD(EOS_ProductUserId_FromString);
    LOAD(EOS_Connect_Login); LOAD(EOS_Connect_CreateUser);
    LOAD(EOS_Lobby_CreateLobbySearch); LOAD(EOS_LobbySearch_SetParameter); LOAD(EOS_LobbySearch_Find);
    LOAD(EOS_LobbySearch_GetSearchResultCount); LOAD(EOS_LobbySearch_CopySearchResultByIndex); LOAD(EOS_LobbySearch_Release);
    LOAD(EOS_LobbyDetails_CopyInfo); LOAD(EOS_LobbyDetails_Info_Release);
    LOAD(EOS_LobbyDetails_GetAttributeCount); LOAD(EOS_LobbyDetails_CopyAttributeByIndex);
    LOAD(EOS_Lobby_Attribute_Release); LOAD(EOS_LobbyDetails_Release);
    LOAD(EOS_Lobby_JoinLobby); LOAD(EOS_Lobby_LeaveLobby);
    LOAD(EOS_P2P_SendPacket); LOAD(EOS_P2P_GetNextReceivedPacketSize); LOAD(EOS_P2P_ReceivePacket);
    LOAD(EOS_P2P_AcceptConnection); LOAD(EOS_P2P_AddNotifyPeerConnectionRequest);
    LOAD(EOS_P2P_AddNotifyPeerConnectionClosed); LOAD(EOS_P2P_CloseConnection);
    LOAD(EOS_Connect_AddNotifyAuthExpiration); LOAD(EOS_Connect_AddNotifyLoginStatusChanged);

    EOS_InitializeOptions initOpts = {
        .ApiVersion = 4,
        .ProductName = "Sid Meier's Civilization VI",
        .ProductVersion = "1.0.12.54",
    };
    if (pEOS_Initialize(&initOpts) != 0) { fprintf(stderr, "EOS_Initialize failed\n"); return 1; }
    pEOS_Logging_SetCallback(on_eos_log);
    pEOS_Logging_SetLogLevel(0x7fffffff, 300);

    EOS_Platform_Options platOpts = {
        .ApiVersion = 9,
        .ProductId = "831ad738547e46e195f87d54e98b8e79",
        .SandboxId = "cd14dcaa4f3443f19f7169a980559c62",
        .ClientCredentials = {
            .ClientId = "0a4056c60cfd4e1f9f28795e529cd0c3",
            .ClientSecret = "MZ8+TE8PHc9+n7WbSYMJ8QlQU4oHPUlVXRO5D6toxAw",
        },
        .bIsServer = 0,
        .DeploymentId = "781eab16ff294bcf8cc7744b7009d300",
        .Flags = 6,
    };
    g_plat = pEOS_Platform_Create(&platOpts);
    g_connect = pEOS_Platform_GetConnectInterface(g_plat);
    g_lobby = pEOS_Platform_GetLobbyInterface(g_plat);
    g_p2p = pEOS_Platform_GetP2PInterface(g_plat);

    EOS_Connect_AddNotifyAuthExpirationOptions expOpts = { .ApiVersion = 1 };
    pEOS_Connect_AddNotifyAuthExpiration(g_connect, &expOpts, NULL, on_auth_expiration);
    EOS_Connect_AddNotifyLoginStatusChangedOptions lscOpts = { .ApiVersion = 1 };
    pEOS_Connect_AddNotifyLoginStatusChanged(g_connect, &lscOpts, NULL, on_login_status_changed);
    eos_login_with_ticket(ticket, ticketLen, NULL);

    for (int i = 0; i < 300 && g_login_done == 0; i++) {
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.05, false);
        pEOS_Platform_Tick(g_plat);
    }
    if (!g_my_puid) { fprintf(stderr, "EOS Connect login failed!\n"); return 1; }
    int32_t plen = sizeof(g_my_puid_str);
    pEOS_ProductUserId_ToString(g_my_puid, g_my_puid_str, &plen);
    printf("[EOS] Logged in as ProductUserId=%s\n", g_my_puid_str);

    // Search EOS lobbies
    EOS_Lobby_CreateLobbySearchOptions sOpts = { .ApiVersion = 1, .MaxResults = mode_list ? 25 : 5 };
    pEOS_Lobby_CreateLobbySearch(g_lobby, &sOpts, &g_search);

    EOS_Lobby_AttributeData bucketAttr = {
        .ApiVersion = 1, .Key = "_BUCKET_", .Value.AsUtf8 = "FXS:879689344", .ValueType = 3
    };
    EOS_LobbySearch_SetParameterOptions pOpts1 = { .ApiVersion = 1, .Parameter = &bucketAttr, .ComparisonOp = 0 };
    pEOS_LobbySearch_SetParameter(g_search, &pOpts1);

    if (!mode_list && strcmp(join_code, "--first") != 0) {
        EOS_Lobby_AttributeData jcAttr = {
            .ApiVersion = 1, .Key = "_LOBBY_JOIN_CODE_", .Value.AsUtf8 = join_code, .ValueType = 3
        };
        EOS_LobbySearch_SetParameterOptions pOpts2 = { .ApiVersion = 1, .Parameter = &jcAttr, .ComparisonOp = 0 };
        pEOS_LobbySearch_SetParameter(g_search, &pOpts2);
    }

    EOS_LobbySearch_FindOptions fOpts = { .ApiVersion = 1, .LocalUserId = g_my_puid };
    pEOS_LobbySearch_Find(g_search, &fOpts, NULL, on_lobby_find);
    for (int i = 0; i < 300 && g_search_done == 0; i++) {
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.05, false);
        pEOS_Platform_Tick(g_plat);
    }

    EOS_LobbySearch_GetSearchResultCountOptions cntOpts = { .ApiVersion = 1 };
    uint32_t count = (g_search_done == 1) ? pEOS_LobbySearch_GetSearchResultCount(g_search, &cntOpts) : 0;

    if (mode_list) {
        printf("\n=== Live Unified PC Play Lobbies (%u found) ===\n", count);
        for (uint32_t i = 0; i < count; i++) {
            EOS_HLobbyDetails d = NULL;
            EOS_LobbySearch_CopySearchResultByIndexOptions cOpts = { .ApiVersion = 1, .LobbyIndex = i };
            if (pEOS_LobbySearch_CopySearchResultByIndex(g_search, &cOpts, &d) != 0 || !d) continue;
            EOS_LobbyDetails_Info* li = NULL;
            EOS_LobbyDetails_CopyInfoOptions iOpts = { .ApiVersion = 1 };
            pEOS_LobbyDetails_CopyInfo(d, &iOpts, &li);
            char name[128] = "?", code[64] = "?", ruleset[64] = "?", started[16] = "?", priv[16] = "?";
            EOS_LobbyDetails_GetAttributeCountOptions acOpts = { .ApiVersion = 1 };
            uint32_t ac = pEOS_LobbyDetails_GetAttributeCount(d, &acOpts);
            for (uint32_t a = 0; a < ac; a++) {
                EOS_Lobby_Attribute* attr = NULL;
                EOS_LobbyDetails_CopyAttributeByIndexOptions aOpts = { .ApiVersion = 1, .AttrIndex = a };
                if (pEOS_LobbyDetails_CopyAttributeByIndex(d, &aOpts, &attr) == 0 && attr && attr->Data && attr->Data->ValueType == 3) {
                    if (strcmp(attr->Data->Key, "_LOBBY_NAME_") == 0) strncpy(name, attr->Data->Value.AsUtf8, sizeof(name)-1);
                    if (strcmp(attr->Data->Key, "_LOBBY_JOIN_CODE_") == 0) strncpy(code, attr->Data->Value.AsUtf8, sizeof(code)-1);
                    if (strcmp(attr->Data->Key, "RULESET") == 0) strncpy(ruleset, attr->Data->Value.AsUtf8, sizeof(ruleset)-1);
                    if (strcmp(attr->Data->Key, "GAMESTARTED") == 0) strncpy(started, attr->Data->Value.AsUtf8, sizeof(started)-1);
                    if (strcmp(attr->Data->Key, "_LOBBY_PRIVATE_") == 0) strncpy(priv, attr->Data->Value.AsUtf8, sizeof(priv)-1);
                }
                if (attr) pEOS_Lobby_Attribute_Release(attr);
            }
            printf("  [%2u] code=%-10s players=%u/%u started=%s priv=%-5s ruleset=%-20s name=\"%s\"\n",
                   i, code, li ? (li->MaxMembers - li->AvailableSlots) : 0, li ? li->MaxMembers : 0,
                   started, priv, ruleset, name);
            if (li) pEOS_LobbyDetails_Info_Release(li);
            pEOS_LobbyDetails_Release(d);
        }
        pEOS_LobbySearch_Release(g_search);
        pEOS_Platform_Release(g_plat);
        pEOS_Shutdown();
        return 0;
    }

    if (count == 0) {
        fprintf(stderr, "No Unified PC Play lobby found for Join Code \"%s\"!\n", join_code);
        return 1;
    }

    EOS_LobbySearch_CopySearchResultByIndexOptions cOpts = { .ApiVersion = 1, .LobbyIndex = 0 };
    if (pEOS_LobbySearch_CopySearchResultByIndex(g_search, &cOpts, &g_target_details) != 0 || !g_target_details) {
        fprintf(stderr, "Failed to copy LobbyDetails\n");
        return 1;
    }

    EOS_LobbyDetails_Info* linfo = NULL;
    EOS_LobbyDetails_CopyInfoOptions iOpts = { .ApiVersion = 1 };
    pEOS_LobbyDetails_CopyInfo(g_target_details, &iOpts, &linfo);
    strncpy(g_lobby_id, linfo->LobbyId, sizeof(g_lobby_id) - 1);
    g_room_id = (uint64_t)crc32_fxs(g_lobby_id);
    g_host_puid = linfo->LobbyOwnerUserId;
    int32_t hlen = sizeof(g_host_puid_str);
    pEOS_ProductUserId_ToString(g_host_puid, g_host_puid_str, &hlen);
    g_max_players = linfo->MaxMembers;
    g_cur_players = linfo->MaxMembers - linfo->AvailableSlots;
    printf("[EOS] Target lobby: id=%s roomID=%llu (0x%llx) host=%s slots=%u/%u\n",
           g_lobby_id, (unsigned long long)g_room_id, (unsigned long long)g_room_id, g_host_puid_str, g_cur_players, g_max_players);
    pEOS_LobbyDetails_Info_Release(linfo);

    build_lan_reply_chunks(g_target_details);

    // Join EOS Lobby!
    EOS_Lobby_JoinLobbyOptions jOpts = {
        .ApiVersion = 2,
        .LobbyDetailsHandle = g_target_details,
        .LocalUserId = g_my_puid,
        .bPresenceEnabled = 1,
    };
    pEOS_Lobby_JoinLobby(g_lobby, &jOpts, NULL, on_lobby_join);
    for (int i = 0; i < 300 && g_join_done == 0; i++) {
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.05, false);
        pEOS_Platform_Tick(g_plat);
    }
    if (g_join_done != 1) {
        fprintf(stderr, "Failed to join EOS lobby!\n");
        return 1;
    }

    // Subscribe to EOS P2P notifications
    EOS_P2P_SocketId dataSock = { .ApiVersion = 1 };
    strncpy(dataSock.SocketName, "DATA", sizeof(dataSock.SocketName) - 1);
    EOS_P2P_AddNotifyPeerConnectionRequestOptions reqOpts = { .ApiVersion = 1, .LocalUserId = g_my_puid, .SocketId = &dataSock };
    pEOS_P2P_AddNotifyPeerConnectionRequest(g_p2p, &reqOpts, NULL, on_p2p_conn_req);
    EOS_P2P_AddNotifyPeerConnectionClosedOptions clsOpts = { .ApiVersion = 1, .LocalUserId = g_my_puid, .SocketId = &dataSock };
    pEOS_P2P_AddNotifyPeerConnectionClosed(g_p2p, &clsOpts, NULL, on_p2p_conn_closed);

    // Start FLANLobby UDP responder on port 62900
    int udp_fd = socket(AF_INET, SOCK_DGRAM, 0);
    int yes = 1;
    setsockopt(udp_fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
    setsockopt(udp_fd, SOL_SOCKET, SO_REUSEPORT, &yes, sizeof(yes));
    fcntl(udp_fd, F_SETFL, O_NONBLOCK);
    struct sockaddr_in uaddr = {0};
    uaddr.sin_family = AF_INET;
    uaddr.sin_port = htons(LAN_DISCOVERY_PORT);
    uaddr.sin_addr.s_addr = INADDR_ANY;
    if (bind(udp_fd, (struct sockaddr*)&uaddr, sizeof(uaddr)) < 0) {
        perror("bind UDP 62900");
        return 1;
    }

    // Reply socket bound to 127.0.0.2 so Civ VI sees ServerAddress=127.0.0.2:62056
    // (avoiding port 62056 collision with Civ VI's own 0.0.0.0:62056 ENet host!)
    int udp_reply_fd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in raddr = {0};
    raddr.sin_family = AF_INET;
    raddr.sin_port = 0;
    raddr.sin_addr.s_addr = inet_addr(BRIDGE_LOOPBACK_IP);
    if (bind(udp_reply_fd, (struct sockaddr*)&raddr, sizeof(raddr)) < 0) {
        fprintf(stderr, "bind UDP reply on %s failed (%s)!\n"
                        "Run ./setup-loopback.sh (or: sudo ifconfig lo0 alias %s up)\n",
                BRIDGE_LOOPBACK_IP, strerror(errno), BRIDGE_LOOPBACK_IP);
        return 1;
    }

    // Initialize ENet & register slot 0 for the EOS host (DO NOT bind 62056 yet!
    // Mac Civ VI binds 0.0.0.0:62056 WITHOUT SO_REUSEADDR when clicking Join, so we
    // watch Civ6_Exe_Child via libproc and bind 127.0.0.2:62056 right after Civ VI does!)
    if (enet_initialize() != 0) { fprintf(stderr, "enet_initialize failed\n"); return 1; }
    memset(g_peers, 0, sizeof(g_peers));
    PeerSlot* host_slot = find_or_alloc_peer_by_str(g_host_puid_str);
    host_slot->puid = g_host_puid;
    host_slot->is_host = 1;

    printf("\n================================================================\n");
    printf("  READY! Open Civ VI on Mac -> Multiplayer -> Local Network\n");
    printf("  Game \"%s\" will appear in the list. Click Join!\n", g_game_name);
    printf("  (ENet 127.0.0.2:62056 will auto-bind right after Civ VI binds 62056)\n");
    printf("  Press Ctrl+C to leave the EOS lobby and stop the bridge.\n");
    printf("================================================================\n\n");
    fflush(stdout);

    uint8_t eos_buf[65536];
    double last_fd_check = 0.0;
    while (g_running) {
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.001, false);
        pEOS_Platform_Tick(g_plat);

        // 0) Watch Civ6_Exe_Child's UDP 62056 socket so we bind AFTER Civ VI (and release when it closes)
        double now = now_sec();
        pump_relogin(now);
        if (now - last_fd_check >= (g_civ_has_62056 ? 0.1 : 0.002)) {
            last_fd_check = now;
            int has = civ6_holds_udp_62056();
            if (has && !g_civ_has_62056) {
                g_civ_has_62056 = 1;
                printf("[WATCH] Detected Civ6_Exe_Child bound UDP 62056 -> binding bridge ENet hosts now!\n");
                for (int i = 0; i < MAX_PEERS; i++) {
                    if (g_peers[i].used) ensure_peer_enet_host(&g_peers[i]);
                }
            } else if (!has && g_civ_has_62056) {
                g_civ_has_62056 = 0;
                destroy_all_enet_hosts();
            }
        }

        // 1) Handle FLANLobby UDP discovery queries
        for (int qiter = 0; qiter < 32; qiter++) {
            uint8_t qbuf[64];
            struct sockaddr_in from; socklen_t flen = sizeof(from);
            ssize_t n = recvfrom(udp_fd, qbuf, sizeof(qbuf), 0, (struct sockaddr*)&from, &flen);
            if (n <= 0) break;
            if (n >= 4) {
                uint32_t magic = 0; memcpy(&magic, qbuf, 4);
                if (magic == LAN_QUERY_MAGIC) {
                    struct sockaddr_in dst = from;
                    dst.sin_addr.s_addr = inet_addr("127.0.0.1");
                    printf("[LAN] Discovery query (%zd bytes) from %s:%u -> replying from %s to 127.0.0.1:%u (%u chunks)\n",
                           n, inet_ntoa(from.sin_addr), ntohs(from.sin_port), BRIDGE_LOOPBACK_IP, ntohs(dst.sin_port), g_lan_num_chunks);
                    for (uint32_t c = 0; c < g_lan_num_chunks; c++) {
                        sendto(udp_reply_fd, &g_lan_chunks[c], sizeof(LANReplyPacket), 0, (struct sockaddr*)&dst, sizeof(dst));
                    }
                } else {
                    printf("[LAN] Unexpected UDP packet on %d (%zd bytes, magic=0x%08x) from %s:%u\n",
                           LAN_DISCOVERY_PORT, n, magic, inet_ntoa(from.sin_addr), ntohs(from.sin_port));
                }
            }
        }

        // 2) Handle Firaxis ENet events from Mac Civ VI across all active peer slots
        for (int si = 0; si < MAX_PEERS; si++) {
            PeerSlot* slot = &g_peers[si];
            if (!slot->enet_host) continue;
            ENetEvent ev;
            while (enet_host_service(slot->enet_host, &ev, 0) > 0) {
                if (ev.type == ENET_EVENT_TYPE_CONNECT) {
                    slot->mac_peer = ev.peer;
                    size_t clen = ev.packet ? ev.packet->dataLength : 0;
                    printf("[ENet:%s] Mac Civ VI connected from %x:%u! connectPacket=%zu bytes (is_host=%d)\n",
                           slot->local_ip, ev.peer->address.host, ev.peer->address.port, clen, slot->is_host);
                    if (g_verbose && ev.packet && clen > 0) {
                        dump_hex("[ENet] connectPacket", ev.packet->data, clen);
                    }
                    // Host connect sends 68B FNetPlayerID ("<PlayerName>@<SteamID>") + extraData,
                    // and EOS Host expects: 'F' + "NNOCeriF" + uint64 roomID + connectData.
                    // Non-host peer connect sends 4B sessionKey, and EOS Peer expects EXACTLY 4 bytes
                    // after "NNOCeriF" (NO roomID!): 'F' + "NNOCeriF" + 4B sessionKey.
                    size_t payloadLen = clen;
                    size_t headerExtra = slot->is_host ? 8 : 0;
                    size_t total = 1 + 8 + headerExtra + payloadLen;
                    uint8_t* cbuf = calloc(1, total);
                    uint8_t* p = cbuf;
                    *p++ = 'F';
                    memcpy(p, "NNOCeriF", 8); p += 8;
                    if (slot->is_host) { memcpy(p, &g_room_id, 8); p += 8; }
                    if (payloadLen > 0) { memcpy(p, ev.packet->data, payloadLen); p += payloadLen; }
                    // Proactively accept P2P with this peer right before sending NNOCeriF
                    EOS_P2P_SocketId aSock = { .ApiVersion = 1 };
                    strncpy(aSock.SocketName, "DATA", sizeof(aSock.SocketName) - 1);
                    EOS_P2P_AcceptConnectionOptions aOpts2 = {
                        .ApiVersion = 1, .LocalUserId = g_my_puid, .RemoteUserId = slot->puid, .SocketId = &aSock
                    };
                    pEOS_P2P_AcceptConnection(g_p2p, &aOpts2);
                    printf("[EOS P2P:%s] Sending NNOCeriF to %s (is_host=%d, roomID=%llu, payload=%zu bytes, total=%zu)\n",
                           slot->local_ip, slot->puid_str, slot->is_host,
                           slot->is_host ? (unsigned long long)g_room_id : 0ULL, payloadLen, total);
                    EOS_EResult r = eos_send_raw(slot->puid, cbuf, (uint32_t)total);
                    printf("[EOS P2P:%s] NNOCeriF send result: %s\n", slot->local_ip, pEOS_EResult_ToString(r));
                    free(cbuf);
                    slot->eos_connecting = 1;
                    slot->last_ping_time = now_sec();
                    if (ev.packet) enet_packet_destroy(ev.packet);
                } else if (ev.type == ENET_EVENT_TYPE_RECEIVE) {
                    if (slot->eos_connected) {
                        forward_mac_to_eos(slot, ev.packet->data, ev.packet->dataLength);
                    } else {
                        printf("[ENet:%s] Queuing Mac->EOS packet (%zu bytes) until YLPReriF\n",
                               slot->local_ip, ev.packet->dataLength);
                        queue_mac_pkt(slot, ev.packet->data, ev.packet->dataLength);
                    }
                    enet_packet_destroy(ev.packet);
                } else if (ev.type == ENET_EVENT_TYPE_DISCONNECT) {
                    printf("[ENet:%s] Mac Civ VI disconnected!\n", slot->local_ip);
                    slot->mac_peer = NULL;
                    clear_peer_queue(slot);
                    if (slot->eos_connected || slot->eos_connecting) {
                        EOS_P2P_SocketId sock = { .ApiVersion = 1 };
                        strncpy(sock.SocketName, "DATA", sizeof(sock.SocketName) - 1);
                        EOS_P2P_CloseConnectionOptions cOpts = {
                            .ApiVersion = 1, .LocalUserId = g_my_puid, .RemoteUserId = slot->puid, .SocketId = &sock
                        };
                        pEOS_P2P_CloseConnection(g_p2p, &cOpts);
                        slot->eos_connected = 0;
                        slot->eos_connecting = 0;
                    }
                }
            }
        }

        // 3) Poll EOS P2P incoming packets (routed per sender PUID)
        for (int iter = 0; g_auth_ok && iter < 64; iter++) {
            uint32_t nextSize = 0;
            EOS_P2P_GetNextReceivedPacketSizeOptions szOpts = { .ApiVersion = 2, .LocalUserId = g_my_puid };
            EOS_EResult szr = pEOS_P2P_GetNextReceivedPacketSize(g_p2p, &szOpts, &nextSize);
            if (szr == EOS_RESULT_INVALID_AUTH) {
                g_auth_ok = 0;
                request_relogin("EOS session invalid (EOS_InvalidAuth)");
                break;
            }
            if (szr != 0 || nextSize == 0) break;
            EOS_P2P_ReceivePacketOptions rOpts = {
                .ApiVersion = 2, .LocalUserId = g_my_puid, .MaxDataSizeBytes = sizeof(eos_buf)
            };
            EOS_ProductUserId sender = NULL;
            EOS_P2P_SocketId rSock = {0};
            uint8_t rChan = 0;
            uint32_t rBytes = 0;
            if (pEOS_P2P_ReceivePacket(g_p2p, &rOpts, &sender, &rSock, &rChan, eos_buf, &rBytes) != 0 || rBytes == 0) break;

            if (eos_buf[0] == 'S' && rBytes >= 2) {
                if (eos_buf[1] == 'P') {
                    uint8_t pong[2] = {'S', 'p'};
                    eos_send_raw(sender, pong, 2);
                }
                continue;
            }
            PeerSlot* slot = find_peer_by_puid(sender);
            if (!slot) continue;
            if (eos_buf[0] == 'F' && rBytes >= 1) {
                const uint8_t* fw = eos_buf + 1;
                size_t fwLen = rBytes - 1;
                if (!slot->eos_connected && fwLen >= 8 && memcmp(fw, "YLPReriF", 8) == 0) {
                    printf("[EOS P2P:%s] *** RECEIVED YLPReriF FROM %s! (%zu extra bytes) ***\n",
                           slot->local_ip, slot->puid_str, fwLen - 8);
                    if (fwLen > 8) dump_hex("[EOS P2P] YLPReriF extra", fw + 8, fwLen - 8);
                    slot->eos_connected = 1;
                    slot->eos_connecting = 0;
                    // Flush queued Mac -> EOS packets for this peer
                    while (slot->q_head) {
                        QueuedPkt* q = slot->q_head; slot->q_head = q->next;
                        forward_mac_to_eos(slot, q->data, q->len);
                        free(q->data); free(q);
                    }
                    slot->q_tail = NULL;
                } else if (fwLen >= 8 && memcmp(fw, "SUFReriF", 8) == 0) {
                    printf("[EOS P2P:%s] *** CONNECTION REFUSED (SUFReriF) BY %s! (%zu extra bytes) ***\n",
                           slot->local_ip, slot->puid_str, fwLen - 8);
                    if (fwLen > 8) dump_hex("[EOS P2P] SUFReriF extra", fw + 8, fwLen - 8);
                    slot->eos_connected = 0;
                    slot->eos_connecting = 0;
                    clear_peer_queue(slot);
                    if (slot->mac_peer) {
                        enet_peer_disconnect(slot->mac_peer, 0);
                        if (slot->enet_host) enet_host_flush(slot->enet_host);
                    }
                } else if (fwLen >= 8 && memcmp(fw, "\xb7\x3a\x13\xb9" "eriF", 8) == 0) {
                    printf("[EOS P2P:%s] *** HOST SENT DISCONNECT (0x46697265B9133AB7) FROM %s! ***\n",
                           slot->local_ip, slot->puid_str);
                    slot->eos_connected = 0;
                    slot->eos_connecting = 0;
                    clear_peer_queue(slot);
                    if (slot->mac_peer) {
                        enet_peer_disconnect(slot->mac_peer, 0);
                        if (slot->enet_host) enet_host_flush(slot->enet_host);
                    }
                } else if (slot->eos_connected) {
                    forward_eos_to_mac(slot, fw, fwLen);
                } else {
                    printf("[EOS P2P:%s] Received unexpected pre-connect 'F' packet (%zu bytes) from %s\n",
                           slot->local_ip, fwLen, slot->puid_str);
                    dump_hex("[EOS P2P] pre-connect", fw, fwLen);
                }
            }
        }

        // 4) Periodic EOS transport keepalive ping ('S','P') every 2s per active peer
        for (int si = 0; si < MAX_PEERS; si++) {
            PeerSlot* slot = &g_peers[si];
            if (g_auth_ok && slot->used && (slot->eos_connected || slot->eos_connecting) && now - slot->last_ping_time >= 2.0) {
                uint8_t ping[2] = {'S', 'P'};
                eos_send_raw(slot->puid, ping, 2);
                slot->last_ping_time = now;
            }
        }
        fflush(stdout);
    }

    printf("\n[BRIDGE] Shutting down and leaving EOS lobby...\n");
    destroy_all_enet_hosts();
    close(udp_reply_fd);
    close(udp_fd);
    EOS_Lobby_LeaveLobbyOptions lOpts = { .ApiVersion = 1, .LocalUserId = g_my_puid, .LobbyId = g_lobby_id };
    pEOS_Lobby_LeaveLobby(g_lobby, &lOpts, NULL, on_lobby_leave);
    for (int i = 0; i < 60 && !g_leave_done; i++) {
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.05, false);
        pEOS_Platform_Tick(g_plat);
    }
    pEOS_LobbyDetails_Release(g_target_details);
    pEOS_LobbySearch_Release(g_search);
    pEOS_Platform_Release(g_plat);
    pEOS_Shutdown();
    return 0;
}
