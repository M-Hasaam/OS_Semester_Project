# OS Semester Project — Smart Traffic & Parking Simulation

Two-process traffic simulation (F10 and F11 intersections) with pthread-based vehicles, semaphore-protected parking, and pipe IPC for emergency alerts — visualised in real time with an SFML GUI.

## Requirements

- Linux / WSL (Ubuntu)
- `gcc`, `make`, `libsfml-dev`

```bash
sudo apt-get update
sudo apt-get install build-essential libsfml-dev
```

## Build

```bash
make        # builds the simulation binary
make gui    # builds the SFML GUI
```

To clean all binaries:

```bash
make clean
```

## Run

```bash
./gui
```

The GUI launches the simulation automatically — no need to run `./simulation` separately.  
Press `Escape` or close the window to stop.

> **CLI only (no GUI):** `./simulation` — press `Ctrl+C` to stop.

## Running the Tests

```bash
bash test_project.sh
bash test_runner.sh
```

Python test suite:

```bash
cd tests
python3 test_simulation.py
```
