#include "AnimationRelated/CharacterAnimInstance.h"
#include "ClimbingSystem/ClimbingSystemCharacter.h"
#include "ClimbingSystem/DebugHelper.h"
#include "Components/CustomMovementComponent.h"
#include "Kismet/KismetMathLibrary.h"

void UCharacterAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	/*ClimbingSystemCharacter = Cast<AClimbingSystemCharacter>(TryGetPawnOwner());
	if(ClimbingSystemCharacter)
	{
		CustomMovementComponent = ClimbingSystemCharacter->ReturnCustomMovementComponent();
	}*/
}
void UCharacterAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	ClimbingSystemCharacter = Cast<AClimbingSystemCharacter>(TryGetPawnOwner());
	if(ClimbingSystemCharacter)
	{
		CustomMovementComponent = ClimbingSystemCharacter->ReturnCustomMovementComponent();
	}
	Super::NativeUpdateAnimation(DeltaSeconds);
	
	if(!ClimbingSystemCharacter || !CustomMovementComponent) return;
	GetGroundSpeed();
	GetAirSpeed();
	GetShouldMove();
	GetIsFalling();
	GetisClimbing();
	GetClimbSpeed();
}
void UCharacterAnimInstance::GetGroundSpeed()
{	
	GroundSpeed = ClimbingSystemCharacter->GetVelocity().Size2D();
}
void UCharacterAnimInstance::GetAirSpeed()
{
	AirSpeed = ClimbingSystemCharacter->GetVelocity().Z;
}
void UCharacterAnimInstance::GetShouldMove()
{	
	// bShouldMove =
	if(CustomMovementComponent->GetCurrentAcceleration().Size()>0.f && GroundSpeed>5.f && !bIsFalling)
	{
		bShouldMove = true;
	}
	else
	{
		bShouldMove = false;
	}
	
}
void UCharacterAnimInstance::GetIsFalling()
{
	bIsFalling = CustomMovementComponent->IsFalling();
}

void UCharacterAnimInstance::GetisClimbing()
{
	bIsClimbing = CustomMovementComponent->IsClimbing();
}
void UCharacterAnimInstance::GetClimbSpeed()
{
	ClimbSpeed = CustomMovementComponent->GetUnrotatedVector();
}