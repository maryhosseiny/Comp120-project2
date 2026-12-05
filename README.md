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

https://github.com/user-attachments/assets/2b116baf-49d4-4d48-9d4c-695dd69fab5e

![Tinkercad circuit diagram](images/tinkercad_circuit.png)
<img src="images/tinkercad_circuit.png" width="50%">
<img width="50%" alt="physical_simon_says" src="https://github.com/user-attachments/assets/be1fcb56-988f-4e88-a657-d2bd1efb9e5a" />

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
| Game flow | `wait_for_start`, `play_game`, `extend_sequence`, `show_sequence`, `get_player_response`, `report_loss`, `update_best_score`, `print_summary` | Run one game from start to finish |
| Buttons and LEDs | `read_button`, `wait_for_press`, `hold_until_release`, `flash_side` | Read buttons with debouncing and a timeout, and drive the LEDs |
| Helpers | `led_pin_for`, `button_pin_for`, `tone_for`, `side_to_char` | Map a Left/Right side to its pin, tone, or letter |
| Sound | `play_note`, `play_intro_tune`, `play_success_sound`, `play_error_sound`, `play_game_over_tune` | All speaker output |

Design choices:

- **Global variables.** The only globals are `const` values: pin numbers, side and result codes, timings, and note frequencies. The game state lives in local variables and moves between functions through parameters and return values.
- **Array for the sequence.** `play_game()` stores the sequence in a local array of up to 50 steps (`MAX_LENGTH`). It passes the array to `extend_sequence()`, `show_sequence()` and `get_player_response()` as a parameter.
- **`static` local variable.** `update_best_score()` keeps the best score between games with `static int best`. The variable is set to 0 only once and keeps its value for the whole session, but no other function can see it.
- **Named constants.** Every pin, game timing (250 ms light, 3 s timeout, 30 ms debounce, 800 ms level pause), and note frequency is a named constant at the top of the file.
- **Real randomness.** The random generator is seeded with `micros()` when the player presses start, so every game gets a new sequence.
- **Debouncing.** After a press is detected, the program waits 30 ms for the button to settle. It then waits for the button to be released and waits another 30 ms, so one press never counts twice.
 


