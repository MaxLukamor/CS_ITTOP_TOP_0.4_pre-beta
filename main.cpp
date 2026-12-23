#define _WINSOCK_DEPRECATED_NO_WARNINGS
#include <winsock2.h>
#include <iphlpapi.h>
#include <windows.h>
#include <vector>
#include <string>
#include <thread>
#include <mutex>
#include <map>
#include <cmath>
#include <cstring>

#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "iphlpapi.lib")

using namespace std;

const int PORT_UDP = 54000;
const char* BROADCAST_IP = "255.255.255.255";
const int KARTA_SHIRINA = 48;
const int KARTA_VYSOTA = 32;

string karta[KARTA_VYSOTA] = {
    "################################################",
    "#..............................................#",
    "#..............................................#",
    "#........########..............########........#",
    "#........#............................#........#",
    "#........#............................#........#",
    "#..............................................#",
    "#................####......####................#",
    "#................####......####................#",
    "#..............................................#",
    "#....######..........................######....#",
    "#....#....................................#....#",
    "#..............................................#",
    "#....................######....................#",
    "#....................#....#....................#",
    "#.........####....................####.........#",
    "#.........####....................####.........#",
    "#....................#....#....................#",
    "#....................######....................#",
    "#..............................................#",
    "#....#....................................#....#",
    "#....######..........................######....#",
    "#..............................................#",
    "#................####......####................#",
    "#................####......####................#",
    "#..............................................#",
    "#........#............................#........#",
    "#........#............................#........#",
    "#........########..............########........#",
    "#..............................................#",
    "#..............................................#",
    "################################################"
};

struct Igrok {
    int id;
    string nik;
    float x, y, z, ugol;
    int zdorovie, ubivstva, uroven, godMode;
    DWORD posledniyOtklik;
    sockaddr_in adres;
};

struct Paket {
    int tip;
    int id;
    char nik[32];
    float x, y, z, ugol;
    int zdorovie, ubivstva, uroven, celId;
};

#pragma pack(push, 1)
struct RayHit {
    float dist;
    int side;
    int corner;
    float texU;
};

struct EnemyData {
    int id;
    char nik[32];
    float x, y, z;
    int hp;
    int kills;
    int level;
    int godMode;
};

struct GameState {
    float myX, myY, myZ, myAngle;
    int myId;
    int hp, maxHp;
    int armor, maxArmor;
    int level, xp, nextLevelXp;
    int godMode;
    int weaponId;
    int ammo, maxAmmo, kills, online;
    int reloading;
    int shootTimer;
    int redScreenTimer;
    int medkitActive;
    float medkitX, medkitY;
    int akActive;
    float akX, akY;
    int hasTempAK;
    char eventMsg[128];
    char bannerMsg[128];
    int bannerType;
};
#pragma pack(pop)

int moyId;
string moyNik = "Player";
string pryamoyIp = "";
float moyaX = 2.5f, moyaY = 2.5f, moyaZ = 0.0f, skorostZ = 0.0f, moyUgol = 0.0f;
int moeZdorovie = 100, moiUbivstva = 0;

int moyOpyt = 0;
int moyUroven = 1;
int moyaBronya = 0;
int maxBronya = 0;
int rezhimBoga = 0;
int tekusheeOruzhie = 1;
int patrony = 7;
int maxPatrony = 7;
int tekushiyUron = 34;
DWORD tekushiyCooldown = 350;

bool estTempKalash = false;
DWORD vremyaPolucheniyaAK = 0;
const DWORD VREMYA_DEYSTVIYA_AK = 60000;

bool perezaryadka = false;
DWORD nachaloPerezaryadki = 0;
const DWORD VREMYA_PEREZARYADKI = 1500;

int taimerVystrela = 0;
DWORD posledniyVystrel = 0;
int taimerKrasnogoEkrana = 0;

bool aptechkaAktivna = false;
float aptechkaX = 0.0f, aptechkaY = 0.0f;
int tekushiyMedId = 0;
int posledniyVzyatiyMedId = 0;
DWORD vremyaPodboraMed = 0;
DWORD posledniySpawnAptechki = 0;
DWORD zaderzhkaAptechki = 45000;

bool akAktivno = false;
float akX = 0.0f, akY = 0.0f;
int tekushiyAkId = 0;
int posledniyVzyatiyAkId = 0;
DWORD vremyaPodboraAk = 0;
DWORD posledniySpawnAK = 0;
DWORD zaderzhkaAK = 60000;

string soobshenieSobytiya = "Searching players...";
string bannerCentr = "";
DWORD vremyaBannera = 0;
int tipBannera = 0;

