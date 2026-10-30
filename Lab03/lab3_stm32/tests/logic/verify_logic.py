from pathlib import Path
import shutil
import subprocess
import tempfile

here = Path(__file__).resolve().parent
root = here.parents[1]
gcc = shutil.which('gcc')
if not gcc:
    raise SystemExit('Install a host GCC compiler or add gcc to PATH to run the GPIO tests.')
sources = [root / 'Core/Src' / name for name in
           ('input_reading.c', 'traffic_light.c', 'seven_segment.c', 'timer.c')]
with tempfile.TemporaryDirectory(prefix='lab3-logic-') as temp:
    for tick in (10, 1, 100):
        exe = Path(temp) / ('logic_' + str(tick) + '.exe')
        subprocess.run([gcc, '-std=c11', '-Wall', '-Wextra', '-Werror',
                        '-DTIMER_TICK_MS=' + str(tick), '-include', str(here / 'mock_hal.h'),
                        '-I', str(root / 'Core/Inc'), '-I', str(here),
                        str(here / 'test_logic.c'), *map(str, sources), '-o', str(exe)], check=True)
        cases = ('phase', 'adaptive', 'buttons', 'hold', 'range', 'bounce', 'blink', 'display', 'timer') if tick == 10 else ('timer',)
        for case in cases:
            print(f'Tick {tick} ms / {case}', flush=True)
            subprocess.run([str(exe), case], check=True)
print('All 11 logic checks passed.')
