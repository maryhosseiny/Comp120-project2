# Simon Says – Arduino Memory Game
 
**COMP 120 – Project 2**
 
**Group members:** Mary, Meescha, Lauryn
 
## Project Overview
 
This is an electronic version of the memory game *Simon Says*, built with an Arduino Uno (virtually and physically). The game flashes a random sequence on two LEDs (Left and Right), and the player has to repeat the sequence  on two push buttons. Each time the player gets it right, the sequence grows by one step. A Piezo speaker is used to play an intro tune, a success sound, an error sound, and a game-over tune. The Serial Monitor shows each level, the LED sequence, and what was pressed, for debugging and extra feedback.
 
## Components
 
- 1 × Arduino Uno + USB cable
- 1 × Breadboard
- 2 × LEDs (Left = red, Right = blue in Tinkercad / green on the real board)
- 2 × 220 Ω resistors (one per LED)
- 2 × Push buttons
- 1 × Piezo speaker
- Jumper wires

## Circuit
 
| Component | Arduino pin | Notes |
|---|---|---|
| Left LED (red) | 5 | Anode to pin 2, cathode through a 220 Ω resistor to GND |
| Right LED (green) | 7 | Anode to pin 3, cathode through a 220 Ω resistor to GND |
| Left button | 6 | Other leg to GND (uses the Arduino's internal pull-up resistor) |
| Right button | 4 | Other leg to GND (uses the Arduino's internal pull-up resistor) |
| Piezo speaker | 3 | (+) to pin 6, (−) to GND |
| Power rails | 5V, GND | Arduino 5V and GND go to the breadboard rails |
 
Because the buttons use `INPUT_PULLUP`, no extra resistors are needed for them. A button reads `HIGH` normally and `LOW` when pressed.

### Tinkercad Simulation
 
![Tinkercad circuit diagram](images/tinkercad_circuit.png)
 
Tinkercad link: https://www.tinkercad.com/things/lPbpmAgqIfB/editel?returnTo=%2Fusers%2FeEAZ0dnr7Ap&sharecode=Ui5oH-NeHJxyn1jUpDMF0729UUy_hQ-uEV0jAiKYc-E

## How to Play
 
1. Press either button to start the game
2. The speaker plays a short intro tune.
3. The game will show a sequence of lights. Each light stays on for 250 ms (a quarter second) with a matching tone. Level 1 has one light, Level 2 has two, and so on.
4. Repeat the sequence with the buttons in the same order: Left button for the Left LED, Right button for the Right LED. The matching LED lights up, and a tone plays while you hold a button.
5. You have 3 seconds for each press.
6. If the whole sequence is correct, you hear a success sound. The game moves on to the next round with one more step added.
7. The game ends if you:
   - press the wrong button (you hear an error buzz)
   - wait more than 3 seconds without pressing anything.
   In either case, a game-over tune plays, and the Serial Monitor shows how many levels you completed plus your best score this session.
8. The LEDs start blinking again. Press a button to play another game.
**Example:** If the sequence is `LLRLR`, press Left, Left, Right, Left, Right.
 
## How to Run
 
1. Build the circuit as shown above (or open the Tinkercad simulation).
2. Open `SimonSays/SimonSays.ino` in the Arduino IDE.
3. Connect the Arduino Uno over USB. Choose **Tools → Board → Arduino Uno** and the correct Port.
4. Click **Upload**.
5. Open **Tools → Serial Monitor** and set it to **9600 baud** to see the game output.
6. Press either button to start playing.
In Tinkercad, paste the code into the **Code → Text** editor, click **Start Simulation**, and open the **Serial Monitor** at the bottom of the code panel.

## Sample Serial Monitor Output
 
```text
Press either button to start a new game.
Game starting...
 
Level 1:
LED sequence: L
You pressed: L
Correct! Move to Level 2!
 
Level 2:
LED sequence: LR
You pressed: LR
Correct! Move to Level 3!
 
Level 3:
LED sequence: LRR
You pressed: LRL
Wrong! Game Over!
Levels completed: 2
Best this session: 2
```
## Program Design
 
The code is split into small functions. Each function does one job:
 
| Group | Functions | Purpose |
|---|---|---|
| Game flow | `waitForStartPress`, `playGame`, `extendSequence`, `showSequence`, `getPlayerResponse`, `reportLoss`, `updateBestScore`, `printSummary` | Run one game from start to finish |
| Input / output | `waitForPress`, `readPressedSide`, `isPressed`, `showPressUntilRelease`, `flashSide`, `setBothLeds` | Read buttons with debouncing and a timeout, and drive the LEDs |
| Helpers | `ledPinFor`, `buttonPinFor`, `toneFor`, `sideToChar` | Map a Left/Right side to its pin, tone, or letter |
| Sound | `playMelody`, `playIntroTune`, `playSuccessSound`, `playErrorSound`, `playGameOverTune` | All speaker output |
 
Design choices:
 
- **Global variables.** The only globals are `const` values including pin numbers, timings, and note frequencies. The game state lives in local variables and moves between functions through parameters and return values.
- - **Array for the sequence.** `playGame()` stores the sequence in a local array. It passes the array to `showSequence()` and `getPlayerResponse()` as a `const` parameter, so those functions can read it but can't change it.
- **`static` local variables.** Used so that each array is set up once and stays in memory for the whole program. Every later call reuses the saved values.
  - `updateBestScore()` keeps the best score between games with `static int bestScore`.
  - The melody arrays inside each sound function are `static const`, so they are created only once.
- **Enums for readability.** `Side` (`SIDE_LEFT`, `SIDE_RIGHT`, `SIDE_NONE`) and `RoundResult` (`ROUND_PASSED`, `ROUND_WRONG_BUTTON`, `ROUND_TIMEOUT`)
- **Constants instead of hard-coded values.** Every timing (250 ms light, 3 s timeout, debounce), pin, and sound frequency are named constants at the top of the file.
- **Real randomness.** The random generator is seeded with `micros()` so every game gets a new sequence each game.
- **Debouncing.** Each press is confirmed after 30 ms. The program then waits for the button to be released, so one press never counts twice.
 


