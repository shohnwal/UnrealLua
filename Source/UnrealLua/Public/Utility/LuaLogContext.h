#pragma once
#include "CoreMinimal.h"
#include "UObject/ScriptInterface.h"

class ILuaContext;
struct lua_State;
class AActor;

enum class ELuaLogContextType : uint8
{
	Log,
	Warning,
	Error
};

struct UNREALLUA_API FLuaLogContext
{
	UWorld* World;
	lua_State* L;
	FString Message;
	ELuaLogContextType LogType;
	AActor* Actor = nullptr;	
	TScriptInterface<ILuaContext> LuaContext = nullptr;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnLuaLogMessageDelegate, FLuaLogContext context);