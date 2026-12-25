#include "display.h"
#include <opxy/math/Q31.hpp>

namespace tesla {
inline void display_reset(DisplayState& state) { state.phase = 0; state.lfo_phase = 0; state.header.reset(); }

// The display mirrors the oscillator control law: sine â†’ saw â†’ square. The
// waveform scrolls slowly but its shape is always determined by its control.
inline opxy::i32 waveform_y(opxy::i32 phase, opxy::u32 point, opxy::i32 shape,
                            opxy::i32 step, opxy::i32 crush) {
    using namespace opxy::draw;
    opxy::i32 angle = (phase + static_cast<opxy::i32>(point) * step) % 3600;
    if (angle < 0) angle += 3600;
    const opxy::i32 sine_wave = -sine(angle) * 26 / unit;
    const opxy::i32 saw_wave = 26 - angle * 52 / 3600;
    const opxy::i32 square_wave = angle < 1800 ? -26 : 26;
    const opxy::i32 half = 0x40000000;
    opxy::i32 wave;
    if (shape < half) {
        const opxy::i32 mix = shape >> 15;
        wave = sine_wave + (saw_wave - sine_wave) * mix / 32767;
    } else {
        const opxy::i32 mix = (shape - half) >> 15;
        wave = saw_wave + (square_wave - saw_wave) * mix / 32767;
    }
    // Crush gives the moving arc a visible stepped resolution, matching its
    // rate/bit-reduced sound without adding any display resources.
    const opxy::i32 grid = 1 + (crush >> 29);
    return wave / grid * grid;
}

// Each half is a closed ribbon centred on its own transform. Taper both
// ends to the breakout pins and a shared midpoint, even while detuned.
inline void waveform(Frame::path_type& path, opxy::i32 phase, opxy::i32 shape,
                     opxy::i32 thickness, opxy::i32 step, opxy::i32 offset,
                     opxy::i32 crush, opxy::i32 span, opxy::i32 lift = 0, bool right = false) {
    using namespace opxy::draw;
    // sin(pi * i / 31)^0.38, mirrored across the half-wave.
    static constexpr opxy::i32 envelope[16] = {
        0, 429, 557, 647, 719, 779, 829, 873, 909, 940, 965, 985, 1000, 1012, 1020, 1024
    };
    opxy::u32 key = static_cast<opxy::u32>(span * 32 + thickness);
    for (opxy::u32 i = 0; i < 32; ++i) {
        const opxy::i32 x = (2 * static_cast<opxy::i32>(i) - 31) * span * unit / 62;
        const opxy::i32 taper = envelope[i < 16 ? i : 31 - i];
        // Spread raises the joined arc in a shallow parabola, fixed at both pins.
        const opxy::i32 t = static_cast<opxy::i32>(right ? 31 - i : i);
        const opxy::i32 rise = lift * t * (62 - t) / (31 * 31);
        const opxy::i32 y = (waveform_y(phase, i, shape, step, crush) + offset) * taper - rise;
        const opxy::i32 half = unit / 2 + (thickness - 1) * taper / 2;
        path.points[i] = {x, y - half};
        path.points[63 - i] = {x, y + half};
        // Include the actual samples so idle parameter changes invalidate the outline.
        key = key * 16777619u ^ static_cast<opxy::u32>(y);
    }
    path.key = key ? key : 1u;
}

// The SVG stores two identical runs of 67 paths after the four currents
// and eight header bars. Each winding moves as a lip, face and highlight.
inline void tower(Frame& frame, opxy::u32 first, opxy::i32 dx, opxy::i32 fan, bool held) {
    using namespace opxy::draw;
    for (opxy::u32 part = 0; part < 67; ++part) {
        if (part >= 65 && !held) {
            hide(frame, first + part);
            continue;
        }
        opxy::i32 dy = 0;
        if (part >= 20 && part < 41) {
            const opxy::i32 turn = static_cast<opxy::i32>((part - 20) / 3) - 3;
            dy = turn * (fan >> 19); // up to four additional pixels per turn
        }
        place(frame, first + part, dx * unit, dy, unit, 0, Paint::keep);
    }
}

inline opxy::i32 tone_zone_amount(opxy::i32 distance) {
    const opxy::i32 third = 0x2aaaaaaa;
    return distance >= third ? opxy::q31::maximum : distance * 3;
}

inline void tone_caption(char* out, opxy::u32 capacity, opxy::i32 tone) {
    using namespace opxy::draw;
    const opxy::i32 third = 0x2aaaaaaa;
    const opxy::i32 two_thirds = 0x55555554;
    const char* label = "raw";
    opxy::i32 amount = opxy::q31::maximum;
    if (tone < third) {
        label = "lp";
        amount = third - tone;
    } else if (tone >= two_thirds) {
        label = "nz";
        amount = tone - two_thirds;
    } else {
        copy(out, capacity, label);
        return;
    }
    char number[4] = {};
    header_amount(number, sizeof(number), tone_zone_amount(amount));
    copy(out, capacity, label);
    opxy::u32 at = 0;
    while (at + 1 < capacity && out[at]) ++at;
    if (at + 1 < capacity) out[at++] = ' ';
    for (opxy::u32 n = 0; at + 1 < capacity && number[n]; ++n) out[at++] = number[n];
    out[at] = 0;
}

inline void display(DisplayState& state, const opxy::SynthScreenInput& input, Frame& frame) {
    using namespace opxy::draw;
    const char* const titles[8] = {"Ampere", "Ground", "Filter", "Detune", "Crush", "Spread", "LFO Rate", "LFO Amt"};
    char values[8][header_capacity] = {};
    for (opxy::u32 i = 0; i < 8; ++i)
        header_amount(values[i], header_capacity, input.slots()[i]);
    tone_caption(values[2], header_capacity, input.slots()[2]);
    const opxy::u8 pages[2][4] = {{0, 1, 2, 3}, {4, 5, 6, 7}};
    page_header(state.header, input, frame, titles, values, 4, pages);

    const auto notes = input.heldNotes().valueOr(0);
    const bool held = notes > 0 && notes <= 128;
    if (!input.reducedMotion() && held)
        state.phase = (state.phase + static_cast<opxy::u32>(clamp(input.elapsed(), 0, 102)) * 4u) % 3600u;

    // Follow the engine's cubic rate curve. The display has its own phase;
    // audio LFO phases are per voice and are not available to the UI.
    const opxy::i32 lfo_rate = input.slots()[6];
    if (!input.reducedMotion() && held && lfo_rate) {
        const opxy::i32 square = opxy::q31::multiply(lfo_rate, lfo_rate);
        const opxy::u32 curve = static_cast<opxy::u32>(opxy::q31::multiply(square, lfo_rate));
        const opxy::u32 increment = 1949u + (curve >> 11) + (curve >> 14);
        // elapsed is Q10 seconds, not milliseconds.
        state.lfo_phase += static_cast<opxy::u32>(static_cast<opxy::i64>(increment)
            * static_cast<opxy::u32>(clamp(input.elapsed(), 0, 102)) * 44100u / 1024u);
    }
    const opxy::i32 lfo_angle = static_cast<opxy::i32>((static_cast<opxy::i64>(state.lfo_phase) * 3600u) >> 32);
    const opxy::i32 lfo_level = lfo_rate ? (sine(lfo_angle) + unit) / 2 : 0;
    const opxy::i32 color_motion = (lfo_level * (input.slots()[7] >> 21)) / 1024;
    const opxy::u32 left_shade = color_motion >= 320 ? 7 : 8;
    const opxy::u32 right_shade = color_motion >= 320 ? 7 : color_motion >= 64 ? 9 : 2;

    // Filter translates each complete resonator by +/-23 px. Only the
    // horizontal span of the wave follows it, never its height or thickness.
    const opxy::i32 dx = 23 - ((input.slots()[2] >> 16) * 46 + 16383) / 32767;
    const opxy::i32 span = 88 - dx;
    const opxy::i32 phase = static_cast<opxy::i32>(state.phase);
    const opxy::i32 crush = input.slots()[4];
    const opxy::i32 lift = (input.slots()[5] >> 16) * (8 * unit) / 32767;
    const opxy::i32 detune = input.slots()[3];
    const opxy::i32 step = 116 - (detune >> 16) * 58 / 32767;
    const opxy::i32 drop = 6 + (detune >> 16) * 12 / 32767;
    for (opxy::u32 side = 0; side < 2; ++side) {
        const opxy::i32 x = 240 * unit + (side ? span : -span) * (unit / 2);
        waveform(frame.paths[side], phase, input.slots()[side], 3, 116, 0, crush, span, lift, side != 0);
        waveform(frame.paths[side + 2], phase + (side ? step * 31 : 0),
                 input.slots()[1], 1, step, drop, crush, span);
        place(frame, side, x, 85 * unit, unit, side ? right_shade : left_shade, Paint::fill_and_stroke);
        place(frame, side + 2, x, 85 * unit, unit, side ? 7 : 5, Paint::fill_and_stroke);
    }
    tower(frame, 12, dx, lfo_rate, held);
    tower(frame, 79, -dx, input.slots()[7], held);
}
}
