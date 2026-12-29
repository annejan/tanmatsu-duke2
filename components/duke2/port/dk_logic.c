// SPDX-FileCopyrightText: 2016-2022 Nikolai Wuttke
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Between the two halves of the game: rigel's logic calls the hooks (RG_...)
// for all that is seen and heard, and the code around it calls the logic. The
// texts are those of GAME3.C, ACTORS.C and PLAYER.C of Duke2Reconstructed.
// Compiled with dk_shell.h in front.

#include "actors.h"
#include "scancode.h"
#include "sounds.h"

void PlaySound(int id);
void AddInventoryItem(word item);
bool RemoveFromInventory(word item);
void HUD_DrawAmmo(word ammo);
void HUD_DrawHealth(word health);
void HUD_DrawWeapon(int weapon);
void DrawBigNumberBlue(word x, word y, dword num);
void DrawText(word x, word y, char* text);
void UnfoldMessageBoxFrame(int top, int height, int width);
void StartMusicPlayback(int* data);
void StopMusic(void);
word GetAssetFileSize(const char* name);
void LoadAssetFile(const char* name, void* buffer);
void SetScreenShift(byte amount);

// What rigel's logic needs

static char* const MESSAGES[] = {
    [MID_CLOAK_DISABLING]        = "CLOAK IS DISABLING...",
    [MID_RAPID_FIRE_DISABLING]   = "RAPID FIRE IS DISABLING...",
    [MID_SECTOR_SECURE]          = "SECTOR SECURE!!!",
    [MID_FORCE_FIELD_DESTROYED]  = "FORCE FIELD DESTROYED... *GOOD WORK...",
    [MID_OH_WELL]                = "OH, WELL... TEN THOUSAND POINTS IS*BETTER THAN NOTHING.",
    [MID_ACCESS_GRANTED]         = "ACCESS GRANTED.",
    [MID_OPENING_DOOR]           = "OPENING DOOR.",
    [MID_INVINCIBLE]             = "YOU ARE NOW INVINCIBLE FOR A SHORT*PERIOD OF TIME...**USE THIS TO ALSO DISABLE*THE "
                                   "FORCE FIELD...",
    [MID_HINT_GLOBE]             = "BRING THIS SPECIAL CRYSTAL GLOBE*BACK TO THE PEDESTAL TO RECEIVE A*SPECIAL HINT FOR "
                                   "THIS LEVEL.",
    [MID_DESTROYED_EVERYTHING]   = "DUKE... YOU HAVE DESTROYED*EVERYTHING.  EXCELLENT...",
};

static char* const TUTORIALS[NUM_TUTORIAL_IDS] = {
    [TUT_RADARS_LEFT]        = " WAIT!!!!!!!!      *YOU NEED TO DESTROY ALL THE RADAR*DISHES FIRST BEFORE YOU CAN "
                               "COMPLETE*THE LEVEL...",
    [TUT_ELEVATOR]           = "PRESS UP OR DOWN TO USE THE*TURBO LIFT.",
    [TUT_CLOAK_NEEDED]       = "OUCH, YOU NEED TO FIND THE CLOAKING*DEVICE TO DISABLE THIS FORCEFIELD.",
    [TUT_FOUND_FORCE_FIELD]  = "USE THE ACCESS CARD TO DISABLE*THIS FORCE FIELD.",
    [TUT_CARD_NEEDED]        = "ACCESS DENIED.",
    [TUT_FOUND_KEYHOLE]      = "USE A KEY TO OPEN THIS DOOR.",
    [TUT_KEY_NEEDED]         = "YOU NEED A KEY TO OPEN*THE DOOR.",
    [TUT_SHIP]               = "THE SHIP. USE THIS TO GET OUT OF THIS*LEVEL.  YOU CAN FLY ANYWHERE, AND*YOUR WEAPON IS "
                               "VERY POWERFUL.",
    [TUT_WPN_REGULAR]        = "THIS IS YOUR REGULAR WEAPON!",
    [TUT_WPN_LASER]          = "THIS WEAPON CAN SHOOT*THROUGH ANYTHING!",
    [TUT_WPN_FLAMETHROWER]   = "THERE ARE MANY SECRETS WITH*THIS WEAPON. USE IT TO*YOUR ADVANTAGE!",
    [TUT_WPN_ROCKETLAUNCHER] = "A ROCKET LAUNCHER IS VERY*DEADLY. IT IS THE STRONGEST OF*ANY WEAPON!",
    [TUT_SODA]               = "THE CAFFEINE IN SODAS PROVIDES*ONE UNIT OF HEALTH.",
    [TUT_HEALTH_MOLECULE]    = "THIS ITEM WILL GIVE YOU ONE UNIT*OF HEALTH.",
    [TUT_N]                  = "GOT THE N.  WHAT IS NEXT?",
    [TUT_U]                  = "GOT THE U.",
    [TUT_K]                  = "GOT THE K.",
    [TUT_E]                  = "GOT THE E.",
    [TUT_LETTERS_COLLECTED]  = "EXCELLENT!  ONE HUNDRED THOUSAND*POINTS!!!!!!!!!!!",
    [TUT_KEY]                = "FIND THE DOOR THAT*THIS KEY OPENS.",
    [TUT_CARD]               = "USE THE CARD TO TURN OFF*FORCE FIELDS.",
    [TUT_RAPID_FIRE]         = "HOLD DOWN YOUR FIRE BUTTON FOR*RAPID FIRE.",
    [TUT_HINT_MACHINE]       = "THIS DEVICE WILL GIVE SPECIFIC HINTS.*FIND THE SPECIAL BLUE GLOBE AND*BRING IT BACK "
                               "HERE.",
    [TUT_TELEPORTER]         = "PRESS UP OR ENTER TO USE*THE TRANSPORTER.*",
};

