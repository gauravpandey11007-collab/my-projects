#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <windows.h>
#include <conio.h>

#define CYAN   3
#define GREEN  10
#define RED    12
#define YELLOW 14
#define WHITE  15

#define SCREEN_WIDTH 100
#define CODE_LENGTH  4
#define MAX_LIVES    5
#define LINE         "===================================="

enum { KEY_OTHER, KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_ENTER };

static char playerName[50];
static char board[3][3];

static void setColor(int color)
{
    fflush(stdout);
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), (WORD)color);
}

static void moveCursor(int x, int y)
{
    COORD c = { (SHORT)x, (SHORT)y };
    fflush(stdout);
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), c);
}

static void clearScreen(void)
{
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO info;
    COORD home = { 0, 0 };
    DWORD cells, written;

    fflush(stdout);
    if (!GetConsoleScreenBufferInfo(out, &info))
        return;

    cells = (DWORD)info.dwSize.X * (DWORD)info.dwSize.Y;
    FillConsoleOutputCharacterA(out, ' ', cells, home, &written);
    FillConsoleOutputAttribute(out, info.wAttributes, cells, home, &written);
    SetConsoleCursorPosition(out, home);
}

static void clearLine(int y)
{
    moveCursor(0, y);
    printf("%*s", SCREEN_WIDTH - 1, "");
    moveCursor(0, y);
}

static void centerText(const char *text, int y)
{
    moveCursor((SCREEN_WIDTH - (int)strlen(text)) / 2, y);
    printf("%s", text);
}

static void banner(const char *title, int color, int y)
{
    setColor(color);
    centerText(LINE, y);
    centerText(title, y + 1);
    centerText(LINE, y + 2);
}

static void flushKeys(void)
{
    FlushConsoleInputBuffer(GetStdHandle(STD_INPUT_HANDLE));
}

static int readKey(void)
{
    int ch = _getch();

    if (ch == 0 || ch == 224) {          
        switch (_getch()) {
            case 72: return KEY_UP;
            case 80: return KEY_DOWN;
            case 75: return KEY_LEFT;
            case 77: return KEY_RIGHT;
            default: return KEY_OTHER;
        }
    }
    return ch == 13 ? KEY_ENTER : KEY_OTHER;
}

static void readLine(char *buffer, int size)
{
    size_t len;
    int c;

    flushKeys();
    fflush(stdout);

    if (fgets(buffer, size, stdin) == NULL) {
        clearerr(stdin);
        buffer[0] = '\0';
        return;
    }

    len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\n')
        buffer[len - 1] = '\0';
    else
        while ((c = getchar()) != '\n' && c != EOF)
            ;          
}

static void pauseGame(void)
{
    flushKeys();
    setColor(CYAN);
    printf("\nPress ENTER to continue...");
    while (readKey() != KEY_ENTER)
        ;
}


static int chooseOption(void (*drawHeader)(void), const char *options[],
                        int count, int startY, int gap, int hintY)
{
    int selected = 0;

    clearScreen();
    drawHeader();
    flushKeys();

    while (1) {
        for (int i = 0; i < count; i++) {
            moveCursor(38, startY + i * gap);
            setColor(i == selected ? GREEN : WHITE);
            printf("%s %s", i == selected ? ">" : " ", options[i]);
        }

        setColor(CYAN);
        centerText("Use Arrow Keys + ENTER", hintY);

        switch (readKey()) {
            case KEY_UP:
                if (selected > 0) { selected--; Beep(700, 50); }
                break;
            case KEY_DOWN:
                if (selected < count - 1) { selected++; Beep(700, 50); }
                break;
            case KEY_ENTER:
                Beep(1200, 100);
                return selected;
        }
    }
}

static void replayHeader(void)
{
    banner("PLAY AGAIN?", CYAN, 9);
}

static void mainHeader(void)
{
    char welcome[80];

    banner("ARCADE GAME", CYAN, 3);
    snprintf(welcome, sizeof welcome, "Welcome %s", playerName);
    setColor(YELLOW);
    centerText(welcome, 8);
}

