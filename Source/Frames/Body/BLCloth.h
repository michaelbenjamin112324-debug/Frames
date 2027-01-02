#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "BLCloth.generated.h"

/** For Tools/make_cloth.py: the cloth asset numbers its corners its own way. */
UCLASS()
class FRAMES_API UBLClothTools : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** The corners of a cloth asset that lie higher than this. */
	UFUNCTION(BlueprintCallable, Category = "Frames")
	static TArray<int32> CornersAbove(const UObject* Cloth, float Height);
};
