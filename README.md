# GridSense

GridSense is designed to watch a 3-phase, 4-wire supply (415/230 V, 50 Hz) and tell maintenance staff which panel and which phase has a problem, before someone has to go looking for it.

In the full design, each panel gets a small node that reads voltage, current, power, energy, frequency and power factor on all three phases, plus the enclosure temperature. The node sends every reading to a backend. The backend checks the readings, logs an event with the panel, phase, value and time, and shows it in the dashboard. Staff can open a work order from it, which closes only once the readings are back to normal.

This is our entry for the Vishwakarma Awards 2026-27 (Sustainable Energy theme). Stage 1 and Stage 2 are cleared. We submitted the working prototype for Stage 3 in December 2026.

## How it started

GridSense is Mutharasappan's own idea. He came up with it while thinking about how faults are handled in a big place like our college. There, people come to know about a fault only after it has happened. So he asked himself:

- What if every floor in every block had its own node?
- What if the readings and faults were kept on a server? A handwritten log can be lost, or an entry can be missed, and then that data is gone.
- What if the power house had one clear procedure to follow for every fault?
- What if a machine learning model could warn us before a fault happens?

The first three shaped what is in this repo: a node, a server log and work orders that follow a fault until it is fixed. The machine learning part is a plan for later. Nothing is built for it yet.

It began as a college project, the IoT Based Power Monitoring and Fault Identification System, and we entered it in the Vishwakarma Awards as GridSense. At Stage 1 it was only an idea on paper. By December we had it on a breadboard, and it did not go smoothly:

- The PZEM energy meter would not answer. We counted 282 failed reads. It started working after we powered its measuring side from mains line and neutral and moved it to the hardware serial pins, D6 and D7. The first good reading came around midnight.
- PCB rev D had 7 wire-link holes drilled on or touching part holes. We fixed that in rev D.1, which passes the design check.
- On 20 December it ran on live mains for 3.75 hours. The results are below, including the target we missed.

## Stage 3 prototype and test results

For Stage 3 we built the node on a breadboard and measured one phase (R): a Seeed XIAO ESP32-S3, one PZEM-004T V4 with a CT, a DS18B20 and a DS3231. One relay is fitted and its state is reported. Mains wiring sits on screw terminals, off the breadboard.

![Stage 3 prototype on our bench](docs/images/stage3-prototype.webp)

We logged live single-phase mains for 3.75 hours on 20 December 2026, from a fused feed and an MCB and RCD protected socket, with a lamp as the load.

| What we measured | Target | Result |
|---|---|---|
| Time between readings | 10 s or less | 7 s median (met), about 12 s average (missed) |
| Delay before a reading shows, 95% of readings | 120 s or less | 52 s |
| Length of the logging run | 3 h or more | 3.75 h, 1,102 readings |
| Mains voltage | Inside 195.5 to 253 V | 202 to 208 V, 205.4 V average |
| Frequency | | 49.8 to 50.1 Hz |
| Power factor | | 0.96 (median) |
| Communication fault | Caught and logged | 1 of 1 caught, logged with its time and cleared |

![Dashboard during the test](docs/images/stage3-dashboard.webp)

We have not tested a real electrical fault on the hardware yet. The only fault it caught was a lost reply from the meter module. The voltage and phase alarm rules are tested in software so far.

Next: get the rev D.1 controller PCB made, add PZEM modules for the Y and B phases, put the node in an enclosure and test on a real 3-phase supply.

## What is built so far

| Part | State |
|---|---|
| Backend (FastAPI, rule engine, database) | Working. Backend tests pass. |
| Dashboard (React + TypeScript) | Working. Builds with no TypeScript errors. |
| Database seed with sample campus, panels and readings | Working |
| Built-in simulator | Working. Simulated readings are stored and shown as simulated. |
| Stage 3 prototype, one phase (R), breadboard | Working. Tested 3.75 h on live mains (see above). |
| Controller PCB rev D.1 | Designed in EasyEDA, passes DRC, not made yet |
| Node firmware (XIAO ESP32-S3), phase R | In [`firmware`](firmware). This is a cleaned-up version. It has not been run on the board yet. |
| Hand-drawn schematic scan | Not in this repo yet |
| KiCad schematic | Planned, will be added as the schematic is redrawn |
| SSR switching | In the design, kept off. The relay API is not wired to hardware. |

## Hardware

