// Copyright Steve Streeting 2020 onwards
// Released under the MIT license
#include "StevesUI/InputImage.h"

#include "EnhancedInputSubsystems.h"
#include "StevesGameSubsystem.h"
#include "StevesUEHelpers.h"
#include "Blueprint/WidgetTree.h"
#include "InputAction.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	class SInputImage
		: public SImage
	{

	public:
		TFunction<void()> OnPaintingCallback = []{};
		
		SLATE_BEGIN_ARGS( SInputImage )
				: _Image( FCoreStyle::Get().GetDefaultBrush() )
				  , _ColorAndOpacity( FLinearColor::White )
				  , _FlipForRightToLeftFlowDirection( false )
			{ }

			/** Image resource */
			SLATE_ATTRIBUTE(const FSlateBrush*, Image)

			/** Color and opacity */
			SLATE_ATTRIBUTE(FSlateColor, ColorAndOpacity)

			/** When specified, ignore the brushes size and report the DesiredSizeOverride as the desired image size. */
			SLATE_ATTRIBUTE(TOptional<FVector2D>, DesiredSizeOverride)

			/** Flips the image if the localization's flow direction is RightToLeft */
			SLATE_ARGUMENT( bool, FlipForRightToLeftFlowDirection )

			/** Invoked when the mouse is pressed in the widget. */
			SLATE_EVENT(FPointerEventHandler, OnMouseButtonDown)
		SLATE_END_ARGS()

		void Construct( const FArguments& InArgs )
		{
			SImage::FArguments BaseArgs;
			BaseArgs._Image = InArgs._Image;
			BaseArgs._ColorAndOpacity = InArgs._ColorAndOpacity;
			BaseArgs._FlipForRightToLeftFlowDirection = InArgs._FlipForRightToLeftFlowDirection;
			BaseArgs._DesiredSizeOverride = InArgs._DesiredSizeOverride;
			BaseArgs._OnMouseButtonDown = InArgs._OnMouseButtonDown;
		
			SImage::Construct(BaseArgs);
		}

		virtual int32 OnPaint(const FPaintArgs& Args,
			const FGeometry& AllottedGeometry,
			const FSlateRect& MyCullingRect,
			FSlateWindowElementList& OutDrawElements,
			int32 LayerId,
			const FWidgetStyle& InWidgetStyle,
			bool bParentEnabled) const override
		{
			OnPaintingCallback();
			return SImage::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
		}

	};


}




TSharedRef<SWidget> UInputImage::RebuildWidget()
{
PRAGMA_DISABLE_DEPRECATION_WARNINGS
	TSharedPtr<SInputImage> TheImage = SNew(SInputImage)
			.FlipForRightToLeftFlowDirection(bFlipForRightToLeftFlowDirection);
PRAGMA_ENABLE_DEPRECATION_WARNINGS

	MyImage = TheImage;
    auto GS = GetStevesGameSubsystem(GetWorld());
    if (GS && !bSubbedToInputEvents)
    {
        bSubbedToInputEvents = true;
        GS->OnInputModeChanged.AddUniqueDynamic(this, &UInputImage::OnInputModeChanged);
        GS->OnButtonInputModeChanged.AddUniqueDynamic(this, &UInputImage::OnInputModeChanged);
        GS->OnAxisInputModeChanged.AddUniqueDynamic(this, &UInputImage::OnInputModeChanged);
    }
	TheImage->OnPaintingCallback = [this]()
	{
		OnSlatePaint();	
	};
    UpdateImage();

    return MyImage.ToSharedRef();
}

void UInputImage::OnInputModeChanged(int ChangedPlayerIdx, EInputMode InputMode)
{
    if (ChangedPlayerIdx == PlayerIndex)
    {
        // Delay update, in case multiple received in short succession
        MarkImageDirty();
        // auto GS = GetStevesGameSubsystem(GetWorld());
        // UE_LOG(LogTemp, Warning, TEXT("Updating image for input mode change: %s Button device: %s"),
        //     *UEnum::GetValueAsString(InputMode),
        //     *UEnum::GetValueAsString(GS->GetLastInputButtonPressed(ChangedPlayerIdx)));
    }
}

void UInputImage::OnEnhancedInputMappingsChanged()
{
    MarkImageDirty();
}

void UInputImage::SetCustomTheme(UUiTheme* Theme)
{
    CustomTheme = Theme;
    UpdateImage();
}

void UInputImage::BeginDestroy()
{
    Super::BeginDestroy();
    
    auto GS = GetStevesGameSubsystem(GetWorld());
    if (GS)
    {
        GS->OnInputModeChanged.RemoveAll(this);
        GS->OnButtonInputModeChanged.RemoveAll(this);
        GS->OnAxisInputModeChanged.RemoveAll(this);
    }
}

void UInputImage::SetVisibility(ESlateVisibility InVisibility)
{
    Super::SetVisibility(InVisibility);

    switch(InVisibility)
    {
    case ESlateVisibility::Collapsed:
    case ESlateVisibility::Hidden:
        break;
    default:
    case ESlateVisibility::Visible: 
    case ESlateVisibility::HitTestInvisible:
    case ESlateVisibility::SelfHitTestInvisible:
        // Make sure we update when our visibility is changed
        UpdateImage();
        break;
    };
}

