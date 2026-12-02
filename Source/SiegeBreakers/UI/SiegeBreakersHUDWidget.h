// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SiegeBreakersHUDWidget.generated.h"

class UBorder;
class UProgressBar;
class UTextBlock;

/**
 *  The in-game HUD, built entirely in C++ like the menus (no widget asset).
 *
 *    Bottom left:  health bar with an outline; drains smoothly when you take damage.
 *    Bottom right: ammo box showing "Ammo / MaxAmmo" (or "RELOADING").
 *
 *  Both are pinned to a screen corner with a fixed offset, and Unreal's DPI scaling resizes them with the
 *  resolution, so the layout looks the same on any screen size.
 *
 *  Every frame it reads these variables straight off the character you control (they are replicated, so this
 *  works the same on the host and on clients):
 *    health, MaxHealth            (BP_Character)
 *    Ammo, MaxAmmo, isReloading   (class Blueprints like BP_Dwarf_Boltrunner)
 *  If a character has no Ammo variable, the ammo box is hidden. If you have no character, the whole HUD is hidden.
 *
 *  USiegeBreakersHUDSubsystem adds it to the screen.
 */
UCLASS()
class USiegeBreakersHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:

	// ---- Look (tweak here) ----

	/** Gap between the HUD elements and the screen edges */
	UPROPERTY(EditAnywhere, Category="HUD")
	float EdgeOffset = 40.0f;

	UPROPERTY(EditAnywhere, Category="HUD|Health")
	FVector2D HealthBarSize = FVector2D(350.0f, 30.0f);

	UPROPERTY(EditAnywhere, Category="HUD|Health")
	float HealthOutlineThickness = 3.0f;

	UPROPERTY(EditAnywhere, Category="HUD|Health")
	FLinearColor HealthOutlineColor = FLinearColor::Black;

	UPROPERTY(EditAnywhere, Category="HUD|Health")
	FLinearColor HealthEmptyColor = FLinearColor(0.05f, 0.05f, 0.05f, 1.0f);

	UPROPERTY(EditAnywhere, Category="HUD|Health")
	FLinearColor HealthFillColor = FLinearColor(0.8f, 0.05f, 0.05f, 1.0f);

	/** How fast the bar slides to the new value (higher = faster; 10 is roughly 0.3 seconds) */
	UPROPERTY(EditAnywhere, Category="HUD|Health")
	float HealthDrainSpeed = 10.0f;

	UPROPERTY(EditAnywhere, Category="HUD|Ammo")
	FVector2D AmmoBoxSize = FVector2D(160.0f, 60.0f);

	UPROPERTY(EditAnywhere, Category="HUD|Ammo")
	FLinearColor AmmoBoxColor = FLinearColor(0.08f, 0.08f, 0.08f, 1.0f);

	UPROPERTY(EditAnywhere, Category="HUD|Ammo")
	FLinearColor AmmoTextColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, Category="HUD|Ammo")
	int32 AmmoFontSize = 24;

	UPROPERTY(EditAnywhere, Category="HUD|Ammo")
	int32 ReloadingFontSize = 18;

protected:

	/** Builds the layout the first time the widget is shown, because there is no widget asset */
	virtual TSharedRef<SWidget> RebuildWidget() override;

	/** Reads health/ammo off our character and updates the bar and text */
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	void BuildLayout();

	UPROPERTY()
	TObjectPtr<UProgressBar> HealthBar;

	UPROPERTY()
	TObjectPtr<UBorder> AmmoBox;

	UPROPERTY()
	TObjectPtr<UTextBlock> AmmoText;

	/** What the bar currently shows (0-1); slides toward the real health each frame */
	float DisplayedHealthPercent = 1.0f;

	/** The character we showed last frame; when it changes (spawn/respawn) the bar jumps instead of sliding */
	TWeakObjectPtr<APawn> LastPawn;

	/** Last ammo text we set, so we only rebuild the text when it changes */
	FString LastAmmoString;
	bool bLastReloading = false;
};