void RG_ShowInGameMessage(Context* ctx, MessageId id) {
    // The beacon: a checkpoint of the running level.
    if (id == MID_SECTOR_SECURE) {
        WriteSavedGame('Z');
    }
    if ((unsigned)id < sizeof(MESSAGES) / sizeof(MESSAGES[0]) && MESSAGES[id] != NULL) {
        ShowInGameMessage(MESSAGES[id]);
    }
    if (id == MID_ACCESS_GRANTED) {
        gmTutorialsShown[TUT_CARD_NEEDED] = true;
    } else if (id == MID_OPENING_DOOR) {
        gmTutorialsShown[TUT_KEY_NEEDED] = true;
    }
}

void RG_ShowTutorial(Context* ctx, TutorialId id) {
    if ((unsigned)id < NUM_TUTORIAL_IDS && !gmTutorialsShown[id] && TUTORIALS[id] != NULL) {
        gmTutorialsShown[id] = true;
        ShowInGameMessage(TUTORIALS[id]);
    }
}

void RG_ShowLevelSpecificHint(Context* ctx) {
    ShowScriptedUI("Hints", "HELP.MNI");
    hudShowingHintMachineMsg = true;
}

byte RG_RandomNumber(Context* ctx) {
    return RandomNumber();
}

void RG_PlaySound(Context* ctx, int16_t id) {
    PlaySound(id);
}

void RG_StopMusic(Context* ctx) {
    StopMusic();
}

void RG_SetScreenShift(Context* ctx, byte amount) {
    SetScreenShift(amount);
}

void RG_HUD_ShowOnRadar(Context* ctx, word x, word y) {
    HUD_ShowOnRadar(x, y);
}

void RG_SetPixel(Context* ctx, word x, word y, byte color) {
    SetPixel(x, y, color);
}

void RG_DrawTileDebris(Context* ctx, word tile, word x, word y) {
    DrawTileDebris(tile, x, y);
}

word RG_Map_GetTile(Context* ctx, word x, word y) {
    const uint32_t at = x + ((uint32_t)y << mapWidthShift);
    return (int)y < 0 || at >= 65536 / 2 ? 0 : mapData[at];
}

void RG_Map_SetTile(Context* ctx, word tile, word x, word y) {
    const uint32_t at = x + ((uint32_t)y << mapWidthShift);
    if (at < 65536 / 2) {
        mapData[at] = tile;
    }
}

void RG_AddInventoryItem(Context* ctx, word item) {
    AddInventoryItem(item);
}

bool RG_RemoveFromInventory(Context* ctx, word item) {
    return RemoveFromInventory(item);
}

void RG_DrawActor(Context* ctx, word id, word frame, word x, word y, word style) {
    DrawActor(id, frame, x, y, style);
}

