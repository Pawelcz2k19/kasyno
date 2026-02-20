#include "Game.h"
#include "Button.h"
#include "Roulette.h"
#include "Blackjack.h"
#include "SlotMachine.h"
#include <sstream>
#include <iomanip>
#include <memory>

static const sf::Color BG_COLOR(15, 15, 35);
static const sf::Color GOLD_COLOR(255, 215, 0);

// ─── helpers ────────────────────────────────────────────────────────────────
static sf::Text makeText(const std::string& s, const sf::Font& f,
                         unsigned size, sf::Color c)
{
    sf::Text t;
    t.setFont(f);
    t.setString(s);
    t.setCharacterSize(size);
    t.setFillColor(c);
    return t;
}

static void centreX(sf::Text& t, float y, float winW)
{
    sf::FloatRect b = t.getLocalBounds();
    t.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
    t.setPosition(winW / 2.f, y);
}

// ────────────────────────────────────────────────────────────────────────────

Game::Game()
    : balance(2000.f), state(GameState::MAIN_MENU)
{
    m_window.create(sf::VideoMode(1280, 720), "Kasyno",
                    sf::Style::Titlebar | sf::Style::Close);
    m_window.setFramerateLimit(60);

    // Try several font paths
    const char* paths[] = {
        "assets/fonts/OpenSans-Regular.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/ubuntu/Ubuntu-R.ttf",
        nullptr
    };
    bool loaded = false;
    for (int i = 0; paths[i] != nullptr; ++i) {
        if (font.loadFromFile(paths[i])) { loaded = true; break; }
    }
    if (!loaded) {
        // Nothing we can do without a font — exit gracefully
        m_window.close();
    }
}

void Game::run()
{
    if (!m_window.isOpen()) return;

    std::unique_ptr<Roulette>    roulette;
    std::unique_ptr<Blackjack>   blackjack;
    std::unique_ptr<SlotMachine> slots;

    while (m_window.isOpen()) {
        sf::Event event{};
        sf::Vector2i mouse = sf::Mouse::getPosition(m_window);

        while (m_window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                m_window.close();
                return;
            }

            switch (state) {
                case GameState::MAIN_MENU:
                    handleMainMenu(event);
                    if (state == GameState::ROULETTE)
                        roulette = std::make_unique<Roulette>(font, balance);
                    else if (state == GameState::BLACKJACK)
                        blackjack = std::make_unique<Blackjack>(font, balance);
                    else if (state == GameState::SLOT_MACHINE)
                        slots = std::make_unique<SlotMachine>(font, balance);
                    break;

                case GameState::GAME_OVER:
                    handleGameOver(event);
                    break;

                default:
                    break;
            }
        }

        // Sub-game update (returns true = go back to menu)
        if (state == GameState::ROULETTE && roulette) {
            if (roulette->update(m_window, event)) {
                roulette.reset();
                state = GameState::MAIN_MENU;
            }
        } else if (state == GameState::BLACKJACK && blackjack) {
            if (blackjack->update(m_window, event)) {
                blackjack.reset();
                state = GameState::MAIN_MENU;
            }
        } else if (state == GameState::SLOT_MACHINE && slots) {
            if (slots->update(m_window, event)) {
                slots.reset();
                state = GameState::MAIN_MENU;
            }
        }

        // Game-over check
        if (balance <= 0.f &&
            state != GameState::GAME_OVER &&
            state != GameState::MAIN_MENU)
        {
            balance = 0.f;
            roulette.reset();
            blackjack.reset();
            slots.reset();
            state = GameState::GAME_OVER;
        }

        // ── Render ──────────────────────────────────────────────────────────
        m_window.clear(BG_COLOR);

        switch (state) {
            case GameState::MAIN_MENU:
                drawMainMenu();
                break;
            case GameState::GAME_OVER:
                drawGameOver();
                break;
            case GameState::ROULETTE:
                if (roulette) roulette->draw(m_window);
                break;
            case GameState::BLACKJACK:
                if (blackjack) blackjack->draw(m_window);
                break;
            case GameState::SLOT_MACHINE:
                if (slots) slots->draw(m_window);
                break;
        }

        m_window.display();

        // Update hover for main-menu / game-over happens inside draw helpers
        (void)mouse; // mouse used inside helper lambdas via closure below
    }
}

// ─── Main Menu ───────────────────────────────────────────────────────────────

static std::unique_ptr<Button> g_btnRoulette;
static std::unique_ptr<Button> g_btnBlackjack;
static std::unique_ptr<Button> g_btnSlots;
static std::unique_ptr<Button> g_btnQuit;
static bool g_menuInit = false;