map<int, Igrok> drugieIgroki;
vector<sockaddr_in> izvestnyeUzly;
mutex blokirovka;
bool igraIdet = false;
SOCKET udpSoket = INVALID_SOCKET;
thread tPriem, tMayak;

void pokazatBanner(string tekst, int tip) {
    bannerCentr = tekst;
    tipBannera = tip;
    vremyaBannera = GetTickCount();
}

int getNextLevelXp(int lvl) {
    if (lvl == 1) return 10;
    if (lvl == 2) return 25;
    if (lvl == 3) return 50;
    if (lvl == 4) return 100;
    if (lvl == 5) return 200;
    if (lvl == 6) return 300;
    return 300;
}

int getMinXpForLevel(int lvl) {
    if (lvl <= 1) return 0;
    if (lvl == 2) return 10;
    if (lvl == 3) return 25;
    if (lvl == 4) return 50;
    if (lvl == 5) return 100;
    if (lvl == 6) return 200;
    return 300;
}

void primenitParametryUrovnya(bool refillAll) {
    if (moyOpyt >= 300) moyUroven = 7;
    else if (moyOpyt >= 200) moyUroven = 6;
    else if (moyOpyt >= 100) moyUroven = 5;
    else if (moyOpyt >= 50) moyUroven = 4;
    else if (moyOpyt >= 25) moyUroven = 3;
    else if (moyOpyt >= 10) moyUroven = 2;
    else moyUroven = 1;

    switch (moyUroven) {
    case 1: maxBronya = 0;   break;
    case 2: maxBronya = 20;  break;
    case 3: maxBronya = 40;  break;
    case 4: maxBronya = 70;  break;
    case 5: maxBronya = 100; break;
    case 6: maxBronya = 150; break;
    case 7: maxBronya = 200; break;
    }

    if (refillAll) {
        moyaBronya = maxBronya;
    }

    int effWeapon = (estTempKalash && moyUroven < 5) ? 5 : moyUroven;
    tekusheeOruzhie = effWeapon;

    switch (effWeapon) {
    case 1: maxPatrony = 7;   tekushiyCooldown = 350; tekushiyUron = 34; break;
    case 2: maxPatrony = 18;  tekushiyCooldown = 220; tekushiyUron = 34; break;
    case 3: maxPatrony = 25;  tekushiyCooldown = 150; tekushiyUron = 34; break;
    case 4: maxPatrony = 30;  tekushiyCooldown = 130; tekushiyUron = 36; break;
    case 5: maxPatrony = 30;  tekushiyCooldown = 115; tekushiyUron = 40; break;
    case 6: maxPatrony = 45;  tekushiyCooldown = 100; tekushiyUron = 42; break;
    case 7: maxPatrony = 100; tekushiyCooldown = 85;  tekushiyUron = 45; break;
    }

    if (refillAll || patrony > maxPatrony) {
        patrony = maxPatrony;
    }
}

void sluchayniySpawn() {
    float tochki[6][2] = {
        {2.5f, 2.5f}, {45.5f, 29.5f}, {45.5f, 2.5f},
        {2.5f, 29.5f}, {23.5f, 2.5f}, {23.5f, 29.5f}
    };
    int luchshaya = rand() % 6;
    float maxDist = -1.0f;

    if (!drugieIgroki.empty()) {
        for (int i = 0; i < 6; i++) {
            float minDist = 9999.0f;
            for (auto& kv : drugieIgroki) {
                float d = hypot(kv.second.x - tochki[i][0], kv.second.y - tochki[i][1]);
                if (d < minDist) minDist = d;
            }
            if (minDist > maxDist) {
                maxDist = minDist;
                luchshaya = i;
            }
        }
    }
    moyaX = tochki[luchshaya][0];
    moyaY = tochki[luchshaya][1];
    moyaZ = 0.0f;
    skorostZ = 0.0f;
    moyUgol = atan2(16.0f - moyaY, 24.0f - moyaX);
}

void nachatPerezaryadku() {
    if (!perezaryadka && patrony < maxPatrony) {
        perezaryadka = true;
        nachaloPerezaryadki = GetTickCount();
        soobshenieSobytiya = "Reloading...";
    }
}

void dobavitUzel(sockaddr_in adr) {
    for (auto& u : izvestnyeUzly) {
        if (u.sin_addr.s_addr == adr.sin_addr.s_addr && u.sin_port == adr.sin_port) return;
    }
    izvestnyeUzly.push_back(adr);
}

