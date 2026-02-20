# Kasyno 🎰

A complete C++ casino-style game application built with **SFML 2.6**.  
Includes three classic casino games: **Roulette**, **Blackjack**, and **Slot Machine**.

---

## Games

| Game | Description |
|------|-------------|
| 🎡 **Roulette** | European roulette (single zero, 0-36). Bet on a number (35:1), Red/Black, Odd/Even, or 1-18/19-36 (all 1:1). |
| 🃏 **Blackjack** | Standard rules — dealer hits on ≤16, stands on ≥17. Aces count as 1 or 11. Blackjack pays 3:2. Includes Double Down. |
| 🎰 **Slot Machine** | Classic 3-reel slots with Cherry, Lemon, Bell, Star, Diamond, and Seven symbols. Jackpot on three 7s (50×). |

Starting balance: **$2 000**

---

## Controls

### Main Menu
- Click **ROULETTE**, **BLACKJACK**, or **SLOT MACHINE** to start a game.
- Click **QUIT** to exit.

### Betting (all games)
- Choose a preset bet: **$10 / $25 / $50 / $100 / $250 / $500 / ALL-IN**.
- You cannot bet more than your current balance.

### Roulette
1. Select bet amount.
2. Click a number (0-36) **or** one of the outside bets (RED, BLACK, ODD, EVEN, 1-18, 19-36).
3. Click **SPIN**.
4. After the result, click **PLACE NEW BET** for another round.
5. Click **BACK TO MENU** to return.

### Blackjack
1. Select bet amount then click **DEAL**.
2. Click **HIT** (draw a card), **STAND** (end your turn), or **DOUBLE DOWN** (double bet, one card).
3. After the round, click **PLAY AGAIN** for another hand.
4. Click **BACK TO MENU** to return.

### Slot Machine
1. Select bet amount then click **SPIN**.
2. The three reels stop left-to-right revealing symbols.
3. Click **SPIN AGAIN** for another round.
4. Click **BACK TO MENU** to return.

### Slot Machine Payouts
| Result | Payout |
|--------|--------|
| Three 7s | 50× bet |
| Three Diamonds | 25× bet |
| Three Stars | 10× bet |
| Three Bells | 5× bet |
| Three Cherries | 3× bet |
| Three Lemons | 2× bet |
| Two matching | 1× bet (push) |
| No match | Lose bet |

---

## Setup — Code::Blocks + MinGW on Windows

### Step 1 — Download SFML 2.6.x
1. Go to <https://www.sfml-dev.org/download/sfml/2.6.2/> and download the **GCC MinGW** package matching the version bundled with your Code::Blocks installation (usually **GCC 13.1.0 MinGW SEH — 64-bit**).
2. Extract the archive to e.g. `C:\SFML`.

### Step 2 — Configure Code::Blocks project
1. Open Code::Blocks and create a new **Empty Project** (C++17).
2. Add all `.cpp` files from this repository to the project.

#### Compiler settings
- Go to **Project → Build Options → Search Directories → Compiler**.
- Add: `C:\SFML\include`

#### Linker settings
- Go to **Project → Build Options → Search Directories → Linker**.
- Add: `C:\SFML\lib`
- Go to **Project → Build Options → Linker Settings → Other Linker Options**.
- Add (Release build):
  ```
  -lsfml-graphics -lsfml-window -lsfml-system
  ```
- For Debug build, use the `-d` suffixed libraries:
  ```
  -lsfml-graphics-d -lsfml-window-d -lsfml-system-d
  ```

### Step 3 — Copy DLLs
Copy the following files from `C:\SFML\bin\` to the same folder as your compiled `.exe`:
```
sfml-graphics-2.dll
sfml-window-2.dll
sfml-system-2.dll
openal32.dll        (only needed if using Audio)
```
For Debug builds use the `-d-2.dll` variants.

### Step 4 — Font
The game looks for a font in this order:
1. `assets/fonts/OpenSans-Regular.ttf` (relative to the executable)
2. System fonts (Linux/macOS automatic fallback)

**To use OpenSans on Windows:**
1. Download from <https://fonts.google.com/specimen/Open+Sans> (click *Download family*).
2. Extract and copy `OpenSans-Regular.ttf` to the `assets/fonts/` folder next to your executable.

### Step 5 — Build & Run
Press **F9** (Build and Run) in Code::Blocks.

---

## Compilation — Command Line (Linux / macOS / MinGW)

Make sure SFML development libraries are installed:
```bash
# Ubuntu / Debian
sudo apt install libsfml-dev

# Fedora
sudo dnf install SFML-devel

# macOS (Homebrew)
brew install sfml
```

Then compile:
```bash
g++ -std=c++17 -Wall -Wextra -o kasyno \
    main.cpp Game.cpp Roulette.cpp Blackjack.cpp SlotMachine.cpp Button.cpp \
    -lsfml-graphics -lsfml-window -lsfml-system
```

Run:
```bash
./kasyno
```

---

## Project Structure

```
kasyno/
├── main.cpp              # Entry point
├── Game.h / Game.cpp     # Core game manager (balance, state machine, main menu)
├── Roulette.h / Roulette.cpp    # Roulette logic + rendering
├── Blackjack.h / Blackjack.cpp  # Blackjack logic + rendering
├── SlotMachine.h / SlotMachine.cpp  # Slot machine logic + rendering
├── Button.h / Button.cpp        # Reusable UI button with hover effects
├── README.md             # This file
└── assets/
    └── fonts/
        └── (place OpenSans-Regular.ttf here)
```

---

## Optional — Free Asset Packs

Enhance the visuals later with free assets:

| Resource | URL |
|----------|-----|
| Playing card sprites | <https://opengameart.org/content/playing-cards-pack> |
| Card games graphics pack | <https://ci.itch.io/card-games-graphics-pack> |
| Slot machine sprite pack | <https://opengameart.org/content/slot-machine-resource-pack> |
| More slot assets | <https://itch.io/game-assets/tag-slot-machine> |

---

## Technical Details

- **Language:** C++17
- **Graphics:** SFML 2.6.x (Graphics, Window, System)
- **No external image dependencies** — all graphics drawn with SFML primitives
- **RNG:** `std::mt19937` seeded via `std::chrono`
- Window: 1280×720
