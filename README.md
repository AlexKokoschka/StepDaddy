# Step Mother firmware v1.5.2

Built by CI from commit `f8810f3` on branch main.
Rewritten on every build; do not edit or commit here by hand.

StepBro and the Yummy Gummy synth in one firmware
(Shift + Bank + Play switches between them).

| Board | File | Installed with |
|---|---|---|
| Step Mother, USB micro (Teensy 4.1) | `firmware/StepMother_firmware_v1.5.2.hex` | StepDaddy, or Teensy Loader |
| Step Mother, USB-C (RP2040) | `firmware/StepMother2_firmware_v1.5.2.uf2` | StepDaddy, or copy onto RPI-RP2 (Glide + Function at power-up) |
| Step Sister (RP2040) | `firmware/StepSister_firmware_v1.5.2.uf2` | StepDaddy, or copy onto RPI-RP2 (Glide + Function at power-up) |

## StepDaddy (the updater)

| Platform | File |
|---|---|
| macOS (Apple Silicon) | `updater/StepDaddy-macOS-v1.5.2.dmg` |
| Windows (x64) | `updater/StepDaddy-Windows-v1.5.2.exe` |

Both are unsigned, so each OS warns once on first run.
See `updater/README.md` on main for how to get past that.
