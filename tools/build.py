"""Build the C99 library and optionally run C/Python tests. No dependencies."""
from __future__ import annotations

import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
SOURCES = [ROOT / 'src' / name for name in (
    'bigint.c', 'arithmetic.c', 'division.c', 'sqrt.c', 'bigint_api.c',
)]


def run(command):
    print(' '.join(map(str, command)), flush=True)
    subprocess.run(list(map(str, command)), cwd=ROOT, check=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--test', action='store_true', help='Run C and Python tests')
    parser.add_argument('--cc', default=os.environ.get('CC', 'gcc'), help='GCC/Clang executable')
    args = parser.parse_args()
    compiler = shutil.which(args.cc)
    if not compiler:
        parser.exit(1, 'Compiler not found. Install GCC/Clang and add it to PATH (or use --cc).\n')
    output = ROOT / 'build'
    output.mkdir(exist_ok=True)
    flags = ['-std=c99', '-O2', '-Wall', '-Wextra', '-Wpedantic',
             '-finput-charset=UTF-8', '-fexec-charset=UTF-8', '-I', ROOT / 'include']
    if sys.platform == 'win32':
        library, link = output / 'bigint.dll', ['-shared', '-static-libgcc']
    elif sys.platform == 'darwin':
        library, link = output / 'libbigint.dylib', ['-dynamiclib', '-fPIC']
    else:
        library, link = output / 'libbigint.so', ['-shared', '-fPIC']
    run([compiler, *flags, *link, *SOURCES, '-o', library])
    print(f'Built: {library}', flush=True)
    if args.test:
        native_test = output / ('test_c_api.exe' if os.name == 'nt' else 'test_c_api')
        run([compiler, *flags, ROOT / 'tests' / 'test_c_api.c', *SOURCES, '-o', native_test])
        run([native_test])
        run([sys.executable, '-m', 'unittest', 'discover', '-s', 'tests', '-v'])


if __name__ == '__main__':
    try:
        main()
    except subprocess.CalledProcessError as error:
        raise SystemExit(error.returncode)
