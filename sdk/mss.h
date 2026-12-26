/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The interface of the Miles Sound System 3.6 mss32.dll that the game uses. mss32.def lists the same exports.

#ifndef DUNE_MSS_H
#define DUNE_MSS_H

#include <windows.h>
#include <mmsystem.h>

#define U8 unsigned char
#define U32 unsigned long
#define S32 signed long

// AIL_sample_status
#define SMP_PLAYING 0x0004

// Sample formats
#define DIG_F_MONO_16 1

#define AIL_IMPORT __declspec(dllimport)
#define AIL_API __stdcall

extern "C" {

// Handles
typedef struct _DIG_DRIVER *HDIGDRIVER;
typedef struct _MDI_DRIVER *HMDIDRIVER;
typedef struct _SAMPLE *HSAMPLE;
typedef struct _SEQUENCE *HSEQUENCE;
typedef struct _STREAM *HSTREAM;
typedef struct _AUDIO *HAUDIO;
typedef struct _REDBOOK *HREDBOOK;
typedef struct _WAVE_SYNTH *HWAVESYNTH;
typedef S32 HTIMER;
typedef void *AILLPDIRECTSOUND;
typedef void *AILLPDIRECTSOUNDBUFFER;

// Callbacks
typedef void (AIL_API *AILTIMERCB)(U32 user);
typedef void (AIL_API *AILSAMPLECB)(HSAMPLE sample);
typedef void (AIL_API *AILSTREAMCB)(HSTREAM stream);
typedef S32 (AIL_API *AILEVENTCB)(HMDIDRIVER driver, HSEQUENCE sequence, S32 status, S32 data1, S32 data2);
typedef S32 (AIL_API *AILTIMBRECB)(HMDIDRIVER driver, S32 bank, S32 patch);
typedef S32 (AIL_API *AILPREFIXCB)(HSEQUENCE sequence, S32 log, S32 data);
typedef void (AIL_API *AILTRIGGERCB)(HSEQUENCE sequence, S32 log, S32 data);
typedef void (AIL_API *AILBEATCB)(HMDIDRIVER driver, HSEQUENCE sequence, S32 beat, S32 measure);
typedef void (AIL_API *AILSEQUENCECB)(HSEQUENCE sequence);

// Start-up, shutdown and settings
AIL_IMPORT S32 AIL_API AIL_startup(void);
AIL_IMPORT void AIL_API AIL_shutdown(void);
AIL_IMPORT S32 AIL_API AIL_set_preference(U32 number, S32 value);
AIL_IMPORT S32 AIL_API AIL_get_preference(U32 number);
AIL_IMPORT LPSTR AIL_API AIL_last_error(void);
AIL_IMPORT void AIL_API AIL_set_error(LPSTR message);
AIL_IMPORT void AIL_API AIL_lock(void);
AIL_IMPORT void AIL_API AIL_unlock(void);
AIL_IMPORT S32 AIL_API AIL_background(void);
AIL_IMPORT void AIL_API AIL_delay(S32 intervals);
AIL_IMPORT void AIL_API AIL_serve(void);
AIL_IMPORT U32 AIL_API AIL_ms_count(void);

// Memory and files
AIL_IMPORT void *AIL_API AIL_mem_alloc_lock(U32 size);
AIL_IMPORT void AIL_API AIL_mem_free_lock(void *memory);
AIL_IMPORT S32 AIL_API AIL_file_error(void);
AIL_IMPORT S32 AIL_API AIL_file_size(char *filename);
AIL_IMPORT void *AIL_API AIL_file_read(char *filename, void *destination);
AIL_IMPORT S32 AIL_API AIL_file_write(char *filename, void *source, U32 size);

// Timers
AIL_IMPORT HTIMER AIL_API AIL_register_timer(AILTIMERCB callback);
AIL_IMPORT U32 AIL_API AIL_set_timer_user(HTIMER timer, U32 user);
AIL_IMPORT void AIL_API AIL_set_timer_period(HTIMER timer, U32 microseconds);
AIL_IMPORT void AIL_API AIL_set_timer_frequency(HTIMER timer, U32 hertz);
AIL_IMPORT void AIL_API AIL_set_timer_divisor(HTIMER timer, U32 divisor);
AIL_IMPORT void AIL_API AIL_start_timer(HTIMER timer);
AIL_IMPORT void AIL_API AIL_start_all_timers(void);
AIL_IMPORT void AIL_API AIL_stop_timer(HTIMER timer);
AIL_IMPORT void AIL_API AIL_stop_all_timers(void);
AIL_IMPORT void AIL_API AIL_release_timer_handle(HTIMER timer);
AIL_IMPORT void AIL_API AIL_release_all_timers(void);

// Digital driver
AIL_IMPORT S32 AIL_API AIL_waveOutOpen(HDIGDRIVER *driver, LPHWAVEOUT *waveOut, U32 deviceId, LPWAVEFORMAT format);
AIL_IMPORT void AIL_API AIL_waveOutClose(HDIGDRIVER driver);
AIL_IMPORT S32 AIL_API AIL_digital_handle_release(HDIGDRIVER driver);
AIL_IMPORT S32 AIL_API AIL_digital_handle_reacquire(HDIGDRIVER driver);
AIL_IMPORT void AIL_API AIL_digital_configuration(HDIGDRIVER driver, S32 *rate, S32 *format, char *description);
AIL_IMPORT S32 AIL_API AIL_digital_master_volume(HDIGDRIVER driver);
AIL_IMPORT void AIL_API AIL_set_digital_master_volume(HDIGDRIVER driver, S32 volume);
AIL_IMPORT S32 AIL_API AIL_active_sample_count(HDIGDRIVER driver);
AIL_IMPORT S32 AIL_API AIL_set_DirectSound_HWND(HDIGDRIVER driver, HWND window);
AIL_IMPORT void AIL_API AIL_get_DirectSound_info(HSAMPLE sample, AILLPDIRECTSOUND *directSound, AILLPDIRECTSOUNDBUFFER *soundBuffer);
AIL_IMPORT S32 AIL_API AIL_set_direct_buffer_control(HSAMPLE sample, U32 command);

// Samples
AIL_IMPORT HSAMPLE AIL_API AIL_allocate_sample_handle(HDIGDRIVER driver);
AIL_IMPORT HSAMPLE AIL_API AIL_allocate_file_sample(HDIGDRIVER driver, void *fileImage, S32 block);
AIL_IMPORT void AIL_API AIL_release_sample_handle(HSAMPLE sample);
AIL_IMPORT void AIL_API AIL_init_sample(HSAMPLE sample);
AIL_IMPORT S32 AIL_API AIL_set_sample_file(HSAMPLE sample, void *fileImage, S32 block);
AIL_IMPORT void AIL_API AIL_set_sample_address(HSAMPLE sample, void *start, U32 size);
AIL_IMPORT void AIL_API AIL_set_sample_type(HSAMPLE sample, S32 format, U32 flags);
AIL_IMPORT void AIL_API AIL_start_sample(HSAMPLE sample);
AIL_IMPORT void AIL_API AIL_stop_sample(HSAMPLE sample);
AIL_IMPORT void AIL_API AIL_resume_sample(HSAMPLE sample);
AIL_IMPORT void AIL_API AIL_end_sample(HSAMPLE sample);
AIL_IMPORT U32 AIL_API AIL_sample_status(HSAMPLE sample);
AIL_IMPORT void AIL_API AIL_set_sample_playback_rate(HSAMPLE sample, S32 rate);
AIL_IMPORT S32 AIL_API AIL_sample_playback_rate(HSAMPLE sample);
AIL_IMPORT void AIL_API AIL_set_sample_volume(HSAMPLE sample, S32 volume);
AIL_IMPORT S32 AIL_API AIL_sample_volume(HSAMPLE sample);
AIL_IMPORT void AIL_API AIL_set_sample_pan(HSAMPLE sample, S32 pan);
AIL_IMPORT S32 AIL_API AIL_sample_pan(HSAMPLE sample);
AIL_IMPORT void AIL_API AIL_set_sample_loop_count(HSAMPLE sample, S32 loopCount);
AIL_IMPORT S32 AIL_API AIL_sample_loop_count(HSAMPLE sample);
AIL_IMPORT void AIL_API AIL_set_sample_loop_block(HSAMPLE sample, S32 startOffset, S32 endOffset);
AIL_IMPORT void AIL_API AIL_set_sample_position(HSAMPLE sample, U32 position);
AIL_IMPORT U32 AIL_API AIL_sample_position(HSAMPLE sample);
AIL_IMPORT void AIL_API AIL_set_sample_user_data(HSAMPLE sample, U32 index, S32 value);
AIL_IMPORT S32 AIL_API AIL_sample_user_data(HSAMPLE sample, U32 index);
AIL_IMPORT S32 AIL_API AIL_minimum_sample_buffer_size(HDIGDRIVER driver, S32 rate, S32 format);
AIL_IMPORT S32 AIL_API AIL_sample_buffer_ready(HSAMPLE sample);
AIL_IMPORT void AIL_API AIL_load_sample_buffer(HSAMPLE sample, U32 bufferIndex, void *buffer, U32 size);
AIL_IMPORT S32 AIL_API AIL_sample_buffer_info(HSAMPLE sample, U32 *position0, U32 *size0, U32 *position1, U32 *size1);
AIL_IMPORT AILSAMPLECB AIL_API AIL_register_SOB_callback(HSAMPLE sample, AILSAMPLECB callback);
AIL_IMPORT AILSAMPLECB AIL_API AIL_register_EOB_callback(HSAMPLE sample, AILSAMPLECB callback);
AIL_IMPORT AILSAMPLECB AIL_API AIL_register_EOS_callback(HSAMPLE sample, AILSAMPLECB callback);
AIL_IMPORT AILSAMPLECB AIL_API AIL_register_EOF_callback(HSAMPLE sample, AILSAMPLECB callback);

// Streams
AIL_IMPORT HSTREAM AIL_API AIL_open_stream(HDIGDRIVER driver, char *filename, S32 memorySize);
AIL_IMPORT void AIL_API AIL_close_stream(HSTREAM stream);
AIL_IMPORT S32 AIL_API AIL_service_stream(HSTREAM stream, S32 fill);
AIL_IMPORT void AIL_API AIL_auto_service_stream(HSTREAM stream, S32 enable);
AIL_IMPORT void AIL_API AIL_start_stream(HSTREAM stream);
AIL_IMPORT void AIL_API AIL_pause_stream(HSTREAM stream, S32 pause);
AIL_IMPORT S32 AIL_API AIL_stream_status(HSTREAM stream);
AIL_IMPORT void AIL_API AIL_stream_info(HSTREAM stream, S32 *rate, S32 *format, S32 *length, S32 *memorySize);
AIL_IMPORT void AIL_API AIL_set_stream_volume(HSTREAM stream, S32 volume);
AIL_IMPORT S32 AIL_API AIL_stream_volume(HSTREAM stream);
AIL_IMPORT void AIL_API AIL_set_stream_pan(HSTREAM stream, S32 pan);
AIL_IMPORT S32 AIL_API AIL_stream_pan(HSTREAM stream);
AIL_IMPORT void AIL_API AIL_set_stream_playback_rate(HSTREAM stream, S32 rate);
AIL_IMPORT S32 AIL_API AIL_stream_playback_rate(HSTREAM stream);
AIL_IMPORT void AIL_API AIL_set_stream_loop_count(HSTREAM stream, S32 loopCount);
AIL_IMPORT S32 AIL_API AIL_stream_loop_count(HSTREAM stream);
AIL_IMPORT void AIL_API AIL_set_stream_position(HSTREAM stream, S32 position);
AIL_IMPORT S32 AIL_API AIL_stream_position(HSTREAM stream);
AIL_IMPORT void AIL_API AIL_set_stream_user_data(HSAMPLE sample, U32 index, S32 value);
AIL_IMPORT S32 AIL_API AIL_stream_user_data(HSAMPLE sample, U32 index);
AIL_IMPORT AILSTREAMCB AIL_API AIL_register_stream_callback(HSTREAM stream, AILSTREAMCB callback);

// MIDI driver
AIL_IMPORT S32 AIL_API AIL_midiOutOpen(HMDIDRIVER *driver, LPHMIDIOUT *midiOut, U32 deviceId);
AIL_IMPORT void AIL_API AIL_midiOutClose(HMDIDRIVER driver);
AIL_IMPORT S32 AIL_API AIL_MIDI_handle_release(HMDIDRIVER driver);
AIL_IMPORT S32 AIL_API AIL_MIDI_handle_reacquire(HMDIDRIVER driver);
AIL_IMPORT S32 AIL_API AIL_XMIDI_master_volume(HMDIDRIVER driver);
AIL_IMPORT void AIL_API AIL_set_XMIDI_master_volume(HMDIDRIVER driver, S32 volume);
AIL_IMPORT S32 AIL_API AIL_active_sequence_count(HMDIDRIVER driver);
AIL_IMPORT S32 AIL_API AIL_lock_channel(HMDIDRIVER driver);
AIL_IMPORT void AIL_API AIL_release_channel(HMDIDRIVER driver, S32 channel);
AIL_IMPORT void AIL_API AIL_send_channel_voice_message(HMDIDRIVER driver, HSEQUENCE sequence, S32 status, S32 data1, S32 data2);
AIL_IMPORT void AIL_API AIL_send_sysex_message(HMDIDRIVER driver, void *message);
AIL_IMPORT AILEVENTCB AIL_API AIL_register_event_callback(HMDIDRIVER driver, AILEVENTCB callback);
AIL_IMPORT AILTIMBRECB AIL_API AIL_register_timbre_callback(HMDIDRIVER driver, AILTIMBRECB callback);
AIL_IMPORT HWAVESYNTH AIL_API AIL_create_wave_synthesizer(HDIGDRIVER digital, HMDIDRIVER midi, void *library, S32 polyphony);
AIL_IMPORT void AIL_API AIL_destroy_wave_synthesizer(HWAVESYNTH synthesizer);

// Sequences
AIL_IMPORT HSEQUENCE AIL_API AIL_allocate_sequence_handle(HMDIDRIVER driver);
AIL_IMPORT void AIL_API AIL_release_sequence_handle(HSEQUENCE sequence);
AIL_IMPORT S32 AIL_API AIL_init_sequence(HSEQUENCE sequence, void *image, S32 number);
AIL_IMPORT void AIL_API AIL_start_sequence(HSEQUENCE sequence);
AIL_IMPORT void AIL_API AIL_stop_sequence(HSEQUENCE sequence);
AIL_IMPORT void AIL_API AIL_resume_sequence(HSEQUENCE sequence);
AIL_IMPORT void AIL_API AIL_end_sequence(HSEQUENCE sequence);
AIL_IMPORT U32 AIL_API AIL_sequence_status(HSEQUENCE sequence);
AIL_IMPORT void AIL_API AIL_set_sequence_tempo(HSEQUENCE sequence, S32 tempo, S32 milliseconds);
AIL_IMPORT S32 AIL_API AIL_sequence_tempo(HSEQUENCE sequence);
AIL_IMPORT void AIL_API AIL_set_sequence_volume(HSEQUENCE sequence, S32 volume, S32 milliseconds);
AIL_IMPORT S32 AIL_API AIL_sequence_volume(HSEQUENCE sequence);
AIL_IMPORT void AIL_API AIL_set_sequence_loop_count(HSEQUENCE sequence, S32 loopCount);
AIL_IMPORT S32 AIL_API AIL_sequence_loop_count(HSEQUENCE sequence);
AIL_IMPORT void AIL_API AIL_sequence_position(HSEQUENCE sequence, S32 *beat, S32 *measure);
AIL_IMPORT void AIL_API AIL_branch_index(HSEQUENCE sequence, U32 marker);
AIL_IMPORT S32 AIL_API AIL_channel_notes(HSEQUENCE sequence, S32 channel);
AIL_IMPORT S32 AIL_API AIL_controller_value(HSEQUENCE sequence, S32 channel, S32 controller);
AIL_IMPORT void AIL_API AIL_map_sequence_channel(HSEQUENCE sequence, S32 sequenceChannel, S32 newChannel);
AIL_IMPORT S32 AIL_API AIL_true_sequence_channel(HSEQUENCE sequence, S32 sequenceChannel);
AIL_IMPORT void AIL_API AIL_set_sequence_user_data(HSEQUENCE sequence, U32 index, S32 value);
AIL_IMPORT S32 AIL_API AIL_sequence_user_data(HSEQUENCE sequence, U32 index);
AIL_IMPORT void AIL_API AIL_register_ICA_array(HSEQUENCE sequence, U8 *array);
AIL_IMPORT AILSEQUENCECB AIL_API AIL_register_sequence_callback(HSEQUENCE sequence, AILSEQUENCECB callback);
AIL_IMPORT AILBEATCB AIL_API AIL_register_beat_callback(HSEQUENCE sequence, AILBEATCB callback);
AIL_IMPORT AILPREFIXCB AIL_API AIL_register_prefix_callback(HSEQUENCE sequence, AILPREFIXCB callback);
AIL_IMPORT AILTRIGGERCB AIL_API AIL_register_trigger_callback(HSEQUENCE sequence, AILTRIGGERCB callback);

// CD audio
AIL_IMPORT HREDBOOK AIL_API AIL_redbook_open(U32 drive);
AIL_IMPORT void AIL_API AIL_redbook_close(HREDBOOK disc);
AIL_IMPORT void AIL_API AIL_redbook_eject(HREDBOOK disc);
AIL_IMPORT void AIL_API AIL_redbook_retract(HREDBOOK disc);
AIL_IMPORT U32 AIL_API AIL_redbook_id(HREDBOOK disc);
AIL_IMPORT U32 AIL_API AIL_redbook_status(HREDBOOK disc);
AIL_IMPORT U32 AIL_API AIL_redbook_tracks(HREDBOOK disc);
AIL_IMPORT U32 AIL_API AIL_redbook_track(HREDBOOK disc);
AIL_IMPORT void AIL_API AIL_redbook_track_info(HREDBOOK disc, U32 track, U32 *start, U32 *end);
AIL_IMPORT U32 AIL_API AIL_redbook_play(HREDBOOK disc, U32 start, U32 end);
AIL_IMPORT U32 AIL_API AIL_redbook_stop(HREDBOOK disc);
AIL_IMPORT U32 AIL_API AIL_redbook_pause(HREDBOOK disc);
AIL_IMPORT U32 AIL_API AIL_redbook_resume(HREDBOOK disc);
AIL_IMPORT U32 AIL_API AIL_redbook_position(HREDBOOK disc);
AIL_IMPORT S32 AIL_API AIL_redbook_volume(HREDBOOK disc);
AIL_IMPORT S32 AIL_API AIL_redbook_set_volume(HREDBOOK disc, S32 volume);

// Quick functions
AIL_IMPORT S32 AIL_API AIL_quick_startup(S32 useDigital, S32 useMidi, U32 rate, S32 bits, S32 channels);
AIL_IMPORT void AIL_API AIL_quick_shutdown(void);
AIL_IMPORT void AIL_API AIL_quick_handles(HDIGDRIVER *digital, HMDIDRIVER *midi);
AIL_IMPORT HAUDIO AIL_API AIL_quick_load(char *filename);
AIL_IMPORT HAUDIO AIL_API AIL_quick_copy(HAUDIO audio);
AIL_IMPORT void AIL_API AIL_quick_unload(HAUDIO audio);
AIL_IMPORT S32 AIL_API AIL_quick_play(HAUDIO audio, U32 loopCount);
AIL_IMPORT HAUDIO AIL_API AIL_quick_load_and_play(char *filename, U32 loopCount, S32 wait);
AIL_IMPORT void AIL_API AIL_quick_halt(HAUDIO audio);
AIL_IMPORT S32 AIL_API AIL_quick_status(HAUDIO audio);
AIL_IMPORT void AIL_API AIL_quick_set_volume(HAUDIO audio, S32 volume, S32 balance);
AIL_IMPORT void AIL_API AIL_quick_set_speed(HAUDIO audio, S32 speed);

// Stands for the parts of the SDK header that are not reproduced here: the driver, sample and sequence records and a few more functions.
extern int zMss000, zMss001, zMss002, zMss003, zMss004, zMss005, zMss006, zMss007, zMss008, zMss009, zMss010, zMss011, zMss012, zMss013;
extern int zMss014, zMss015, zMss016, zMss017, zMss018, zMss019, zMss020, zMss021, zMss022, zMss023, zMss024, zMss025, zMss026, zMss027;
extern int zMss028, zMss029, zMss030, zMss031, zMss032, zMss033, zMss034, zMss035, zMss036, zMss037, zMss038, zMss039, zMss040, zMss041;
extern int zMss042, zMss043, zMss044, zMss045, zMss046, zMss047, zMss048, zMss049, zMss050, zMss051, zMss052, zMss053, zMss054, zMss055;
extern int zMss056, zMss057, zMss058, zMss059, zMss060, zMss061, zMss062, zMss063, zMss064, zMss065, zMss066, zMss067, zMss068, zMss069;
extern int zMss070, zMss071, zMss072, zMss073, zMss074, zMss075, zMss076, zMss077, zMss078, zMss079, zMss080, zMss081, zMss082, zMss083;
extern int zMss084, zMss085, zMss086, zMss087, zMss088, zMss089, zMss090, zMss091, zMss092, zMss093, zMss094, zMss095, zMss096, zMss097;
extern int zMss098, zMss099, zMss100, zMss101, zMss102, zMss103, zMss104, zMss105, zMss106, zMss107, zMss108, zMss109, zMss110, zMss111;
extern int zMss112, zMss113, zMss114, zMss115, zMss116, zMss117, zMss118, zMss119, zMss120, zMss121;

}

#endif