void otpravitVsem(Paket& pkt) {
    sockaddr_in br{};
    br.sin_family = AF_INET;
    br.sin_port = htons(PORT_UDP);
    br.sin_addr.s_addr = inet_addr(BROADCAST_IP);
    sendto(udpSoket, (char*)&pkt, sizeof(Paket), 0, (sockaddr*)&br, sizeof(br));

    ULONG outBufLen = 15000;
    PIP_ADAPTER_INFO pAddresses = (IP_ADAPTER_INFO*)malloc(outBufLen);
    if (pAddresses && GetAdaptersInfo(pAddresses, &outBufLen) == NO_ERROR) {
        for (PIP_ADAPTER_INFO pCurr = pAddresses; pCurr != NULL; pCurr = pCurr->Next) {
            for (PIP_ADDR_STRING pIp = &pCurr->IpAddressList; pIp != NULL; pIp = pIp->Next) {
                unsigned long ip = inet_addr(pIp->IpAddress.String);
                unsigned long mask = inet_addr(pIp->IpMask.String);
                if (ip != 0 && ip != INADDR_NONE && mask != 0 && mask != INADDR_NONE) {
                    sockaddr_in subBr{};
                    subBr.sin_family = AF_INET;
                    subBr.sin_port = htons(PORT_UDP);
                    subBr.sin_addr.s_addr = (ip & mask) | (~mask);
                    sendto(udpSoket, (char*)&pkt, sizeof(Paket), 0, (sockaddr*)&subBr, sizeof(subBr));
                }
            }
        }
    }
    if (pAddresses) free(pAddresses);

    if (!pryamoyIp.empty()) {
        sockaddr_in dir{};
        dir.sin_family = AF_INET;
        dir.sin_port = htons(PORT_UDP);
        dir.sin_addr.s_addr = inet_addr(pryamoyIp.c_str());
        if (dir.sin_addr.s_addr != INADDR_NONE) {
            sendto(udpSoket, (char*)&pkt, sizeof(Paket), 0, (sockaddr*)&dir, sizeof(dir));
        }
    }

    for (auto& u : izvestnyeUzly) {
        sendto(udpSoket, (char*)&pkt, sizeof(Paket), 0, (sockaddr*)&u, sizeof(sockaddr_in));
    }
}