void RG_RaiseError(Context* ctx, const char* message) {
    Quit(message);
}

// Rigel finds the water with the other actors. It goes on top of them.
#define WATER_MAX 256
static word water[WATER_MAX][3];
static int  water_count;

void RG_DrawWaterArea(Context* ctx, word left, word top, word step) {
    if (water_count < WATER_MAX) {
        water[water_count][0]   = left;
        water[water_count][1]   = top;
        water[water_count++][2] = step;
    }
}

// What the code around the logic calls

void dk_logic_actors(void) {
    water_count = 0;
    RG_UpdateAndDrawActors(&dk_logic);
}

void UpdateAndDrawWaterAreas(void) {
    for (int i = 0; i < water_count; i++) {
        DrawWaterArea(water[i][0], water[i][1], water[i][2]);
    }
}

void UpdatePlayer(void) {
    RG_UpdatePlayer(&dk_logic);
}

void UpdateMovingMapParts(void) {
    RG_UpdateMovingMapParts(&dk_logic);
}

void UpdateAndDrawParticles(void) {
    // Each dot alone, also after a tile that was copied in the card.
    EGA_SET_DEFAULT_MODE();
    RG_UpdateAndDrawParticles(&dk_logic);
}

void UpdateAndDrawPlayerShots(void) {
    RG_UpdateAndDrawPlayerShots(&dk_logic);
}

void UpdateAndDrawEffects(void) {
    RG_UpdateAndDrawEffects(&dk_logic);
}

bool SpawnActorInSlot(word slot, word id, word x, word y) {
    return RG_SpawnActorInSlot(&dk_logic, slot, id, x, y);
}

void ClearParticles(void) {
    RG_ClearParticles(&dk_logic);
}

void InitParticleSystem(void) {
    RG_InitParticleSystem(&dk_logic);
}

void ResetEffectsAndPlayerShots(void) {
    RG_ResetEffectsAndPlayerShots(&dk_logic);
}

// The HUD. The original draws a number where it changes; rigel's logic only
// changes it.

static struct {
    dword score;
    byte  health, ammo, weapon;
    word  letters, boss;
    bool  boss_shown;
} hud;

void dk_hud_forget(void) {
    hud.score      = plScore;
    hud.health     = plHealth;
    hud.ammo       = plAmmo;
    hud.weapon     = plWeapon;
    hud.letters    = plCollectedLetters;
    hud.boss       = gmBossHealth;
    hud.boss_shown = gmBossActivated;
}

// The third boss has more health than the bar has room for.
word dk_boss_health(void) {
    return gmCurrentEpisode == 2 ? gmBossHealth / 4 : gmBossHealth;
}

static void update_hud(void) {
    if (hud.score != plScore) {
        DrawBigNumberBlue(15, 22, plScore);
        SetDrawPage(!gfxCurrentDisplayPage);
        DrawBigNumberBlue(15, 22, plScore);
        SetDrawPage(gfxCurrentDisplayPage);
        DrawBigNumberBlue(15, 22, plScore);
    }
    if (hud.health != plHealth && plHealth > 0) {
        HUD_DrawHealth(plHealth);
    }
    if (hud.weapon != plWeapon) {
        HUD_DrawWeapon(plWeapon);
    }
    if (hud.ammo != plAmmo || hud.weapon != plWeapon) {
        HUD_DrawAmmo(plAmmo);
    }
    static const struct {
        word bit, sprite;
    } LETTERS[] = {
        {0x100, ACT_LETTER_INDICATOR_N}, {0x200, ACT_LETTER_INDICATOR_U},  {0x400, ACT_LETTER_INDICATOR_K},
        {0x800, ACT_LETTER_INDICATOR_E}, {0x1000, ACT_LETTER_INDICATOR_M},
    };
    for (int i = 0; i < 5; i++) {
        if (plCollectedLetters & ~hud.letters & LETTERS[i].bit) {
            HUD_DrawLetterIndicator(LETTERS[i].sprite);
        }
    }
    if (gmBossActivated && !hud.boss_shown) {
        // The boss wakes up: from the quiet music to its own.
        StopPreBossMusic();
        HUD_DrawBossHealthBar(dk_boss_health());
        StartMusicPlayback(sndInGameMusicBuffer);
    } else if (gmBossActivated && hud.boss != gmBossHealth) {
        HUD_DrawBossHealthBar(dk_boss_health());
    }
    dk_hud_forget();
}

