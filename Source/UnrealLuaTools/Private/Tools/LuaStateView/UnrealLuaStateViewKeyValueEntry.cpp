#include "Tools/LuaStateView/UnrealLuaStateViewKeyValueEntry.h"
#include "UnrealLua.h"

FUnrealLuaStateViewKeyValueEntry::FUnrealLuaStateViewKeyValueEntry()
	: Key()
{
}

FUnrealLuaStateViewKeyValueEntry::FUnrealLuaStateViewKeyValueEntry(TSharedPtr<FUnrealLuaStateViewKeyValueEntry> parent, const sol::object& key, const sol::object& value)
	: Key(), Value(), Parent(parent), Children()
{
	this->Key.SetValue(key, "");
	this->Value.SetValue(value, "");
	this->MarkDirty();
}

FString FUnrealLuaStateViewKeyValueEntry::GetKeyDisplyName() const
{
	return this->Key.GetDisplayName();
}

FString FUnrealLuaStateViewKeyValueEntry::GetKeyTypeName() const
{
	return this->Key.GetTypeName()	;
}

void FUnrealLuaStateViewKeyValueEntry::GetChildren(TArray<TSharedPtr<FUnrealLuaStateViewKeyValueEntry>>& outChildren)
{
	outChildren = this->Children;
}

bool FUnrealLuaStateViewKeyValueEntry::CanBeExpanded() const
{
	return this->IsTableValue(); //@TODO : add other types that can be expanded
}

bool FUnrealLuaStateViewKeyValueEntry::IsPrimitivevalue() const
{
	switch (this->Value.GetTypeIndex())
	{
	default:
		return false;
	case LuaValueData::IndexOfType<bool>(): [[fallthrough]];	
	case LuaValueData::IndexOfType<int64>(): [[fallthrough]];	
	case LuaValueData::IndexOfType<double>(): [[fallthrough]];	
	case LuaValueData::IndexOfType<std::string>():
		return true;
	} 
}

bool FUnrealLuaStateViewKeyValueEntry::IsTableValue() const
{
	return this->Value.IsType<FLuaTableHandle>();
}

void FUnrealLuaStateViewKeyValueEntry::SetChildren(TArray<TSharedPtr<FUnrealLuaStateViewKeyValueEntry>> children)
{
	this->Children = children;
	this->Children.Sort([](const TSharedPtr<FUnrealLuaStateViewKeyValueEntry>& a, const TSharedPtr<FUnrealLuaStateViewKeyValueEntry>& b) -> bool
	{
		return a->Key.GetValue() < b->Key.GetValue();
	});
}

FString FUnrealLuaStateViewKeyValueEntry::GetValueDisplayName() const
{
	return this->Value.GetDisplayName();
}

FString FUnrealLuaStateViewKeyValueEntry::GetValueTypeName() const
{
	return this->Value.GetTypeName();
}

void FUnrealLuaStateViewKeyValueEntry::AddChild(TSharedRef<FUnrealLuaStateViewKeyValueEntry> child)
{
	this->Children.Add(child);
}

bool FUnrealLuaStateViewKeyValueEntry::IsValid() const
{
	return true;
}

//returns false if list needs to update
bool FUnrealLuaStateViewKeyValueEntry::TickUpdate(sol::state_view& lua)
{	
	if (!this->CheckRootPath())
	{
		return false;
	}
	
	if (this->IsTableValue())
	{
		return this->TickTableUpdate(lua);
	}
	else if (this->IsPrimitivevalue())
	{
		return this->TickPrimitiveUpdate(lua);
	}
	return true;
}

void FUnrealLuaStateViewKeyValueEntry::BuildParentChain(TArray<FLuaValue*>& keys)
{
	keys.Add(&this->Key.GetValue());
	if (!this->bIsGlobalTable && this->Parent.IsValid())
	{
		this->Parent.Pin()->BuildParentChain(keys);
	}
}

bool FUnrealLuaStateViewKeyValueEntry::HasChild(const sol::object& key)
{
	FLuaValue keyVal{key};
	for (auto child : this->Children)
	{
		if (child->Key.GetValue() == key)
		{
			return true;
		}
	}
	return false;
}

TSharedPtr<FUnrealLuaStateViewKeyValueEntry> FUnrealLuaStateViewKeyValueEntry::FindChild(const sol::object& key)
{
	FLuaValue keyVal{key};
	for (auto child : this->Children)
	{
		if (child->Key.GetValue() == key)
		{
			return child;
		}
	}
	return nullptr;
}

void FUnrealLuaStateViewKeyValueEntry::MarkAsGlobal()
{
	this->bIsGlobalTable = true;
}

