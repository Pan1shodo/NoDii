#include "chart.hpp"
#include <MidiFile.h>

// track with the playable notes (track 0 holds the tempo)
const int CHART_TRACK = 1;

// distinct pitches sorted low -> high, split by rank into LANE_COUNT groups
static void build_pitch_map(smf::MidiEventList& track, int* lane_of_pitch)
{
    // which pitches are used
    bool used[128] = {};
    for(int i = 0; i < track.getEventCount(); ++i)
        if(track[i].isNoteOn())
            used[track[i].getKeyNumber()] = true;

    // how many different ones
    int distinct = 0;
    for(int p = 0; p < 128; ++p)
        if(used[p])
            ++distinct;

    // rank -> lane (low pitches left, high right)
    int rank = 0;
    for(int p = 0; p < 128; ++p)
    {
        lane_of_pitch[p] = -1;
        if(!used[p])
            continue;

        lane_of_pitch[p] = rank * LANE_COUNT / distinct;
        ++rank;
    }
}

bool chart_load(const char* path, Lane* lanes)
{
    smf::MidiFile midi;
    if(!midi.read(path))
    {
        SDL_Log("could not read MIDI '%s'", path);
        return false;
    }

    if(midi.getTrackCount() <= CHART_TRACK)
    {
        SDL_Log("MIDI '%s' has no track %d", path, CHART_TRACK);
        return false;
    }

    // ticks + tempo -> event.seconds
    midi.doTimeAnalysis();

    smf::MidiEventList& track = midi[CHART_TRACK];

    int lane_of_pitch[128];
    build_pitch_map(track, lane_of_pitch);

    // pass 1: count notes per lane
    int counts[LANE_COUNT] = {};
    for(int i = 0; i < track.getEventCount(); ++i)
        if(track[i].isNoteOn())
            ++counts[lane_of_pitch[track[i].getKeyNumber()]];

    // allocate exactly that much
    for(int l = 0; l < LANE_COUNT; ++l)
    {
        lanes[l].hit_times = (double*)SDL_calloc(counts[l], sizeof(double));
        lanes[l].count     = 0;   // used as "write position" in pass 2
    }

    // pass 2: fill (events are in time order, so each lane comes out sorted)
    for(int i = 0; i < track.getEventCount(); ++i)
    {
        smf::MidiEvent& e = track[i];
        if(!e.isNoteOn())
            continue;

        Lane* lane = &lanes[lane_of_pitch[e.getKeyNumber()]];
        lane->hit_times[lane->count] = e.seconds;
        ++lane->count;
    }

    for(int l = 0; l < LANE_COUNT; ++l)
        SDL_Log("lane %d: %d notes", l, lanes[l].count);

    return true;
}
