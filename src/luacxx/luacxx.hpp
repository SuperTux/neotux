//  SuperTux
//  Copyright (C) 2026 Hyland B. <me@ow.swag.toys>
//
//  This program is free software: you can redistribute it and/or modify
//  it under the terms of the GNU General Public License as published by
//  the Free Software Foundation, either version 3 of the License, or
//  (at your option) any later version.
//
//  This program is distributed in the hope that it will be useful,
//  but WITHOUT ANY WARRANTY; without even the implied warranty of
//  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//  GNU General Public License for more details.
//
//  You should have received a copy of the GNU General Public License
//  along with this program.  If not, see <http://www.gnu.org/licenses/>.

#pragma once

#include "config.h"

#include <type_traits>
#include <memory>
#include <lua.hpp>
#include <concepts>

namespace lua
{

struct copy
{
	//explicit copy(int&& idx) :relative_index{idx} {}
	explicit copy(int idx) :index{idx} {}
	int index;
	//int relative_index;
};

template <typename T>
T bind_function_arg(lua_State* state)
{
	if constexpr (std::is_pointer_v<T>)
	{
		void* val = const_cast<void*>(lua_topointer(state, -1));
		return static_cast<T>(val);
	}
	else
		static_assert(not true, "Not to be called!");
}

template <>
std::string bind_function_arg<std::string>(lua_State* state);

template <std::integral T>
T bind_function_arg(lua_State* _s)
{
	auto val = lua_tointeger(_s, -1);
	return val;
}

template <std::floating_point T>
T bind_function_arg(lua_State *_s)
{
	auto val = lua_tonumber(_s, -1);
	return val;
}

// return argument from c++ which we push onto lua stack
template <typename T>
void pop_return_arg(lua_State* state, T&& val)
{
	static_assert(not true, "Not to be called!");
}

template <std::integral T>
void pop_return_arg(lua_State* _s, T&& val)
{
	lua_pushinteger(_s, val);
}

// we don't need any fancy compile-time checks-- they just cast to lua_Number
template <std::floating_point T>
void pop_return_arg(lua_State* _s, T&& val)
{
	lua_pushnumber(_s, val);
}

template <>
void pop_return_arg<std::string>(lua_State* state, std::string&& val);
// note that we don't handle lua_Number, since we cast it down to that anyway

class LuaState;
class LuaStateIndex;

class LuaState
{
public:
	friend class LuaStateIndex;
	LuaState();
	// does not manage memory of m_L
	LuaState(const LuaState& state);
	LuaState(lua_State* L);
	~LuaState() = default;

	void openlibs();

	void rawset(const std::string& key, lua::copy x);

	template <std::integral T>
	void rawset(const std::string& key, T x)
	{
		pushstring(key);
		pushinteger(x);
		rawset(-3);
	}

	template <std::floating_point T>
	void rawset(const std::string& key, T x)
	{
		pushstring(key);
		pushnumber(x);
		rawset(-3);
	}

	template <typename Object>
	int getmetatable()
	{
		if constexpr (std::is_same_v<std::decay_t<decltype(Object::metatable)>, std::string_view>)
			return getmetatable(Object::metatable.data());
		else // lazy: just assume char const* :S
			return getmetatable(Object::metatable);
	}

	template <typename Object>
	int newmetatable()
	{
		if constexpr (std::is_same_v<std::decay_t<decltype(Object::metatable)>, std::string_view>)
			return newmetatable(Object::metatable.data());
		else // lazy: just assume char const* :S
			return newmetatable(Object::metatable);
	}

	template <auto Func, typename Return, typename... Args>
	void bind_function_internal(Return (*)(Args...))
	{
		pushcfunction([](lua_State *_s)->int {
			std::tuple<Args...> myargs{ bind_function_arg<Args>(_s)... };
			if constexpr (std::is_void_v<Return>)
				std::apply(Func, std::move(myargs));
			else
			{
				auto ret = std::apply(Func, std::move(myargs));
				pop_return_arg<Return>(_s, std::move(ret));
			}
			return 1;
		});
	}

	template <auto Func, typename Return, typename Object, typename... Args>
	void bind_function_internal(Return (Object::*)(Args...))
	{
		pushcfunction([](lua_State *_s)->int {
			// TODO Object* must be an actual object :^)
			std::tuple<Object*, Args...> myargs{ (Object*)nullptr, bind_function_arg<Args>(_s)... };
			if constexpr (std::is_void_v<Return>)
				std::apply(Func, std::move(myargs));
			else
			{
				auto ret = std::apply(Func, std::move(myargs));
				pop_return_arg<Return>(_s, std::move(ret));
			}
			return 1;
		});
	}

	template <auto Func>
	LuaState bind_function()
	{
		bind_function_internal<Func>(Func);
		return LuaState{*this};
	}


	// allocates a userdata and binds the constructo
	template <typename Object, typename... Args>
	LuaState bind_function()
	{
		pushcfunction([](lua_State *_s)->int {
			void *data = lua_newuserdatauv(_s, sizeof(Object), 0);
			new(data) Object(bind_function_arg<Args>(_s)...);

			if constexpr (std::is_same_v<std::decay_t<decltype(Object::metatable)>, std::string_view>)
				luaL_getmetatable(_s, Object::metatable.data());
			else // lazy: just assume char const* :S
				luaL_getmetatable(_s, Object::metatable);

			lua_setmetatable(_s, -2);

			return 1;
		});
		return LuaState{*this};
	}

	// binds an object to light userdata and a metatable
	template <typename Object>
	LuaState bind_object(Object& obj)
	{
		lua_State *_s = get_state();
		lua_pushlightuserdata(_s, static_cast<void*>(&obj));

		if constexpr (std::is_same_v<std::decay_t<decltype(Object::metatable)>, std::string_view>)
			luaL_getmetatable(_s, Object::metatable.data());
		else // lazy: just assume char const* :S
			luaL_getmetatable(_s, Object::metatable);

		lua_setmetatable(_s, -2);

		return LuaState{*this};
	}

#define GEN_LUAFUNC(_ret, _name, ...) _ret _name (__VA_ARGS__);
#include "gen_luafunc_data.hpp"

	lua_State* get_state() const { return m_L.get(); }

private:
	std::unique_ptr<lua_State, decltype(&lua_close)> m_L;
};

class LuaStateIndex : public LuaState
{
	friend class LuaState;

public:
	~LuaStateIndex() = default;

private:
	LuaStateIndex(int index, lua_State* L)
		: LuaState(L)
		, m_index(index)
	{}

public:
	inline int get_index() { return m_index; }

#define GEN_LUAFUNC_IDX(_ret, _name, NOOP, ...) inline _ret _name (__VA_ARGS__)
#define INDEX_SPECIALIZATION
#define GET_INDEX get_index()
#include "gen_luafunc_data.hpp"

	//void len() { lua_len(m_L.get(), get_index()); }

private:
	int m_index;
};

#define GEN_LUAFUNC(_ret, _name, ...) inline _ret LuaState::_name (__VA_ARGS__)
#define GEN_BODY
#include "gen_luafunc_data.hpp"

} // namespace lua
