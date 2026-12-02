// Copyright Epic Games, Inc. All Rights Reserved.

#include "UI/SiegeBreakersHUDSubsystem.h"
#include "UI/SiegeBreakersHUDWidget.h"
#include "Networking/SiegeBreakersMenuPlayerController.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

void USiegeBreakersHUDSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// Fires on the host and on clients whenever a character gets a (new) controller, including our own spawn
	GetGameInstance()->GetOnPawnControllerChanged().AddDynamic(this, &USiegeBreakersHUDSubsystem::HandlePawnControllerChanged);
}

void USiegeBreakersHUDSubsystem::Deinitialize()
{
	GetGameInstance()->GetOnPawnControllerChanged().RemoveDynamic(this, &USiegeBreakersHUDSubsystem::HandlePawnControllerChanged);

	Super::Deinitialize();
}

void USiegeBreakersHUDSubsystem::HandlePawnControllerChanged(APawn* Pawn, AController* Controller)
{
	APlayerController* PlayerController = Cast<APlayerController>(Controller);

	// Only the player sitting at this PC (the host also has controllers for every remote player), not on the main menu
	if (!PlayerController || !PlayerController->IsLocalController() || PlayerController->IsA<ASiegeBreakersMenuPlayerController>())
	{
		return;
	}

	// Already showing a HUD for this controller (e.g. this is just a respawn)
	if (HUDController.Get() == PlayerController && HUDWidget.IsValid() && HUDWidget->IsInViewport())
	{
		return;
	}

	USiegeBreakersHUDWidget* Widget = CreateWidget<USiegeBreakersHUDWidget>(PlayerController, USiegeBreakersHUDWidget::StaticClass());
	if (!Widget)
	{
		return;
	}

	Widget->AddToViewport(0); // bottom layer: the pause menu (100) draws over it
	HUDController = PlayerController;
	HUDWidget = Widget;
}
