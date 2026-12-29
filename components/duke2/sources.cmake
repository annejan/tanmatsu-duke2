# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: GPL-2.0-or-later
#
# What is built of the two unchanged upstreams, for the badge (CMakeLists.txt)
# and for a PC (host/CMakeLists.txt):
#   rigel/  RigelEngine: the game logic, src/game_logic_classic/*.c, as it is.
#   d2r/    Duke2Reconstructed: all around it. It is code for Turbo C and an
#           EGA card. Its files are copied into the build folder with the
#           changes below: the parts for the hardware go out (port/ has new
#           ones), and so does the game logic that comes from rigel/.
# Both submodules stay as they are.

set(DK_BASE ${CMAKE_CURRENT_LIST_DIR})
set(DK_RIGEL ${DK_BASE}/rigel/src/game_logic_classic)
set(DK_D2R ${DK_BASE}/d2r/SRC)

if(NOT EXISTS ${DK_RIGEL}/game.h OR NOT EXISTS ${DK_D2R}/MAIN.C)
    message(FATAL_ERROR "An upstream is missing. Run: git submodule update --init (without --recursive)")
endif()

set(DK_RIGEL_SRCS)
foreach(name actors game1 game2 game3 memory misc particls player sprite)
    list(APPEND DK_RIGEL_SRCS ${DK_RIGEL}/${name}.c)
endforeach()

# Replaces text in a copied file, and stops when the text is not there: an
# update of an upstream must not lose a change without a word.
function(dk_change file old new)
    file(READ ${DK_NEW}/${file} text)
    string(FIND "${text}" "${old}" at)
    if(at EQUAL -1)
        message(FATAL_ERROR "Not found in ${file}: ${old}")
    endif()
    string(REPLACE "${old}" "${new}" text "${text}")
    file(WRITE ${DK_NEW}/${file} "${text}")
endfunction()

# Puts `new` in the place of everything from the text `from` up to, and
# without, the next text `to`. An empty `to` is the end of the file.
function(dk_cut file from to new)
    file(READ ${DK_NEW}/${file} text)
    string(FIND "${text}" "${from}" at)
    if(at EQUAL -1)
        message(FATAL_ERROR "Not found in ${file}: ${from}")
    endif()
    string(SUBSTRING "${text}" 0 ${at} head)
    string(SUBSTRING "${text}" ${at} -1 tail)
    if(to STREQUAL "")
        set(tail "")
    else()
        string(FIND "${tail}" "${to}" end)
        if(end LESS 1)
            message(FATAL_ERROR "Not found in ${file} after ${from}: ${to}")
        endif()
        string(SUBSTRING "${tail}" ${end} -1 tail)
    endif()
    file(WRITE ${DK_NEW}/${file} "${head}${new}${tail}")
endfunction()

set(DK_COPIED
    ACTORS.H COMMON.H LVLHEAD.H SCANCODE.H SOUNDS.H
    UNIT1.C COREUTIL.C DRAW1.C DRAW2.C DRAW3.C FILES1.C FILES2.C SCRIPT1.C UI1.C UI2.C SCRFADE.C HUD1.C HUD2.C
    LVLUTIL1.C LVLUTIL2.C HISCORE.C MEMORY.C BONUSSCR.C VIDEO1.C
    UNIT2.C SOUND.C HUD3.C SPRITE.C GAME2.C GAME3.C SCRIPT2.C MAIN.C DEMO.C PLAYER.C)

