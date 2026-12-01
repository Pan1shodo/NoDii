# Report notes: issues and challenges

## The game runs on song time, not frame time
- **Problem:** in most games things move with `position += speed * delta`. In a rhythm game that slowly drifts away from the music: small timing errors add up every frame, and the audio plays on its own clock (the sound card), not the game loop's.
- **Decision:** the song's playback position is the one clock for gameplay. Every frame we read it once from SDL_mixer (`MIX_GetTrackPlaybackPosition`), and everything is calculated from `hit_time − song_time`: where a note is drawn, whether a press is a hit, and when a note is a miss. Notes are never moved; their position is recalculated from the song time every frame.
- **Why:** notes can't drift from the music, because they are tied to the audio itself. If a frame is slow, notes jump to the right place instead of falling behind.
- **Read once per frame:** the clock is read at the start of the update, so all code in that frame uses the same time.
- **Engine time is still used** for things that aren't tied to the music, like the 3-second countdown. During the countdown the song time runs from −3 up to 0, so the first notes can fall in before the music starts.

## Linker error when splitting code into files
- **Problem:** `itu_common.hpp` defines the global array `easing_names`. The engine is a unity build and expects its headers in one `.cpp` only. Once `game.cpp` and `lanes.cpp` included engine headers, each had its own copy, causing a "multiple definition" link error.
- **Solution:** a unity build for our own code too. `main.cpp` includes the other `.cpp` files, and CMake compiles only `main.cpp`. No engine changes needed.

## Mapping MIDI pitches to 4 lanes
- **Problem:** a melody MIDI uses many pitches (the test song uses 7), but the game has 4 lanes. A fixed table of 4 pitches would ignore most notes, and other tracks reuse the same pitches.
- **Solution:** read only the chart track, collect the distinct pitches it uses, sort them and split them by rank into 4 groups (low pitches left, high right). Any melody MIDI works without re-charting.

## Memory for the chart: manual allocation instead of a growing array
- **Problem:** the number of notes per lane is only known after the MIDI file is read, so the hit-time arrays can't have a fixed size. A growing array (stb_ds `stbds_arrput`, or `std::vector`) solves this, but hides when memory is allocated, moved and freed.
- **Solution:** `chart_load` reads the chart track twice. Pass 1 counts the notes per lane, then each lane gets exactly one `SDL_calloc` of the right size, and pass 2 fills it. Each `Lane` stores `double* hit_times` and `int count`, owns that memory, and frees it in `lanes_shutdown` with `SDL_free` (pointer reset to `NULL`).
- **Why:** one exact-size allocation per lane, no reallocation or copying, and every allocate/free is visible in our own code (same approach as the course exercise ES01). Easier to reason about for the "no memory leaks" requirement.

## Freeing memory the engine allocates
- **Problem:** registering keys with `itu_lib_input_set_mapping_keyboard` makes the engine store them in stb_ds hashmaps inside `EngineContext`. The engine has no shutdown function, so this memory would leak.
- **Solution:** at shutdown we free them ourselves with `stbds_hmfree(context->mappings_keyboard / mappings_mouse)`, together with the renderer, window and `working_dir`. These are the only stb_ds calls left in our code, and they match the engine's own allocations.
- **Note:** we keep using the engine's input mapping (extended with timestamps, see "Input with exact timestamps"), so these two `stbds_hmfree` calls stay.

## Judging: timing windows and points
- **Decision:** forgiving windows, Perfect = within ±50 ms of the note, Good = within ±100 ms. Later than 100 ms = Miss. Earlier than 100 ms = the press is ignored (no penalty), so pressing too soon doesn't throw away a note.
- **Why forgiving:** human timing plus audio and display latency easily add up to tens of milliseconds. A tight window (e.g. ±30 ms) would feel unfair in a small game with no calibration yet.
- **Points:** Perfect = 300, Good = 100, Miss = 0. We also count how many of each, for the results screen.
- **How:** each lane only ever looks at its front note (`hit_times[next]`). A hit or a miss moves `next` forward, so judged notes are also no longer drawn. Presses are judged before misses, so a press in the last moment of a note's window still counts.

## Input with exact timestamps (engine change)
- **Problem:** the engine's input only tells us a key was pressed "this frame". At 60 fps a press can be up to ~16.7 ms off before we even judge it, which is a third of the Perfect window.
- **Solution: a small addition to the engine** (`extra_dependencies/itu`, marked with `// NoDii:` comments):
  - `itu_lib_context.hpp`: new field `Uint64 btn_justpressed_time_ns[BTN_TYPE_MAX]` in `EngineContext`.
  - `itu_lib_context.cpp`, `itu_lib_input_key_process`: when a key is "just pressed", also store `event->key.timestamp` (nanoseconds, same clock as `SDL_GetTicksNS`).
  - Only additions: no existing engine line was changed, so the engine behaves exactly as before.
- **Converting to song time:** when the song clock is read each frame, we also store `SDL_GetTicksNS()` at that moment. A press's song time = song time + (press timestamp − that moment). Presses happen before the clock is read, so the difference is negative and moves the press back to when it really happened.
- **Why change the engine instead of writing our own input:** about 5 lines instead of a new input system, and we keep using the course engine's key mapping.
- **Known limit:** the engine keeps one press per button per frame, and resets "just pressed" when a key is released. A tap where the key goes down and up within one frame (< ~16 ms) is not counted. Normal key presses last 50–100 ms, so this doesn't happen in practice.

## Beat rows from the MIDI tempo
- **Problem:** with only notes on screen it is hard to read the rhythm, especially in gaps between notes. Horizontal lines on every beat help, but they must follow the song's tempo, not a fixed BPM guessed by hand.
- **Solution:** `beats.cpp` / `beats.hpp`. `beats_load` reads the same MIDI file and, after `doTimeAnalysis`, converts every quarter note (each `getTicksPerQuarterNote` ticks, up to `getFileDurationInTicks`) to seconds with `getTimeInSeconds`. That uses the tempo track, so tempo changes are followed automatically.
- **Drawing:** `beats_render` uses the same rule as the notes: `y = hit row − (beat_time − song_time) × SCROLL_SPEED`, with the same `SCROLL_SPEED` (declared in `notes.hpp`). So the lines stay in sync with the notes and the music. They are drawn before lanes and notes, so they sit underneath. Every 4th line (bar start) is bright, the others dim.
- **Memory:** same approach as the chart: the number of beats is known before filling, so one exact-size `SDL_calloc`, freed in `beats_shutdown` (called from `game_shutdown`).
- **Known limit:** bars are assumed to be 4/4. The MIDI time signature is not read, so a song in 3/4 or 6/8 would get bar lines in the wrong places. The beat lines themselves are still correct.
