#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Missing-input diagnostics remain deterministic en_US, including JSON errors."""
import os
from pathlib import Path
import subprocess
import sys

binary = Path(sys.argv[1]).resolve()
base = {k: v for k, v in os.environ.items()
        if k not in {'LANG', 'LC_ALL', 'LC_MESSAGES', 'LANGUAGE'}}
base.update(LANG='C', SYNAPSE_SHORTCUTS_ALLOW_TEST_DATA='1',
            SYNAPSE_SHORTCUTS_DATA='/synapse-test-missing-catalogue')
commands = [['--help'], ['--version'], ['list', '--format', 'text'],
            ['list', '--format', 'json'], ['audit', '--format', 'json']]
locales = ['en_US.UTF-8', 'it_IT.UTF-8', 'de_DE.UTF-8', 'tr_TR.UTF-8',
           'C.UTF-8', 'invalid_LOCALE']

def run(args, env):
    p = subprocess.run([str(binary), *args], env=env, stdin=subprocess.DEVNULL,
                       capture_output=True, timeout=5)
    assert len(p.stdout) + len(p.stderr) < 65536
    return p.returncode, p.stdout, p.stderr

for args in commands:
    expected = run(args, base)
    if args[0] in {'list', 'audit'}:
        assert expected[0] != 0 and b'No such file or directory' in expected[1] + expected[2]
    for locale in locales:
        actual = run(args, {**base, 'LC_ALL': locale, 'LANGUAGE': 'it'})
        assert actual == expected, (args, locale, expected, actual)
print('PASS: 30 CLI locale comparisons including missing-input diagnostics')
