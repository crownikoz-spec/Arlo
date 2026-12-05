#include <nds.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#define MAP_W 16
#define MAP_H 9
#define TEAM_MAX 6
#define CHEAT_COUNT 8

typedef struct {
    const char *name;
    int hp;
    int maxHp;
    int level;
    int xp;
    int attack;
    bool shiny;
} Monster;

typedef enum { SCREEN_START, SCREEN_MAP, SCREEN_BATTLE, SCREEN_CHEATS } Screen;

static PrintConsole topScreen, bottomScreen;
static Screen screen = SCREEN_START;
static int playerX = 2, playerY = 4;
static int teamCount = 0, activeMonster = 0, captures = 0, money = 300;
static Monster team[TEAM_MAX];
static Monster wild;
static int starterChoice = 0;
static int battleChoice = 0;
static int cheatCursor = 0;
static bool cheats[CHEAT_COUNT] = {false,false,false,false,false,false,false,false};
static const char *cheatNames[CHEAT_COUNT] = {
    "Argent illimite", "Orbes illimitees", "XP x10", "Soin equipe",
    "Rencontres rares", "Toutes les zones", "Niveau 100", "Rencontres brillantes"
};
static const char *starterNames[3] = {"MOUSSELIN", "BRAISEAU", "BUBULLE"};
static const char *monsterNames[6] = {"PIKOU", "FLAMICH", "FLORIN", "AQUABULLE", "ROCORNE", "NOCTY"};
static const char *mapRows[MAP_H] = {
    "################",
    "#....gg....g...#",
    "#..##gg....g...#",
    "#..##....##....#",
    "#......gg......#",
    "#..g...gg..g...#",
    "#..g.......g...#",
    "#..............#",
    "################"
};

static void selectTop(void) { consoleSelect(&topScreen); }
static void selectBottom(void) { consoleSelect(&bottomScreen); }

static void initScreens(void) {
    videoSetMode(MODE_0_2D | DISPLAY_BG0_ACTIVE);
    videoSetModeSub(MODE_0_2D | DISPLAY_BG0_ACTIVE);
    vramSetBankA(VRAM_A_MAIN_BG);
    vramSetBankC(VRAM_C_SUB_BG);
    consoleInit(&topScreen, 0, BgType_Text4bpp, BgSize_T_256x256, 31, 0, true, true);
    consoleInit(&bottomScreen, 0, BgType_Text4bpp, BgSize_T_256x256, 31, 0, false, true);
}

static void clearTop(void) { selectTop(); consoleClear(); }
static void clearBottom(void) { selectBottom(); consoleClear(); }

static void addMonster(const char *name, int level, bool shiny) {
    if (teamCount >= TEAM_MAX) return;
    Monster *m = &team[teamCount++];
    m->name = name; m->level = level; m->xp = 0; m->maxHp = 18 + level * 4;
    m->hp = m->maxHp; m->attack = 5 + level * 2; m->shiny = shiny;
}

static void healTeam(void) {
    for (int i = 0; i < teamCount; i++) team[i].hp = team[i].maxHp;
}

static int firstHealthy(void) {
    for (int i = 0; i < teamCount; i++) if (team[i].hp > 0) return i;
    return -1;
}

static void gainXp(int amount) {
    if (activeMonster < 0 || activeMonster >= teamCount) return;
    Monster *m = &team[activeMonster];
    m->xp += amount * (cheats[2] ? 10 : 1);
    while (m->xp >= m->level * 12 && m->level < 100) {
        m->xp -= m->level * 12;
        m->level++;
        m->maxHp += 4; m->hp = m->maxHp; m->attack += 2;
    }
    if (cheats[6]) {
        m->level = 100; m->maxHp = 418; m->hp = m->maxHp; m->attack = 205;
    }
}

static void startEncounter(void) {
    int idx = rand() % 6;
    wild.name = monsterNames[idx];
    wild.level = 2 + rand() % 5;
    wild.maxHp = 14 + wild.level * 3;
    wild.hp = wild.maxHp;
    wild.attack = 3 + wild.level * 2;
    wild.xp = 0;
    wild.shiny = cheats[7] || (rand() % 100 == 0);
    if (cheats[4] && rand() % 2 == 0) wild.shiny = true;
    battleChoice = 0;
    screen = SCREEN_BATTLE;
}

