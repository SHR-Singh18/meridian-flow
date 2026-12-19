# Meridian Flow

A C++17 command-line planner for fictional shipments in Uttar Pradesh. What happens if one route closes while two cities still need 1,600 crates?

| Scenario | Shipped | Unmet | Freight cost |
| --- | ---: | ---: | ---: |
| Normal operations | 1,600 | 0 | ₹20,600 |
| Lucknow to Gorakhpur closed | 1,600 | 0 | ₹24,600 |

The closure raises freight cost by ₹4,000 (19.4%). Kanpur sends 500 more crates to Gorakhpur. It releases 400 crates from its Varanasi allocation and uses the 100 spare units of supply. Lucknow covers the 400-crate gap in Varanasi.

## Run

From this folder with GCC and Python 3.10+ for the tests:

```sh
g++ -std=c++17 -Wall -Wextra -O2 main.cpp -o meridian
./meridian base.txt
./meridian disruption.txt
python -m unittest -v
```

On Windows use `.\\meridian.exe` in place of `./meridian`.

## How it works

The planner first maximises the total number of crates delivered. Among plans with that volume it minimises transport cost. A solution with unmet demand is still valid.

1. Connect a source to warehouses with their available stock as capacity. Add a lane to each reachable city with a capacity and cost per crate. Connect each city to a sink with its requested quantity as capacity.
2. Use Bellman–Ford to find the cheapest remaining source-to-sink path. Send as much as the smallest remaining capacity allows.
3. Add reverse capacity at negative cost. This lets the algorithm undo a cheap early choice if it makes a later shipment expensive.
4. Stop when the sink becomes unreachable. Read final shipments from the original lane capacities minus their remaining capacities.

With V vertices, E residual edges and K augmentations, the bound is O(KVE) time and O(V+E) space. The implementation favours traceability for small scenarios.

## Scenario format

One whitespace-separated record per line. Names cannot contain spaces. Lines may end with comments beginning with #.

```text
supply WarehouseName 100
demand CityName 80
lane WarehouseName CityName 70 12
```

This ships 70 crates for ₹840 and leaves 10 unmet. A missing lane or zero capacity forbids shipment. Quantities and costs are integers from 0 to 1,000,000. Up to 200 sites are supported. Only one lane per warehouse and city pair is allowed. Prices, routes and capacities are invented. The model omits trucks, schedules, fixed costs and multi-stop routes.

## Verification

The tests cover disconnected demand, invalid input and a case where a greedy method costs ₹101 versus ₹4 for the optimum. They also enumerate every feasible plan for 100 seeded two-by-two networks, checking the output, total cost and each constraint.