void UpdateAndDrawTileDebris(void) {
    EGA_SETUP_LATCH_COPY();
    RG_UpdateAndDrawTileDebris(&dk_logic);
    update_hud();
}

// Enter works at a teleporter, as the game says. Rigel's logic knows only up.
void dk_enter_at_teleporter(void) {
    if (!kbKeyState[SCANCODE_ENTER] || plState != PS_NORMAL) {
        return;
    }
    for (word i = 0; i < gmNumActors; i++) {
        const ActorState* a = gmActorStates + i;
        if (a->id == ACT_TELEPORTER_2 && !a->deleted && a->x <= plPosX && a->x + 3 >= plPosX && a->y == plPosY) {
            inputMoveUp = true;
        }
    }
}

void dk_logic_reset(void) {
    RG_ResetGameState(&dk_logic);
}

// Music: MUSIC.C without the timer

void ResetAdLibMusicChannels(void) {
    dk_audio_music_reset();
}

void StartMusicPlayback(int* data) {
    dk_audio_music(data, sndCurrentMusicFileSize);
}

void PlayMusic(char* filename, void* buffer) {
    LoadAssetFile(filename, buffer);
    sndCurrentMusicFileSize = GetAssetFileSize(filename);
    if (gmCurrentLevel < 7) {
        StartMusicPlayback(buffer);
    }
}

void StopMusic(void) {
    dk_audio_music_stop();
}

void dk_play_voc(const byte* data) {
    const byte* end = mmRawMem + sizeof(mmRawMem);
    if (data >= mmRawMem && data < end) {
        dk_audio_voc(data, end - data);
    }
}

// The bar of the loading screen, in the timer's interrupt of the original.
void dk_progress_bar(void) {
    static const byte COLORS[] = {12, 11, 10, 11};
    uiProgressBarTicksElapsed++;
    if (uiProgressBarState != 0 && uiProgressBarTicksElapsed >= uiProgressBarStepDelay && uiProgressBarState < 284) {
        uiProgressBarTicksElapsed = 0;
        uiProgressBarState++;
        for (int i = 0; i < 4; i++) {
            EGA_SET_DEFAULT_MODE();
            dk_ega_map_mask(15);
            SetPixel(108 + (uiProgressBarState >> 2), 105 + i, COLORS[i]);
        }
        EGA_SET_DEFAULT_MODE();
    }
}

#ifndef DK_RELEASE
void dk_test(uint32_t number) {
    if (number == 1) {
        gmGameState = gmCurrentLevel == 7 ? GS_EPISODE_FINISHED : GS_LEVEL_FINISHED;
    } else if (number == 2) {
        gmGameState = GS_PLAYER_DIED;
    } else if (number == 3) {
        plScore += 100000;
    } else if (number >= 11 && number <= 14) {
        // The level after this one is the first.
        gmCurrentEpisode = number - 11;
        gmCurrentLevel   = -1;
        gmGameState      = GS_LEVEL_FINISHED;
    }
}
#endif

// Pictures and films

void SetPaletteEntry_16(word index, byte r, byte g, byte b) {
    dk_vga_color(index & 15, r, g, b);
}

void DrawFullscreenImage(char* filename) {
    int fd;
    OpenAssetFile(filename, &fd);
    byte* data = dkp_alloc(32000);
    if (data == NULL) {
        Quit("No memory for a picture");
    }
    _read(fd, data, 32000);
    _read(fd, gfxCurrentPalette, 16 * 3);
    CloseFile(fd);
    SetDrawPage(0);
    dk_ega_planes(data);
    SetDisplayPage(0);
    free(data);
}

void ShowVGAScreen(const char* filename) {
    byte palette[256 * 3];
    LoadAssetFilePart(filename, 0, palette, sizeof(palette));
    LoadAssetFilePart(filename, sizeof(palette), dk_vga_pixels(), 320 * 200);
    for (int i = 0; i < 256; i++) {
        dk_vga_color(i, palette[3 * i], palette[3 * i + 1], palette[3 * i + 2]);
    }
    AwaitInput();
}

