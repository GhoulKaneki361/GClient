/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you are missing that file, acquire a complete release at teeworlds.com.                */
#ifndef GAME_VERSION_H
#define GAME_VERSION_H

// ddnet
#define GAME_NAME "DDNet"
#define DDNET_VERSION_NUMBER 20030
extern const char *GIT_SHORTREV_HASH;
#ifndef GAME_RELEASE_VERSION_INTERNAL
#define GAME_RELEASE_VERSION_INTERNAL 20.3
#endif
#define GAME_RELEASE_VERSION STRINGIFY(GAME_RELEASE_VERSION_INTERNAL)

// teeworlds
#define CLIENT_VERSION7 0x0705
// For compatibility with DDNet client 15.8 and older we need to include the prefix `0.6` in the version string
// because this was used for a "Compatible version" filter in the server browser.
#define GAME_VERSION "0.6, " GAME_RELEASE_VERSION
#define GAME_NETVERSION "0.6 626fce9a778df4d4"
#define GAME_NETVERSION7 "0.7 802f1be60a05665f"

// Hello, Spoofer.
#define TCLIENT_BUILD_DATE "10.9.0 built on Sep 10 2026, 17:58:24"
#define RCLIENT_BUILD_DATE "RClient 4.2.0 built on Nov  9 2026, 17:08:06"
#define CACTUS_BUILD_DATE "Cactus 1.16.1 (built on Dec  9 2026, 19:01:35)"
#define BCLIENT_BUILD_DATE "3.1.1 stable-beta built on Nov 10 2026, 10:07:09"
#define STA_BUILD_DATA "StA 0.0.1 (Teeworlds 0.6.4, 17.4.2, DDNet 0.6.4, 17.4.2, built on Mar  3 2024, 22:31:08)"
#define ENTITY_BUILD_DATA "entityclient.net v3.3 built on Nov 22 2026, 19:32:03"

#define BCLIENT_EXE_SIZE 26206720

#define TCLIENT_DDNET_STR "TClient 10.9.0 (3666e31d272a19a2c905c7c9387997d3)"
#define CACTUS_DDNET_STR "Cactus 1.16.1 (ec605f0bbb6ae49a)"
#define RCLIENT_DDNET_STR "RClient 4.2.0 (10f5b2e1525210dba02f7ee72de7388e)"
#define BCLIENT_DDNET_STR "BestClient 3.1.1 stable-beta (cf192e3fb8590dbe2e4f66a191aa6616)"
#define CHILLERBOT_DDNET_STR "DDNet 19.2 (569d454803266ea3)"
#define FEXCLIENT_DDNET_STR "FeX 6.1.19.3 (13d551bb30b4195a)"
#define ENTITY_DDNET_STR "E-Client v3.3 (747c2eb1e282b43abe281d25b78605b5)"
#define STA_DDNET_STR "DDNet 17.4.2 (aa1ee6709d931d77)"

#endif
