// Fill out your copyright notice in the Description page of Project Settings.


#include "Components/CustomMovementComponent.h"

#include "KismetTraceUtils.h"
#include "Kismet/KismetSystemLibrary.h"
#include "ClimbingSystem/ClimbingSystemCharacter.h"
#include "ClimbingSystem/DebugHelper.h"
#include "Components/CapsuleComponent.h"
#include "GenericPlatform/GenericPlatformCrashContext.h"
#include "Kismet/KismetMathLibrary.h"


void UCustomMovementComponent::BeginPlay()
{
	Super::BeginPlay();
	OwningPlayerAnimInstance = CharacterOwner->GetMesh()->GetAnimInstance();
	if(OwningPlayerAnimInstance)
	{
		OwningPlayerAnimInstance->OnMontageEnded.AddDynamic(this,&UCustomMovementComponent::OnClimbMontageEnded);
		OwningPlayerAnimInstance->OnMontageBlendingOut.AddDynamic(this,&UCustomMovementComponent::OnClimbMontageEnded);
	}
}

void UCustomMovementComponent::TickComponent(float DeltaTime, enum ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	/*TraceClimbableSurface();
	EyeHeightTrace(100.f);*/
}
void UCustomMovementComponent::OnMovementModeChanged(EMovementMode PreviousMovementMode, uint8 PreviousCustomMode)
{
	if(IsClimbing())
	{
		bOrientRotationToMovement = false;
		CharacterOwner->GetCapsuleComponent()->SetCapsuleHalfHeight(48.f);
	}

	if(PreviousMovementMode == MOVE_Custom && PreviousCustomMode == ECustomMovementMode::MOVE_Climb)
	{
		bOrientRotationToMovement = true;
		CharacterOwner->GetCapsuleComponent()->SetCapsuleHalfHeight(96.f);

		const FRotator DirtyRotation = UpdatedComponent->GetComponentRotation();
		const FRotator CleanStandRotation = FRotator(0.f,DirtyRotation.Yaw,0.f);
		UpdatedComponent->SetRelativeRotation(CleanStandRotation);
		
		StopMovementImmediately();
	}
	Super::OnMovementModeChanged(PreviousMovementMode, PreviousCustomMode);
}

void UCustomMovementComponent::PhysCustom(float deltaTime, int32 Iterations)
{
	if(IsClimbing())
	{
		PhysClimb(deltaTime,Iterations);
	}
	Super::PhysCustom(deltaTime, Iterations);
}

float UCustomMovementComponent::GetMaxSpeed() const
{
	if(IsClimbing())
	{
		return MaxClimbSpeed;
	}
	else
	{
		return Super::GetMaxSpeed();
	}
}

float UCustomMovementComponent::GetMaxAcceleration() const
{
	if(IsClimbing())
	{
		return MaxClimbAcceleration;
	}
	else
	{
		return Super::GetMaxAcceleration();
	}
}

FVector UCustomMovementComponent::ConstrainAnimRootMotionVelocity(const FVector& RootMotionVelocity,
	const FVector& CurrentVelocity) const
{
	const bool bIsPlayingRMMontage =
	IsFalling() && OwningPlayerAnimInstance && OwningPlayerAnimInstance->IsAnyMontagePlaying();

	if(bIsPlayingRMMontage)
	{
		return RootMotionVelocity;
	}
	else
	{
		return Super::ConstrainAnimRootMotionVelocity(RootMotionVelocity,CurrentVelocity);
	}
}

#pragma region ClimbTrace

TArray<FHitResult>UCustomMovementComponent::DoCapsuleTraceByMultiObject(const FVector& Start, const FVector& End,
                                                                         bool bShowDebugShape, bool bDrawPersistantShapes)
{
	
	TArray<AActor*> ActorsToIgnore;
	TArray<FHitResult> OutCapsuleTraceHitResults;
	EDrawDebugTrace::Type DebugTraceType = EDrawDebugTrace::None;

	if(bShowDebugShape)
	{
		DebugTraceType = EDrawDebugTrace::ForOneFrame;

		if(bDrawPersistantShapes)
		{
			DebugTraceType = EDrawDebugTrace::Persistent;
		}
	}
	
	UKismetSystemLibrary::CapsuleTraceMultiForObjects(this,
		Start,
		End,
		TraceRadius,
		TraceHalfHeight,
		ClimbSurfaceObjectTypes,
		false,ActorsToIgnore,
		DebugTraceType,
		OutCapsuleTraceHitResults,
		false);
	
	return OutCapsuleTraceHitResults;
}

//gets the value and does the trace
FHitResult UCustomMovementComponent::DoEyeHeightTrace(const FVector& Start, const FVector& End,
																		 bool bShowDebugShape, bool bDrawPersistantShapes)
{
	FHitResult OutHit;

	EDrawDebugTrace::Type DebugTraceType = EDrawDebugTrace::None;

	if(bShowDebugShape)
	{
		DebugTraceType = EDrawDebugTrace::ForOneFrame;

		if(bDrawPersistantShapes)
		{
			DebugTraceType = EDrawDebugTrace::Persistent;
		}
	}
	
	UKismetSystemLibrary::LineTraceSingleForObjects(
		this,
		Start,
		End,
		ClimbSurfaceObjectTypes,
		false,
		TArray<AActor*>(),
		DebugTraceType,
		OutHit,
		false);
	
	return OutHit;
}

