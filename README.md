# ABYSS MORPH

Open-source guitar DSP and an experimental editor for the NanoCore. The project explores how to fit a stereo distortion effect into a small RISC-V callback and how to verify each block of audio against a native C implementation.

**Start offline.** The DSP builds on a computer with synthetic inputs. No pedal, firmware, neural model or account is required. There is no flashable image, updater or verified recovery procedure here. Do not install the review ELF on a pedal.

| Start here | What you can do |
| --- | --- |
| [015V HOST](firmware/015V-host) | Run CRUSH in a 48 kHz, 64-frame planar callback and compare native and emulated output. |
| [015U SYMBIONT](firmware/015U-symbiont) | Explore CRUSH and FOLD with stereo isolation, ramps and bypass handling. |
| [015S native MORPH](firmware/015S-native-morph) | Study the headless parameter mailbox, preset encoding and engine transitions. |
| [NEXUS 008](nexus/README.md) | Open the desktop editor or pair a phone with a desktop through a local relay. |
| [Research notes](docs/RESEARCH.md) | Review CPU and stack evidence, the Xuantie build, limitations and open questions. |

## Run the DSP

Use Python 3.10+ and a C11 compiler with GCC or Clang builtins. Run from the repository root. On systems with `cc`, use the first command. With the full Zig 0.13.0 distribution, use the second instead. On Windows, use `python` and the path to `zig.exe`.

~~~sh
python3 tools/check.py
python3 tools/check.py --zig zig --soak
~~~

`--soak` exercises one million paired in-place and separate-buffer blocks. The tests keep assertions enabled. All build products go under `build/`. Use `--cc clang` to select another native compiler.

For the optional RISC-V comparison, use Zig 0.13.0 and a Python environment with Unicorn 2.1.4 installed.

~~~sh
python3 tools/check.py --zig zig --rv32 --soak
~~~

The runner compiles two generic review layouts and a native reference library. Only run with trusted source and local build outputs. The comparison loads native code into Python. No tests download dependencies or open hardware.

## Work on NEXUS

The [editor guide](nexus/README.md) covers desktop use, simulated tests and phone pairing. The editor can change live sound and recall presets when connected and armed. Keep it disconnected for development.

## Contributing

Useful contributions include portable build results, additional synthetic audio cases, and tests for stale or malformed editor state. Include the command, tool versions, expected result and observed result. Keep issues and pull requests free of firmware, device dumps, private presets, recordings, models, identifiers and pairing links.

## License

[MIT](LICENSE) for the software and documentation in this repository. Preserve the [third-party notices](THIRD_PARTY.md). This is an independent research project. Vendor software, private sound assets and theme artwork are outside this distribution.
