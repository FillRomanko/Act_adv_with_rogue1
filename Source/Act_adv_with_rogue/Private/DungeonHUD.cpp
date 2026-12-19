#include "DungeonHUD.h"
#include "DungeonGameMode.h"
#include "RoomBase.h"
#include "PlayerCharacter.h"
#include "Engine/Canvas.h"

void ADungeonHUD::DrawHUD()
{
	Super::DrawHUD();
	auto* Mode = GetWorld()->GetAuthGameMode<ADungeonGameMode>();
	auto* Player = Cast<APlayerCharacter>(GetOwningPawn());
	if (!Mode || !Mode->CurrentRoom || !Player || !Canvas) return;
	const float X = Canvas->SizeX * .5f;
	const float Y = Canvas->SizeY * .5f;
	const FLinearColor Ink(.008f,.016f,.04f,.86f), Mint(.1f,1,.65f), Amber(1,.55f,.08f);
	DrawRect(Ink, 22, 22, 274, 84);
	DrawRect(Mint, 36, 87, 246*Player->GetHealthPercent(), 6);
	DrawText(FString::Printf(TEXT("HP %.0f / %.0f"),Player->CurrentHealth,Player->MaxHealth),Mint,36,32,nullptr,1.35f);
	DrawText(FString::Printf(TEXT("ROOM  %02d / %02d    %s"),Mode->CurrentRoomIndex,Mode->TotalRoomsToGenerate,
		Mode->CurrentRoom->Difficulty == ERoomDifficulty::Hard ? TEXT("HARD") : TEXT("NORMAL")),FLinearColor::White,36,59,nullptr,1.15f);
	float Line = 114;
	auto Status = [&](const TCHAR* Label, float Time, FLinearColor Tint){
		if (Time <= 0) return;
		DrawRect(Ink,22,Line,240,26);
		DrawText(FString::Printf(TEXT("%s   %.1fs"),Label,Time),Tint,36,Line+4,nullptr,1.2f);
		Line += 29;
	};
	Status(TEXT("SLOW TRAPS"),Player->EffectTime(EBuffType::SlowTraps),Mint);
	Status(TEXT("PHASE"),Player->EffectTime(EBuffType::PhaseThroughStatic),Mint);
	Status(TEXT("HEAVY"),Player->SlowTime(),Amber);
	// Draw markers after tone mapping so exposure and bloom cannot wash out text.
	TArray<FBox2D> Used;
	Used.Emplace(FVector2D(20,20),FVector2D(300,Line));
	for (const FDungeonSign& Sign : Mode->CurrentRoom->Signs)
	{
		auto* Anchor = Sign.Anchor.Get();
		if (!Anchor) continue;
		FVector2D Point;
		const FVector World = Anchor->GetActorLocation() + Sign.Offset;
		if (!PlayerOwner->ProjectWorldLocationToScreen(World, Point, true)) continue;
		if (Point.X < 0 || Point.X >= Canvas->SizeX || Point.Y < 0 || Point.Y >= Canvas->SizeY) continue;
		const float Scale = (Sign.bPortal ? 1.35f : 1.1f)*FMath::Clamp(Canvas->SizeY/720.f,.9f,2.f);
		float Width, Height;
		GetTextSize(Sign.Text, Width, Height, nullptr, Scale);
		const FVector2D Size(Width+20, Height+10);
		FVector2D Corner(Point.X-Size.X*.5, Point.Y-Size.Y);
		Corner.X = FMath::Clamp(Corner.X, 4., FMath::Max(4., Canvas->SizeX-Size.X-4.));
		for (int32 Try=0; Try<=Used.Num(); ++Try)
		{
			const FBox2D Box(Corner,Corner+Size);
			if (!Used.ContainsByPredicate([&](const FBox2D& B){return B.Intersect(Box);}))
			{
				if (Corner.Y < 2) break;
				Used.Add(Box);
				DrawRect(FLinearColor(.003f,.009f,.021f,.94f),Corner.X,Corner.Y,Size.X,Size.Y);
				DrawRect(Sign.Tint,Corner.X,Corner.Y,3,Size.Y);
				DrawText(Sign.Text,FLinearColor::White,Corner.X+11,Corner.Y+5,nullptr,Scale);
				break;
			}
			Corner.Y -= Size.Y+3;
		}
	}
	if (Mode->Result)
	{
		DrawRect(Ink,X-168,Y-42,336,84);
		DrawText(Mode->Result>0 ? TEXT("DAM SAVED") : TEXT("RUN FAILED"),Amber,X-108,Y-23,nullptr,3);
	}
}
