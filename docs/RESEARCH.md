# From a distortion kernel to a stereo callback

## Signal path and contract

CRUSH smooths DEFORM and LEVEL independently. A one-pole filter provides a low-frequency component. Increasing DEFORM emphasizes the difference between the input and that component, then blends a soft saturator with a clipped signal. Four interpolated evaluations per frame reduce abrupt steps. The result is mixed with the dry sample. The audio loop uses caller-owned memory and performs no file, network, UI or heap operations.

[015V HOST](../firmware/015V-host/src/host.c) models a nine-argument MOD10 interface. Start with a zeroed `AbyssHost` and set `sample_rate` to `48000.f`. Use separate left and right arrays of 64 floats, either exactly in place per channel or disjoint. Input mode 0 is mono, nonzero is stereo. Keep a state per stream. The first normalized parameter controls DEFORM through the existing RATE position. LEVEL stays at 70. Clearing the marker at byte offset 4 reinitializes the two channels on the next valid block.

~~~c
#include "host.h"

void process_demo(void) {
    AbyssHost state = {.sample_rate = 48000.f};
    float left[64] = {0.25f}, right[64] = {0};
    float deform = 0.7f;
    uint8_t mode = 0;
    abyss_host(&state, left, right, left, right, 64, &deform, 1, &mode);
    /* Retain state between calls in a streaming application. */
}
~~~

For a standalone interleaved audio application see [015U](../firmware/015U-symbiont/src/symbiont.h). It exposes both CRUSH and FOLD. The [015S controller](../firmware/015S-native-morph/src/hal.h) shares the bridge and kernel from 015U. The public build keeps it headless.

## Reproducible offline checks

The [runner](../tools/check.py) was exercised on Windows x86-64 with Python 3.12, Zig 0.13.0 and Unicorn 2.1.4. Other compiler and operating system combinations need independent confirmation.

| Check | Observed result |
| --- | --- |
| 015S | 50 settings cases, engine ramp, stereo isolation and preset migration checks passed. |
| 015U | 3,200 blocks matched the shared bridge bit for bit. |
| 015V | 800 stereo blocks per build matched the standalone kernel. Reset, mono, guard words, fallback and invalid control cases passed. State occupied 56 bytes. |
| Exact-repeat experiment | 10,000 blocks of silence, positive and negative DC, alternating extremes and deterministic noise matched baseline audio and state byte for byte. |
| Soak | 1,000,000 paired blocks, 64 million frames per path. In-place and separate buffers matched with finite output. Peak absolute sample was 0.595000088. |
| Generic RV32 | Both layouts passed 16 mono and 16 stereo blocks each against a native library. The two code sections measured 1,136 and 1,134 bytes. Peak observed stack displacement was 112 bytes. |

The optional `ABYSS_EXACT_REPEAT` path evaluates the shaper once when consecutive shaped endpoints are equal. It preserves the original sequence of additions. A measured match on these inputs does not prove universal equivalence or a worst-case speedup. Distinct endpoints still require four evaluations. Fast math stays off and floating-point contraction is disabled.

The first generic layout allows the entry point anywhere in the review section. The second forces it to the start with halfword alignment. Neither linker script describes the physical device. The emulator supplies synthetic arguments and checks the return address, stack pointer, samples, state and guard bytes. It does not simulate clock speed or the full operating system.

## Xuantie reproduction

The original experiment used the Linux x86-64 Xuantie-900 V2.6.1 B-20220906 compiler, GCC 10.2.0 and GNU ld 2.35, targeting RV32 ILP32D. The SDK was identified by [Luban-Lite revision 77fbe30](https://github.com/artinchip/luban-lite/tree/77fbe30dd2de366fae702ece84e1694153d94591/tools/toolchain).

- Archive name `Xuantie-900-gcc-elf-newlib-x86_64-V2.6.1-20220906.tar.gz`
- Size 165,260,682 bytes
- SHA-256 `cdff169b09e9424f127a71300ce2e62ab059291a1b3fbc56c115dfb91c29b991`

With that toolchain already verified and on PATH, run `sh firmware/015V-host/xuantie.sh` from the root. The script creates a single translation unit, retains the callback as an externally visible symbol and links at a generic address. It does not fetch an SDK or read vendor files. The packaged shell wrapper has not been rerun with Xuantie for this release.

In the earlier experiment the ordinary two-file build exceeded the 1,366-byte research budget at 1,402 bytes. Whole-program optimization and section collection brought the code to 1,206 bytes with 160 bytes left. The original offline caller study passed 16 mono and 16 stereo blocks with observed callback stack displacement up to 144 bytes. This measured code size and call compatibility under emulation.

## Where the device work stopped

The following figures come from earlier offline work with stock 1.2. The proprietary inputs and device-specific harness are excluded. These results cannot be regenerated from the synthetic checks alone.

At 48 kHz each 64-frame block spans about 1.333 ms. A requested 600 MHz clock would allow 800,000 cycles per block if sustained. Instruction counts alone cannot establish how many of those cycles are available to the effect.

| Matched trace | Stock steps | HOST steps |
| --- | ---: | ---: |
| Six effects, first switch | 455,769 | 469,708 |
| Six effects, following peak | 103,472 | 117,547 |
| Synthetic four-delay stress, first switch | 1,178,477 | 1,192,629 |
| Synthetic four-delay stress, following peak | 148,444 | 162,519 |

The table pairs each HOST peak with stock on the same input and block. The delay stress layout deliberately duplicated processors. Its availability as a real preset was never established. Initialization work dominated the first block. The paired multi-effect traces reached 4,240 bytes of stack displacement in both versions. These are observed execution paths. They do not bound interrupt nesting, cache stalls, preemption or task stack requirements.

The remaining engineering questions are physical worst-case timing during initialization and switching, stack margin, safe handling of interrupted preset changes, and supported installation and independent restoration. A preset export covers only part of the system. No independent full-OS recovery path was verified. Keep experiments offline and respect device safeguards.
