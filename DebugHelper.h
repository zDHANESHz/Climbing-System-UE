#pragma once
namespace Debugger
{
	static void OnScreenDebug(int32 key, float TimeToDisplay, const FColor& Color, const FString& stringToDisplay)
	{
		if(GEngine)
		{
			GEngine->AddOnScreenDebugMessage(key,TimeToDisplay,Color,stringToDisplay);
		}
	}

	static void LogDebugger()
	{
		UE_LOG(LogTemp,Warning, TEXT("gotha this is a debugger"));
	}
}
