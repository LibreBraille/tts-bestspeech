"""Tests for the BestSpeech provider.

Run after build.sh. Environment:
  PROVIDER_DIR  where build.sh wrote provider and provider-host (default: ./dist)
  QEMU_ARM      a command that runs ARM Linux programs, such as "qemu-arm -r 5.10".
                When it is unset the ARM audio parity test is skipped.
"""
from pathlib import Path
import hashlib
import io
import os
import shlex
import subprocess
import unittest
import wave

BASE = Path(__file__).resolve().parent
PROVIDERS = Path(os.environ.get('PROVIDER_DIR', BASE / 'dist')).resolve()
QEMU = shlex.split(os.environ.get('QEMU_ARM', ''))
TEXT = 'Hello, this is a test of the native speech synthesizer voices.'


class ProviderTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        for name in ('provider', 'provider-host'):
            assert (PROVIDERS / name).is_file(), name + ' is missing; run build.sh first'

    def run_provider(self, *args, text=TEXT, arm=False):
        command = (QEMU if arm else []) + [str(PROVIDERS / ('provider' if arm else 'provider-host')), *map(str, args)]
        return subprocess.run(command, input=text.encode() if isinstance(text, str) else text,
                              capture_output=True, timeout=60)

    def audio(self, voice, rate=145, arm=False, text=TEXT):
        result = self.run_provider('synthesize', voice, rate, arm=arm, text=text)
        self.assertEqual(result.returncode, 0, result.stderr)
        with wave.open(io.BytesIO(result.stdout)) as wav:
            self.assertEqual((wav.getnchannels(), wav.getsampwidth(), wav.getframerate()), (1, 2, 11025))
            frames = wav.readframes(wav.getnframes())
            self.assertTrue(any(frames))
            return frames

    def test_native_presets_produce_distinct_audio(self):
        catalog = self.run_provider('voices').stdout.decode().splitlines()
        self.assertEqual(catalog, ['voice-%d\tVoice %d' % (i, i) for i in range(1, 7)])
        audio = [hashlib.sha256(self.audio('voice-%d' % i)).hexdigest() for i in range(1, 7)]
        self.assertEqual(len(set(audio)), 6, 'Presets must change native voice data, not only labels')

    def test_rate_changes_native_duration(self):
        slow = self.audio('voice-1', 80)
        fast = self.audio('voice-1', 450)
        self.assertGreater(len(slow), len(fast) * 1.5)

    def test_arm_executable_is_static_hardfloat(self):
        binary = str(PROVIDERS / 'provider')
        elf = subprocess.check_output(['arm-linux-gnueabihf-readelf', '-h', binary], text=True)
        self.assertIn('hard-float ABI', elf)
        program = subprocess.check_output(['arm-linux-gnueabihf-readelf', '-l', binary], text=True)
        self.assertNotIn('INTERP', program)

    @unittest.skipUnless(QEMU, 'QEMU_ARM is not set')
    def test_arm_audio_matches_host_audio(self):
        self.assertEqual(self.audio('voice-1'), self.audio('voice-1', arm=True))

    def test_invalid_voice_rate_and_utf8_are_rejected_without_wav(self):
        for voice, rate in [('missing', '145'), ('voice-1', '79'), ('voice-1', '451'), ('voice-1', '145;bad')]:
            result = self.run_provider('synthesize', voice, rate)
            self.assertNotEqual(result.returncode, 0)
            self.assertEqual(result.stdout, b'')
        result = self.run_provider('synthesize', 'voice-1', '145', text=b'\xff')
        self.assertNotEqual(result.returncode, 0)
        self.assertEqual(result.stdout, b'')
        self.assertTrue(self.run_provider('synthesize', 'voice-1', '145', text='café — test').stdout.startswith(b'RIFF'))


if __name__ == '__main__':
    unittest.main()