static void rpsHeader(void)
{
    banner("ROCK PAPER SCISSORS", YELLOW, 5);
}

static int replayMenu(void)
{
    const char *options[] = { "Replay Game", "Main Menu" };
    return chooseOption(replayHeader, options, 2, 15, 3, 24);
}

static int menu(void)
{
    const char *options[] = {
        "Guess The Number", "Rock Paper Scissors",
        "Tic Tac Toe", "Code Breaker", "Exit"
    };
    return chooseOption(mainHeader, options, 5, 13, 2, 27);
}

static void loadingScreen(void)
{
    clearScreen();
    setColor(CYAN);
    centerText("ARCADE GAME", 10);
    moveCursor(35, 15);
    printf("Loading ");

    for (int i = 0; i < 20; i++) {
        printf("#");
        fflush(stdout);
        Beep(700 + i * 20, 10);
        Sleep(40);
    }
    Sleep(700);
}

static void welcomeScreen(void)
{
    clearScreen();
    banner("ARCADE GAME", YELLOW, 5);
    setColor(GREEN);
    centerText("Enter Your Name:", 12);
    moveCursor(43, 14);
    readLine(playerName, sizeof playerName);

    if (playerName[0] == '\0')
        strcpy(playerName, "Player");

    setColor(CYAN);
    centerText("Press ENTER To Continue", 20);
    while (readKey() != KEY_ENTER)
        ;
}


static void guessNumber(void)
{
    do {
        int secret = rand() % 100 + 1;
        char input[32];
        char *end;
        long guess;

        clearScreen();
        setColor(YELLOW);
        centerText("GUESS THE NUMBER", 5);

        while (1) {
            clearLine(12);
            setColor(WHITE);
            moveCursor(35, 12);
            printf("Enter Number (1-100): ");
            readLine(input, sizeof input);

            guess = strtol(input, &end, 10);
            int noDigits = (end == input);
            while (isspace((unsigned char)*end))
                end++;

            clearLine(18);
            setColor(RED);

            if (noDigits || *end != '\0' || guess < 1 || guess > 100) {
                centerText("Please type a whole number from 1 to 100.", 18);
                Beep(400, 100);
                continue;
            }
            if (guess == secret)
                break;

            centerText(guess < secret ? "TOO LOW!" : "TOO HIGH!", 18);
            Beep(400, 100);
        }

        setColor(GREEN);
        centerText("CORRECT! YOU WIN!", 18);
        Beep(1500, 300);
        moveCursor(0, 20);
        pauseGame();
    } while (replayMenu() == 0);
}


static void rockPaperScissors(void)
{
    const char *names[] = { "Rock", "Paper", "Scissors" };

    do {
        int player = chooseOption(rpsHeader, names, 3, 13, 3, 24);
        int cpu = rand() % 3;
        char text[60];

        clearScreen();
        banner("GAME RESULT", YELLOW, 3);

        setColor(CYAN);
        snprintf(text, sizeof text, "You Chose: %s", names[player]);
        centerText(text, 9);
        snprintf(text, sizeof text, "Computer Chose: %s", names[cpu]);
        centerText(text, 11);

        if (player == cpu) {
            banner("DRAW!", YELLOW, 15);
            Beep(800, 150);
        } else if ((player - cpu + 3) % 3 == 1) {   /* each beats the one before */
            banner("YOU WIN!", GREEN, 15);
            Beep(1500, 200);
            Beep(1300, 200);
        } else {
            banner("YOU LOSE!", RED, 15);
            Beep(400, 200);
            Beep(300, 200);
        }

        moveCursor(0, 19);
        pauseGame();
    } while (replayMenu() == 0);
}


