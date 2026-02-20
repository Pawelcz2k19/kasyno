#pragma once
#include <SFML/Graphics.hpp>

enum class GameState {
    MAIN_MENU,
    ROULETTE,
    BLACKJACK,
    SLOT_MACHINE,
    GAME_OVER
};

class Game {
public:
    Game();
    void run();

    float      balance;
    GameState  state;
    sf::Font   font;

private:
    sf::RenderWindow m_window;

    void handleMainMenu(sf::Event& event);
    void drawMainMenu();
    void handleGameOver(sf::Event& event);
    void drawGameOver();
};
