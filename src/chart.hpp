#pragma once

#include "lanes.hpp"

// reads the chart track of a MIDI file into each lane's hit_times
bool chart_load(const char* path, Lane* lanes);
