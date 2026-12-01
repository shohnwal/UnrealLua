
#include "Utility/LuaLogMacros.h"

#include "GameFramework/Actor.h"
#include "Logging/LogMacros.h"
#include "SubSystem/UnrealLuaEngineSubsystem.h"
#include "Utility/LuaLogContext.h"

DEFINE_LOG_CATEGORY(LuaLog)

void UnrealLua::Log::LogError(lua_State* L, const FString& msg)
{
	UUnrealLuaEngineSubsystem::NotifyLuaLogMessage(FLuaLogContext{nullptr, L, msg, ELuaLogContextType::Error});
}

void UnrealLua::Log::LogError(AActor* actor, const FString& msg)
{
	UUnrealLuaEngineSubsystem::NotifyLuaLogMessage(FLuaLogContext{actor->GetWorld(), nullptr, msg, ELuaLogContextType::Error, actor, nullptr});
}

void UnrealLua::Log::LogError(UWorld* world, const FString& msg)
{
	UUnrealLuaEngineSubsystem::NotifyLuaLogMessage(FLuaLogContext{world, nullptr, msg, ELuaLogContextType::Error});
}

void UnrealLua::Log::LogError(std::nullptr_t nptr, const FString& msg)
{
	UUnrealLuaEngineSubsystem::NotifyLuaLogMessage(FLuaLogContext{nullptr, nullptr, msg, ELuaLogContextType::Error});
}

void UnrealLua::Log::LogWarning(const FString& msg)
{
	//::UE::Logging::Private::BasicLog<::ELogVerbosity::Warning>(LOG_Static, &LuaLog, ##__VA_ARGS__);
	UUnrealLuaEngineSubsystem::NotifyLuaLogMessage(FLuaLogContext{nullptr, nullptr, msg, ELuaLogContextType::Warning});
}

void UnrealLua::Log::Log(const FString& msg)
{
	UUnrealLuaEngineSubsystem::NotifyLuaLogMessage(FLuaLogContext{nullptr, nullptr, msg, ELuaLogContextType::Log});
};
