// Copyright Steve Streeting 2020 onwards
// Released under the MIT license

#pragma once

#include "CoreMinimal.h"
#include "StevesBalancedRandomStream.h"
#include "Kismet/BlueprintFunctionLibrary.h"

#include "StevesMathHelpers.h"
#include "Components/PanelSlot.h"
#include "StevesBPL.generated.h"

class UPanelWidget;
class UWidget;
/**
 * Blueprint library exposing various things in a Blueprint-friendly way e.g. using by-value FVectors so they can
 * be entered directly if required, rather than const& as in C++. Also use degrees not radians.
 */
UCLASS()
class STEVESUEHELPERS_API UStevesBPL : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	* Return whether a sphere overlaps a cone
	* @param ConeOrigin Origin of the cone
	* @param ConeDir Direction of the cone, must be normalised
	* @param ConeAngle Angle of the cone, in degrees
	* @param Distance Length of the cone
	* @param SphereCentre Centre of the sphere
	* @param SphereRadius Radius of the sphere
	* @return True if the sphere overlaps the cone
	*/
	UFUNCTION(BlueprintCallable, Category="StevesUEHelpers|Math")
	static bool SphereOverlapCone(FVector ConeOrigin, FVector ConeDir, float ConeAngle, float Distance, FVector SphereCentre, float SphereRadius)
	{
		return StevesMathHelpers::SphereOverlapCone(ConeOrigin, ConeDir, FMath::DegreesToRadians(ConeAngle*0.5f), Distance, SphereCentre, SphereRadius);
	}


	
	/**
	* Set the focus to a given widget "properly", which means that if this is a widget derived
	* from UFocusableWidget, it calls SetFocusProperly on it which allows a customised implementation.
    * @param Widget The widget to give focus to
	*/
	UFUNCTION(BlueprintCallable, Category="StevesUEHelpers|UI")
	static void SetWidgetFocus(UWidget* Widget);

	/**
	 * Insert a child widget at a specific index
	 * @param Parent The container widget
	 * @param Child The child widget to add
	 * @param AtIndex The index at which the new child should exist
	 * @returns The slot the child was inserted at
	 */
	UFUNCTION(BlueprintCallable, Category="StevesUEHelpers|UI")
	static UPanelSlot* InsertChildWidgetAt(UPanelWidget* Parent, UWidget* Child, int AtIndex = 0);

	UFUNCTION(BlueprintPure, Category="StevesUEHelpers|Random", meta=(NativeMakeFunc))
	static FStevesBalancedRandomStream MakeBalancedRandomStream(int64 Seed);

	UFUNCTION(BlueprintCallable, Category="StevesUEHelpers|Random")
	static float BalancedRandom(FStevesBalancedRandomStream& Stream) { return Stream.Rand(); }

	UFUNCTION(BlueprintCallable, Category="StevesUEHelpers|Random")
	static FVector2D BalancedRandom2D(FStevesBalancedRandomStream& Stream) { return Stream.Rand2D(); }

	UFUNCTION(BlueprintCallable, Category="StevesUEHelpers|Random")
	static FVector BalancedRandom3D(FStevesBalancedRandomStream& Stream) { return Stream.Rand3D(); }

	UFUNCTION(BlueprintCallable, Category="StevesUEHelpers|Random")
	static FVector BalancedRandomVector(FStevesBalancedRandomStream& Stream) { return Stream.RandUnitVector(); }

	UFUNCTION(BlueprintCallable, Category="StevesUEHelpers|Random")
	static FVector BalancedRandomPointInBox(FStevesBalancedRandomStream& Stream, const FVector& Min, const FVector& Max) { return Stream.RandPointInBox(FBox(Min, Max)); }

	
	/**
	 * Let the content streaming system know that there is a viewpoint other than a possessed camera that should be taken
	 * into account when deciding what to stream in. This can be useful when you're using a scene capture component,
	 * which if it's capturing a scene that isn't close to a player, can result in blurry textures.
	 * @param ViewOrigin The world space view point
	 * @param ScreenWidth The width in pixels of the screen being rendered
	 * @param FOV Horizontal field of view, in degrees
	 * @param BoostFactor How much to boost the LOD by (1 being normal, higher being higher detail)
	 * @param bOverrideLocation	Whether this is an override location, which forces the streaming system to ignore all other regular locations
	 * @param Duration How long the streaming system should keep checking this location (in seconds). 0 means just for the next Tick.
	 * @param ActorToBoost Optional pointer to an actor who's textures should have their streaming priority boosted
	 */
	UFUNCTION(BlueprintCallable, Category="StevesUEHelpers|Streaming")
	static void AddViewOriginToStreaming(const FVector& ViewOrigin,
	                                     float ScreenWidth,
	                                     float FOV,
	                                     float BoostFactor = 1.0f,
	                                     bool bOverrideLocation = false,
	                                     float Duration = 0.0f,
	                                     AActor* ActorToBoost = nullptr); 
	

	/**
	 * Force content streaming to update. Useful if you need things to stream in sooner than usual.
	 * @param DeltaTime The amount of time to tell the streaming system that has passed.
	 * @param bBlockUntilDone If true, this call will not return until the streaming system has updated
	 */
	UFUNCTION(BlueprintCallable, Category="StevesUEHelpers|Streaming")
	static void UpdateStreaming(float DeltaTime, bool bBlockUntilDone = false);
	
	/**
	 * Return whether texture streaming is complete for the given material
	 * @param Mat The material to test
	 */
	UFUNCTION(BlueprintCallable, Category="StevesUEHelpers|Streaming")
	static bool IsStreamingCompleteForMaterial(UMaterialInterface* Mat);

	/**
	 * Return whether texture streaming is complete for the given primitive
	 * @param Primitive The primitive to test
	 */
	UFUNCTION(BlueprintCallable, Category="StevesUEHelpers|Streaming")
	static bool IsStreamingCompleteForPrimitive(UPrimitiveComponent* Primitive);
	
	/**
	 * Forces streaming of the top-level mips for a material
	 * @param Mat The material
	 * @param Seconds The number of seconds that the best mips should be kept loaded
	 */
	UFUNCTION(BlueprintCallable, Category="StevesUEHelpers|Streaming")
	static void ForceStreamingForMaterial(UMaterialInterface* Mat, float Seconds = 2);

	/**
	 * Forces streaming of the top-level mips for a primitive
	 * @param Primitive The primitive
	 * @param Seconds The number of seconds that the best mips should be kept loaded
	 * @return 
	 */
	UFUNCTION(BlueprintCallable, Category="StevesUEHelpers|Streaming")
	static void ForceStreamingForPrimitive(UPrimitiveComponent* Primitive, float Seconds = 2);

	/// Calculate the perceived luminance of a colour using ITU BT.709 standard
	UFUNCTION(BlueprintCallable, Category="StevesUEHelpers|Colour")
	static float GetPerceivedLuminance(const FLinearColor& InColour);

	/// Calculate the perceived luminance of a colour using ITU BT.601 standard (more R & B)
	UFUNCTION(BlueprintCallable, Category="StevesUEHelpers|Colour")
	static float GetPerceivedLuminance2(const FLinearColor& InColour);

	
	/**
		 * Equivalent to FVector::HeadingAngle but for FVector2D
		 * @param Dir Input direction in 2D, does not need to be normalised
		 * @return 'Heading' angle between +/-PI. 0 is pointing down +X.
		 */
	UFUNCTION(BlueprintPure, Category="StevesUEHelpers|Math")
	static float HeadingAngle2D(const FVector2D& Dir);

	/**
	 * Find the angle between two 2D vectors
	 * @param DirA Input direction in 2D, does not need to be normalised
	 * @param DirB Input direction in 2D, does not need to be normalised
	 * @return Difference in heading angle, between +/-PI, positive is anti-clockwise. 0 means directions match.
	 */
	UFUNCTION(BlueprintPure, Category="StevesUEHelpers|Math")
	static float AngleBetween2D(const FVector2D& DirA, const FVector2D& DirB);

	UFUNCTION(BlueprintPure, Category="StevesUEHelpers|Project")
	static FString GetProjectVersion();
	
	/**
	 * Utility function to find an input widget based on an input direction. Unlike regular UI navigation,
	 * this supports a full 2D direction and not juse Left/Right/Up/Down
	 * @param FromWidget The widget to start from
	 * @param Direction The input direction
	 * @param InParent The parent container to search for widgets. This is because we can't use the internal Slate
	 * hit grid (it's inaccessible) so we have to check widgets manually
	 * @param AngleDegrees The angle to search for hits
	 * @return 
	 */
	UFUNCTION(BlueprintCallable, Category="StevesUEHelpers|UI")
	static UWidget* FindClosestWidgetInInputDirection(UWidget* FromWidget,
	                                                  const FVector2D& Direction,
	                                                  UPanelWidget* InParent,
	                                                  float AngleDegrees = 30);
	
};
