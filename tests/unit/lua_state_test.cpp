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

#include <cassert>
#include <iostream>
#include <string>
#include "luacxx/luacxx.hpp"

std::string
another_cfunction(std::string arg, int x)
{
	//std::cout << "Arg 1 " << arg << std::endl;
	return "my fun c++ string with " + std::to_string(x);
}

void
empty()
{
}

class Poop
{
public:
	Poop() = default;
	~Poop() = default;

	double
	unclog(std::string hi)
	{
		std::cout << "This is my friendly helper from Poop" << std::endl;
		return 42.1;
	}

	void
	empty()
	{
		// Just like life
	}

	void
	register_class(lua::LuaState& state)
	{
		state.bind_function<&Poop::unclog>().setglobal("unclog");
		state.bind_function<&Poop::empty>().setglobal("empty");
	}
};

int
main()
{
	lua::LuaState state{};

	state.openlibs();

	// create a cfunction traditionally
	state.pushcfunction([](lua_State *_s) {
		lua::LuaState(_s).pushstring("hi");
		return 1;
	});
	state.setglobal("mycoolfunction");

	state.loadstring("return mycoolfunction()..' world'");
	state.pcall(0, LUA_MULTRET, 0);
	std::cout << "mycoolfunction: Got " << state.tostring(-1) << std::endl;
	state.pop();

	// create a cfunction from a c++ one
	state.bind_function<&empty>().setglobal("empty");
	state.bind_function<&another_cfunction>().setglobal("another_cfunction");

	state.loadstring("return another_cfunction('hellooooooo', 42)");
	state.pcall(0, LUA_MULTRET, 0);
	std::cout << "another_cfunction: Got " << state.tostring(-1) << std::endl;
	state.pop();

	// create a class and register from member functions
	Poop caca;
	caca.register_class(state);

	state.loadstring("return unclog('hi')");
	state.pcall(0, LUA_MULTRET, 0);
	std::cout << "unclog: Got " << state.tostring(-1) << std::endl;
	state.pop();



	return 0;
}
