// Copyright Epic Games, Inc. All Rights Reserved.

#include "UI/SiegeBreakersHUDWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "GameFramework/Pawn.h"
#include "Styling/SlateBrush.h"
#include "UObject/UnrealType.h"

namespace SiegeHUD
{
	/**
	 *  Reads a number variable (float, double or int) from a Blueprint by name, e.g. "Ammo".
	 *  Blueprint variables aren't visible to C++ directly, so we look them up by name (case doesn't matter).
	 */
	bool ReadNumber(const UObject* Object, FName Name, double& OutValue)
	{
		const FNumericProperty* Property = CastField<FNumericProperty>(Object->GetClass()->FindPropertyByName(Name));
		if (!Property)
		{
			return false;
		}

		const void* Value = Property->ContainerPtrToValuePtr<void>(Object);
		OutValue = Property->IsFloatingPoint() ? Property->GetFloatingPointPropertyValue(Value) : static_cast<double>(Property->GetSignedIntPropertyValue(Value));
		return true;
	}

	/** Same, for a true/false variable */
	bool ReadBool(const UObject* Object, FName Name, bool& OutValue)
	{
		const FBoolProperty* Property = CastField<FBoolProperty>(Object->GetClass()->FindPropertyByName(Name));
		if (!Property)
		{
			return false;
		}

		OutValue = Property->GetPropertyValue_InContainer(Object);
		return true;
	}

	/** A plain solid-colour brush (no texture), for the bar's background and fill */
	FSlateBrush SolidBrush(const FLinearColor& Color)
	{
		FSlateBrush Brush;
		Brush.DrawAs = ESlateBrushDrawType::Box;
		Brush.TintColor = FSlateColor(Color);
		return Brush;
	}

	/** Pins a widget to a screen corner. Corner (0,1) = bottom left, (1,1) = bottom right. */
	void PinToCorner(UCanvasPanelSlot* Slot, const FVector2D& Corner, const FVector2D& Size, float EdgeOffset)
	{
		Slot->SetAnchors(FAnchors(Corner.X, Corner.Y));
		Slot->SetAlignment(Corner); // the widget's own matching corner sits on the anchor
		Slot->SetAutoSize(false);
		Slot->SetSize(Size);

		// Move in from the edges: right edge -> move left, bottom edge -> move up
		Slot->SetPosition(FVector2D(Corner.X > 0.5f ? -EdgeOffset : EdgeOffset, Corner.Y > 0.5f ? -EdgeOffset : EdgeOffset));
	}
}

TSharedRef<SWidget> USiegeBreakersHUDWidget::RebuildWidget()
{
	// No widget asset, so we make the widget tree ourselves (same trick as the menus)
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	}

	if (!WidgetTree->RootWidget)
	{
		BuildLayout();
	}

	return Super::RebuildWidget();
}

