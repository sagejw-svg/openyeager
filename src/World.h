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
Mesh makeClouds(float hours, float timeSeconds);

Vec3 sunDirection(float hours);
Vec3 skyZenithColor(float hours);
Vec3 skyHorizonColor(float hours);
Vec3 hazeColor(float hours, float altitudeMeters);
float hazeStart(float altitudeMeters);
float hazeEnd(float altitudeMeters);

Mesh makeCockpit(Era era);
Mesh makeCockpitNeedles(Era era, const FlightState& state, int ammo, int ammoMax);
Mesh makeGaugeOverlay(Era era, const FlightState& state, int ammo, int ammoMax, float aspect = 16.f / 9.f);

const char* eraLabel(Era era);

} // namespace yeager