void UInputImage::SetFromAction(FName Name)
{
    BindingType = EInputBindingType::Action;
    ActionOrAxisName = Name;
    UpdateImage();
	
	// Enhanced input now has a mappings rebuilt hook which we can use (Since July 2022)
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetOwningLocalPlayer()))
	{
		Subsystem->ControlMappingsRebuiltDelegate.RemoveAll(this);
	}
	
}

void UInputImage::SetFromAxis(FName Name)
{
    BindingType = EInputBindingType::Axis;
    ActionOrAxisName = Name;
    UpdateImage();
	
	// Enhanced input now has a mappings rebuilt hook which we can use (Since July 2022)
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetOwningLocalPlayer()))
	{
		Subsystem->ControlMappingsRebuiltDelegate.RemoveAll(this);
	}
}

void UInputImage::SetFromKey(FKey K)
{
    BindingType = EInputBindingType::Key;
    Key = K;
    UpdateImage();
	
	// Enhanced input now has a mappings rebuilt hook which we can use (Since July 2022)
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetOwningLocalPlayer()))
	{
		Subsystem->ControlMappingsRebuiltDelegate.RemoveAll(this);
	}

}

void UInputImage::SetFromInputAction(UInputAction* Action)
{
    BindingType = EInputBindingType::EnhancedInputAction;
    InputAction = Action;
    UpdateImage();
	
	// Enhanced input now has a mappings rebuilt hook which we can use (Since July 2022)
	// This callback deals with both mapping changes and user customisations
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetOwningLocalPlayer()))
	{
		Subsystem->ControlMappingsRebuiltDelegate.AddUniqueDynamic(this, &UInputImage::OnEnhancedInputMappingsChanged);
	}

}

void UInputImage::SetFromInputActionMapping(const FName& InMappingName)
{
	BindingType = EInputBindingType::EnhancedInputActionMapping;
	InputAction.Reset();
	MappingName = InMappingName;
	UpdateImage();
	
	// Enhanced input now has a mappings rebuilt hook which we can use (Since July 2022)
	// This callback deals with both mapping changes and user customisations
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetOwningLocalPlayer()))
	{
		Subsystem->ControlMappingsRebuiltDelegate.AddUniqueDynamic(this, &UInputImage::OnEnhancedInputMappingsChanged);
	}

	
}

void UInputImage::OnSlatePaint()
{
	if (IsValid(this) && IsValid(GetOuter()))
	{
		// Assume paint at 60hz for the sake of argument
		const float DeltaTime = UGameplayStatics::GetWorldDeltaSeconds(GetOwningPlayer());
		if (bIsDirty)
		{
			if (DelayUpdate > 0)
			{
				DelayUpdate -= DeltaTime;
				if (DelayUpdate <= 0)
				{
					UpdateImage();
				}
			}
			else
			{
				UpdateImage();
			}
		}
		else if (bAlwaysTick && DelayUpdate > 0)
		{
			// Count down to next auto-dirty
			DelayUpdate -= DeltaTime;
			if (DelayUpdate <= 0)
			{
				UpdateImage();
			}
		}
	}

}

void UInputImage::UpdateImage()
{
    auto GS = GetStevesGameSubsystem(GetWorld());
    if (GS)
    {
        UPaperSprite* Sprite = nullptr;
        if (BindingType == EInputBindingType::EnhancedInputAction && !InputAction.IsNull())
        {
            if (auto IA = InputAction.LoadSynchronous())
            {
                Sprite = GS->GetInputImageSpriteFromEnhancedInputAction(IA, DevicePreference, PlayerIndex, GetOwningPlayer(), CustomTheme, bSearchInactiveMappingContexts);
            }
        }
    	else if (BindingType == EInputBindingType::EnhancedInputActionMapping && MappingName != NAME_None)
    	{
    		Sprite = GS->GetInputImageSpriteFromEnhancedInputActionMapping(MappingName, PlayerIndex, GetOwningPlayer(), CustomTheme);
    	}
        else
        {
            Sprite = GS->GetInputImageSprite(BindingType, ActionOrAxisName, Key, DevicePreference, PlayerIndex, CustomTheme);    
        }
        
        if (Sprite)
        {
            if (bHiddenBecauseBlank || bOverrideHiddenState)
            {
                // Use Internal so as not to recurse back here
                SetVisibilityInternal(OldVisibility);
                bHiddenBecauseBlank = false;
            }
            // Match size is needed incase size has changed
            // Need to make it update region in case inside a scale box or something else that needs to adjust
            SetBrushFromAtlasInterface(Sprite, true);
        }
        else
        {
            if (IsVisible())
            {
                bHiddenBecauseBlank = true;
                OldVisibility = GetVisibility();
                // Use Internal so as not to recurse back here
                SetVisibilityInternal(ESlateVisibility::Hidden);
            }
        }
    }
    bIsDirty = false;
    DelayUpdate = 0;
	
	if (bAlwaysTick)
	{
		// Cycle the delay constantly and mark dirty again
		DelayUpdate = UpdateDelay;
	}
}

void UInputImage::MarkImageDirty()
{
    bIsDirty = true;

	if (UpdateDelay > 0)
    {
        DelayUpdate = UpdateDelay;
    }
}


void UInputImage::FinishDestroy()
{
	
	// Enhanced input now has a mappings rebuilt hook which we can use (Since July 2022)
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetOwningLocalPlayer()))
	{
		Subsystem->ControlMappingsRebuiltDelegate.RemoveAll(this);
	}

	Super::FinishDestroy();
}



