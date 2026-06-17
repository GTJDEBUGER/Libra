# Libra

A top-down tank battle game. In this game, players pilot a tank against enemies that utilize heatmap-based pathfinding algorithms to navigate the battlefield.

> **Gameplay Showcase:** Watch the game in action [here](https://gaotianji.site/#portfolio/project14).

## Screenshot

<table style="width:100%">
  <tr>
    <td width="50%"><img src="https://github.com/user-attachments/assets/4f233d5e-9aa7-46ef-b05c-7d0e79b63593" alt="Gameplay Screenshot 1" width="100%"></td>
    <td width="50%"><img src="https://github.com/user-attachments/assets/7c3ddac4-4497-40d0-85d9-9b384d0772c6" alt="Gameplay Screenshot 2" width="100%"></td>
  </tr>
	<tr>
    <td width="50%"><img src="https://github.com/user-attachments/assets/5c18533e-24dd-47bf-85be-93635b37f943" alt="Gameplay Screenshot 3" width="100%"></td>
    <td width="50%"><img src="https://github.com/user-attachments/assets/69eabd67-b223-433a-9fe2-253eb6cd5c7e" alt="Gameplay Screenshot 4" width="100%"></td>
  </tr>
</table>

## How to Play

### Keyboard Controls

* <kbd>W</kbd> <kbd>A</kbd> <kbd>S</kbd> <kbd>D</kbd> — Move tank body
* <kbd>I</kbd> <kbd>J</kbd> <kbd>K</kbd> <kbd>L</kbd> — Aim tank turret
* <kbd>SPACE</kbd> — Shoot primary weapon
* <kbd>F</kbd> — Fire secondary weapon
* <kbd>N</kbd> — Respawn player (when dead)
* <kbd>P</kbd> — Pause the game / Start game / Continue
* <kbd>ESC</kbd> — Exit application (attract mode) / Pause / Return to attract mode

### Debug & System Controls (PC Only)

* <kbd>~</kbd> — Open Development Console
* <kbd>F1</kbd> — Toggle debug rendering (rings, lines, and heatmap)
* <kbd>F2</kbd> — Toggle Invincibility mode (God mode)
* <kbd>F3</kbd> — Toggle No-Clip mode
* <kbd>F4</kbd> — Toggle view entire map
* <kbd>F6</kbd> — Cycle through heatmap draw index
* <kbd>F8</kbd> — Force reboot the entire application
* <kbd>F9</kbd> — Trigger map fade out
* <kbd>T</kbd> — Slow down game time (while held)
* <kbd>Y</kbd> — Speed up game time (while held)
* <kbd>O</kbd> — Step forward one frame

### Xbox Controller Support

* <kbd>Left Stick</kbd> — Move tank body
* <kbd>Right Stick</kbd> — Aim tank turret
* <kbd>Right Trigger</kbd> — Shoot primary weapon
* <kbd>Left Trigger</kbd> — Fire secondary weapon
* <kbd>START</kbd> — Start game / Respawn / Return to attract mode
* <kbd>BACK</kbd> — Quit application / Pause / Return to attract mode

## Build Instructions

> **Important Dependency Note:**
> This game is built on my [Custom Game Engine](https://github.com/GTJDEBUGER/GameEngine). You must pull the engine project first to build this game. 
> 
> Additionally, due to FMOD audio dependencies, **you must manually place `fmod64.dll` into the `Run/` directory after building**, otherwise the executable will throw a missing DLL error.

**Prerequisites:**
* Visual Studio 2022
* FMOD DLL

**Compilation Steps:**
1. Clone the [Game Engine](https://github.com/GTJDEBUGER/GameEngine) repository.
2. Ensure both the engine project and the tank game project are located in the same parent directory.
3. Open the game project solution using **Visual Studio 2022**.
4. Set the build configuration to **Release / x64**.
5. Build the solution.
6. Download or locate `fmod64.dll` and place it directly into the game's `Run/` folder.
7. Navigate to the `Run/` directory and launch the compiled executable.