#pragma endregion

#pragma region ClimbCore

void UCustomMovementComponent::ToggleClimbing(bool bCanClimb)
{
	if(bCanClimb)
	{
		if(CanStartClimbing())
		{
			Debugger::OnScreenDebug(-1,5.f,FColor::Red,TEXT("Can Climb"));
			//Start Climbing
			// StartClimbing();
			PlayClimbMontage(IdleToClimbMontage);
		}
		else
		{
			Debugger::OnScreenDebug(-1,5.f,FColor::Red,TEXT("Can Not Climb"));
			//Do not climb
		}
	}
	else
	{
		StopClimbing();
	}
}

bool UCustomMovementComponent::CanStartClimbing()
{
	if(IsFalling()) return false;
	if(!TraceClimbableSurface()) return false;
	if(!EyeHeightTrace(100.f).bBlockingHit) return false;
	
	return true;
}

bool UCustomMovementComponent::IsClimbing() const
{	
	return MovementMode == MOVE_Custom && CustomMovementMode == ECustomMovementMode::MOVE_Climb;
}

void UCustomMovementComponent::StartClimbing()
{
	SetMovementMode(MOVE_Custom, ECustomMovementMode::MOVE_Climb);
}

void UCustomMovementComponent::StopClimbing()
{
	SetMovementMode(MOVE_Falling);
}

void UCustomMovementComponent::PhysClimb(float deltaTime, int32 Iterations)
{
	if (deltaTime < MIN_TICK_TIME)
	{
		return;
	}

	/*Process all the climbable surfaces info*/
	TraceClimbableSurface();
	ProcessClimbableSurfaceInfo();

	if(CheckShouldStopClimbing() || CheckHasReachedTheFloor())
	{
		StopClimbing();
	}
	
	RestorePreAdditiveRootMotionVelocity();

	if( !HasAnimRootMotion() && !CurrentRootMotion.HasOverrideVelocity() )
	{
		
		CalcVelocity(deltaTime, 0.f, true, ClimbDownDeceleration);
	}

	ApplyRootMotionToVelocity(deltaTime);

	FVector OldLocation = UpdatedComponent->GetComponentLocation();
	const FVector Adjusted = Velocity * deltaTime;
	FHitResult Hit(1.f);
	
	//Handle climb rotation
	SafeMoveUpdatedComponent(Adjusted,  GetClimbRotation(deltaTime), true, Hit);

	if (Hit.Time < 1.f)
	{
		//adjust and try again
		HandleImpact(Hit, deltaTime, Adjusted);
		SlideAlongSurface(Adjusted, (1.f - Hit.Time), Hit.Normal, Hit, true);
	}

	if( !HasAnimRootMotion() && !CurrentRootMotion.HasOverrideVelocity() )
	{
		Velocity = (UpdatedComponent->GetComponentLocation() - OldLocation) / deltaTime;
	}

	/*Snap movement to climbable surfaces*/
	SnapMovementToClimableSurfaces(deltaTime);
	if (CheckHasReachedLedge())
	{
		// StopClimbing();
		PlayClimbMontage(ClimbToLedgeMontage);
	}
		
}

//Takes the value you give and pass it to the "DoEyeHeightTrace" to do the trace
FHitResult UCustomMovementComponent::EyeHeightTrace(float TraceDistance, float TraceStartOffset)
{
	
	const FVector ComponentLocation = UpdatedComponent->GetComponentLocation();
	const FVector EyeHeightOffset = UpdatedComponent->GetUpVector() * (CharacterOwner->BaseEyeHeight + TraceStartOffset);

	const FVector Start = ComponentLocation + EyeHeightOffset;
	const FVector End = Start + UpdatedComponent->GetForwardVector() * TraceDistance;

	return DoEyeHeightTrace(Start,End, true);
}

void UCustomMovementComponent::ProcessClimbableSurfaceInfo()
{
	ClimbableSurfaceResultLocation = FVector::Zero();
	ClimbableSurfaceResultNormal = FVector::Zero();

	if (CapsuleTraceHitResults.IsEmpty()) { return; }
	
	for (const FHitResult& TraceHitResult : CapsuleTraceHitResults)
	{
		ClimbableSurfaceResultLocation += TraceHitResult.ImpactPoint;
		ClimbableSurfaceResultNormal += TraceHitResult.ImpactNormal;
	}
	ClimbableSurfaceResultLocation /= CapsuleTraceHitResults.Num();
	ClimbableSurfaceResultNormal = ClimbableSurfaceResultNormal.GetSafeNormal();
	/*Debugger::OnScreenDebug(-1,5.f,FColor::Red,TEXT("ClimbableSurfaceLocation: ") + ClimbableSurfaceResultLocation.ToCompactString());
	Debugger::OnScreenDebug(-1,5.f,FColor::Cyan,TEXT("ClimbableSurfaceLocation: ") + ClimbableSurfaceResultNormal.ToCompactString());*/
}

