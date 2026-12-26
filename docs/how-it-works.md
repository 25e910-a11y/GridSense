# How GridSense works

## From the panel to the screen

1. The node reads the meter and sends one reading per phase to the backend.
2. The backend checks who sent it and saves it.
3. The alarm rules check the reading.
4. If something is wrong, a fault is saved and a notification shows in the dashboard.
5. Staff create a work order, fix the problem and mark it restored.
6. The work order closes only after a new reading from that phase is normal.

## Parts of the code

| Part | Where | Built with |
|---|---|---|
| Backend | `backend/app` | FastAPI, SQLAlchemy |
| Alarm rules | `backend/app/rules/engine.py` | Python |
| Alarm limits | `backend/app/rules/thresholds.py`, values from `backend/.env` | Python |
| Database changes | `backend/alembic` | Alembic |
| Dashboard | `frontend/src` | React, TypeScript, Recharts |

The node firmware is in the [firmware](../firmware/README.md) folder. It reads phase R only.

## Device status

The dashboard shows a device as **Offline** if any of these is true:

- the device is turned off in the settings
- a phase (R, Y or B) has no reading
- any reading is older than 120 seconds, or dated more than 60 seconds in the future

If it is online, the status comes from its open faults: **Normal**, **Warning**, **Fault** or **Sensor/Communication Error**.

This version of the code needs readings from all three phases. If only one phase is wired, it shows the device as Offline.

## What each role can do

| | Operator | Shift in-charge | Electrical engineer | Management | Technician | Admin |
|---|---|---|---|---|---|---|
| See readings, faults and relays | Yes | Yes | Yes | Yes | Yes | Yes |
| Acknowledge a fault | | Yes | Yes | | | Yes |
| Mark a fault as fixed | | | Yes | | Yes | Yes |
| See work orders | | Yes | Yes | Yes | Own only | Yes |
| Create a work order | | Yes | Yes | | | Yes |
| Add notes and update a work order | | | Yes | | Own only | Yes |
| Switch relays, manage users and devices, see the audit log | | | | | | Yes |

A user can also be limited to one block or floor. They then see only the devices there.

## Relays

Relay commands are saved in the database only. They are not wired to any SSR, so the dashboard shows the real state as "Not confirmed". This stays off until a safety review.
