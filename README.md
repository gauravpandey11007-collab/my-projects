# 💻 C Programming Projects

A collection of two independent C programming projects demonstrating problem-solving, logical thinking, algorithms, data structures, and Windows-based application development.

This repository includes an interactive Arcade Game and a Huffman Coding-based File & Text Compression Tool, developed collaboratively with a college friend using our own logic and AI assistance.

## 📂 Projects Overview

| Project | Description |
|---|---|
| 🎮 Arcade Game | Four interactive mini-games integrated into one application. |
| 📦 Huffman Compressor | A file and text compression tool using the Huffman Coding algorithm. |

---

# 🎮 1. Arcade Game

A Windows-based console gaming application featuring four mini-games with an interactive menu, keyboard navigation, colorful interface, and sound effects.

### 🕹️ Games Included

- **Guess the Number:** Guess a randomly generated number between 1 and 100 with HIGH/LOW hints.
- **Rock Paper Scissors:** Play against the computer with randomly generated choices.
- **Tic Tac Toe:** A 3×3 game featuring player vs computer, keyboard navigation, and winner detection.
- **Code Breaker:** Crack a secret four-digit code within five attempts using color-based hints.

### ✨ Key Features
- Interactive menu and player name input.
- Arrow-key navigation and ENTER selection.
- Colorful console interface and sound effects.
- Input validation and replay functionality.
- Random number generation and game result detection.

### 🧠 Core Concepts
Functions, loops, conditional statements, arrays, 2D arrays, pointers, strings, random number generation, and input validation.

---

# 📦 2. Huffman File & Text Compressor

A Windows desktop application built using the **Huffman Coding Algorithm** to compress files and text and restore them to their original content.

### ⚙️ How It Works

1. **Frequency Counting:** Calculates how frequently each byte occurs.
2. **Min Heap:** Selects the least frequent nodes efficiently.
3. **Huffman Tree:** Builds a binary tree based on character frequencies.
4. **Code Generation:** Assigns variable-length binary codes to symbols.
5. **Compression:** Encodes the original data and saves it in a custom `.huf` format.
6. **Decompression:** Reconstructs the Huffman tree and restores the original data.

### ✨ Key Features
- File compression and restoration.
- Built-in text compression.
- Custom `.huf` file format.
- Graphical user interface using Windows API.
- Drag-and-drop file support.
- Huffman binary code visualization.
- CRC-32 checksum for data integrity.
- File validation and corruption detection.
- Compression results and file size information.

### 🧠 Core Concepts
Huffman Coding, Binary Trees, Min Heap, Priority Queue, Dynamic Memory Allocation, Bitwise Operations, File Handling, Binary Data Processing, and CRC-32.

---

# 🛠️ Technologies Used

| Technology | Purpose |
|---|---|
| C Programming | Core development |
| Standard C Libraries | Memory, strings, input/output |
| Windows API (Win32) | GUI and console functionality |
| GCC / MinGW | Compilation |
| Data Structures & Algorithms | Game logic and compression engine |

**Platform:** Windows

---

# 📁 Repository Structure

```text
C-Programming-Projects/
│
├── arcade_game.c       # Arcade Game
├── test.c              # Huffman Compressor
└── README.md           # Project Documentation
```

---

# 🚀 How to Run

**Requirements:** Windows OS and GCC (MinGW) compiler.

### Arcade Game

```bash
gcc arcade_game.c -o ArcadeGame.exe
```

Run:

```bash
.\ArcadeGame.exe
```

### Huffman File Compressor

```bash
gcc test.c -o HuffmanCompressor.exe -mwindows -lcomdlg32 -lshell32 -lgdi32 -luser32
```

Run:

```bash
.\HuffmanCompressor.exe
```

---

# 👨‍💻 Contributions & Development

These projects were developed collaboratively by two college students.

**My Contributions:**
- Primarily designed and implemented the core logic of both applications.
- Developed all four Arcade Game mini-games and their gameplay mechanisms.
- Implemented the Huffman compression and decompression engine.
- Worked on algorithms, data structures, file handling, and validation.

**Collaborator's Contributions:**
- Assisted with UI development and visual presentation.
- Helped improve application interfaces and user experience.
- Collaborated throughout the development process.

**AI Assistance:**

AI tools were used in both projects to enhance code implementation, refine UI elements, improve functionality, and assist with debugging and development.

---

# 🔮 Future Improvements

- More arcade games and difficulty levels.
- Intelligent Tic Tac Toe opponent and score tracking.
- Improved compression interface and statistics.
- Additional file compression options.
- Further performance and usability improvements.

---

# 📌 Project Status

Both projects are functional in their current implementations and are still open to improvements and new features.

**Built with C, logical thinking, teamwork, and continuous learning.** 🚀
