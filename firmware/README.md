# Node firmware

Code for the one-phase GridSense node. It reads voltage, current, power, energy, frequency and power factor on phase R, plus the enclosure temperature, and sends them to the backend over Wi-Fi.

## Where this code stands

We used an earlier version of this program while building the prototype. That one had our Wi-Fi details and test code in it, so this is a cleaned-up version for the repo.

- Checked on a laptop with stand-in sensors: good, bad and missing meter replies, a missing temperature sensor and a clock that is not set.
- Not compiled for the ESP32 or run on the board yet.
- The relay stays off. This version does not switch it or report its state.
- Only phase R is read. Y and B will be added when their PZEM modules are fitted.

## Wiring

| XIAO pin | GPIO | Goes to |
|---|---|---|
| D1 | 2 | DS18B20 data, with a 4.7 kΩ resistor to 3.3 V |
| D4 | 5 | DS3231 SDA |
| D5 | 6 | DS3231 SCL |
| D6 | 43 | PZEM RX |
| D7 | 44 | PZEM TX, through a level shifter or resistor divider (5 V to 3.3 V) |
| D8 | 7 | Relay input, kept off |

The PZEM's measuring side is live at 230 V, and it does not answer until mains is on. Use a fused feed and an MCB and RCD protected socket, and switch off before touching any wire.

## Upload it

1. Install VS Code with the PlatformIO extension and open this `firmware` folder.
2. Copy `include/config.h.example` to `include/config.h` and fill in your Wi-Fi, the backend address and the device key. Git ignores `config.h`.
3. Upload: `pio run -e node -t upload`
4. Open the Serial Monitor at 115200 and set the clock once, in UTC: `SET 2026 12 20 10 30 00`

## If something goes wrong

| What you see | What to check |
|---|---|
| `No good reply from the PZEM (timeout)` | Mains on L and N, 5 V and GND, and that TX and RX are crossed |
| `Clock not set, so nothing was sent` | Send the `SET` command. Change the DS3231 battery if it keeps happening. |
| `server replied 401` | The device key in `config.h` |

If the meter does not reply, the node sends empty values marked `timeout`. The backend logs that as a sensor fault, not a lost phase.

`src/set_pzem_address.cpp` gives each PZEM its own address, for when three share one line. Run it with `pio run -e set_pzem_address -t upload`, with one meter connected at a time.
