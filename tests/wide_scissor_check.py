"""Build and run tests/wide_scissor_check.c: runtime/wide_scissor.h's scissors of the interface plane in frames of
other shapes than 16:9 against values worked out by hand.

Usage: wide_scissor_check.py
"""
import os
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tests' / 'diff'))
from common import MSYS_BIN, compiler  # noqa: E402


def main():
    work = ROOT / 'build' / 'test' / 'wide_scissor'
    work.mkdir(parents=True, exist_ok=True)
    exe = work / ('wide_scissor_check.exe' if os.name == 'nt' else 'wide_scissor_check')
    env = dict(os.environ)
    if os.name == 'nt' and MSYS_BIN.exists():
        env['PATH'] = str(MSYS_BIN) + os.pathsep + env.get('PATH', '')
    for opt in ('-O0', '-O2'):
        subprocess.check_call([compiler(), opt, '-Wall', '-I', str(ROOT / 'runtime'),
                               str(ROOT / 'tests' / 'wide_scissor_check.c'), '-o', str(exe), '-lm'], env=env)
        print(opt, end=': ', flush=True)
        if subprocess.run([str(exe)], env=env).returncode:
            return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