static void drawStart(void) {
    clearTop(); clearBottom();
    selectTop();
    iprintf("\x1b[2;5HARLO MONSTERS DS\n\n");
    iprintf("  Une aventure de capture\n");
    iprintf("  et d'exploration originale\n\n");
    iprintf("  Choisis ton premier monstre\n\n");
    iprintf("       < %s >\n", starterNames[starterChoice]);
    iprintf("\n  A : commencer\n");
    selectBottom();
    iprintf("ARLO MONSTERS - VERSION DS\n\n");
    iprintf("Gauche / Droite : choisir\n");
    iprintf("A : valider\n\n");
    iprintf("Ecran tactile :\n");
    iprintf("Zone gauche = precedent\n");
    iprintf("Zone droite = suivant\n");
}

static void drawMap(void) {
    clearTop(); clearBottom();
    selectTop();
    iprintf("ARLO MONSTERS   ROUTE 01\n\n");
    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            if (x == playerX && y == playerY) iprintf("@ ");
            else if (mapRows[y][x] == '#') iprintf("# ");
            else if (mapRows[y][x] == 'g') iprintf("g ");
            else iprintf(". ");
        }
        iprintf("\n");
    }
    iprintf("\n@ Toi  g Herbes  # Mur\n");
    selectBottom();
    iprintf("EQUIPE : %d/6     ARGENT : %d\n", teamCount, money);
    if (teamCount > 0) {
        Monster *m = &team[activeMonster];
        iprintf("Actif : %s Nv.%d\n", m->name, m->level);
        iprintf("PV : %d/%d\n", m->hp, m->maxHp);
    }
    iprintf("\nCroix : bouger\nA : equipe / action\nX : menu CHEATS\nSTART : soigner au camp\n");
}

static void drawBattle(void) {
    clearTop(); clearBottom();
    selectTop();
    iprintf("RENCONTRE SAUVAGE !\n\n");
    iprintf("       .-^^^^-.\n      /  o  o  \\\n     |    __    |\n      \\  ----  /\n       '------'\n\n");
    iprintf("%s%s  Nv.%d\n", wild.shiny ? "* " : "", wild.name, wild.level);
    iprintf("PV : %d/%d\n\n", wild.hp, wild.maxHp);
    if (teamCount > 0) {
        Monster *m = &team[activeMonster];
        iprintf("%s Nv.%d  PV %d/%d\n", m->name, m->level, m->hp, m->maxHp);
    }
    selectBottom();
    iprintf("COMBAT\n\n");
    iprintf("%c Attaquer\n", battleChoice == 0 ? '>' : ' ');
    iprintf("%c Lancer une orbe\n", battleChoice == 1 ? '>' : ' ');
    iprintf("%c Fuir\n", battleChoice == 2 ? '>' : ' ');
    iprintf("\nHaut/Bas : choisir  A : valider\n");
}

static void drawCheats(void) {
    clearTop(); clearBottom();
    selectTop();
    iprintf("ARLO MONSTERS DS\nMENU CHEATS\n\n");
    iprintf("Selectionne un effet :\n\n");
    for (int i = 0; i < CHEAT_COUNT; i++) {
        iprintf("%c [%s] %s\n", cheatCursor == i ? '>' : ' ', cheats[i] ? "ON " : "OFF", cheatNames[i]);
    }
    selectBottom();
    iprintf("CHEATS - COMMANDES\n\n");
    iprintf("HAUT / BAS : selection\n");
    iprintf("A : activer / desactiver\n");
    iprintf("X : tout activer\n");
    iprintf("Y : tout desactiver\n");
    iprintf("B : retour au jeu\n\n");
    iprintf("Note : certains effets\nprennent effet au prochain\nevenement correspondant.\n");
}

static void finishBattle(bool captured) {
    if (!captured && teamCount > 0) gainXp(8 + wild.level * 2);
    if (captured) {
        captures++;
        if (teamCount < TEAM_MAX) addMonster(wild.name, wild.level, wild.shiny);
    }
    screen = SCREEN_MAP;
}

