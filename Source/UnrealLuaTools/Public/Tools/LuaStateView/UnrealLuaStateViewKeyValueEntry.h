#pragma once
#include "CoreMinimal.h"
#include "sol.hpp"
#include "LuaValue/LuaValue.h"

struct FUnrealLuaStateViewLuaItem
{
	template<typename T>
	bool IsType() const
	{
		return this->LuaValue.IsType<T>(); 
	}
	
	const FLuaValue& GetValue() const
	{
		return this->LuaValue;
	}
	
	FLuaValue& GetValue()
	{
		return this->LuaValue;
	}
	
	template<typename T>
	const T& GetValue() const
	{
		return this->LuaValue.Get<T>();
	}
	
	void SetValue(const sol::object& value, const std::string_view& key)
	{
		this->LuaValue.SetValue(value, key);
		this->TypeName = UnrealLua::LuaTypes::TypeInfo::UType(value).data();
	}
	
	FString GetDisplayName() const
	{
		return this->LuaValue.ToValueString(ELuaValueToStringFlags::None);
	}
	
	const FString& GetTypeName() const { return this->TypeName; }
	int32 GetTypeIndex() const { return this->LuaValue.GetTypeIndex(); };

	FLuaValue LuaValue = {};
	FString TypeName = "";
};

struct FUnrealLuaStateViewKeyValueEntry : TSharedFromThis<FUnrealLuaStateViewKeyValueEntry>
{
	FUnrealLuaStateViewKeyValueEntry();
	FUnrealLuaStateViewKeyValueEntry(TSharedPtr<FUnrealLuaStateViewKeyValueEntry> parent, const sol::object& key, const sol::object& value);
	
	FString GetKeyDisplyName() const;
	FString GetKeyTypeName() const;
	
	void GetChildren(TArray<TSharedPtr<FUnrealLuaStateViewKeyValueEntry>>& outChildren);
	bool CanBeExpanded() const;
	bool IsPrimitivevalue() const;
	bool IsTableValue() const;
	bool IsUObjectValue() const;
	bool IsStructValue() const;
	void SetChildren(TArray<TSharedPtr<FUnrealLuaStateViewKeyValueEntry>> children);
	FString GetValueDisplayName() const;
	FString GetValueTypeName() const;

	template<typename T>
	bool IsKeyType() const
	{
		return this->Key.IsType<T>(); 
	}
	
	template<typename T>
	bool IsValueType() const
	{
		return this->Value.IsType<T>(); 
	}

	const FLuaValue& GetValue() const
	{
		return this->Value.GetValue();
	}
	
	template<typename T>
	const T& GetValue() const
	{
		return this->Value.GetValue<T>();
	}
	
	template<typename T>
	const T& GetKey() const
	{
		return this->Key.GetValue<T>();
	}
	
	const FLuaValue& GetKey() const
	{
		return this->Key.GetValue();
	}
	
	void AddChild(TSharedRef<FUnrealLuaStateViewKeyValueEntry> child);
	bool IsValid() const;
	bool TickUpdate(sol::state_view& lua);

	void BuildParentChain(TArray<FLuaValue*>& keys);

	bool HasChild(const sol::object& key);
	TSharedPtr<FUnrealLuaStateViewKeyValueEntry> FindChild(const sol::object& key);
	void MarkAsGlobal();
	void Invalidate();
	
	sol::object Access() const;
	sol::object GetParentLuaObject() const;
	bool CanBeDeleted() const;
	void Delete();
	TSharedPtr<FUnrealLuaStateViewKeyValueEntry> GetParent() const;
	void RemoveChild(TSharedRef<FUnrealLuaStateViewKeyValueEntry> child);
	void DeleteLuaValue();

private:
	bool CheckRootPath();
	
	bool TickTableUpdate(sol::state_view& lua);
	bool TickPrimitiveUpdate(const sol::state_view& Lua);
	
	TArray<TSharedPtr<FUnrealLuaStateViewKeyValueEntry>> Children = {};
	FUnrealLuaStateViewLuaItem Key = {};
	FUnrealLuaStateViewLuaItem Value = {};
	TWeakPtr<FUnrealLuaStateViewKeyValueEntry> Parent = nullptr;
	sol::this_state Lua = nullptr;
	bool bIsGlobalTable = false;
	bool bNeedsToUpdate = false;
};
