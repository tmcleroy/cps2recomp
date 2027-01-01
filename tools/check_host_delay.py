#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
"""Check the delay actually negotiated by two local MVC processes with isolated launcher settings."""
import argparse
from pathlib import Path
import re
import shutil
import socket
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def play(work, program, rom, global_delay, cli, expected, theirs):
    # Each machine's delay is its own: `expected` the host's, which has `cli`; `theirs` the guest's, from launcher.ini alone.
    (work / 'game.ini').write_text('')
    prefs = work / 'user/CPS-2 Recomp/launcher.ini'
    prefs.write_text('[online]\n' + ('' if global_delay is None else f'delay={global_delay}\n'))
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as available:
        available.bind(('127.0.0.1', 0))
        port = str(available.getsockname()[1])
    base = [str(program), '--rom', str(rom), '--headless', '--frames', '90', '--net-service', 'off']
    host_args = base + ['--host', port, '--settings', str(work / 'game.ini'), '--eeprom', str(work / 'host.eeprom'), *cli]
    guest_args = base + ['--join', '127.0.0.1:' + port, '--settings', str(work / 'guest.ini'), '--eeprom', str(work / 'guest.eeprom')]
    with subprocess.Popen(host_args, cwd=work, stderr=subprocess.PIPE, text=True) as host:
        try:
            guest = subprocess.run(guest_args, cwd=work, capture_output=True, text=True, timeout=50)
            _, host_log = host.communicate(timeout=10)
        finally:
            if host.poll() is None:
                host.kill()
    def says(log, own, other):
        return re.search(rf"the match is on: .*\({own} frames? of delay; the others' {other}\)", log)
    if host.returncode or guest.returncode or not says(host_log, expected, theirs) or not says(guest.stderr, theirs, expected):
        raise RuntimeError(f'expected {expected} frames for the host and {theirs} for the guest\n{host_log}\n{guest.stderr}')
    print(f'PASS {global_delay=} {cli=} → host {expected}, guest {theirs}', flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--rom', type=Path, required=True)
    parser.add_argument('--program', type=Path, default=ROOT / 'build/mvsc/mvsc')
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix='cps2-host-delay-') as tmp:
        work = Path(tmp)
        # Portable mode lets each case supply a real launcher.ini without touching the player's settings.
        program = Path(shutil.copy2(args.program.resolve(), work))
        for dll in args.program.resolve().parent.glob('*.dll'):
            shutil.copy2(dll, work)
        (work / 'portable.txt').touch()
        (work / 'user/CPS-2 Recomp').mkdir(parents=True)
        for case in (
            (None, [], 0, 0),
            (5, [], 5, 5),
            (0, [], 0, 0),
            (5, ['--launcher-net-delay', '3'], 3, 5),
            (5, ['--net-delay', '0', '--launcher-net-delay', '5'], 0, 5),
        ):
            play(work, program, args.rom.resolve(), *case)


if __name__ == '__main__':
    main()