static void printBoard(int selected)
{
    clearScreen();
    setColor(YELLOW);
    centerText("TIC TAC TOE  (You: X   Computer: O)", 4);
    setColor(CYAN);
    centerText(LINE, 5);

    for (int row = 0; row < 3; row++) {
        moveCursor(44, 10 + row * 2);
        for (int col = 0; col < 3; col++) {
            int isSelected = (row * 3 + col == selected);

            setColor(isSelected ? GREEN : WHITE);
            printf(isSelected ? "[%c]" : " %c ", board[row][col]);
            setColor(WHITE);
            if (col < 2)
                printf("|");
        }
        if (row < 2) {
            moveCursor(44, 11 + row * 2);
            printf("---|---|---");
        }
    }

    if (selected >= 0) {
        setColor(CYAN);
        centerText("Use ARROW KEYS to select | Press ENTER to place", 20);
    }
}

static int checkWinner(char mark)
{
    for (int i = 0; i < 3; i++) {
        if (board[i][0] == mark && board[i][1] == mark && board[i][2] == mark)
            return 1;
        if (board[0][i] == mark && board[1][i] == mark && board[2][i] == mark)
            return 1;
    }
    if (board[0][0] == mark && board[1][1] == mark && board[2][2] == mark)
        return 1;
    return board[0][2] == mark && board[1][1] == mark && board[2][0] == mark;
}

static int boardFull(void)
{
    return memchr(board, ' ', sizeof board) == NULL;
}

static void playerTurn(int *cursor)
{
    flushKeys();

    while (1) {
        int row = *cursor / 3;
        int col = *cursor % 3;

        printBoard(*cursor);

        switch (readKey()) {
            case KEY_UP:    row = (row + 2) % 3; break;
            case KEY_DOWN:  row = (row + 1) % 3; break;
            case KEY_LEFT:  col = (col + 2) % 3; break;
            case KEY_RIGHT: col = (col + 1) % 3; break;
            case KEY_ENTER:
                if (board[row][col] == ' ') {
                    board[row][col] = 'X';
                    Beep(1200, 100);
                    return;
                }
                setColor(RED);
                centerText("Box already taken! Try another.", 23);
                Sleep(1000);
                flushKeys();
                continue;
            default:
                continue;
        }

        *cursor = row * 3 + col;
        Beep(700, 50);
    }
}

static void computerTurn(void)
{
    int row, col;

    do {
        row = rand() % 3;
        col = rand() % 3;
    } while (board[row][col] != ' ');

    board[row][col] = 'O';
}

static void ticTacToe(void)
{
    do {
        int cursor = 0;
        int color = YELLOW;
        const char *result = "DRAW!";

        memset(board, ' ', sizeof board);

        while (1) {
            playerTurn(&cursor);
            if (checkWinner('X')) {
                result = "YOU WIN!";
                color = GREEN;
                break;
            }
            if (boardFull())
                break;

            printBoard(-1);
            setColor(CYAN);
            centerText("Computer is thinking...", 23);
            Sleep(800);

            computerTurn();
            if (checkWinner('O')) {
                result = "COMPUTER WINS!";
                color = RED;
                break;
            }
        }

        printBoard(-1);
        setColor(color);
        centerText(result, 23);
        if (color == GREEN)
            Beep(1500, 300);
        else if (color == RED)
            Beep(400, 300);

        moveCursor(0, 25);
        pauseGame();
    } while (replayMenu() == 0);
}


static void generateCode(int secret[])
{
    int used[10] = { 0 };

    for (int i = 0; i < CODE_LENGTH; i++) {
        int num;
        do {
            num = rand() % 10;
        } while (used[num]);

        secret[i] = num;
        used[num] = 1;
    }
}

static int readGuess(int guess[])
{
    char input[64];
    int count = 0;

    readLine(input, sizeof input);

    for (const char *p = input; *p != '\0'; p++) {
        if (isdigit((unsigned char)*p)) {
            if (count == CODE_LENGTH)
                return 0;
            guess[count++] = *p - '0';
        } else if (!isspace((unsigned char)*p)) {
            return 0;
        }
    }
    return count == CODE_LENGTH;
}

