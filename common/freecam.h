// Emacs style mode select   -*- C++ -*-
//-----------------------------------------------------------------------------
//
// $Id$
//
// Copyright (C) 2026 Jess W
//
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// DESCRIPTION:
//   Controllable freecam object for various use cases
//
//-----------------------------------------------------------------------------
#pragma once

#include "odamex.h"
#include <list>
#include "g_deathspot.h"

// the freecam that is auto-added when CL_FreecamAllowedOnLevel
inline constexpr byte firstcam_id = 1;

// the cam written to moviedemo
inline constexpr byte moviecam_id = 255;

struct save_pos_t
{
	int tic{0};
	fixed_t x{0};
	fixed_t y{0};
	fixed_t z{0};
	fixed_t angle{0};
	fixed_t pitch{0};

	void clear() { tic = x = y = z = angle = pitch = 0; }
};

class freecam_t
{
public:
	freecam_t() = default;
	freecam_t(byte id, mapthing2_t spawn, bool noclip);

	byte id = 0;
	std::string netname = "Freecam";
	AActor::AActorPtr mo;

	struct ticcmd_t cmd;
	std::list<save_pos_t> save_positions;
	bool isMoviecam = false;

	void build(mapthing2_t spawn, bool setSpawnPos, bool noclip);
	save_pos_t getPosition();
	void persistPosition();
	void teleportToPosition(DeathSpot_s spot);
	void teleportToPosition(save_pos_t spot);
	void reset();
	void setDelta(save_pos_t current, save_pos_t previous);
	save_pos_t getDelta() const;

	[[nodiscard]] bool needsPosition() const;
	[[nodiscard]] bool wipedOnLevelChange() const;

	static freecam_t* getfreecam(byte id);
	static freecam_t* getmoviecam();

	inline static std::string prevmap;

private:
	save_pos_t persist;
	save_pos_t delta;
};

inline std::list<freecam_t> freecams;

void P_SerializeMoviecam(FArchive& arc);
