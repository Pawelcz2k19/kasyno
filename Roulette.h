#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include <memory>
#include <random>
#include "Button.h"

enum class RouletteState { BETTING, SPINNING, RESULT };
enum class BetType { NONE, NUMBER, RED, BLACK, ODD, EVEN, LOW, HIGH };

class Roulette {
public:
    Roulette(sf::Font& font, float& balance);

    // Returns true when the player wants to go back to the main menu
    bool update(sf::RenderWindow& window, sf::Event& event);
    void draw(sf::RenderWindow& window);

private:
    sf::Font&  m_font;
    float&     m_balance;

    RouletteState m_state;
    BetType       m_betType;
    int           m_betNumber;   // only used when m_betType == NUMBER
    float         m_bet;

    // Spin animation
    int           m_spinResult;
    int           m_spinDisplay;  // number shown during animation
    float         m_spinTimer;
    float         m_spinInterval; // seconds between updates
    int           m_spinSteps;
    int           m_spinStep;

    std::string   m_resultMsg;
    sf::Color     m_resultColor;

    std::mt19937  m_rng;

    // Buttons
    std::vector<std::unique_ptr<Button>> m_betAmountBtns;
    std::vector<std::unique_ptr<Button>> m_betTypeBtns;
    std::vector<std::unique_ptr<Button>> m_numberBtns;
    std::unique_ptr<Button>              m_spinBtn;
    std::unique_ptr<Button>              m_backBtn;
    std::unique_ptr<Button>              m_nextBtn; // "Place New Bet" after result

    void buildButtons();
    void startSpin();
    void updateSpin(float dt);
    void applyResult();

    bool isRed(int n) const;
    float betLimit() const;
};
