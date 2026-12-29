// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// In front of rigel's files (-include). Rigel's game logic and the code from
// Duke2Reconstructed around it are two halves of one program, and many
// functions exist in both with other parameters: rigel's get RG_ in front.

#define Sign RG_Sign
#define RandomNumber RG_RandomNumber
#define MM_Init RG_MM_Init
#define MM_PushChunk RG_MM_PushChunk
#define InitParticleSystem RG_InitParticleSystem
#define SpawnParticles RG_SpawnParticles
#define UpdateAndDrawParticles RG_UpdateAndDrawParticles
#define ClearParticles RG_ClearParticles
#define GiveScore RG_GiveScore
#define Map_DestroySection RG_Map_DestroySection
#define DamagePlayer RG_DamagePlayer
#define InstaKillPlayer RG_InstaKillPlayer
#define CheckWorldCollision RG_CheckWorldCollision
#define AreSpritesTouching RG_AreSpritesTouching
#define ApplyWorldCollision RG_ApplyWorldCollision
#define FindPlayerShotInRect RG_FindPlayerShotInRect
#define PlaySoundIfOnScreen RG_PlaySoundIfOnScreen
#define IsActorOnScreen RG_IsActorOnScreen
#define IsSpriteOnScreen RG_IsSpriteOnScreen
#define Boss3_IsTouchingPlayer RG_Boss3_IsTouchingPlayer
#define PlayerInRange RG_PlayerInRange
#define SpawnEffect RG_SpawnEffect
#define SpawnDestructionEffects RG_SpawnDestructionEffects
#define SpawnBurnEffect RG_SpawnBurnEffect
#define SpawnPlayerShot RG_SpawnPlayerShot
#define SpawnActor RG_SpawnActor
#define SpawnActorInSlot RG_SpawnActorInSlot
#define InitActorState RG_InitActorState
#define UpdatePlayer RG_UpdatePlayer
#define UpdateMovingMapParts RG_UpdateMovingMapParts
#define UpdateAndDrawActors RG_UpdateAndDrawActors
#define UpdateAndDrawPlayerShots RG_UpdateAndDrawPlayerShots
#define UpdateAndDrawEffects RG_UpdateAndDrawEffects
#define UpdateAndDrawTileDebris RG_UpdateAndDrawTileDebris
#define UpdateAndDrawGame RG_UpdateAndDrawGame
#define TestShotCollision RG_TestShotCollision
#define HandleActorShotCollision RG_HandleActorShotCollision
#define ResetEffectsAndPlayerShots RG_ResetEffectsAndPlayerShots
#define ResetGameState RG_ResetGameState
#define CenterViewOnPlayer RG_CenterViewOnPlayer
#define SpawnLevelActors RG_SpawnLevelActors
#define Map_GetTile RG_Map_GetTile
#define Map_SetTile RG_Map_SetTile
#define RaiseError RG_RaiseError
#define ShowInGameMessage RG_ShowInGameMessage
#define ShowLevelSpecificHint RG_ShowLevelSpecificHint
#define ShowTutorial RG_ShowTutorial
#define DrawActor RG_DrawActor
#define DrawWaterArea RG_DrawWaterArea
#define DrawTileDebris RG_DrawTileDebris
#define SetPixel RG_SetPixel
#define HUD_ShowOnRadar RG_HUD_ShowOnRadar
#define AddInventoryItem RG_AddInventoryItem
#define RemoveFromInventory RG_RemoveFromInventory
#define SetScreenShift RG_SetScreenShift
#define PlaySound RG_PlaySound
#define StopMusic RG_StopMusic
