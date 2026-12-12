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

#include "luacxx.hpp"
#include <lauxlib.h>

#define _L (m_L.get())

template <class T>
static void
noop_delete(T* U)
{}

namespace lua
{

LuaState::LuaState()
	: m_L(nullptr, lua_close)
{
	m_L.reset(luaL_newstate());
}

// should we use a weak pointer for these instead?
LuaState::LuaState(lua_State* L)
	: m_L(L, ::noop_delete)
{}

LuaState::LuaState(const LuaState& state)
	: LuaState(state.get_state())
{}

void
LuaState::openlibs()
{
	// TODO better control over this/sandboxing, whatever
	luaL_openlibs(_L);
}

template <>
std::string bind_function_arg<std::string>(lua_State* _s)
{
	auto val = LuaState{_s}.tostring(-1);
	return val;
}

template <>
int bind_function_arg<int>(lua_State* _s)
{
	auto val = LuaState{_s}.tointeger(-1);
	return val;
}

template <>
float bind_function_arg<float>(lua_State* _s)
{
	auto val = LuaState{_s}.tonumber(-1);
	return val;
}

template <>
double bind_function_arg<double>(lua_State* _s)
{
	auto val = LuaState{_s}.tonumber(-1);
	return val;
}

template <>
void pop_return_arg<std::string>(lua_State* _s, std::string&& val)
{
	LuaState{_s}.pushstring(val.c_str());
}

template <>
void pop_return_arg<int>(lua_State* _s, int&& val)
{
	LuaState{_s}.pushinteger(val);
}

// we don't need any fancy compile-time checks-- they just cast to lua_Number
template <>
void pop_return_arg<float>(lua_State* _s, float&& val)
{
	LuaState{_s}.pushnumber(static_cast<float>(val));
}

template <>
void pop_return_arg<double>(lua_State* _s, double&& val)
{
	LuaState{_s}.pushnumber(static_cast<double>(val));
}

} // namespace lua