void USiegeBreakersHUDWidget::BuildLayout()
{
	// A canvas covering the whole screen lets us pin things to corners
	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("HUDCanvas"));
	WidgetTree->RootWidget = Canvas;

	// ---- Health bar (bottom left): black outline (a border with padding) around two stacked bars ----
	//   back:  white "just lost" bar on a dark background
	//   front: red health bar with a see-through background, so the white shows past the end of the red
	UBorder* Outline = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("HealthOutline"));
	HealthOutline = Outline;
	Outline->SetBrushColor(HealthOutlineColor);
	Outline->SetPadding(FMargin(HealthOutlineThickness));

	UOverlay* Bars = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("HealthBars"));
	Outline->SetContent(Bars);

	auto MakeBar = [this, Bars](const FName Name, const FLinearColor& Background, const FLinearColor& Fill)
	{
		UProgressBar* Bar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), Name);
		FProgressBarStyle BarStyle = Bar->GetWidgetStyle();
		BarStyle.BackgroundImage = SiegeHUD::SolidBrush(Background);
		BarStyle.FillImage = SiegeHUD::SolidBrush(FLinearColor::White); // tinted by FillColorAndOpacity below
		BarStyle.MarqueeImage = SiegeHUD::SolidBrush(FLinearColor::White);
		Bar->SetWidgetStyle(BarStyle);
		Bar->SetFillColorAndOpacity(Fill);
		Bar->SetPercent(1.0f);

		UOverlaySlot* BarSlot = Bars->AddChildToOverlay(Bar);
		BarSlot->SetHorizontalAlignment(HAlign_Fill);
		BarSlot->SetVerticalAlignment(VAlign_Fill);
		return Bar;
	};

	HealthLostBar = MakeBar(TEXT("HealthLostBar"), HealthEmptyColor, HealthLostColor);
	HealthBar = MakeBar(TEXT("HealthBar"), FLinearColor::Transparent, HealthFillColor);

	SiegeHUD::PinToCorner(Canvas->AddChildToCanvas(Outline), FVector2D(0.0f, 1.0f), HealthBarSize, EdgeOffset);

	// ---- Ammo box (bottom right): solid box with centred text ----
	AmmoBox = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("AmmoBox"));
	AmmoBox->SetBrushColor(AmmoBoxColor);
	AmmoBox->SetHorizontalAlignment(HAlign_Center);
	AmmoBox->SetVerticalAlignment(VAlign_Center);

	AmmoText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("AmmoText"));
	AmmoText->SetColorAndOpacity(FSlateColor(AmmoTextColor));
	AmmoText->SetJustification(ETextJustify::Center);
	FSlateFontInfo Font = AmmoText->GetFont();
	Font.Size = AmmoFontSize;
	AmmoText->SetFont(Font);
	AmmoBox->SetContent(AmmoText);

	SiegeHUD::PinToCorner(Canvas->AddChildToCanvas(AmmoBox), FVector2D(1.0f, 1.0f), AmmoBoxSize, EdgeOffset);

	// ---- Fade layer: black, covering the whole screen, on top of everything ----
	FadeLayer = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("FadeLayer"));
	FadeLayer->SetBrushColor(FLinearColor(0.0f, 0.0f, 0.0f, FadeAlpha));
	UCanvasPanelSlot* FadeSlot = Canvas->AddChildToCanvas(FadeLayer);
	FadeSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f)); // stretch to all four edges
	FadeSlot->SetOffsets(FMargin(0.0f));

	// The HUD never takes mouse clicks
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void USiegeBreakersHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!HealthBar || !HealthLostBar || !HealthOutline || !AmmoBox || !AmmoText || !FadeLayer)
	{
		return;
	}

	APawn* Pawn = GetOwningPlayerPawn();

	// ---- Death/respawn fade ----
	// Dead (or no character yet): fade to black. Alive: fade back in.
	bool bDead = false;
	if (Pawn)
	{
		SiegeHUD::ReadBool(Pawn, TEXT("isDead"), bDead);
	}
	const bool bAlive = Pawn && !bDead;
	FadeAlpha = bAlive
		? FMath::FInterpConstantTo(FadeAlpha, 0.0f, InDeltaTime, 1.0f / FMath::Max(FadeInTime, 0.01f))
		: FMath::FInterpConstantTo(FadeAlpha, 1.0f, InDeltaTime, 1.0f / FMath::Max(FadeOutTime, 0.01f));
	FadeLayer->SetBrushColor(FLinearColor(0.0f, 0.0f, 0.0f, FadeAlpha));
	FadeLayer->SetVisibility(FadeAlpha > 0.0f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);

	// Health and ammo only show while you're alive
	HealthOutline->SetVisibility(bAlive ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (!bAlive)
	{
		AmmoBox->SetVisibility(ESlateVisibility::Collapsed);
		if (!Pawn)
		{
			LastPawn.Reset();
		}
		return;
	}

	// ---- Health ----
	double Health = 0.0;
	double MaxHealth = 0.0;
	if (SiegeHUD::ReadNumber(Pawn, TEXT("health"), Health) && SiegeHUD::ReadNumber(Pawn, TEXT("MaxHealth"), MaxHealth) && MaxHealth > 0.0)
	{
		const float TargetPercent = FMath::Clamp(static_cast<float>(Health / MaxHealth), 0.0f, 1.0f);

		if (LastPawn.Get() != Pawn)
		{
			// New character (spawn/respawn): show its health right away, no sliding
			DisplayedHealthPercent = TargetPercent;
			DisplayedLostPercent = TargetPercent;
			LostDelayRemaining = 0.0f;
		}
		else
		{
			// A new hit restarts the white strip's wait
			if (TargetPercent < LastTargetPercent)
			{
				LostDelayRemaining = HealthLostDelay;
			}

			// Red slides toward the real health
			DisplayedHealthPercent = FMath::FInterpTo(DisplayedHealthPercent, TargetPercent, InDeltaTime, HealthDrainSpeed);

			// White waits, then slides down to the red. It never sits below the red (healing pulls it up).
			LostDelayRemaining = FMath::Max(0.0f, LostDelayRemaining - InDeltaTime);
			if (LostDelayRemaining <= 0.0f)
			{
				DisplayedLostPercent = FMath::FInterpTo(DisplayedLostPercent, DisplayedHealthPercent, InDeltaTime, HealthLostDrainSpeed);
			}
			DisplayedLostPercent = FMath::Max(DisplayedLostPercent, DisplayedHealthPercent);
		}
		LastTargetPercent = TargetPercent;

		HealthLostBar->SetPercent(DisplayedLostPercent);
		HealthBar->SetPercent(DisplayedHealthPercent);
	}
	LastPawn = Pawn;

	// ---- Ammo ----
	double Ammo = 0.0;
	double MaxAmmo = 0.0;
	if (!SiegeHUD::ReadNumber(Pawn, TEXT("Ammo"), Ammo) || !SiegeHUD::ReadNumber(Pawn, TEXT("MaxAmmo"), MaxAmmo))
	{
		AmmoBox->SetVisibility(ESlateVisibility::Collapsed); // this class has no ammo
		return;
	}
	AmmoBox->SetVisibility(ESlateVisibility::HitTestInvisible);

	bool bReloading = false;
	SiegeHUD::ReadBool(Pawn, TEXT("isReloading"), bReloading);

	const FString AmmoString = bReloading
		? TEXT("RELOADING")
		: FString::Printf(TEXT("%d / %d"), FMath::RoundToInt(Ammo), FMath::RoundToInt(MaxAmmo));

	if (AmmoString != LastAmmoString)
	{
		AmmoText->SetText(FText::FromString(AmmoString));

		if (bReloading != bLastReloading || LastAmmoString.IsEmpty())
		{
			FSlateFontInfo Font = AmmoText->GetFont();
			Font.Size = bReloading ? ReloadingFontSize : AmmoFontSize;
			AmmoText->SetFont(Font);
		}

		LastAmmoString = AmmoString;
		bLastReloading = bReloading;
	}
}