# dk_make_sources(<folder>): the changed copies, in <folder>/shell.
function(dk_make_sources folder)
    set(DK_NEW ${folder}/new)
    file(REMOVE_RECURSE ${DK_NEW})
    file(MAKE_DIRECTORY ${DK_NEW} ${folder}/shell)
    set(names)
    foreach(name ${DK_COPIED})
        # The files include each other in lower case.
        string(TOLOWER ${name} lower)
        list(APPEND names ${lower})
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${DK_D2R}/${name})
        execute_process(COMMAND ${CMAKE_COMMAND} -E copy ${DK_D2R}/${name} ${DK_NEW}/${lower})
    endforeach()

    # ---- Headers. The types of the game's world are rigel's (game.h).
    dk_change(actors.h [==[#include "types.h"]==] "")
    dk_cut(common.h [==[#include "defs.h"]==] [==[typedef enum {
  VT_APOGEE_LOGO]==] "")
    dk_cut(common.h [==[// Convert a tile value to pixels]==] [==[#define ANY_KEY_PRESSED()]==] "")
    dk_cut(common.h [==[typedef struct
{
  word timeAlive;]==] [==[void pascal CopyStringUppercased(]==] "")
    dk_change(common.h [==[extern byte gfxCurrentPalette[16 * 3];]==] [==[extern byte gfxCurrentPalette[16 * 3];
extern byte INGAME_PALETTE[];]==])

    # ---- Unit 1: the hardware, texts, menus.
    dk_cut(coreutil.c "byte pascal DN2_inportb(int address)" "static char pascal DN2_toupper(" "")
    dk_change(unit1.c "byte jsButtonsSwapped = false;" "bool jsButtonsSwapped = false;")
    dk_cut(unit1.c "void pascal UploadTileset(" [==[#include "script1.c"]==] "")
    dk_cut(unit1.c "void SetScreenShift(byte amount)" [==[#include "lvlutil1.c"]==] "")
    dk_cut(unit1.c "void interrupt KeyboardHandler(void)" "/** Draw vertical strip of checkboxes" "")
    dk_cut(unit1.c "void pascal DrawFullscreenImage(" [==[#include "lvlutil2.c"]==] "")
    dk_cut(unit1.c "/** Load and display specified text-mode screen */" [==[#include "video1.c"]==] "")
    dk_cut(unit1.c "/** Load and display specified 256-color image and wait for input." "" "")
    # The original has room for 390000 bytes, at any address. The badge likes
    # its words at even ones.
    dk_change(memory.c "mmRawMem = farmalloc(MM_TOTAL_SIZE);" "")
    dk_change(memory.c "  void far* mem;
" "  void far* mem;

  size = (size + 3) & ~3;
")
    dk_change(memory.c "  mmMemUsed = 0;" "  mmMemUsed = (4 - ((uintptr_t)mmRawMem & 3)) & 3;")
    # This loop waits for the timer's interrupt.
    dk_change(ui1.c "      uiProgressBarStepDelay = 0;" "      uiProgressBarStepDelay = 0;
      dk_poll();")
    dk_change(ui1.c [==[#include "joystk1.c"]==] "")
    # A saved game without a name would count as an empty place.
    dk_change(ui1.c "      nameBuffer[cursorPos] = '\\0';
      return true;" "      nameBuffer[cursorPos] = '\\0';
      dk_default_name(nameBuffer);

      return true;")
    # Esc leaves the question for a key: it cannot be one, it opens the menu.
    dk_change(ui2.c "  newBinding = GetTextInput(26, index * 2 + 5);
" "  dk_context(DK_CTX_BIND);
  newBinding = GetTextInput(26, index * 2 + 5);
  dk_context(DK_CTX_MENU);
  if (newBinding == SCANCODE_ESC) { return; }
")
    dk_change(lvlutil2.c [==[#include "music.c"]==] "")
    dk_change(draw3.c "        byte index;" "        byte index = 36;")
    # The name of a saved game stays as it was when the player goes back, or
    # when the card is full.
    dk_change(ui1.c "static bool pascal SaveGameNameEntry_Impl(" "bool pascal SaveGameNameEntry_Impl(")
    dk_change(ui2.c "  return SaveGameNameEntry_Impl(" "  return dk_enter_save_name(")
    dk_change(hiscore.c "      RunHighScoreNameEntry(" "      dk_context(DK_CTX_TEXT);
      RunHighScoreNameEntry(")

    # ---- Unit 2: the game around its logic.
    dk_cut(unit2.c "byte gmDifficulty = 0;" "// Pairs of (animation frame, Y movement)" "")
    dk_change(unit2.c [==[#include "vars.c"]==] "")
    dk_change(unit2.c "bool gmBeaconActivated = false;" "")
    dk_change(unit2.c "bool sysTecMode = false;" "")
    dk_change(unit2.c [==[  WriteWord(bdAddressAdjust, fd);]==] [==[  WriteWord(dk_logic.bdUseSecondary ? 0x4000 : 0, fd);]==])
    dk_change(unit2.c [==[  bdAddressAdjust = ReadWord(fd);]==] [==[  dk_logic.bdUseSecondary = ReadWord(fd) != 0;]==])
    dk_change(unit2.c [==[    CloseFile(fd);
  }
}


#include "sound.c"]==] [==[    CloseFile(fd);
    dk_check_options();
  }
}


#include "sound.c"]==])
    dk_change(unit2.c [==[#include "game1.c"]==] "")
    # Written to: not a constant.
    dk_change(unit2.c [==[static char* filename = "NUKEM2.-S ";]==] [==[static char filename[] = "NUKEM2.-S ";]==])
    dk_change(unit2.c "    _read(fd, &plScore, sizeof(dword));
  }
" "    _read(fd, &plScore, sizeof(dword));
  }

  dk_check_saved_game();
")

    # The sounds of the films have no priority.
    dk_change(sound.c "= SOUND_PRIORITY[id];" "= id < NUM_SOUNDS ? SOUND_PRIORITY[id] : 0;")
    dk_cut(sound.c "static void pascal PlayBasicSound(ibool useAdLib, word id)" "/** Play sound effect using"
        "static void PlayBasicSound(bool useAdLib, word id)
{
  dk_audio_basic(sndAudioData + sndPackageHeader[id + (useAdLib ? STARTADLIBSOUNDS : 0)], useAdLib);
}


")

    dk_cut(game2.c "void pascal TeleportTo(word x, word y)" "/** Update backdrop state" "")
    dk_change(game2.c "word frontMaskeds[500];" "word frontMaskeds[VIEWPORT_WIDTH * (VIEWPORT_HEIGHT + 2) * 2];")
    dk_change(game2.c "    if (bdAddressAdjust && mapHasReactorDestructionEvent)" "    if (dk_logic.bdUseSecondary && mapHasReactorDestructionEvent)")
    dk_change(game2.c "bdAddressAdjust" "(dk_logic.bdUseSecondary ? 0x4000 : 0)")
    dk_cut(game2.c "int pascal CheckWorldCollision(" "static void pascal DrawTileDebris(" "")
    dk_change(game2.c "static void pascal DrawTileDebris(" "void DrawTileDebris(")
    dk_cut(game2.c "/** Update and draw a currently active tile explosion */" "" "")

    dk_cut(game3.c "void pascal SpawnActor(word id, word x, word y);" "void HUD_DrawLetterIndicator(word id)" "")
    dk_cut(game3.c "/** Check if the player has collected all letters, but in the wrong order */"
        "void pascal LoadActorExtraSprites(word id)" "")
    dk_cut(game3.c "void UpdateAndDrawWaterAreas(void)" "void UpdateAndDrawActors(void)" "")
    dk_cut(game3.c "  for (handle = 0; handle < numActors; handle++)" "  //
  // HUD message (top row) update and drawing" "  dk_logic_actors();

")
    dk_change(game3.c "        int msgCharValue;" "        int msgCharValue = XY_TO_OFFSET(8, 4);")

    dk_change(script2.c "bool pascal QueryOrToggleOption(bool toggle, char optionId)"
        "bool pascal QueryOrToggleOption(bool toggle, byte optionId)")

    # Yes to a question that asks for Y: a gamepad has only an Enter.
    dk_change(script2.c "          scancode = AwaitInput();
" "          scancode = AwaitInput();
          if (scancode == SCANCODE_ENTER && numKeyCodes && keyCodes[0] == SCANCODE_Y)
          {
            scancode = SCANCODE_Y;
          }
")

    # Only the reading of the input is left of the player.
    dk_cut(player.c "/** Handle shooting" "/** Pace the game and update the player" "")
    dk_change(player.c "    // If there was no keyboard input, poll" "    dk_enter_at_teleporter();

    // If there was no keyboard input, poll")
    dk_change(player.c "  WaitTicks(12 - gmSpeedIndex);" "  dk_frame_wait(12 - gmSpeedIndex);")

    dk_cut(main.c "static void InitSubsystems(void)
{" "bool ShowIntroVideo(void)" "static void InitSubsystems(void)
{
  ReadOptionsFile();
  LoadSoundEffects();
  SetVideoMode(0xD);
  LoadCommonSprites();
  InitParticleSystem();
  AllocateBackdropOffsetTable();
  LoadStatusIcons();
}


")
    dk_cut(main.c "int main(int argc, char** argv)" "" [==[void DK_Main(void)
{
  LoadGroupFileDict();
  Initialize();
  RunMainLoop(false);
  Quit("");
}
]==])
    dk_change(main.c "          WriteSavedGame('0' + menuSelection);" "          WriteSavedGame('0' + menuSelection);
          dk_saved(menuSelection - 1);")
    dk_change(main.c "static void ResetGameState(void)
{
  int i;
" "static void ResetGameState(void)
{
  int i;

  dk_logic_reset();
")
    dk_change(main.c "bdAddressAdjust = 0;" "")
    dk_change(main.c "gmWaterAreasPresent = false;" "")
    dk_change(main.c "    HUD_DrawBossHealthBar(gmBossHealth);" "    HUD_DrawBossHealthBar(dk_boss_health());")
    dk_change(main.c "  GiveScore(0);
" "  GiveScore(0);
  dk_hud_forget();
")
    dk_change(main.c "  SpawnLevelActors();
" "  SpawnLevelActors();
  dk_note_level();
")

    # Only a real change touches the file that the compiler reads.
    foreach(name ${names})
        execute_process(COMMAND ${CMAKE_COMMAND} -E copy_if_different ${DK_NEW}/${name} ${folder}/shell/${name})
    endforeach()
    # Both include the other files of the folder.
    set(DK_SHELL_SRCS ${folder}/shell/unit1.c ${folder}/shell/unit2.c PARENT_SCOPE)
    set(DK_SHELL_DIR ${folder}/shell PARENT_SCOPE)
endfunction()

# Compiled with dk_shell.h in front, like the two above.
set(DK_BRIDGE_SRCS ${DK_BASE}/port/dk_logic.c ${DK_BASE}/port/dk_vars.c)
set(DK_PORT_SRCS)
foreach(name audio ega files flic script settings shell stats)
    list(APPEND DK_PORT_SRCS ${DK_BASE}/port/dk_${name}.c)
endforeach()
set(DK_OPL_SRCS ${DK_BASE}/opl2/adlibemu.c)
# Rigel's #include "base/warnings.hpp" is found from src/.
set(DK_INCS ${DK_BASE}/port ${DK_BASE}/opl2)
set(DK_RIGEL_INCS ${DK_BASE}/rigel/src)
set(DK_RIGEL_OPTIONS -std=gnu17 -w -include ${DK_BASE}/port/rg_names.h)
# Turbo C's char here is unsigned, and its functions forget to return.
set(DK_SHELL_OPTIONS -std=gnu17 -w -fpermissive -funsigned-char -fno-strict-aliasing -include ${DK_BASE}/port/dk_shell.h
    -I${DK_BASE} -I${DK_BASE}/shim)