bool mozhnoIdti(float x, float y) {
    float o = 0.2f;
    if (x - o < 1.0f || x + o >= KARTA_SHIRINA - 1.0f) return false;
    if (y - o < 1.0f || y + o >= KARTA_VYSOTA - 1.0f) return false;
    if (karta[(int)(y - o)][(int)(x - o)] == '#') return false;
    if (karta[(int)(y - o)][(int)(x + o)] == '#') return false;
    if (karta[(int)(y + o)][(int)(x - o)] == '#') return false;
    if (karta[(int)(y + o)][(int)(x + o)] == '#') return false;
    return true;
}
void potokPriema() {
    Paket pkt;
    sockaddr_in otKogo;
    int sz = sizeof(otKogo);

    while (igraIdet) {
        int bayt = recvfrom(udpSoket, (char*)&pkt, sizeof(Paket), 0, (sockaddr*)&otKogo, &sz);
        if (!igraIdet) break;
        if (bayt == sizeof(Paket)) {
            if (pkt.id == moyId) continue;

            lock_guard<mutex> z(blokirovka);
            dobavitUzel(otKogo);

            if (pkt.tip == 1) {
                if (drugieIgroki.find(pkt.id) == drugieIgroki.end()) {
                    soobshenieSobytiya = "Connected: " + string(pkt.nik);
                }
                int lvl = (pkt.uroven >= 1 && pkt.uroven <= 7) ? pkt.uroven : 1;
                int god = (pkt.celId != 0) ? 1 : 0;
                Igrok ig{ pkt.id, pkt.nik, pkt.x, pkt.y, pkt.z, pkt.ugol, pkt.zdorovie, pkt.ubivstva, lvl, god, GetTickCount(), otKogo };
                drugieIgroki[ig.id] = ig;
            }
            else if (pkt.tip == 2 && pkt.celId == moyId) {
                if (rezhimBoga) {
                    soobshenieSobytiya = "Blocked hit from " + string(pkt.nik) + " (GOD MODE)!";
                    continue;
                }
                int dmg = (pkt.zdorovie > 0) ? pkt.zdorovie : 34;
                if (moyaBronya > 0) {
                    int armorDmg = max(1, dmg / 2);
                    if (moyaBronya >= armorDmg) {
                        moyaBronya -= armorDmg;
                        dmg = 0;
                    }
                    else {
                        int absorbed = moyaBronya * 2;
                        moyaBronya = 0;
                        dmg = max(0, dmg - absorbed);
                    }
                }
                moeZdorovie -= dmg;
                taimerKrasnogoEkrana = 5;
                soobshenieSobytiya = "Hit by " + string(pkt.nik) + "!";

                if (moeZdorovie <= 0) {
                    moeZdorovie = 100;
                    estTempKalash = false;
                    perezaryadka = false;
                    primenitParametryUrovnya(true);
                    sluchayniySpawn();
                    taimerKrasnogoEkrana = 15;

                    string msg = "KILLED BY " + string(pkt.nik);
                    soobshenieSobytiya = msg;
                    pokazatBanner(msg, 2);

                    Paket pktSmert{ 3, moyId, "", 0, 0, 0, 0, 0, 0, moyUroven, pkt.id };
                    strncpy_s(pktSmert.nik, moyNik.c_str(), 31);
                    sendto(udpSoket, (char*)&pktSmert, sizeof(Paket), 0, (sockaddr*)&otKogo, sizeof(otKogo));
                }
            }
            else if (pkt.tip == 3 && pkt.celId == moyId) {
                moiUbivstva++;
                moyOpyt += 2;
                int staryUroven = moyUroven;
                primenitParametryUrovnya(false);

                if (moyUroven > staryUroven) {
                    moyaBronya = maxBronya;
                    patrony = maxPatrony;
                    perezaryadka = false;
                    string lvlMsg = "LEVEL UP! LVL " + to_string(moyUroven) + " (+2 XP)";
                    soobshenieSobytiya = lvlMsg;
                    pokazatBanner("LEVEL UP! LVL " + to_string(moyUroven), 1);
                }
                else {
                    string msg = "YOU KILLED " + string(pkt.nik) + " (+2 XP)";
                    soobshenieSobytiya = msg;
                    pokazatBanner("YOU KILLED " + string(pkt.nik), 1);
                }
            }
            else if (pkt.tip == 4) {
                int mId = pkt.uroven;
                if (!aptechkaAktivna && mId > posledniyVzyatiyMedId) {
                    aptechkaAktivna = true;
                    tekushiyMedId = mId;
                    aptechkaX = pkt.x;
                    aptechkaY = pkt.y;
                    soobshenieSobytiya = "Medkit spawned on the map!";
                }
            }
            else if (pkt.tip == 5) {
                int mId = pkt.uroven;
                if (mId >= tekushiyMedId) {
                    aptechkaAktivna = false;
                    posledniyVzyatiyMedId = max(posledniyVzyatiyMedId, mId);
                    posledniySpawnAptechki = GetTickCount();
                    zaderzhkaAptechki = 30000 + (rand() % 30001);
                    soobshenieSobytiya = string(pkt.nik) + " picked up a Medkit!";
                }
            }
            else if (pkt.tip == 6) {
                int aId = pkt.uroven;
                if (!akAktivno && aId > posledniyVzyatiyAkId) {
                    akAktivno = true;
                    tekushiyAkId = aId;
                    akX = pkt.x;
                    akY = pkt.y;
                    soobshenieSobytiya = "EVENT: AK-47 spawned on the map!";
                    pokazatBanner("AK-47 SPAWNED!", 1);
                }
            }
            else if (pkt.tip == 7) {
                int aId = pkt.uroven;
                if (aId >= tekushiyAkId) {
                    akAktivno = false;
                    posledniyVzyatiyAkId = max(posledniyVzyatiyAkId, aId);
                    posledniySpawnAK = GetTickCount();
                    zaderzhkaAK = 45000 + (rand() % 45001);
                    soobshenieSobytiya = string(pkt.nik) + " picked up AK-47!";
                }
            }
            else if (pkt.tip == 8 && pkt.celId == moyId) {
                if (pkt.zdorovie == 1) {
                    int newLvl = max(1, min(7, pkt.ubivstva));
                    moyOpyt = getMinXpForLevel(newLvl);
                    estTempKalash = false;
                    perezaryadka = false;
                    primenitParametryUrovnya(true);
                    soobshenieSobytiya = "ADMIN set your level to LVL " + to_string(newLvl);
                    pokazatBanner("ADMIN: LVL " + to_string(newLvl), 1);
                }
                else if (pkt.zdorovie == 2) {
                    rezhimBoga = (pkt.ubivstva != 0) ? 1 : 0;
                    if (rezhimBoga) {
                        moeZdorovie = 100;
                        moyaBronya = maxBronya;
                    }
                    soobshenieSobytiya = rezhimBoga ? "ADMIN enabled GOD MODE for you!" : "ADMIN disabled GOD MODE!";
                    pokazatBanner(rezhimBoga ? "GOD MODE: ON" : "GOD MODE: OFF", 1);
                }
            }
        }
    }
}

