// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "FlightModel.h"
#include "Mesh.h"

#include <string>

namespace yeager
{

enum class Era
{
    WorldWarII = 0,
    Korea = 1,
    Vietnam = 2,
};

float terrainHeight(float x, float z);
bool onAirfield(float x, float z);

Mesh makeModernWorld();
Mesh makeSkyDome(float hours, const Vec3& camera);
// Round clustered cumulus facing the camera. Classic look does not draw these.
Mesh makeClouds(float hours, float timeSeconds, Vec3 cameraRight = Vec3(1.f, 0.f, 0.f),
    Vec3 cameraUp = Vec3(0.f, 1.f, 0.f));

// Unlit runway edge and threshold lamps. Empty while the sun is high.
Mesh makeRunwayLights(float hours);

Vec3 sunDirection(float hours);
Vec3 skyZenithColor(float hours);
Vec3 skyHorizonColor(float hours);
Vec3 hazeColor(float hours, float altitudeMeters);
float hazeStart(float altitudeMeters);
float hazeEnd(float altitudeMeters);

// Where the ground shadow sits relative to the airplane, in meters.
// A high sun keeps it close. A low sun pushes it out, up to 90 m.
// Night and a sun below the horizon return zero.
Vec3 sunShadowOffset(Vec3 sunDir, float heightAboveGround);

// Small view offset in a hard pull or a stall. Zero in level flight.
// Nose view uses a shorter throw so the sight stays usable.
Vec3 cameraBuffet(float gLoad, bool stalled, float timeSeconds, bool nose, Vec3 right, Vec3 up);

Mesh makeCockpit(Era era);
Mesh makeCockpitNeedles(Era era, const FlightState& state, int ammo, int ammoMax);
Mesh makeGaugeOverlay(Era era, const FlightState& state, int ammo, int ammoMax, float aspect = 16.f / 9.f);

const char* eraLabel(Era era);

} // namespace yeager
