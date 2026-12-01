#pragma once
#include "Logging/LogMacros.h"
#define LUA_ANY_LOGGING

class AActor;
UNREALLUA_API DECLARE_LOG_CATEGORY_EXTERN(LuaLog, Log, All); 

#ifdef LUA_ANY_LOGGING
#include "Logging/LogVerbosity.h"
#define LUA_LOGGING
#endif

struct lua_State;
class UWorld;

namespace UnrealLua::Log
{
	UNREALLUA_API void LogError(lua_State* L, const FString& msg);
	UNREALLUA_API void LogError(AActor* actor, const FString& msg); 
	UNREALLUA_API void LogError(UWorld* world, const FString& msg); 
	UNREALLUA_API void LogError(std::nullptr_t nptr, const FString& msg); 
	UNREALLUA_API void LogWarning(const FString& msg); 
	UNREALLUA_API void Log(const FString& msg); 
}

#ifdef LUA_LOGGING
#define LUA_LOG_ERROR(L, str, ...) UnrealLua::Log::LogError(L, FString::Printf(TEXT(str), ##__VA_ARGS__));
#define LUA_LOG_WARNING(str, ...) UnrealLua::Log::LogWarning(FString::Printf(TEXT(str), ##__VA_ARGS__));
#define LUA_LOG(str, ...) UnrealLua::Log::Log(FString::Printf(TEXT(str), ##__VA_ARGS__));
#define LUA_LOG_CONDITIONAL(cond, str, ...) if(cond) { UUnrealLua::Log::Log(FString::Printf(TEXT(str), ##__VA_ARGS__));}
	//SET_WARN_COLOR(COLOR_CYAN);\
	//\
	//CLEAR_WARN_COLOR();
#else
#define LUA_LOG_ERROR(str, ...)
#define LUA_LOG_WARNING(str, ...)
#define LUA_LOG(str, ...)
#endif

#ifndef __LINE__
#define __builtin_LINE() __LINE__
#endif
#ifndef __FILE__
#define __builtin_FILE() __FILE__
#endif