| Part | Used for |
|---|---|
| Seeed XIAO ESP32-S3 | Node controller, Wi-Fi |
| 3 x PZEM-004T V4 with CTs | One per phase. Modbus-RTU on one serial bus, addresses 01 to 03. Separate UARTs during bring-up. |
| DS18B20 on GPIO2 (D1) | Enclosure temperature |
| DS3231 on I2C, GPIO5/6 (D4/D5) | Keeps time when the network drops |
| Serial bus on D6/D7 (GPIO43/44) | ESP TX to PZEM RX, PZEM TX to ESP RX |
| 3 x SSR-40DA on GPIO7/8/9 | In the design, kept off until a safety review |
| Hi-Link HLK-5M05 + LiPo cell | 5 V supply with battery backup |

## Alarm rules (defaults)

All limits live in `backend/.env` and can be changed per device.

| Check | Default |
|---|---|
| Undervoltage | Below 195.5 V (15% under 230 V) |
| Overvoltage | Above 253 V (10% over 230 V) |
| Phase imbalance | Above 10% |
| Loss of voltage | 15 V or less, and only when another phase still has healthy voltage |
| Enclosure temperature | 65 °C, warning only |
| Device offline | No reading for 120 s |
| Clock skew allowed | 60 s |

A PZEM that stops answering, or sends a bad reading, is logged as a sensor fault. It is never treated as a lost phase.

Each device can also be put in log-only mode. Events are still logged, but nobody is alerted. This is meant for the first days on a new panel, while the limits are checked against a reference meter.

## How a fault moves

1. A reading goes outside its limits.
2. The backend checks that it is not just a sensor fault.
3. An event is logged with the panel, phase, value and time.
4. A notification shows in the dashboard, and staff open a work order. SMS and email alerts are not built yet.
5. The repair is logged and marked restored.
6. The work order closes only after a new reading from that phase is back to normal.

## How the node talks to the backend

The node sends each reading as JSON over HTTP POST to `/telemetry/`. Every device has its own key, sent in the `X-Ingest-Key` header. An admin creates the key with `POST /devices/{id}/ingest-key`. It is shown once and only a hash is stored. Sample time from the node is stored apart from the time the backend received it.

In the database, a campus has blocks, a block has floors, and each device sits on a floor.

## Run it on your laptop

You need Python and Node.js. We last tested with Python 3.13 and Node.js 22.

Backend:

```bash
cd backend
python -m venv .venv
source .venv/bin/activate        # Windows: .\.venv\Scripts\Activate.ps1
pip install -r requirements.txt
cp .env.example .env             # then edit it, see below
alembic upgrade head
python ../database/seed.py       # run from backend, so it uses the same .env and database
uvicorn app.main:app --reload --port 8000
```

In `backend/.env`, set at least:
- `DATABASE_URL=sqlite:///./power_monitoring.db` to try it without PostgreSQL
- `ADMIN_USERNAME` and `ADMIN_PASSWORD` (8 or more characters) for the admin login
- `INGEST_API_KEY` to any long random text

API docs open at http://127.0.0.1:8000/docs.

Dashboard:

```bash
cd frontend
npm install
npm run dev
```

The dashboard opens at http://localhost:5173.

Demo logins created by the seed (local demo data only):

| Role | Username | Password |
|---|---|---|
| Admin | your `ADMIN_USERNAME` | your `ADMIN_PASSWORD` |
| Operator | `operator1` | `operator123` |
| Shift in-charge | `shift_incharge1` | `shift123` |
| Electrical engineer | `engineer1` | `engineer123` |
| Management | `mgmt1` | `mgmt123` |
| Technician | `technician1` | `tech123` |

Use "Simulate fault" in the top bar to send test readings. They are stored and shown as demo data.

Tests:

```bash
cd backend
ADMIN_USERNAME=sysadmin ADMIN_PASSWORD=testadminpassword123 pytest -q

cd ../frontend
npm run build
npm run lint
npm run test:e2e                 # needs: npx playwright install chromium
```

## Folders

| Folder | What is in it |
|---|---|
| `firmware` | [Code for the node](firmware/README.md) |
| `backend/app/rules` | The alarm rules |
| `backend/app/api` | API routes |
| `backend/app/services` | Fault logging, device settings, return-to-normal check |
| `backend/alembic` | Database migrations |
| `backend/tests` | Backend tests |
| `frontend/src` | Dashboard |
| `database/seed.py` | Sample data |
| `frontend/e2e` | Browser tests |
| `docs` | [How it works](docs/how-it-works.md), [API](docs/api.md), [database](docs/database.md) |

## Safety

This is a monitoring system, not a protection device. It does not replace fuses, MCBs, MCCBs, earthing or proper isolation. Our Stage 3 mains test ran only from a fused feed and an MCB and RCD protected socket. It has not been tried on a real panel, and that needs a safety review and qualified supervision first. The SSRs stay off until that review is done.

## Team

We are three students at PSG College of Technology, Coimbatore.

- **Mutharasappan AR:** idea and planning, software, PCB design
- **Subhasree G:** pitching and presentation
- **Aswin:** soldering
