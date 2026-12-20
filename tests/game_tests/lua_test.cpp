//  SuperTux
//  Copyright (C) 2025 Hyland B. <me@ow.swag.toys>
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

#include <optional>
#include <util/logger.hpp>
#include "lua_test.hpp"
#include "video/font_cache.hpp"
#include "config.h"
#include "camera.hpp"
#include "input_manager.hpp"
#include "level_reader.hpp"
#include "tiles_reader.hpp"
#include "util/filesystem.hpp"
#include "gui/gui_reader.hpp"
#include "video/sdl/surface_blitter.hpp"
#ifdef NEOTUX_BGFX
#include "video/bgfx/bgfx_video_system.hpp"
#endif
#include "video/texture_manager.hpp"
#include "video/video_system.hpp"
#include <SDL3/SDL_events.h>
#include <SDL3/SDL.h>

void
LuaTest::run()
{
	lua::LuaState state{};

	g_video_system->register_object(*g_video_system, state);

	state.dostring(R"(
		VideoSystem:moo()
	)");
}
