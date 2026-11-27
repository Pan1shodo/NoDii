#include "song.hpp"

bool song_init(Song* song, const char* path)
{
    if(!MIX_Init())
    {
        SDL_Log("MIX_Init failed: %s", SDL_GetError());
        return false;
    }

    // default speakers, default format
    song->mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);
    if(!song->mixer)
    {
        SDL_Log("mixer failed: %s", SDL_GetError());
        return false;
    }

    // predecode: decode the whole file now, not while playing
    song->audio = MIX_LoadAudio(song->mixer, path, true);
    if(!song->audio)
    {
        SDL_Log("could not load '%s': %s", path, SDL_GetError());
        return false;
    }

    song->track = MIX_CreateTrack(song->mixer);
    MIX_SetTrackAudio(song->track, song->audio);

    // length: frames -> ms -> seconds
    Sint64 frames = MIX_GetAudioDuration(song->audio);
    song->length  = MIX_AudioFramesToMS(song->audio, frames) / 1000.0;
    song->time    = 0.0;
    return true;
}

void song_play(Song* song)
{
    // always starts from the beginning
    MIX_PlayTrack(song->track, 0);
}

void song_stop(Song* song)
{
    MIX_StopTrack(song->track, 0);   // 0: no fade-out
}

bool song_is_playing(const Song* song)
{
    return MIX_TrackPlaying(song->track);
}

// set the clock by hand (used during the countdown, before the music starts)
void song_set_time(Song* song, double time)
{
    song->time       = time;
    song->sampled_ns = SDL_GetTicksNS();
}

void song_update(Song* song)
{
    // playback position: frames -> ms -> seconds
    Sint64 frames = MIX_GetTrackPlaybackPosition(song->track);
    song->time    = MIX_TrackFramesToMS(song->track, frames) / 1000.0;
    song->sampled_ns = SDL_GetTicksNS();
}

// song time at another moment (an SDL_GetTicksNS timestamp), based on the last song_update
double song_time_at(const Song* song, Uint64 time_ns)
{
    Sint64 diff_ns = (Sint64)time_ns - (Sint64)song->sampled_ns;   // negative: before the sample
    return song->time + diff_ns / 1000000000.0;
}

void song_shutdown(Song* song)
{
    // reverse order of init
    MIX_DestroyTrack(song->track);
    MIX_DestroyAudio(song->audio);
    MIX_DestroyMixer(song->mixer);
    MIX_Quit();
}
