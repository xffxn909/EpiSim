# EpiSim implementation plan

Build a desktop C++17 and raylib teaching simulator. The audience should be able to pause a run, follow one agent, and explain why the search algorithm matters. All timing and rules are invented for the demo.

## 1. Simulation and spatial search
- Separate drawing from fixed time steps. Give agents stable IDs, a byte of traits, a position and a changing state.
- Index the field with a reusable point Quadtree. Keep an exhaustive pair search as a reference.
- Check boundary cases, overlapping points, tiny groups and identical contact sets on seeded runs.

## 2. Events and analysis
- Use a directed adjacency list for history, BFS for distance and DFS for descendants. Use Union-Find for cumulative contacts.
- Schedule risk checks with a min heap and prioritize patients within each doctor’s reach with a max heap. Keep doctor roles independent of health. Store recent counts in a circular buffer.
- Verify replay, priority ordering, contact groups, history and state counts without opening a window.
- Trigger the response once at the active case threshold. Reuse the Quadtree for pursuit and avoidance. Require in-person treatment for recovery and exclude dead people from future interactions while preserving history.

## 3. Visual experience
- Put the live field first. Keep one stable scale and a compact instrument panel with counts, trend and search metrics. Use shape plus color, a brief event marker and optional trails. No scrolling or decorative motion.
- Include pause, single step, speed, repeatable reset, scenario settings, agent inspection, seeding, spatial cells and history links. Provide a reduced motion mode.
- Compare both searches on the same positions, counting exact distance checks and elapsed search time.

## 4. Delivery
- Build on Windows, inspect rendered frames and test input, resize, restart and multiple population sizes. Review the code and UI independently.
- Write a build guide, controls, complexity notes, limitations and a short viva walkthrough. Publish the reviewed source on GitHub and provide a Windows build.
