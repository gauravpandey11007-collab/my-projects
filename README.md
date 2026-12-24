# 🎮 Arcade Game (C Language)

A console-based arcade gaming project developed using C programming. This project brings together four different mini-games in one interactive application, featuring an interactive menu, keyboard navigation, colorful console interface, sound effects, and individual game logic.

The project is a collaborative effort between two college students, with core gameplay logic developed by me, UI and presentation support from my friend, and AI assistance used to enhance and refine the overall implementation.

**Project Status:** Work in Progress 🚧

---

## 🎯 About the Project

The Arcade Game is a Windows-based console application designed to provide multiple mini-games through a single platform. Instead of running separate programs for each game, users can select and play different games from one main menu.

The project focuses on applying fundamental C programming concepts such as functions, loops, conditional statements, arrays, strings, random number generation, input validation, and game logic.

It also uses Windows Console API features to create a more interactive gaming experience.

---

## 🕹️ Games Included

The application currently contains four mini-games:

### 1. Guess the Number
- The computer randomly generates a number between 1 and 100.
- The player has to guess the correct number.
- The game provides hints such as **TOO HIGH** or **TOO LOW**.
- Input validation prevents invalid entries.
- The game continues until the correct number is guessed.

### 2. Rock Paper Scissors
- The player chooses between Rock, Paper, and Scissors.
- The computer randomly selects its choice.
- The program compares both choices to determine the result.
- Displays whether the player wins, loses, or draws.

### 3. Tic Tac Toe
- A classic 3×3 Tic Tac Toe game.
- The player uses **X**, while the computer uses **O**.
- Arrow keys are used to navigate through the board.
- Pressing ENTER places the player's symbol in the selected cell.
- The computer automatically selects an available position.
- The program checks rows, columns, and diagonals to identify the winner.
- Detects draw situations when the board is full.

### 4. Code Breaker
- A number-based code-cracking game.
- The computer generates a secret code containing four unique digits (0–9).
- The player gets five chances to crack the code.
- The game provides color-based feedback after every guess.

**Feedback System:**

| Color | Meaning |
|---|---|
| 🟢 GREEN | Correct digit in the correct position |
| 🟡 YELLOW | Correct digit in the wrong position |
| 🔴 RED | Digit is not in the code or has already been counted |

The objective is to identify all four digits in their correct positions before running out of lives.

---

## ✨ Key Features

- Four different games integrated into one application.
- Interactive main menu with arrow-key navigation.
- Player name input and personalized welcome screen.
- Colorful Windows console interface.
- Keyboard-based navigation and selection.
- Sound effects using Windows Beep functionality.
- Random number and computer choice generation.
- Input validation to handle incorrect entries.
- Individual replay options for each game.
- Organized code using separate functions for different operations.
- Loading screen and custom game result messages.
- Option to return to the main menu or exit the application.

---

## 🛠️ Technologies Used

| Technology | Purpose |
|---|---|
| C Programming | Core programming language |
| Standard C Libraries | Input/output, strings, random numbers, and validation |
| Windows API | Console colors, cursor positioning, screen management, and sound |
| `conio.h` | Keyboard input handling using `_getch()` |
| `windows.h` | Windows-specific console functionality |

---

## 🧠 Technical Concepts Implemented

This project demonstrates the practical use of several programming concepts:

- **Functions:** Dividing the program into smaller, reusable functions.
- **Conditional Statements:** Implementing game rules and result checking.
- **Loops:** Managing gameplay, repeated inputs, menus, and replay functionality.
- **Arrays:** Managing the Tic Tac Toe board and secret code digits.
- **Strings:** Handling player names and user inputs.
- **Random Number Generation:** Creating unpredictable game situations using `rand()` and `srand()`.
- **Input Validation:** Checking user input before processing it.
- **Pointer Usage:** Passing and updating values through function arguments.
- **2D Arrays:** Managing the Tic Tac Toe game board.
- **Windows Console Functions:** Controlling the console interface, colors, cursor, and sound.

---

## ⚙️ How the Program Works

The application follows a simple gameplay flow:

1. **Program Initialization:** Initializes random number generation and prepares the Windows console.
2. **Loading Screen:** Displays a loading animation with sound effects.
3. **Welcome Screen:** Asks the player to enter their name.
4. **Main Menu:** Displays all four games along with an exit option.
5. **Game Selection:** The player navigates through the menu using arrow keys and selects a game using ENTER.
6. **Gameplay:** The selected game executes its own logic and displays the result.
7. **Replay Menu:** The player can either replay the current game or return to the main menu.
8. **Exit:** Restores the original console color settings and terminates the application.

---

## 🎮 Controls

| Key | Action |
|---|---|
| ↑ Up Arrow | Move selection upward |
| ↓ Down Arrow | Move selection downward |
| ← Left Arrow | Move selection left |
| → Right Arrow | Move selection right |
| ENTER | Select an option / Confirm a move |

Keyboard navigation is used in the main menu, replay menu, and Tic Tac Toe game.

---

## 💻 Installation & Execution

### Requirements
- Windows Operating System
- GCC Compiler (MinGW) or another compatible C compiler.
- Windows Terminal or Command Prompt.

### Steps to Run

**1. Clone the Repository**

```bash
git clone <your-repository-link>
```

**2. Open the Project Folder**

```bash
cd <repository-folder>
```

**3. Compile the Program**

Using GCC:

```bash
gcc arcade_game.c -o ArcadeGame.exe
```

**4. Execute the Game**

```bash
.\ArcadeGame.exe
```

You can also compile and run the source file using an IDE that supports C programming on Windows.

---

## 👨‍💻 Development & Contributions

This project was developed collaboratively by two college students as a practical application of C programming concepts.

### My Contribution
- Designed and implemented the core gameplay logic.
- Developed the logic for all four mini-games.
- Implemented random number generation and game result calculations.
- Worked on input validation and gameplay flow.
- Implemented winner detection and game conditions.
- Structured the program using reusable functions.
- Worked on integrating all games into a single application.

### Collaborator's Contribution
- Helped with the console UI and visual presentation.
- Contributed to improving the menu layout and overall interface.
- Assisted in making the application more interactive and user-friendly.

### AI Assistance
AI tools were used as development assistance to enhance and refine the implementation, improve parts of the code, and support the overall development process.

The core gameplay logic and programming implementation were primarily developed by me, with collaborative UI support from my friend.

---

## 🚧 Current Limitations & Future Improvements

This project is still a work in progress. Some features and improvements that can be considered for future versions include:

- Adding difficulty levels to individual games.
- Implementing an intelligent computer opponent in Tic Tac Toe.
- Adding a score and high-score tracking system.
- Improving the overall gaming interface.
- Adding more mini-games to the collection.
- Introducing a player statistics system.
- Improving portability beyond the Windows console environment.

---

## 📌 Project Information

**Project Type:** Console-Based Arcade Game  
**Programming Language:** C  
**Platform:** Windows  
**Development:** Collaborative College Project  
**Status:** Work in Progress

---

## 🙌 Acknowledgement

This project represents our practical learning experience in C programming, problem-solving, and collaborative development.

Special thanks to my college friend for contributing to the UI and presentation, and AI tools for assisting us in enhancing and refining the project.

**Built with C, logic, teamwork, and continuous learning.** 🚀
