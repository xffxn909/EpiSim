# Presenting EpiSim

## A short opening

I built a visual experiment to find nearby agents without checking every pair. I can freeze the field, run both searches and verify their results. The directed graph records individual events, while Union-Find tells me which groups have ever connected.

## A one-minute demo

1. Choose **New scenario → Defaults** and start at **0.25x**. Point out the case counter at the top. With the default Windows settings, seed 42 reaches 40 active cases at **00:03.30**. Point out the violet line on the chart. **Discovered at** stays fixed while **Simulation time** advances. The response stays on even when the count falls.
2. Pause after discovery and click a violet cross. The large circle is the search range. The small white circle is the treatment range. The doctor and an infected person can see each other before they are close enough for treatment. Resume and watch for a blue square.
3. Click a healthy resident near an infected person. The coral circle shows the shorter avoidance range. The inspector identifies the person they are avoiding. The same Quadtree supports all three ranges.
4. Switch to **4x**. Select a gray X to show that a dead person keeps their ID and history. Press **C** to compare the two contact searches on the remaining living people.
5. For a quick control experiment, start a new scenario with zero doctors. Nobody can recover. A person who survives a risk check remains infected.

## Five questions to demonstrate

**Why a Quadtree?** Each internal node divides the field into four regions. A query skips regions outside its search square and then checks exact squared distances in the remaining leaves. Each point belongs to one leaf. Checking only higher IDs avoids duplicate pairs. Leaves split after eight points. The depth limit of eight stops endless subdivision when points overlap.

**What does the comparison prove?** At 2,000 living agents there are 2,000 × 1,999 / 2 = 1,999,000 unordered pairs. Both searches run on the same coordinates. EpiSim checks the complete sorted lists, including both IDs in each pair. Timings are single measurements. The brute-force scan can win for small populations. Repeat several times. The comparison measures contact search only. Steering uses the Quadtree in either mode.

![Comparing the two search results](comparison.png)

**Why keep two kinds of connections?** The directed graph stores one parent for each non-seed case. Recovery and death are permanent, so the history forms a forest. BFS counts edges from the root. Iterative DFS counts all descendants. Union-Find joins every nearby pair, even two healthy agents. Groups are cumulative and never split. A single large group does not mean everyone was infected.

**Why two heaps?** The min heap gives the earliest risk check. Each untreated person faces a one-in-four chance of death every 15 simulated seconds. Checks for treated people are discarded when they reach the top, so heap size can exceed active cases. Each doctor builds a small max heap of patients within 17 units, choosing priority first, then earliest infection, then lowest ID. No timer can heal a person.

**What does 00100001 mean?** Read from right to left starting at zero. Bit 0 marks a doctor, bits 1–2 store speed, 3–4 store turning style, 5 marks immunity, 6 limits speed and 7 marks priority. This example is an immune doctor with the lowest speed level and a straight path. The byte encodes fictional traits. Current state, timestamps and position are separate.

## Algorithm costs

| Operation | Time |
|---|---|
| Scan all pairs | O(n²) |
| Rebuild spatial tree | O(n d) for depth limit d |
| One query | O(visited nodes + candidate points) |
| Order k matches in per-agent groups | O(k log k) upper bound |
| BFS or DFS | O(V + E) worst case |
| Union-Find with path compression and union by size | O(α(n)) amortized |
| Heap push or pop | O(log n) |
| Heap peek, agent lookup by ID and bit tests | O(1) |
| Append counts to the 121-sample history | O(1) |

A packed scene can still have quadratically many matches. Both methods store every match. Only the matching neighbors of each agent need sorting. This keeps replay order consistent between algorithms. The search timer excludes drawing, frame pacing and event processing.

## Where to find the rules

- `Simulation.h` holds the threshold and distances. `Simulation.cpp` records the first discovery in `infect()`. Read `step()` for the order of events.
- `Response.cpp` checks untreated cases, lets eligible doctors treat before contact spread, and picks movement directions after new cases are recorded. The Quadtree gives candidates. Comparing squared distance with squared radius removes the corners of the search square.
- `Agent.h` separates the doctor bit from health. An infected doctor seeks help. A recovered doctor can treat again. A dead doctor stays in the historical record and cannot treat.
- `PointQuadtree.cpp` and `ContactSearch.cpp` exclude dead people. `Field.cpp` draws the markers and circles. `Dashboard.cpp` shows the counts and each person's history.

## Reading the display

The simulation runs at 60 fixed ticks per simulated second. Contacts and spatial cells refresh every six ticks. The comparison button samples the current positions. The simulation decides new cases before applying them, so nobody can pass an infection on in the same sample. When a batch crosses the threshold, the first discovery frame stops at that exact count. Any remaining cases keep their original sources and appear one tick later. Starting above the threshold means discovery at time zero. A high threshold can become unreachable if deaths leave too few people available. Counts update immediately and the chart samples twice per simulated second.

Restart reproduces the initial settings on the same build. Repeat manual actions at the same tick for identical replay. Different C++ standard libraries can produce different shuffles. All rules are classroom examples with arbitrary units.