static int scoreGuess(const int secret[], const int guess[], int colors[])
{
    int used[CODE_LENGTH] = { 0 };
    int greens = 0;

    for (int i = 0; i < CODE_LENGTH; i++) {
        colors[i] = RED;
        if (guess[i] == secret[i]) {
            colors[i] = GREEN;
            used[i] = 1;
            greens++;
        }
    }

    for (int i = 0; i < CODE_LENGTH; i++) {
        if (colors[i] == GREEN)
            continue;
        for (int j = 0; j < CODE_LENGTH; j++) {
            if (!used[j] && guess[i] == secret[j]) {
                colors[i] = YELLOW;
                used[j] = 1;
                break;
            }
        }
    }
    return greens;
}

static void printRule(int color, const char *name, const char *meaning)
{
    setColor(color);
    printf("%-7s", name);
    setColor(WHITE);
    printf("= %s\n", meaning);
}

static void codeBreaker(void)
{
    do {
        int secret[CODE_LENGTH], guess[CODE_LENGTH], colors[CODE_LENGTH];
        int solved = 0;

        generateCode(secret);

        for (int lives = MAX_LIVES; lives > 0 && !solved; lives--) {
            clearScreen();
            setColor(CYAN);
            printf("%s\n         CODE BREAKER GAME\n%s\n", LINE, LINE);
            setColor(WHITE);
            printf("\nMISSION: CRACK THE SECRET CODE\n");
            setColor(RED);
            printf("LIVES: %d\n\n", lives);

            printRule(GREEN,  "GREEN",  "Correct digit, correct position");
            printRule(YELLOW, "YELLOW", "Correct digit, wrong position");
            printRule(RED,    "RED",    "Not in the code (or already counted)");
            printf("All 4 secret digits are different.\n");

            while (1) {
                clearLine(12);
                setColor(WHITE);
                printf("Enter 4 digits: ");
                if (readGuess(guess))
                    break;
                clearLine(13);
                setColor(RED);
                printf("Type exactly 4 digits, e.g. 1234. No life lost.");
            }
            clearLine(13);

            solved = (scoreGuess(secret, guess, colors) == CODE_LENGTH);

            setColor(WHITE);
            printf("========== RESULT ==========\n");
            for (int i = 0; i < CODE_LENGTH; i++) {
                setColor(WHITE);
                printf("%d = ", guess[i]);
                setColor(colors[i]);
                printf("%s\n", colors[i] == GREEN  ? "GREEN" :
                               colors[i] == YELLOW ? "YELLOW" : "RED");
            }

            if (!solved && lives > 1) {
                setColor(YELLOW);
                printf("\nWrong code! You lost 1 life.");
                pauseGame();
            }
        }

        setColor(solved ? GREEN : RED);
        printf("\n%s\n", LINE);
        if (solved) {
            printf("   MISSION SUCCESSFUL!\n");
            printf("   YOU UNLOCKED THE SECRET CODE!\n");
        } else {
            printf("   MISSION UNSUCCESSFUL!\n");
            printf("   YOUR LIVES ARE OUT!\n");
        }
        printf("%s\n", LINE);

        setColor(CYAN);
        printf("The Secret Code Was: ");
        for (int i = 0; i < CODE_LENGTH; i++)
            printf("%d ", secret[i]);
        printf("\n");

        if (solved) {
            Beep(1200, 300);
            Beep(1500, 300);
        } else {
            for (int i = 0; i < 3; i++) {
                Beep(1500, 100);
                Beep(1000, 100);
            }
        }

        pauseGame();
    } while (replayMenu() == 0);
}


int main(void)
{
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO info;
    WORD originalColor = 7;

    if (GetConsoleScreenBufferInfo(out, &info))
        originalColor = info.wAttributes;

    system("mode con: cols=100 lines=30");
    srand((unsigned)time(NULL));

    loadingScreen();
    welcomeScreen();

    while (1) {
        switch (menu()) {
            case 0: guessNumber();       break;
            case 1: rockPaperScissors(); break;
            case 2: ticTacToe();         break;
            case 3: codeBreaker();       break;
            default:
                clearScreen();
                setColor(CYAN);
                centerText("THANK YOU FOR PLAYING!", 12);
                Sleep(1500);
                setColor(originalColor);
                clearScreen();
                return 0;
        }
    }
}
