// Fill out your copyright notice in the Description page of Project Settings.


#include "AnimationRelated/ClimbCharacterAnimInstance.h"
#include "ClimbingSystem/ClimbingSystemCharacter.h"
#include "Components/CustomMovementComponent.h"
#include "Kismet/KismetMathLibrary.h"

void UClimbCharacterAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	ClimbingSystemCharacter = Cast<AClimbingSystemCharacter>(TryGetPawnOwner());
	if(ClimbingSystemCharacter)
	{
		CustomMovementComponent = ClimbingSystemCharacter->ReturnCustomMovementComponent();
	}
}

void UClimbCharacterAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	if(!ClimbingSystemCharacter || !CustomMovementComponent) return;
	
	GetGroundSpeed();
	GetAirSpeed();
	GetCanMove();
	GetIsFalling();
	GetisClimbing();
}

void UClimbCharacterAnimInstance::GetGroundSpeed()
{
	GroundSpeed = UKismetMathLibrary::VSizeXY(ClimbingSystemCharacter->GetVelocity());
}

void UClimbCharacterAnimInstance::GetAirSpeed()
{
	AirSpeed = ClimbingSystemCharacter->GetVelocity().Z;
}

void UClimbCharacterAnimInstance::GetCanMove()
{
	bCanMove = CustomMovementComponent->GetCurrentAcceleration().Size() > 0 &&
		GroundSpeed > 5 && !bIsFalling;
}

void UClimbCharacterAnimInstance::GetIsFalling()
{
	bIsFalling = CustomMovementComponent->IsFalling();
}

void UClimbCharacterAnimInstance::GetisClimbing()
{
	isClimbing = CustomMovementComponent->IsClimbing();
}