void potokMayak() {
    while (igraIdet) {
        {
            lock_guard<mutex> z(blokirovka);
            Paket pkt{ 1, moyId, "", moyaX, moyaY, moyaZ, moyUgol, moeZdorovie, moiUbivstva, moyUroven, rezhimBoga };
            strncpy_s(pkt.nik, moyNik.c_str(), 31);
            otpravitVsem(pkt);

            bool yaHost = true;
            for (auto& kv : drugieIgroki) {
                if (kv.first < moyId) yaHost = false;
            }
            DWORD now = GetTickCount();

            if (!drugieIgroki.empty()) {
                if (yaHost && !aptechkaAktivna && (now - posledniySpawnAptechki > zaderzhkaAptechki)) {
                    for (int attempt = 0; attempt < 100; attempt++) {
                        float rx = 1.5f + (float)(rand() % (KARTA_SHIRINA - 3)) + 0.5f;
                        float ry = 1.5f + (float)(rand() % (KARTA_VYSOTA - 3)) + 0.5f;
                        if (mozhnoIdti(rx, ry)) {
                            aptechkaX = rx;
                            aptechkaY = ry;
                            aptechkaAktivna = true;
                            tekushiyMedId = max(tekushiyMedId, posledniyVzyatiyMedId) + 1;
                            zaderzhkaAptechki = 30000 + (rand() % 30001);
                            soobshenieSobytiya = "Medkit spawned on the map!";
                            break;
                        }
                    }
                }
                if (yaHost && aptechkaAktivna) {
                    Paket pMed{ 4, moyId, "", aptechkaX, aptechkaY, 0, 0, 0, 0, tekushiyMedId, 0 };
                    otpravitVsem(pMed);
                }
            }
            else {
                aptechkaAktivna = false;
                posledniySpawnAptechki = now;
            }

            if (drugieIgroki.size() >= 2) {
                if (yaHost && !akAktivno && (now - posledniySpawnAK > zaderzhkaAK)) {
                    for (int attempt = 0; attempt < 100; attempt++) {
                        float rx = 1.5f + (float)(rand() % (KARTA_SHIRINA - 3)) + 0.5f;
                        float ry = 1.5f + (float)(rand() % (KARTA_VYSOTA - 3)) + 0.5f;
                        if (mozhnoIdti(rx, ry) && (!aptechkaAktivna || hypot(rx - aptechkaX, ry - aptechkaY) > 2.0f)) {
                            akX = rx;
                            akY = ry;
                            akAktivno = true;
                            tekushiyAkId = max(tekushiyAkId, posledniyVzyatiyAkId) + 1;
                            zaderzhkaAK = 45000 + (rand() % 45001);
                            soobshenieSobytiya = "EVENT: AK-47 spawned on the map!";
                            pokazatBanner("AK-47 SPAWNED!", 1);
                            break;
                        }
                    }
                }
                if (yaHost && akAktivno) {
                    Paket pAK{ 6, moyId, "", akX, akY, 0, 0, 0, 0, tekushiyAkId, 0 };
                    otpravitVsem(pAK);
                }
            }
            else {
                akAktivno = false;
                posledniySpawnAK = now;
            }
        }
        Sleep(40);
    }
}