static void handleBattle(int keys) {
    if (keys & KEY_UP) battleChoice = (battleChoice + 2) % 3;
    if (keys & KEY_DOWN) battleChoice = (battleChoice + 1) % 3;
    if (!(keys & KEY_A)) return;
    if (battleChoice == 0) {
        if (teamCount <= 0) { screen = SCREEN_MAP; return; }
        Monster *m = &team[activeMonster];
        int damage = m->attack + rand() % 4;
        wild.hp -= damage;
        if (wild.hp <= 0) { finishBattle(false); return; }
        m->hp -= wild.attack;
        if (m->hp <= 0) {
            m->hp = 0;
            int next = firstHealthy();
            if (next < 0) { healTeam(); screen = SCREEN_MAP; }
            else activeMonster = next;
        }
    } else if (battleChoice == 1) {
        if (cheats[1] || money >= 20) {
            if (!cheats[1]) money -= 20;
            int chance = 35 + (wild.maxHp - wild.hp) * 55 / wild.maxHp;
            if (wild.shiny) chance += 10;
            if (rand() % 100 < chance || cheats[1]) finishBattle(true);
            else {
                if (teamCount > 0) team[activeMonster].hp -= wild.attack;
                if (teamCount > 0 && team[activeMonster].hp <= 0) team[activeMonster].hp = 0;
            }
        }
    } else {
        finishBattle(false);
    }
}

static void beginGame(void) {
    teamCount = 0; captures = 0; money = 300;
    addMonster(starterNames[starterChoice], 5, false);
    activeMonster = 0;
    playerX = 2; playerY = 4;
    screen = SCREEN_MAP;
}

static void handleMap(int keys) {
    int nx = playerX, ny = playerY;
    if (keys & KEY_LEFT) nx--;
    if (keys & KEY_RIGHT) nx++;
    if (keys & KEY_UP) ny--;
    if (keys & KEY_DOWN) ny++;
    if (nx >= 0 && nx < MAP_W && ny >= 0 && ny < MAP_H && mapRows[ny][nx] != '#') {
        playerX = nx; playerY = ny;
        if (mapRows[ny][nx] == 'g' && rand() % 5 == 0) startEncounter();
    }
    if (keys & KEY_X) screen = SCREEN_CHEATS;
    if (keys & KEY_START) {
        healTeam();
        if (cheats[0]) money = 999999;
    }
    if (keys & KEY_A) {
        if (teamCount > 1) activeMonster = (activeMonster + 1) % teamCount;
        else if (cheats[3]) healTeam();
    }
    if (cheats[0]) money = 999999;
    if (cheats[3]) healTeam();
    if (cheats[6]) {
        for (int i = 0; i < teamCount; i++) {
            team[i].level = 100; team[i].maxHp = 418; team[i].hp = 418; team[i].attack = 205;
        }
    }
}

static void handleCheats(int keys) {
    if (keys & KEY_UP) cheatCursor = (cheatCursor + CHEAT_COUNT - 1) % CHEAT_COUNT;
    if (keys & KEY_DOWN) cheatCursor = (cheatCursor + 1) % CHEAT_COUNT;
    if (keys & KEY_A) cheats[cheatCursor] = !cheats[cheatCursor];
    if (keys & KEY_X) for (int i = 0; i < CHEAT_COUNT; i++) cheats[i] = true;
    if (keys & KEY_Y) for (int i = 0; i < CHEAT_COUNT; i++) cheats[i] = false;
    if (keys & KEY_B) screen = SCREEN_MAP;
}

int main(void) {
    initScreens();
    srand((unsigned int)REG_VCOUNT + 1234);
    while (1) {
        scanKeys();
        int keys = keysDown();
        if (screen == SCREEN_START) {
            if (keys & KEY_LEFT) starterChoice = (starterChoice + 2) % 3;
            if (keys & KEY_RIGHT) starterChoice = (starterChoice + 1) % 3;
            if (keys & KEY_A) beginGame();
            drawStart();
        } else if (screen == SCREEN_MAP) {
            handleMap(keys); drawMap();
        } else if (screen == SCREEN_BATTLE) {
            handleBattle(keys); drawBattle();
        } else if (screen == SCREEN_CHEATS) {
            handleCheats(keys); drawCheats();
        }
        swiWaitForVBlank();
    }
    return 0;
}
