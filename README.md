# BestSpeech for Bread OS

`tts-bestspeech` is the BestSpeech speech engine for Bread OS readers, packaged
for the Openbread feeds. It depends on `bread-speech-runtime` (>= 0.6-3) and
registers `bestspeech` / BestSpeech on every supported firmware. NLS eReader
firmware discovers changes immediately; Braille Reader firmware needs a reboot.

This repository holds the provider, a small adapter between the speech runtime
and the engine. The engine is [mudb0y/openbst](https://github.com/mudb0y/openbst),
pinned by commit in the Openbread recipe (`packages/tts-bestspeech/package.yaml`)
and built unmodified. The provider runs OpenBST's synthesis pipeline with its
embedded tables; it does not redirect speech to eSpeak.

## Voices and rate

The provider exposes `voice-1` through `voice-6`, labelled Voice 1 through
Voice 6. They use the six native voice indices of OpenBST's 1995 English engine,
each with its own acoustic coefficient tables. Voice 1 is the default. Upstream
supplies no person names, so the adapter does not invent any. The 2006 builds
have `voice_span=0`, which makes their voice number an alias, so they are not
offered as separate voices.

The rate input is a decimal number from 80 to 450. OpenBST's native setting is a
signed percent change to phoneme durations; the adapter sets
`round(14500 / rate) - 100`, which gives the native timing at the shared 145
reference. This is an approximate words-per-minute mapping. Output is 11025 Hz,
so rate changes do not change pitch.

## Provider protocol

`provider voices` prints the voice catalogue as tab-separated rows.
`provider synthesize VOICE RATE` reads at most 4096 bytes of UTF-8 from stdin and
writes a complete mono 16-bit PCM WAV to stdout. The English engine gets ASCII:
common Latin accents and typographic punctuation are transliterated and other
characters become spaces. Malformed UTF-8, NUL, invalid voices or rates, and
oversized input fail. Text cannot inject the engine's tilde commands. The
process never opens a mixer or playback device and stays in the caller's process
group.

## Build and test

On Linux or WSL with Debian gcc 14 and `arm-linux-gnueabihf-gcc`:

```sh
sh build.sh /path/to/openbst            # writes dist/
python3 test_provider.py
```

The build writes `dist/provider-host` for the tests and a fully static
Cortex-A5/VFPv3-D16 hard-float ARM executable, `dist/provider`, with no dynamic
linker or libc dependency on the reader. Set `QEMU_ARM` (for example
`qemu-arm -r 5.10`) to also compare host and ARM audio.

## Licenses

The adapter (`provider.c`, `provider_io.h`) is MIT. OpenBST's code, tests and
tools are MIT, copyright 2026 Stanislaw Przedzinkowski. Its embedded tables are
Berkeley Speech Technologies' and later HumanWare's work; upstream says it
cannot license that data and its MIT grant does not cover it. The complete
upstream notice is installed as
`/opt/share/licenses/tts-bestspeech/LICENSE.upstream` and must stay with the
package.