extern "C" {
    __declspec(dllexport) void SetDirectIP(const char* ip) {
        lock_guard<mutex> z(blokirovka);
        pryamoyIp = ip ? string(ip) : "";
    }

    __declspec(dllexport) bool InitGame(const char* nickname) {
        srand((unsigned int)time(0));
        moyId = 1000 + rand() % 9000;
        moyNik = nickname;
        moyOpyt = 0;
        rezhimBoga = 0;
        estTempKalash = false;
        tekushiyMedId = 0;
        posledniyVzyatiyMedId = 0;
        vremyaPodboraMed = 0;
        tekushiyAkId = 0;
        posledniyVzyatiyAkId = 0;
        vremyaPodboraAk = 0;
        primenitParametryUrovnya(true);
        sluchayniySpawn();
        DWORD now = GetTickCount();
        posledniySpawnAptechki = now;
        zaderzhkaAptechki = 30000 + (rand() % 30001);
        posledniySpawnAK = now;
        zaderzhkaAK = 45000 + (rand() % 45001);
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return false;
        udpSoket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        if (udpSoket == INVALID_SOCKET) return false;
        char br = 1, reuse = 1;
        setsockopt(udpSoket, SOL_SOCKET, SO_BROADCAST, &br, sizeof(br));
        setsockopt(udpSoket, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
        sockaddr_in adr{};
        adr.sin_family = AF_INET;
        adr.sin_port = htons(PORT_UDP);
        adr.sin_addr.s_addr = INADDR_ANY;
        if (bind(udpSoket, (sockaddr*)&adr, sizeof(adr)) == SOCKET_ERROR) return false;
        igraIdet = true;
        tPriem = thread(potokPriema);
        tMayak = thread(potokMayak);
        return true;
    }
    __declspec(dllexport) void AdminCommand(int targetId, int cmdType, int value) {
        lock_guard z(blokirovka);
        if (targetId == moyId) {
            if (cmdType == 1) {
                int newLvl = max(1, min(7, value));
                moyOpyt = getMinXpForLevel(newLvl);
                estTempKalash = false;
                perezaryadka = false;
                primenitParametryUrovnya(true);
                soobshenieSobytiya = "Admin: Set self level to LVL " + to_string(newLvl);
            }
            else if (cmdType == 2) {
                rezhimBoga = (value != 0) ? 1 : 0;
                if (rezhimBoga) {
                    moeZdorovie = 100;
                    moyaBronya = maxBronya;
                }
                soobshenieSobytiya = rezhimBoga ? "Admin: Self GOD MODE ON" : "Admin: Self GOD MODE OFF";
            }
        }
        else {
            Paket pAdm{ 8, moyId, "", 0, 0, 0, 0, cmdType, value, moyUroven, targetId };
            strncpy_s(pAdm.nik, moyNik.c_str(), 31);
            otpravitVsem(pAdm);
            if (drugieIgroki.find(targetId) != drugieIgroki.end()) {
                if (cmdType == 1) {
                    drugieIgroki[targetId].uroven = value;
                    soobshenieSobytiya = "Admin: Set " + drugieIgroki[targetId].nik + " to LVL " + to_string(value);
                }
                else if (cmdType == 2) {
                    drugieIgroki[targetId].godMode = value;
                    soobshenieSobytiya = "Admin: Toggled GOD MODE for " + drugieIgroki[targetId].nik;
                }
            }
        }
    }
    __declspec(dllexport) void UpdateInput(int forward, int backward, int left, int right, float deltaAngle, int shoot, int reload, int jump) {
        DWORD now = GetTickCount();
        if (estTempKalash && (now - vremyaPolucheniyaAK >= VREMYA_DEYSTVIYA_AK)) {
            estTempKalash = false;
            perezaryadka = false;
            primenitParametryUrovnya(false);
            soobshenieSobytiya = "Event AK-47 expired!";
        }
        if (perezaryadka && now - nachaloPerezaryadki >= VREMYA_PEREZARYADKI) {
            patrony = maxPatrony;
            perezaryadka = false;
            soobshenieSobytiya = "Reload complete!";
        }
        if (jump && moyaZ <= 0.001f) {
            skorostZ = 0.052f;
        }
        if (moyaZ > 0.0f || skorostZ != 0.0f) {
            moyaZ += skorostZ;
            skorostZ -= 0.0032f;
            if (moyaZ <= 0.0f) {
                moyaZ = 0.0f;
                skorostZ = 0.0f;
            }
        }
        moyUgol += deltaAngle;
        float skorost = 0.05f;
        if (forward) {
            float nx = moyaX + cos(moyUgol) * skorost, ny = moyaY + sin(moyUgol) * skorost;
            if (mozhnoIdti(nx, moyaY)) moyaX = nx;
            if (mozhnoIdti(moyaX, ny)) moyaY = ny;
        }
        if (backward) {
            float nx = moyaX - cos(moyUgol) * skorost, ny = moyaY - sin(moyUgol) * skorost;
            if (mozhnoIdti(nx, moyaY)) moyaX = nx;
            if (mozhnoIdti(moyaX, ny)) moyaY = ny;
        }
        if (left) {
            float nx = moyaX + sin(moyUgol) * skorost, ny = moyaY - cos(moyUgol) * skorost;
            if (mozhnoIdti(nx, moyaY)) moyaX = nx;
            if (mozhnoIdti(moyaX, ny)) moyaY = ny;
        }
        if (right) {
            float nx = moyaX - sin(moyUgol) * skorost, ny = moyaY + cos(moyUgol) * skorost;
            if (mozhnoIdti(nx, moyaY)) moyaX = nx;
            if (mozhnoIdti(moyaX, ny)) moyaY = ny;
        }
        {
            lock_guard z(blokirovka);
            if (aptechkaAktivna && !drugieIgroki.empty() && moeZdorovie < 100 && moyaZ < 0.2f) {
                if (hypot(moyaX - aptechkaX, moyaY - aptechkaY) < 0.8f) {
                    moeZdorovie = 100;
                    aptechkaAktivna = false;
                    posledniyVzyatiyMedId = max(posledniyVzyatiyMedId, tekushiyMedId);
                    vremyaPodboraMed = now;
                    posledniySpawnAptechki = now;
                    zaderzhkaAptechki = 30000 + (rand() % 30001);
                    soobshenieSobytiya = "Health restored to 100 HP!";
                }
            }
            if (vremyaPodboraMed > 0 && (now - vremyaPodboraMed < 1500)) {
                Paket pTake{ 5, moyId, "", 0, 0, 0, 0, 0, 0, posledniyVzyatiyMedId, 0 };
                strncpy_s(pTake.nik, moyNik.c_str(), 31);
                otpravitVsem(pTake);
            }
            if (akAktivno && drugieIgroki.size() >= 2 && moyaZ < 0.2f) {
                if (hypot(moyaX - akX, moyaY - akY) < 0.85f) {
                    if (moyUroven < 5) {
                        estTempKalash = true;
                        vremyaPolucheniyaAK = now;
                        primenitParametryUrovnya(false);
                        patrony = 30;
                        perezaryadka = false;
                        soobshenieSobytiya = "You picked up Event AK-47 (60s)!";
                        pokazatBanner("EVENT AK-47 (60s)!", 1);
                    }
                    else {
                        patrony = maxPatrony;
                        perezaryadka = false;
                        soobshenieSobytiya = "Ammo refilled from AK-47 crate!";
                    }
                    akAktivno = false;
                    posledniyVzyatiyAkId = max(posledniyVzyatiyAkId, tekushiyAkId);
                    vremyaPodboraAk = now;
                    posledniySpawnAK = now;
                    zaderzhkaAK = 45000 + (rand() % 45001);
                }
            }
            if (vremyaPodboraAk > 0 && (now - vremyaPodboraAk < 1500)) {
                Paket pTakeAK{ 7, moyId, "", 0, 0, 0, 0, 0, 0, posledniyVzyatiyAkId, 0 };
                strncpy_s(pTakeAK.nik, moyNik.c_str(), 31);
                otpravitVsem(pTakeAK);
            }
        }
        if (reload) nachatPerezaryadku();
        if (shoot && !perezaryadka) {
            if (patrony <= 0) {
                nachatPerezaryadku();
                return;
            }
            if (now - posledniyVystrel >= tekushiyCooldown) {
                posledniyVystrel = now;
                patrony--;
                taimerVystrela = 2;
                if (patrony == 0) nachatPerezaryadku();
                float sx = cos(moyUgol) * 0.15f, sy = sin(moyUgol) * 0.15f;
                float lx = moyaX, ly = moyaY;
                for (int i = 0; i < 260; i++) {
                    lx += sx; ly += sy;
                    int kx = (int)lx, ky = (int)ly;
                    if (kx < 0 || kx >= KARTA_SHIRINA || ky < 0 || ky >= KARTA_VYSOTA || karta[ky][kx] == '#') break;
                    lock_guard z(blokirovka);
                    for (auto& kv : drugieIgroki) {
                        if (hypot(kv.second.x - lx, kv.second.y - ly) < 0.7f && fabs(moyaZ - kv.second.z) < 0.35f) {
                            Paket pHit{ 2, moyId, "", 0, 0, 0, 0, tekushiyUron, 0, moyUroven, kv.first };
                            strncpy_s(pHit.nik, moyNik.c_str(), 31);
                            sendto(udpSoket, (char*)&pHit, sizeof(Paket), 0, (sockaddr*)&kv.second.adres, sizeof(sockaddr_in));
                            soobshenieSobytiya = "Hit " + kv.second.nik + " (-" + to_string(tekushiyUron) + ")!";
                            return;
                        }
                    }
                }
            }
        }
    }
    __declspec(dllexport) void CastRays(RayHit* hits, int screenWidth, float fov) {
        for (int x = 0; x < screenWidth; x++) {
            float rayAngle = (moyUgol - fov / 2.0f) + ((float)x / (float)screenWidth) * fov;
            float dist = 0.0f;
            bool hit = false;
            int corner = 0, side = 0;
            float texU = 0.0f;
            float gx = cos(rayAngle), gy = sin(rayAngle);
            while (!hit && dist < 40.0f) {
                dist += 0.025f;
                float tx = moyaX + gx * dist, ty = moyaY + gy * dist;
                int ix = (int)tx, iy = (int)ty;
                if (ix < 0 || ix >= KARTA_SHIRINA || iy < 0 || iy >= KARTA_VYSOTA) {
                    hit = true;
                    dist = 40.0f;
                }
                else if (karta[iy][ix] == '#') {
                    hit = true;
                    float bx = tx - ix, by = ty - iy;
                    if ((bx < 0.05f || bx > 0.95f) && (by < 0.05f || by > 0.95f)) corner = 1;
                    if (by < 0.03f || by > 0.97f) { side = 0; texU = bx; }
                    else { side = 1; texU = by; }
                }
            }
            hits[x].dist = max(0.25f, dist * cos(rayAngle - moyUgol));
            hits[x].side = side;
            hits[x].corner = corner;
            hits[x].texU = texU;
        }
    }
    __declspec(dllexport) int GetEnemies(EnemyData* outEnemies, int maxCount) {
        lock_guard z(blokirovka);
        DWORD now = GetTickCount();
        int count = 0;
        for (auto it = drugieIgroki.begin(); it != drugieIgroki.end(); ) {
            if (now - it->second.posledniyOtklik > 4000) {
                it = drugieIgroki.erase(it);
            }
            else {
                if (count < maxCount) {
                    outEnemies[count].id = it->second.id;
                    strncpy_s(outEnemies[count].nik, it->second.nik.c_str(), 31);
                    outEnemies[count].x = it->second.x;
                    outEnemies[count].y = it->second.y;
                    outEnemies[count].z = it->second.z;
                    outEnemies[count].hp = it->second.zdorovie;
                    outEnemies[count].kills = it->second.ubivstva;
                    outEnemies[count].level = it->second.uroven;
                    outEnemies[count].godMode = it->second.godMode;
                    count++;
                }
                ++it;
            }
        }
        return count;
    }
    __declspec(dllexport) void GetGameState(GameState* state) {
        lock_guard z(blokirovka);
        state->myX = moyaX;
        state->myY = moyaY;
        state->myZ = moyaZ;
        state->myAngle = moyUgol;
        state->myId = moyId;
        state->hp = moeZdorovie;
        state->maxHp = 100;
        state->armor = moyaBronya;
        state->maxArmor = maxBronya;
        state->level = moyUroven;
        state->xp = moyOpyt;
        state->nextLevelXp = getNextLevelXp(moyUroven);
        state->godMode = rezhimBoga;
        state->weaponId = tekusheeOruzhie;
        state->ammo = patrony;
        state->maxAmmo = maxPatrony;
        state->kills = moiUbivstva;
        state->online = (int)drugieIgroki.size() + 1;
        state->reloading = perezaryadka ? 1 : 0;
        state->shootTimer = taimerVystrela;
        if (taimerVystrela > 0) taimerVystrela--;
        state->redScreenTimer = taimerKrasnogoEkrana;
        if (taimerKrasnogoEkrana > 0) taimerKrasnogoEkrana--;
        state->medkitActive = (aptechkaAktivna && !drugieIgroki.empty()) ? 1 : 0;
        state->medkitX = aptechkaX;
        state->medkitY = aptechkaY;
        state->akActive = (akAktivno && drugieIgroki.size() >= 2) ? 1 : 0;
        state->akX = akX;
        state->akY = akY;
        state->hasTempAK = estTempKalash ? 1 : 0;
        strncpy_s(state->eventMsg, soobshenieSobytiya.c_str(), 127);
        if (!bannerCentr.empty() && GetTickCount() - vremyaBannera < 2500) {
            strncpy_s(state->bannerMsg, bannerCentr.c_str(), 127);
            state->bannerType = tipBannera;
        }
        else {
            state->bannerMsg[0] = '\0';
            state->bannerType = 0;
        }
    }
    __declspec(dllexport) void GetMapData(char* outMap) {
        for (int y = 0; y < KARTA_VYSOTA; y++) {
            memcpy(outMap + y * KARTA_SHIRINA, karta[y].c_str(), KARTA_SHIRINA);
        }
    }
    __declspec(dllexport) void ShutdownGame() {
        igraIdet = false;
        if (udpSoket != INVALID_SOCKET) closesocket(udpSoket);
        if (tPriem.joinable()) tPriem.join();
        if (tMayak.joinable()) tMayak.join();
        WSACleanup();
    }
}