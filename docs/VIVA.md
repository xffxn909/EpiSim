# Presenting EpiSim

## A short opening

I built a visual experiment to find nearby agents without checking every pair. I can freeze the field, run both searches and verify their results. The directed graph records individual events, while Union-Find tells me which groups have ever connected.

## Five questions to demonstrate

**Why a Quadtree?** Each internal node divides the field into four regions. A query skips regions outside its search square and then checks exact squared distances in the remaining leaves. Each point belongs to one leaf. Checking only higher IDs avoids duplicate pairs. Leaves split after eight points. The depth limit of eight stops endless subdivision when points overlap.

**What does the comparison prove?** At 2,000 agents there are 2,000 × 1,999 / 2 = 1,999,000 unordered pairs. Both searches run on the same coordinates. EpiSim checks the complete sorted lists, including both IDs in each pair. Timings are single measurements. The brute-force scan can win for small populations. Repeat several times.

![Comparing the two search results](comparison.png)

**Why keep two kinds of connections?** The directed graph stores one parent for each non-seed case. Recovery is permanent, so the history forms a forest. BFS counts edges from the root. Iterative DFS counts all descendants. Union-Find joins every nearby pair, even two healthy agents. Groups are cumulative and never split. A single large group does not mean everyone was infected.

**Why two heaps?** The min heap serves the earliest scheduled recovery. The max heap serves the highest priority request, breaking ties by waiting time and then ID. A doctor can assign remote help. An earlier recovery may finish before the original deadline. Old events are skipped when popped, so heap size can exceed active cases.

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

## Reading the display

The simulation runs at 60 fixed ticks per simulated second. Contacts and spatial cells refresh every six ticks. The comparison button samples the current positions. New cases are applied together so a newly changed agent cannot trigger another transition in that sample. Counts update immediately and the chart samples twice per simulated second.

Restart reproduces the initial settings on the same build. Repeat manual actions at the same tick for identical replay. Different C++ standard libraries can produce different shuffles. All rules are classroom examples with arbitrary units.