bool UCustomMovementComponent::CheckShouldStopClimbing()
{
	if (CapsuleTraceHitResults.IsEmpty()) return false;
	const float DotResult = FVector::DotProduct(ClimbableSurfaceResultNormal, FVector::UpVector);
	const float DegreeDiff = FMath::RadiansToDegrees(FMath::Acos(DotResult));

	if (DegreeDiff <= 60.f)
	{
		return true;
	}
	
	return false;
}

bool UCustomMovementComponent::CheckHasReachedTheFloor()
{
	const FVector DownVector = -UpdatedComponent->GetUpVector();
	const FVector StartOffset = DownVector * 50.f;

	const FVector Start = UpdatedComponent->GetComponentLocation() + StartOffset;
	const FVector End = Start + DownVector;

	TArray<FHitResult> PossibleFloorHits = DoCapsuleTraceByMultiObject(Start, End, true);

	if(PossibleFloorHits.IsEmpty()) return false;

	for(const FHitResult& PossibleFloorHit:PossibleFloorHits)
	{	
		const bool bFloorReached =
		FVector::Parallel(-PossibleFloorHit.ImpactNormal,FVector::UpVector) &&
		GetUnrotatedVector().Z<-10.f;

		if(bFloorReached)
		{
			return true;
		}
	}

	return false;
}

FQuat UCustomMovementComponent::GetClimbRotation(float DeltaTime)
{	
	const FQuat CurrentQuat = UpdatedComponent->GetComponentQuat();

	if(HasAnimRootMotion() || CurrentRootMotion.HasOverrideVelocity())
	{
		return CurrentQuat;
	}

	const FQuat TargetQuat = FRotationMatrix::MakeFromX(-ClimbableSurfaceResultNormal).ToQuat();

	return FMath::QInterpTo(CurrentQuat,TargetQuat,DeltaTime,5.f);
}

void UCustomMovementComponent::SnapMovementToClimableSurfaces(float DeltaTime)
{
	const FVector ComponentForward = UpdatedComponent->GetForwardVector();
	const FVector ComponentLocation = UpdatedComponent->GetComponentLocation();

	const FVector ProjectedCharacterToSurface = 
	(ClimbableSurfaceResultLocation - ComponentLocation).ProjectOnTo(ComponentForward);

	const FVector SnapVector = -ClimbableSurfaceResultNormal * ProjectedCharacterToSurface.Length();

	const float UpwardOffset = 20.f; // Adjust this value to control how much higher you want to move the capsule
	FVector AdjustedSnapVector = SnapVector + FVector(0.f, 0.f, UpwardOffset);//this shit is not working change that shit back to normal now

	UpdatedComponent->MoveComponent(
	SnapVector*DeltaTime*MaxClimbSpeed,
	UpdatedComponent->GetComponentQuat(),
	true);
}

bool UCustomMovementComponent::CheckHasReachedLedge()
{
	FHitResult LedgeHitResult = EyeHeightTrace(100.f, 50.f);

	if (!LedgeHitResult.bBlockingHit)
	{
		const FVector TraceLedgeSurfaceStart = LedgeHitResult.TraceEnd;
		const FVector DownVector = -UpdatedComponent->GetUpVector();
		const FVector TraceLedgeSurfaceEnd = TraceLedgeSurfaceStart + DownVector * 100.f;

		FHitResult LedgeWalkableSurfaceHitResult = DoEyeHeightTrace(TraceLedgeSurfaceStart,TraceLedgeSurfaceEnd,true);

		if (LedgeWalkableSurfaceHitResult.bBlockingHit && GetUnrotatedVector().Z > 10.f)
		{
			return true;
		}
	}
	return false;
}

bool UCustomMovementComponent::TraceClimbableSurface()
{
	const FVector StartOffset = UpdatedComponent->GetForwardVector() * 40.f;
	const FVector Start = UpdatedComponent->GetComponentLocation() + StartOffset;
	const FVector End  = Start + UpdatedComponent->GetForwardVector();
	CapsuleTraceHitResults = DoCapsuleTraceByMultiObject(Start, End,true);
	return !CapsuleTraceHitResults.IsEmpty();
}


void UCustomMovementComponent::PlayClimbMontage(UAnimMontage* Montage)
{
	if(!Montage) return;
	if(!OwningPlayerAnimInstance) return;
	if(OwningPlayerAnimInstance->IsAnyMontagePlaying()) return;
	OwningPlayerAnimInstance->Montage_Play(Montage);
}

void UCustomMovementComponent::OnClimbMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	//Debug::Print(TEXT("Climb montage ended"));
	Debugger::OnScreenDebug(-1,5.f,FColor::Red,TEXT("Climb montage ended"));
	if(Montage == IdleToClimbMontage)
	{
		StartClimbing();
	}
	else
	{
		SetMovementMode(MOVE_Walking);
	}
}

FVector UCustomMovementComponent::GetUnrotatedVector() const
{
	return UKismetMathLibrary::Quat_UnrotateVector(UpdatedComponent->GetComponentQuat(),Velocity);
}
#pragma endregion