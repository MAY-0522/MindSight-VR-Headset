# MindSight VR Headset

CST305 Computer Graphics · Individual project

![MindSight motion chair and headset optics](preview.png)

I modelled an eye-tracking VR headset and a motion chair in C++ using OpenGL, GLU and freeglut. The lens view shows the eye cameras while the main view follows the chair through running, reclining and floating. The demonstration simulates motion and does not collect biometric data.

## Run on Windows

1. Download the repository as a ZIP and extract the entire folder.
2. Open **MindSight.sln** in Visual Studio 2022 with Desktop development with C++, MSVC v143 and the Windows SDK installed.
3. Select **Release | x64**, rebuild the solution and press **Ctrl+F5**.

The project uses the included x64 freeglut headers, import library and DLL. Keep the folder structure intact. See [freeglut-license.txt](freeglut-license.txt).

## Controls

| Key | Action |
| --- | --- |
| D | Restart the 21-second sequence |
| R / G / O | Run, recline or float |
| 0 / Space | Return to the static pose or pause and resume |
| 1–6 | Select a camera angle |
| Left drag or arrow keys | Rotate the view |
| + / - | Zoom in or out |
| E | Toggle the enlarged lens view |
| W / F | Toggle wireframe or change projection |
| H / T | Toggle the heading or show the primitive examples |
| Esc | Exit |

## Source

[AIT2409047.cpp](AIT2409047.cpp) contains the model, animation, lighting, textures and controls. [VRPanel.inc](VRPanel.inc) preserves the optional scene preview from an earlier layout. It is disabled in the default build. To try it, uncomment `#define WITH_VR_PANEL` in the source, rebuild and press **V** during motion.
