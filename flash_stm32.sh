#! /bin/bash
# Flash the firmware and stream its output over RTT (Ctrl+C to stop).
# Check the chip name with: probe-rs chip list | grep -i L4S5
set -e
probe-rs run --chip STM32L4S5VITx --connect-under-reset build/ignition_control_unit.elf
