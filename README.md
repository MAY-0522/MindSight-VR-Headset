# MindSight VR Headset

**CST305 · Computer Graphics · Individual project**  
Xu Luyi · C++17 · OpenGL · GLU · freeglut

[View the source](AIT2409047.cpp) · [Check the drawing functions](FunctionCheck.csv)

![Three-quarter view of the moving chair with the two eye cameras visible in the lens inset](preview.png)

I built this model to show how a headset and a motion chair could work together during an immersive assessment. The front casing hides the cameras, so I draw the same headset a second time from the wearer's side. The program demonstrates the mechanics and optics. It does not record gaze or heart rate.

## Run in Visual Studio 2022

1. Download **Code → Download ZIP** and extract the folder. Keep the bundled x64 freeglut headers, library and DLL together.
2. Open **MindSight.sln** with the **Desktop development with C++** workload, MSVC v143 and the Windows SDK installed.
3. Choose **Release | x64**, rebuild, then press **Ctrl+F5**. The project copies freeglut.dll to the output folder.

Alternatively, run `run.cmd` from an x64 Native Tools Command Prompt in the project folder. If the DLL cannot be found, check that it is beside the executable.

## Watch one cycle

Press **D** to start the 12-second loop. During the first six seconds, press **3** and watch the exposed section of the piston rise and fall. Press **5** for the second half to see the seat slide and turn above the stationary base.

| Low position · 2.00 s | High position · 2.25 s |
| --- | --- |
| ![Retracted supports](views/low.png) | ![Extended supports](views/high.png) |

| Key | Action |
| --- | --- |
| R / O | Repeat the bounce / lateral slide and turn |
| Space / 0 | Pause or resume / return to neutral |
| 1–6 | Choose a preset view |
| Arrow keys or left drag | Rotate the camera |
| + / − | Zoom in / out |
| E | Inspect the inside of the headset |
| W / F | Toggle wireframe / perspective |
| T / H | Show the solid and wire primitives / toggle the heading |
| P / Esc | Save a PPM frame / quit |

## How the model works

- **Motion.** `pose()` drives lift, slide and turn. The seat rises by up to 0.30 model units. The second motion pairs a displacement of ±0.28 units with a rotation of ±15°.
- **Linkage.** `pistons()` keeps the lower six joints fixed and computes each upper joint from the moving platform. `moveSeat()` applies the same transform to the chair, wrist band and headset.
- **Surfaces.** `panel()` builds rounded panels from quad strips. `belt()` evaluates a Bézier surface. The fabric texture is generated at startup.
- **Rendering.** `display()` projects a shadow onto the floor and uses the stencil buffer to avoid darkening overlaps twice. `opticsView()` sets a smaller viewport for the lenses.

[FunctionCheck.csv](FunctionCheck.csv) lists the source lines and test modes for the 101 functions on my course checklist. [VRPanel.inc](VRPanel.inc) is an earlier scene experiment and is excluded from the current build.

## Dependencies

The Windows build uses the bundled [freeglut distribution](freeglut-license.txt) and the Windows OpenGL and GLU libraries.