bool PlayVideo(char* filename, word type, int repetitions) {
    flicFrameDelay = 0;
    return dk_flic_play(filename, type, repetitions);
}

// Files that a player can have from anywhere

void dk_check_options(void) {
    byte* const keys[] = {&kbBindingUp,   &kbBindingDown, &kbBindingLeft,
                          &kbBindingRight, &kbBindingJump, &kbBindingFire};
    static const byte DEFAULTS[] = {SCANCODE_UP,    SCANCODE_DOWN, SCANCODE_LEFT,
                                    SCANCODE_RIGHT, SCANCODE_CTRL, SCANCODE_ALT};
    for (int i = 0; i < 6; i++) {
        if (*keys[i] == 0 || *keys[i] > 0x7F) {
            *keys[i] = DEFAULTS[i];
        }
    }
    if (gmDifficulty < DIFFICULTY_EASY || gmDifficulty > DIFFICULTY_HARD) {
        gmDifficulty = DIFFICULTY_EASY;
    }
    // The menu has 1 to 7.
    if (gmSpeedIndex < 1 || gmSpeedIndex > 7) {
        gmSpeedIndex = 4;
    }
    jsCalibrated = false;
}

void dk_check_saved_game(void) {
    gmCurrentEpisode = gmCurrentEpisode > 4 ? 0 : gmCurrentEpisode;
    gmCurrentLevel   = gmCurrentLevel > 7 ? 0 : gmCurrentLevel;
    plWeapon         = plWeapon > WPN_FLAMETHROWER ? WPN_REGULAR : plWeapon;
    if (plHealth > PLAYER_MAX_HEALTH || plHealth == 0) {
        plHealth = PLAYER_MAX_HEALTH;
    }
    if (gmDifficulty < DIFFICULTY_EASY || gmDifficulty > DIFFICULTY_HARD) {
        gmDifficulty = DIFFICULTY_EASY;
    }
}

void dk_default_name(char* name) {
    for (const char* c = name; *c != '\0'; c++) {
        if (*c != ' ') {
            return;
        }
    }
    snprintf(name, SAVE_SLOT_NAME_MAX_LEN + 1, "Episode %d Level %d", gmCurrentEpisode + 1, gmCurrentLevel + 1);
}

static char old_name[SAVE_SLOT_NAME_MAX_LEN + 1];

bool SaveGameNameEntry_Impl(word x, word y, char* name, word max);
bool dk_enter_save_name(word x, word y, char* name, word max) {
    memcpy(old_name, name, sizeof(old_name));
    dk_context(DK_CTX_TEXT);
    const bool ok = SaveGameNameEntry_Impl(x, y, name, max);
    dk_context(DK_CTX_MENU);
    if (!ok) {
        memcpy(name, old_name, sizeof(old_name));
    }
    return ok;
}

void WriteSaveSlotNames(void);
// After a game was saved: its name, when it is there.
void dk_saved(word slot) {
    if (!dk_write_failed()) {
        WriteSaveSlotNames();
        if (!dk_write_failed()) {
            dk_note("Saved in place %d: %s", slot + 1, saveSlotNames[slot]);
            return;
        }
    }
    memcpy(saveSlotNames[slot], old_name, sizeof(old_name));
    dk_note("NOT saved in place %d", slot + 1);
    UnfoldMessageBoxFrame(8, 6, 34);
    DrawText(6, 10, "THE GAME COULD NOT BE SAVED.");
    DrawText(6, 11, "IS THE SD CARD FULL?");
    AwaitInput();
}

// A PC's joystick port. jsCalibrated is never true.
void PollJoystick(void) {}

bool RunJoystickCalibration(void) {
    DrawText(5, 6, "A GAMEPAD WORKS AS IT IS.");
    AwaitInput();
    return true;
}

void dk_note_level(void) {
    dk_note("Episode %d level %d, difficulty %d: %u actors, %u of %u bytes of the game's memory", gmCurrentEpisode + 1,
            gmCurrentLevel + 1, gmDifficulty, gmNumActors, (unsigned)mmMemUsed, (unsigned)sizeof(mmRawMem));
}

// The end

void Quit(const char* message) {
    if (message != NULL && message[0] != '\0') {
        dkp_exit(1, message);
    }
    dk_leave();
}
