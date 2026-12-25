# API

Start the backend and open http://127.0.0.1:8000/docs to see every route and try it. This page covers the main ones.

## Login

`POST /auth/login` with a username and password returns a token. Send it with every request:

```
Authorization: Bearer <token>
```

Anyone can register with `POST /auth/register`, but only as an operator. An admin creates the other accounts.

## Sending a reading

`POST /telemetry/`, one request per phase. The device sends its key in the `X-Ingest-Key` header.

```json
{
  "device_id": 1,
  "phase": "R",
  "voltage": 205.4,
  "current": 0.027,
  "power": 5.3,
  "energy": 0.017,
  "power_factor": 0.95,
  "frequency": 50.0,
  "temperature": 28.9,
  "sampled_at": "2026-12-20T00:49:01+05:30",
  "source": "REAL",
  "data_quality": "good"
}
```

- `phase` is R, Y or B.
- `source` is REAL, SIMULATION or TEST.
- A reading dated more than 60 seconds in the future is refused.
- If a device has its own key, the shared key does not work for it.

## Main routes

| Route | What it does |
|---|---|
| `GET /dashboard/live?device_id=1` | Latest readings, status and open faults of one device |
| `GET /dashboard/summary` | Campus summary |
| `GET /telemetry/?device_id=1&phase=R` | Past readings |
| `GET /faults/` | List of faults |
| `PUT /faults/{id}/acknowledge` | Acknowledge a fault |
| `PUT /faults/{id}/rectify` | Mark a fault as fixed |
| `POST /maintenance/work-orders` | Create a work order |
| `POST /maintenance/work-orders/{id}/attempts` | Add a note |
| `PUT /maintenance/work-orders/{id}/status` | Change the status: assigned, in_progress, restored or closed |
| `GET /devices/{id}/limits` | Alarm limits of a device |
| `PUT /devices/{id}/limits` | Change them, or switch to log-only mode (admin) |
| `POST /devices/{id}/ingest-key` | Make a new key for a device (admin). It is shown once. |
| `POST /relays/{id}/on` and `/off` | Save a relay command (admin). Nothing is switched. |
| `GET /notifications/` | Notifications |
| `GET /audit/` | Audit log (admin) |
| `GET /health` | Check that the backend is up |

Closing a work order returns error 409 if the new reading is not normal yet.