void Game::handleMainMenu(sf::Event& event)
{
    if (!g_menuInit) {
        float bw = 300.f, bh = 55.f, bx = (1280.f - bw) / 2.f;
        g_btnRoulette  = std::make_unique<Button>(bx, 300.f, bw, bh, "ROULETTE",    font);
        g_btnBlackjack = std::make_unique<Button>(bx, 375.f, bw, bh, "BLACKJACK",   font);
        g_btnSlots     = std::make_unique<Button>(bx, 450.f, bw, bh, "SLOT MACHINE",font);
        g_btnQuit      = std::make_unique<Button>(bx, 550.f, bw, bh, "QUIT",        font,
                             sf::Color(180, 30, 30), sf::Color(233, 69, 96));
        g_menuInit = true;
    }

    sf::Vector2i mp = sf::Mouse::getPosition(m_window);
    g_btnRoulette ->update(mp);
    g_btnBlackjack->update(mp);
    g_btnSlots    ->update(mp);
    g_btnQuit     ->update(mp);

    if (g_btnRoulette ->isClicked(mp, event)) state = GameState::ROULETTE;
    if (g_btnBlackjack->isClicked(mp, event)) state = GameState::BLACKJACK;
    if (g_btnSlots    ->isClicked(mp, event)) state = GameState::SLOT_MACHINE;
    if (g_btnQuit     ->isClicked(mp, event)) m_window.close();
}

void Game::drawMainMenu()
{
    const float W = 1280.f;

    sf::Text title = makeText("K A S Y N O", font, 72, GOLD_COLOR);
    centreX(title, 120.f, W);
    m_window.draw(title);

    // Decorative line
    sf::RectangleShape line(sf::Vector2f(400.f, 2.f));
    line.setFillColor(sf::Color(233, 69, 96));
    line.setPosition((W - 400.f) / 2.f, 175.f);
    m_window.draw(line);

    std::ostringstream oss;
    oss << "Balance: $" << std::fixed << std::setprecision(2) << balance;
    sf::Text bal = makeText(oss.str(), font, 26, sf::Color::White);
    centreX(bal, 220.f, W);
    m_window.draw(bal);

    sf::Text sub = makeText("Choose your game", font, 20, sf::Color(180, 180, 200));
    centreX(sub, 268.f, W);
    m_window.draw(sub);

    if (g_btnRoulette)  g_btnRoulette ->draw(m_window);
    if (g_btnBlackjack) g_btnBlackjack->draw(m_window);
    if (g_btnSlots)     g_btnSlots    ->draw(m_window);
    if (g_btnQuit)      g_btnQuit     ->draw(m_window);
}

// ─── Game Over ───────────────────────────────────────────────────────────────

static std::unique_ptr<Button> g_btnRestart;
static std::unique_ptr<Button> g_btnQuitGO;
static bool g_goInit = false;

void Game::handleGameOver(sf::Event& event)
{
    if (!g_goInit) {
        float bw = 300.f, bh = 55.f, bx = (1280.f - bw) / 2.f;
        g_btnRestart = std::make_unique<Button>(bx, 400.f, bw, bh, "PLAY AGAIN ($2000)", font,
                           sf::Color(15, 100, 15), sf::Color(30, 160, 30));
        g_btnQuitGO  = std::make_unique<Button>(bx, 480.f, bw, bh, "QUIT", font,
                           sf::Color(180, 30, 30), sf::Color(233, 69, 96));
        g_goInit = true;
    }

    sf::Vector2i mp = sf::Mouse::getPosition(m_window);
    g_btnRestart->update(mp);
    g_btnQuitGO ->update(mp);

    if (g_btnRestart->isClicked(mp, event)) {
        balance  = 2000.f;
        state    = GameState::MAIN_MENU;
        g_goInit = false; // reset so buttons re-created next visit
    }
    if (g_btnQuitGO->isClicked(mp, event)) m_window.close();
}

void Game::drawGameOver()
{
    const float W = 1280.f;

    sf::Text title = makeText("GAME OVER", font, 80, sf::Color(233, 69, 96));
    centreX(title, 220.f, W);
    m_window.draw(title);

    sf::Text msg = makeText("Your balance reached $0", font, 28, sf::Color::White);
    centreX(msg, 320.f, W);
    m_window.draw(msg);

    if (g_btnRestart) g_btnRestart->draw(m_window);
    if (g_btnQuitGO)  g_btnQuitGO ->draw(m_window);
}
