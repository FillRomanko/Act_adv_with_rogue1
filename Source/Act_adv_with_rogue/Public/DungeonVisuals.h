#pragma once
#include "RoomBase.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"

namespace Dungeon
{
inline void Paint(UStaticMeshComponent* Mesh, FLinearColor Color)
{
	auto* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/LevelPrototyping/Materials/M_FlatCol.M_FlatCol"));
	if (Base)
	{
		auto* Mat = UMaterialInstanceDynamic::Create(Base, Mesh);
		TArray<FMaterialParameterInfo> Vectors;
		TArray<FGuid> Ids;
		Base->GetAllVectorParameterInfo(Vectors,Ids);
		if (!Vectors.IsEmpty()) Mat->SetVectorParameterValue(Vectors[0].Name, Color);
		Mesh->SetMaterial(0, Mat);
	}
}

inline void Label(ARoomBase* Room, FVector Offset, const TCHAR* Text, FColor Color)
{
	Room->Signs.Add(FDungeonSign{Room, Offset, Text, FLinearColor(Color), true});
}

inline void Pickup(ARoomBase* Room, AActor* Actor, const TCHAR* Text, FLinearColor Tint)
{
	auto* Root = CastChecked<UStaticMeshComponent>(Actor->GetRootComponent());
	auto* Gem = NewObject<UStaticMeshComponent>(Actor);
	Gem->SetupAttachment(Root);
	Gem->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")));
	Gem->SetRelativeScale3D(FVector(.63f));
	Gem->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Gem->RegisterComponent();
	Paint(Gem, Tint);
	Room->Signs.Add(FDungeonSign{Actor, FVector(0,0,62), Text, Tint, false});
}
}
