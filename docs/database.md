# Database

PostgreSQL, or SQLite for trying it on a laptop. The tables are created with `alembic upgrade head`.

| Table | What it holds |
|---|---|
| `colleges`, `blocks`, `floors` | Where things are |
| `devices` | One row per node: its floor, last seen time, own alarm limits, alert mode and a hash of its key |
| `telemetry` | One row per phase per reading |
| `faults` | What went wrong, on which phase, the measured value, the limit and the times |
| `work_orders` | One repair job for a fault |
| `work_attempts` | Notes added to a work order |
| `relays` | Relay commands. `actual_state` is empty because nothing is wired yet. |
| `notifications` | Alerts shown in the dashboard |
| `users` | Logins, roles, and the block or floor a user can see |
| `audit_logs` | Who did what, and when |

Two times are saved for each reading. `sampled_at` is when the node took it. `received_at` is when the backend got it.

`python ../database/seed.py`, run from the `backend` folder, adds sample data.
