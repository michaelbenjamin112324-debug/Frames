#include "BLCloth.h"
#include "ChaosClothAsset/ClothAssetBase.h"
#include "ChaosClothAsset/CollectionClothFacade.h"
#include "GeometryCollection/ManagedArrayCollection.h"

TArray<int32> UBLClothTools::CornersAbove(const UObject* Cloth, float Height)
{
	TArray<int32> Out;
	const UChaosClothAssetBase* Asset = Cast<UChaosClothAssetBase>(Cloth);
	if (!Asset || Asset->GetCollections(0).IsEmpty()) { return Out; }
	const UE::Chaos::ClothAsset::FCollectionClothConstFacade Facade(Asset->GetCollections(0)[0]);
	const TConstArrayView<FVector3f> Corners = Facade.GetSimPosition3D();
	for (int32 Index = 0; Index < Corners.Num(); ++Index) { if (Corners[Index].Z > Height) { Out.Add(Index); } }
	return Out;
}
