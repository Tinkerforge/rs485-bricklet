#!/usr/bin/env python3

from pathlib import Path
import sys

EMULATOR_DIR = Path(__file__).resolve().parent
sys.path.insert(0, str(EMULATOR_DIR.parent / 'src' / 'bricklib2' / 'emulator'))

from virtual_bricklet import build

build(EMULATOR_DIR, 'XMC1404_Q048x0128', [
    'communication.c',
    'modbus.c',
    'bricklib2/protocols/tfp/tfp.c',
    'bricklib2/utility/communication_callback.c',
    'bricklib2/utility/crc16.c',
    'bricklib2/utility/led_flicker.c',
    'bricklib2/utility/ringbuffer.c',
])
