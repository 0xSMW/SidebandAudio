#ifndef SB_DSP_H
#define SB_DSP_H
#include <stddef.h>
#include "include/SBEngine.h"
#define SB_DSP_MAX_EQ_BANDS SB_ENGINE_MAX_EQ_BANDS
/* All frequencies are Hz, gains dB. rate, smart_speed and silence_sensitivity are ignored here.
   Normalization mode 0 targets -14 with Voice Boost, otherwise unity; the custom target is
   clamped to -20...-6. De-esser threshold / maximum reduction in dB:
   normal -6.75 / 10, strong -9 / 13. */
typedef SBEngineEQBand sb_dsp_eq_band;
typedef SBEngineConfig sb_dsp_config;
typedef struct sb_dsp sb_dsp;
/* Supports 8...192 kHz, one or two channels; NULL on invalid bounds/allocation.
   A zero-initialized configuration disables optional effects. */
sb_dsp *sb_dsp_create(double sample_rate, unsigned channels, size_t max_frames);
void sb_dsp_destroy(sb_dsp *dsp);
/* Configure/reset/process must be serialized. Configuration changes crossfade EQ. */
void sb_dsp_configure(sb_dsp *dsp, const sb_dsp_config *config);
/* Same contract as sb_engine_custom_eq_gain_db in include/SBEngine.h. */
double sb_dsp_custom_eq_gain_db(const sb_dsp_config *config, double sample_rate, double frequency);
void sb_dsp_reset(sb_dsp *dsp);
/* Call after reset/configure and before PCM. Seeds accepted loudness history and
   applies the configured normalization gain immediately. Invalid/nonfinite levels
   outside -70...0 are ignored; normalization off always retains unity gain. */
void sb_dsp_seed_loudness(sb_dsp *dsp, float level);
/* Planar channels 1 or 2, finite values sanitized. Rejects n > max_frames,
   invalid pointers or cap < n WITHOUT accepting input (returns 0). Otherwise
   consumes all n, returns <= n. Output may alias input. No allocation here.
   The linked -0.7 dBFS sample limiter always remains active. PCM below its
   ceiling is bit-exact with all optional effects disabled after reset.
   Fixed latency is retained with effects disabled. Leading padding is never
   returned: every produced frame corresponds to accepted source PCM. */
size_t sb_dsp_process(sb_dsp *dsp, const float *const input[2], size_t n,
                      float *const output[2], size_t cap);
/* Drain delayed SOURCE frames only; repeat until zero. No extra synthetic tail.
   After flushing, reset before accepting another stream. cap may be any size. */
size_t sb_dsp_flush(sb_dsp *dsp, float *const output[2], size_t cap);
/* Constant 1024 + ceil(0.010 * sample_rate) source frames. */
size_t sb_dsp_latency(const sb_dsp *dsp);
float sb_dsp_loudness_db(const sb_dsp *dsp); /* -160 until first valid window */
float sb_dsp_smart_threshold(const sb_dsp *dsp); /* processed-domain amplitude */
#endif