void FUnrealLuaStateViewKeyValueEntry::Invalidate()
{
	
}

sol::object FUnrealLuaStateViewKeyValueEntry::Access() const
{
	return sol::nil;
}

sol::object FUnrealLuaStateViewKeyValueEntry::GetParentLuaObject() const
{
	if (this->bIsGlobalTable)
	{
		verify(this->IsTableValue())
		return this->GetValue<FLuaTableHandle>().GetTable();
	}
	if (!this->Parent.IsValid())
	{
		return sol::nil;
	}
	sol::object parentObj = this->Parent.Pin()->Access();
	if (!parentObj.valid())
	{
		return sol::nil;
	}
	if (parentObj.get_type() == sol::type::table)
	{
		sol::table tbl = parentObj;
		if (!tbl.valid())
		{
			return sol::nil;
		}
		return tbl[this->GetKey()];
	}
	return sol::nil;
}

bool FUnrealLuaStateViewKeyValueEntry::TickTableUpdate(sol::state_view& lua)
{
	verify(this->IsTableValue())
	//tables only check whether their keys are still present
	sol::table tbl = this->GetValue<FLuaTableHandle>().GetTable();
	if (!tbl.valid())
	{
		//table itself is not valid anymore
		LUA_LOG_WARNING("table %s no longer valid", *this->GetKeyDisplyName())
		this->MarkDirty();
		return false;
	}
	bool isDirty = false;
	
	for (auto childIt = this->Children.CreateIterator(); childIt; ++childIt)
	{
		auto child = *childIt;
		if (!child.IsValid())
		{
			LUA_LOG_WARNING("table %s has invalid child longer valid", *this->GetKeyDisplyName())
			childIt.RemoveCurrent();
			isDirty = true;
			continue;
		}
		sol::object keyobj = child->GetKey().GetValue(lua.lua_state());
		if (!tbl[keyobj].valid())
		{
			LUA_LOG_WARNING("table %s has nil child %s", *this->GetKeyDisplyName(), *child->GetKeyDisplyName())
			childIt.RemoveCurrent();
			isDirty = true;
			continue;
		}
	}
	
	if (!isDirty)
	{
		//all known children valid, check if table has any new values
		tbl.for_each([this, &isDirty](const sol::object& key, const sol::object& val)
		{
			if (!this->HasChild(key))
			{
				if (key.get_type() == sol::type::string && key.as<sol::string_view>().starts_with("sol."))
				{
					return;
				}
				FLuaValue keyVal{key};
				auto newEntry = MakeShared<FUnrealLuaStateViewKeyValueEntry>(SharedThis(this), key, val);
				this->AddChild(newEntry);
				isDirty = true;
			}
		});		
	}
	
	if (isDirty)
	{
		LUA_LOG_WARNING("marking table %s as dirty", *this->GetKeyDisplyName())
		this->MarkDirty();
	}
	return !isDirty;
}

bool FUnrealLuaStateViewKeyValueEntry::TickPrimitiveUpdate(const sol::state_view& lua)
{
	TSharedPtr<FUnrealLuaStateViewKeyValueEntry> parent = this->Parent.Pin();
	if (!parent->IsTableValue())
	{
		LUA_LOG_WARNING("primitive %s not in table", *this->GetKeyDisplyName());
		this->MarkDirty();
		parent->MarkDirty();
		return false;
	}

	sol::table tbl = parent->GetValue<FLuaTableHandle>().GetTable();
	if (!tbl.valid())
	{
		LUA_LOG_WARNING("primitive %s parent table invalid", *this->GetKeyDisplyName());
		this->MarkDirty();
		parent->MarkDirty();
		return false;
	}
	
	sol::object obj = tbl[this->Key];
	if (!obj.valid())
	{
		this->MarkDirty();
		parent->MarkDirty();
		return false;
	}
	FLuaValue currentVal{obj};
	if (currentVal != this->Value.GetValue())
	{
		this->Value.LuaValue = currentVal;
		this->MarkDirty();
		parent->MarkDirty();
		return false;
	}
	return true;
}

bool FUnrealLuaStateViewKeyValueEntry::CheckRootPath()
{
	if (this->bIsGlobalTable)
	{
		return true;
	}
	TSharedPtr<FUnrealLuaStateViewKeyValueEntry> parent = this->Parent.Pin();
	if (!parent.IsValid())
	{
		this->Children.Empty();
		return false;
	}
	return parent->CheckRootPath();
}

void FUnrealLuaStateViewKeyValueEntry::MarkDirty()
{
}

