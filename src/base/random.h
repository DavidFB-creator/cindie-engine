/**
 * @file random.h
 * @brief Chance and distances, which everything needs.
 */
#pragma once
#include "graphics/gfx.h"

/** Any number between two, for what is only seen. For the rules, rules/chance.h. */
float random_between(float least, float most);
float distance(Vec2 a, Vec2 b); ///< from one point to another
