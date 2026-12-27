# EpiSim

Watch 100 to 2,000 agents move, inspect one agent's history, and compare two ways of finding nearby pairs on exactly the same frame. A desktop project built with C++17 and raylib.

[Windows download](https://github.com/xffxn909/EpiSim/releases/latest) · [Implementation plan](IMPLEMENTATION_PLAN.md) · [Viva guide](docs/VIVA.md)

![EpiSim simulation field, population counts and history](docs/field.png)

## Get started

Extract the Windows x64 ZIP from Releases and open **EpiSim.exe**. The app uses system fonts and runs offline. The simulation uses fictional rules and arbitrary time units for teaching DSA. It has no predictive or clinical use.

1. Pause with **Space**. Toggle **Quadtree grid** to see the active subdivisions.
2. Click a coral ring. **Person details** shows the person's traits, who infected them and how many people were infected directly or indirectly. White arrows show immediate history at current positions. **Infection links** adds the remaining history.
3. Select **Contacts** for cumulative contact groups and treatment history. Press **C** to compare the exact contact lists and time each search.
4. Open **New scenario**, set 2,000 agents and compare again. The timing includes building the tree and ordering results. Fewer distance checks do not always mean a faster search.
5. For a fully healthy start, choose zero initial cases and zero immunity. Right-click a healthy dot to start a chain. Restart repeats the initial setup with the same seed.

![Agent inspector with Quadtree cells and directed links](docs/agent.png)

## Discovery and treatment

In **New scenario**, click the **Discovery threshold** number and type a case count, then press **Enter** or click **Start simulation**. The **+** and **−** buttons change it by one. The range runs from 1 to the number of people without starting immunity, up to 2,000. If a value is outside that range, the form keeps your number and shows the valid range. Correct the threshold or change the population or immunity before starting.

Discovery uses **active infections**. The default threshold is 40. Initial cases and manual infections count. If the initial count already meets or exceeds the threshold, discovery happens at the start. If too few people remain alive and susceptible to reach the threshold, the header shows **Unreachable**.

**Discovered at** records the first time the threshold was reached. **Simulation time** keeps advancing with playback. Both clocks use simulated minutes, seconds and hundredths. A violet line marks discovery on the population chart while the event is in view. Discovery stays active until restart, even if the number of infections falls.

If several people become infected together, the first discovery frame shows the exact threshold. The simulation applies any remaining cases on the next tick, keeping their original sources.

- Select a violet doctor or an infected person. The violet circle shows their 120-unit search range. Each moves toward the nearest eligible person in range. The connecting line shows the current target.
- Healthy residents move away from the nearest case inside a 50-unit coral circle. Doctors prioritize care. Immune and recovered residents keep moving normally.
- The small white circle marks the 17-unit contact range. Only a living, uninfected doctor can treat someone here. Each can treat one patient per contact sample. An infected doctor needs another doctor.
- Every 15 simulated seconds since infection, each untreated person has a one-in-four chance of dying. Surviving means staying infected. This rule applies even before discovery.
- A gray X marks a death. Click it to inspect the person's history. Dead people remain in the original population total and historical records. They stop moving and leave both contact searches.

![A doctor seeking a patient within the violet circle](docs/doctor.png)

## Controls

| Action | Input |
|---|---|
| Zoom from 100% to 400% | Scroll over the field, use + and - buttons or press + and - |
| Pan while zoomed in | Shift and left-drag, or drag with the middle mouse button |
| Fit the full field | Reset view or 0 |
| Pause or play | Space |
| Advance one tick and pause | Right arrow or Step |
| Restart or edit a new scenario | R or N |
| Show the Quadtree grid or infection links | Q or L |
| Toggle direction trails or low motion | T or M |
| View a person's details | Left-click a person |
| Infect a healthy person | Right-click a healthy person |
| Compare searches | C |
| Close a dialog or clear selection | Esc |
| Choose playback rate | 0.25x through 4x below the field |

Low motion removes trails, temporary pulses and brief event lines. A violet cross marks a doctor. Its small colored marker shows health. Doctors are included in the state totals. Blue squares mark people treated by doctors. A brief violet line shows the latest treatment.

## Build from source

Use CMake 3.24 or newer, a C/C++ toolchain and a desktop with OpenGL 3.3 support. On Windows install the Visual Studio Desktop development with C++ workload. CMake fetches raylib 5.5 and verifies its archive hash on first configuration. The application and tests use C++. The graphics library itself uses C.

From the repository root in PowerShell run

```powershell
cmake -S . -B build
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
.\build\Release\EpiSim.exe
```

For a graphics check run **ui_checks.exe** in the Release folder. It opens a hidden rendering window, exercises controls and writes PNG snapshots. Use an empty working folder for these screenshots. Single-configuration generators place executables directly under build.

For a headless test configure with `cmake -S . -B core-build -DEPISIM_DESKTOP=OFF` and use that folder for build and CTest. This skips raylib entirely.

## Source map

| File | What to look for |
|---|---|
| [main.cpp](src/main.cpp) | Window, input and frame loop |
| [Simulation.cpp](src/simulation/Simulation.cpp) | Start at step() to follow one tick |
| [Response.cpp](src/simulation/Response.cpp) | Circular searches, movement, local treatment and deaths |
| [Agent.h](src/simulation/Agent.h) | Byte masks and changing state |
| [ContactSearch.cpp](src/simulation/ContactSearch.cpp) | Two ways to produce the same pairs |
| [structures](src/structures) | Quadtree, heap, graph and Union-Find |
| [Field.cpp](src/ui/Field.cpp) | Shapes, motion, selection and links |
| [Dashboard.cpp](src/ui/Dashboard.cpp) | Chart, live statistics and inspector |
| [Controls.cpp](src/ui/Controls.cpp) | Keyboard controls, scenario setup and comparison |
| [tests](tests) | Edge cases, replay, data structures and UI checks |

Built with [raylib](https://github.com/raysan5/raylib) and its bundled GLFW backend. See [third-party notices](THIRD_PARTY_NOTICES.txt).
