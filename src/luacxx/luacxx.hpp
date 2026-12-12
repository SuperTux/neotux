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

namespace lua
{

template <typename T>
T bind_function_arg(lua_State* state)
{
	static_assert(not true, "Not to be called!");
}

template <>
std::string bind_function_arg<std::string>(lua_State* state);
template <>
int bind_function_arg<int>(lua_State* state);
// note that we don't handle lua_Number, since we cast it down to that anyway
template <>
float bind_function_arg<float>(lua_State* state);
template <>
double bind_function_arg<double>(lua_State* state);

template <typename T>
void pop_return_arg(lua_State* state, T&& val)
{
	static_assert(not true, "Not to be called!");
}

template <>
void pop_return_arg<std::string>(lua_State* state, std::string&& val);
template <>
void pop_return_arg<int>(lua_State* state, int&& val);
// note that we don't handle lua_Number, since we cast it down to that anyway
template <>
void pop_return_arg<float>(lua_State* state, float&& val);
template <>
void pop_return_arg<double>(lua_State* state, double&& val);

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
