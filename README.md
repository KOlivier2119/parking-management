# Kigali City Smart Parking Management System

A console-based parking management system written in C++.

---

## How to Compile and Run

**Requirements:** A C++ compiler with C++17 support (g++ recommended).

```bash
# Compile
g++ -std=c++17 -o parking main.cpp

# Run
./parking          # Linux / macOS
parking.exe        # Windows
```

---

## How It Works

On startup the system loads 7 default slots (3 Cars, 2 Motorcycles, 2 Trucks) and presents a numbered menu. Navigate by typing a number and pressing Enter.

| Option | Action |
|--------|--------|
| 1 | Add a new parking slot |
| 2 | View all slots and their status |
| 3 | Register a vehicle entry |
| 4 | Register a vehicle exit (calculates and prints fee) |
| 5 | View current hourly rates |
| 6 | Update a rate (does not affect past transactions) |
| 7 | See all currently available slots |
| 8 | See all currently parked vehicles |
| 9 | Look up a vehicle's parking history by plate |
| 10 | Daily revenue report |
| 11 | Full transaction history |
| 0 | Exit |

**Billing rule:** Partial hours are rounded up (e.g. 1 hr 20 min → billed as 2 hrs).

---

## Default Rates

| Vehicle Type | Rate |
|---|---|
| Motorcycle | 500 RWF / hr |
| Car | 1,000 RWF / hr |
| Truck | 2,000 RWF / hr |

---

## Data Structures Used

**`unordered_map<string, ParkingSlot>` — slot registry**
Stores all slots keyed by Slot ID. Chosen for O(1) average lookup, insert, and delete — fast regardless of how many slots exist.

**`map<VehicleType, queue<string>>` — available slot queues**
One FIFO queue per vehicle type holding the IDs of free slots. A queue gives O(1) retrieval of the next available slot and O(1) release when a vehicle exits. No scanning needed.

**`unordered_map<string, VehicleRecord>` — active sessions**
Tracks currently parked vehicles keyed by plate number. O(1) lookup ensures fast entry/exit checks.

**`unordered_map<string, string>` — plate-to-slot index**
A reverse lookup from plate → slot ID. Used to prevent a vehicle from being parked twice without having to search the slot map.

**`vector<ParkingTransaction>` — transaction history**
An append-only log of completed parking sessions. A vector is ideal here: records are only ever added (never deleted) and reports iterate through them in order. Each record snapshots the rate at exit time so price updates never alter history.