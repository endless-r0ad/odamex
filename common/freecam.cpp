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

#include "freecam.h"
#include <p_local.h>

freecam_t::freecam_t(byte id, mapthing2_t spawn, bool noclip) : id(id)
{
	this->build(spawn, true, noclip);
};

void freecam_t::build(mapthing2_t spawn, bool setSpawnPos, bool noclip)
{
	this->cmd.clear();

	if (setSpawnPos)
	{
		persist.x = INT2FIXED(spawn.x);
		persist.y = INT2FIXED(spawn.y);
		persist.z = ONFLOORZ;
		persist.angle = MapThingToAngle(spawn.angle);
		persist.pitch = 0;
	}

	auto* mobj = new AActor(persist.x, persist.y, persist.z, MT_FREECAM);

	mobj->angle = persist.angle;
	mobj->pitch = persist.pitch;
	mobj->prevx = mobj->x;
	mobj->prevy = mobj->y;
	mobj->prevangle = mobj->angle;
	mobj->prevpitch = mobj->pitch;

	// recalc starting z once we have floorz
	if (setSpawnPos)
	{
		persist.z = mobj->floorz + VIEWHEIGHT;
	}

	mobj->z = persist.z;
	mobj->prevz = persist.z;
	mobj->viewz = persist.z + mobj->height;
	mobj->prevviewz = mobj->viewz;

	this->mo = mobj->ptr();

	if (noclip)
		this->mo->flags |= MF_NOCLIP;
}

save_pos_t freecam_t::getPosition()
{
	save_pos_t pos;

	if (this->mo)
	{
		pos.x = this->mo->x;
		pos.y = this->mo->y;
		pos.z = this->mo->z;
		pos.angle = this->mo->angle;
		pos.pitch = this->mo->pitch;
	}

	return pos;
}

void freecam_t::persistPosition()
{
	if (this->mo)
	{
		this->persist = this->getPosition();
	}
}

void freecam_t::teleportToPosition(DeathSpot_s spot)
{
	if (this->mo)
	{
		this->mo->angle = spot.angle;
		this->mo->pitch = 0;
		this->mo->SetOrigin(spot.x, spot.y, spot.z);
		this->mo->z = this->mo->floorz + VIEWHEIGHT;

		// this is meant for large movements, so dont interpolate
		this->mo->prevangle = this->mo->angle;
		this->mo->prevpitch = this->mo->pitch;
		this->mo->prevx = this->mo->x;
		this->mo->prevy = this->mo->y;
		this->mo->prevz = this->mo->z;
	}
}

void freecam_t::teleportToPosition(save_pos_t spot)
{
	if (this->mo)
	{
		this->mo->angle = spot.angle;
		this->mo->pitch = spot.pitch;
		this->mo->SetOrigin(spot.x, spot.y, spot.z);

		// this is meant for large movements, so dont interpolate
		this->mo->prevangle = this->mo->angle;
		this->mo->prevpitch = this->mo->pitch;
		this->mo->prevx = this->mo->x;
		this->mo->prevy = this->mo->y;
		this->mo->prevz = this->mo->z;
	}
}

void freecam_t::reset()
{
	this->persist.clear();
	this->save_positions.clear();
}

// set a delta between 2 positions - used by movie_setpos
void freecam_t::setDelta(save_pos_t current, save_pos_t previous)
{
	const int num_tics = current.tic - previous.tic;

	delta.tic = current.tic;
	delta.x = (current.x - previous.x) / num_tics;
	delta.y = (current.y - previous.y) / num_tics;
	delta.z = (current.z - previous.z) / num_tics;
	delta.angle = (current.angle - previous.angle) / num_tics;
	delta.pitch = (current.pitch - previous.pitch) / num_tics;
}

save_pos_t freecam_t::getDelta() const
{
	return this->delta;
}

bool freecam_t::needsPosition() const
{
	return (persist.x == 0 and persist.y == 0 and persist.z == 0);
}

bool freecam_t::wipedOnLevelChange() const
{
	return (this->mo == nullptr);
}

freecam_t* freecam_t::getfreecam(byte id)
{
	for (auto& fcam : freecams)
	{
		if (fcam.id == id)
			return &fcam;
	}

	return nullptr;
}

freecam_t* freecam_t::getmoviecam()
{
	for (auto& fcam : freecams)
	{
		if (fcam.isMoviecam)
			return &fcam;
	}

	return nullptr;
}

void P_SerializeMoviecam(FArchive& arc)
{
	if (arc.IsStoring())
	{
		freecam_t* fcam = freecam_t::getmoviecam();

		if (fcam and fcam->mo)
		{
			arc << 1;
			arc << fcam->id << fcam->netname << fcam->cmd << fcam->isMoviecam
				<< fcam->mo->x << fcam->mo->y << fcam->mo->z << fcam->mo->angle
				<< fcam->mo->pitch << fcam->mo->viewz;
		}
	}
	else
	{
		int camnum;
		arc >> camnum;

		// note only resize if the cam is not there yet (initial netplay)
		if (camnum > 0 and camnum + 1 > freecams.size())
		{
			freecams.resize(camnum + 1);
			freecam_t* cam = freecam_t::getfreecam(0);
			cam->isMoviecam = true;
		}

		freecam_t* fcam = freecam_t::getmoviecam();

		if (fcam)
		{
			arc >> fcam->id >> fcam->netname >> fcam->cmd >> fcam->isMoviecam;

			fixed_t x;
			fixed_t y;
			fixed_t z;
			fixed_t angle;
			fixed_t pitch;
			fixed_t viewz;

			arc >> x >> y >> z >> angle >> pitch >> viewz;

			auto* mobj = new AActor(x, y, z, MT_FREECAM);
			mobj->angle = angle;
			mobj->viewz = viewz;

			mobj->prevx = x;
			mobj->prevy = y;
			mobj->prevz = z;
			mobj->prevangle = angle;
			mobj->prevpitch = pitch;
			mobj->prevviewz = viewz;

			fcam->mo = mobj->ptr();
		}
	}
}
