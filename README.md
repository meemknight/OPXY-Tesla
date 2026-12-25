# Tesla

An efficient, clean-room Open-XY recreation of the behavior of the original
OP-1 VOltage synth engine. It is not affiliated with or endorsed by Teenage
Engineering. It was designed from public manuals, demonstrations and user
analysis, not from proprietary implementation code.

Tesla combines two lookup-table oscillators with a fixed-memory AM path:

- **Ampere** moves the primary oscillator from sine, through saw, to square while increasing a modest AM edge.
- **Ground** moves the secondary oscillator through the same sine → saw → square path. With both at the saw midpoint and a small Detune, they form a compact, supersaw-like pair.
- **Filter** is divided into three continuous regions: 0–33% opens a low-pass filter; 33–66% is raw and noise-free; 66–100% progressively adds noise while leaving the oscillator harmonics unfiltered. The default, 50%, is in the raw, noise-free region.
- **Detune** sweeps the second oscillator smoothly from unison down one octave.
- **Crush** (parameter 5, directly below Ampere on the second encoder page; default 0) adds rate reduction and bit-depth loss for coarse, rain-like textures.
- **Spread** (parameter 6) is a short, slowly moving additive ensemble delay. It broadens a mono sound without adding another stable detune, retains the dry level, and grows to a stronger one-third wet layer at 100%; use the track mixer for actual stereo placement.
- **LFO Rate** and **LFO Amt** (parameters 7–8) currently move Ampere at block rate; Amount 0 is inert, smaller turns are intentionally more audible, and the curve lifts further near the top for a 25% deeper maximum sweep. The cubic rate curve is very slow near 0 and reaches roughly 12 Hz at 100%. A local disabled compile-time constant in `engine.cpp` retains the clean Filter sweep for future experimentation; it never changes Filter noise.

The Twin Resonators display joins Ampere and Ground at the center of the
arc. Filter moves the complete towers, Detune stretches the dimmer trace,
Crush steps the waveform and Spread lifts the main arc up to 8 pixels. LFO Rate and Amount open
the seven windings on the left and right respectively. Held notes light
the tips and move the current. Reduced motion keeps the trace still.

The audio callback uses no allocation, I/O, floating point or platform-specific
code. Each voice is 2,084 bytes, including a fixed 512-sample ensemble buffer, and the sine lookup table is shared read-only data.

## Develop

Keep the [SDK](https://github.com/etcetc000/open-xy) beside this repository as
`../open-xy`, on `staging`; adjust the commands if yours is elsewhere. The
[first-machine guide](https://github.com/etcetc000/open-xy/blob/staging/docs/first-machine.md)
covers prerequisites. Read the
[core machines](https://github.com/etcetc000/open-xy-core-machines) as worked
examples and the [machine API](https://github.com/etcetc000/open-xy/blob/staging/docs/api.md)
for the supported interfaces. Follow the
[UX conventions](https://github.com/etcetc000/open-xy/blob/staging/docs/ux.md);
Macro Osc is the two-page reference. Synth starters with five to eight controls
use the [shared header](https://github.com/etcetc000/open-xy/blob/staging/docs/display.md#two-page-header):
keep its SVG block and update the labels/value captions with your controls.
Columns without alternates repeat the same saved parameter on both rows.
Agent instructions are in [AGENTS.md](AGENTS.md).

Build and audition the synth in the browser:

```sh
python ../open-xy/sdk.py preview --machine . --out ../previews/tesla-001
python ../open-xy/tools/serve_harness.py --preview ../previews/tesla-001
```

```sh
python ../open-xy/sdk.py test --machine . --cxx clang++ --host-cxx g++
```

Extend `tests/` as the machine's behavior grows. The starter is a minimal
implementation, not a finished instrument. Keep generated output outside this
repository. The generated workflow checks source, sound tests and synth previews
on Linux, and compiles the native module on Windows; it never uses a device.
Its `OPEN_XY_REF` starts at `staging`; pin a compatible SDK commit for a release.

## Hardware and publication

Follow the SDK's [firmware build guide](https://github.com/etcetc000/open-xy/blob/staging/docs/build.md)
and [hardware profiling workflow](https://github.com/etcetc000/open-xy/blob/staging/docs/profiling.md).
Keep firmware and stock content outside every checkout. Commit the machine,
build with profiling enabled, install when authorized and collect three runs.
The host estimate printed by `test` cannot substitute for those measurements.

### Hardware CPU measurement

Three OP-XY OS 1.2.1 captures measured Tesla at commit
`a742ab1f927086dc28135d8f6a5070d337284fc8` with the SDK's
`opxy-synth-c8-sweep-v1` benchmark. Each capture covered 74 workloads
including the midpoint, 72 individual control settings and the combined run.

The highest median average was **3.068589%** of the audio block budget
at Crush 25%. The highest single block across all three captures reached
**3.247120%** at Crush 87.5%. Both are below Open-XY's recommended 3.5%.
The midpoint median was 2.246128% and the combined median was 2.348363%.

| Capture | Highest mean (Crush 25%) | Worst observed block | Peak setting |
| --- | ---: | ---: | --- |
| 1 | 3.068589% | 3.247120% | Crush 87.5% |
| 2 | 3.068589% | 3.247120% | Crush 87.5% |
| 3 | 3.068589% | 3.224231% | Crush 75.0% |

The benchmark measures one synth voice, including the oscillator and filter.
It excludes graphics and does not establish full-project CPU use or maximum
polyphony. Normal playing and the device checklist need separate validation.

For [catalog submission](https://github.com/etcetc000/open-xy/blob/staging/docs/catalog.md#submit-a-machine),
use the SDK-generated `cpu` object for this revision.

```json
{
  "benchmark": "opxy-synth-c8-sweep-v1",
  "commit": "a742ab1f927086dc28135d8f6a5070d337284fc8",
  "firmware_sha256": "a1a1b1efdb6fd939e29f4e2f0baa350ae036b75cba28f3c8fd82ecbc9075f83f",
  "runs": 3,
  "block_percent": 3.068589,
  "peak_percent": 3.24712,
  "midpoint_percent": 2.246128,
  "combined_percent": 2.348363,
  "worst_setting": {
    "control": 4,
    "label": "Crush",
    "value": 536870911
  }
}
```

The catalog must pin the measured commit. Committing this README creates a new
commit and does not automatically transfer this record to it; remeasure the
new revision or request a maintainer-approved CPU carry for a change that
cannot affect performance. Keep raw captures and firmware private; publish the
generated report separately if a public evidence link is needed.

The generated starter is covered by [LICENSE](LICENSE). Preserve notices for
code you reuse and include the licences of any dependencies or ports.
