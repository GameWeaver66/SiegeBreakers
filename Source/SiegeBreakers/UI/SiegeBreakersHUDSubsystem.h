// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SiegeBreakersHUDSubsystem.generated.h"

class APawn;
class AController;
class APlayerController;
class USiegeBreakersHUDWidget;

/**
 *  Puts the in-game HUD (health bar + ammo) on screen for the player sitting at this PC.
 *
 *  Same approach as the pause menu: whenever our own player takes control of a character, we make sure their
 *  player controller has a HUD widget. No teammate Blueprint needs changing. The main menu map is skipped.
 *  The widget itself follows whatever character the player controls, so respawning needs nothing extra.
 */
UCLASS()
class USiegeBreakersHUDSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

protected:

	/** The engine calls this whenever any character changes controller; we look for our own local player */
	UFUNCTION()
	void HandlePawnControllerChanged(APawn* Pawn, AController* Controller);

	// Weak pointers: these live in the map's world, and must be free to go away when the map changes

	TWeakObjectPtr<APlayerController> HUDController;
	TWeakObjectPtr<USiegeBreakersHUDWidget> HUDWidget;
};
