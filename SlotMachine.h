#pragma once
#include <SFML/Graphics.hpp>
#include <array>
#include <memory>
#include <random>
#include "Button.h"

enum class SlotState { IDLE, SPINNING, RESULT };

// 0=Cherry, 1=Lemon, 2=Bell, 3=Star, 4=Diamond, 5=Seven
static const int SYMBOL_COUNT = 6;

class SlotMachine {
public:
    SlotMachine(sf::Font& font, float& balance);

    bool update(sf::RenderWindow& window, sf::Event& event);
    void draw(sf::RenderWindow& window);

private:
    sf::Font& m_font;
    float&    m_balance;

    SlotState m_state;
    float     m_bet;

    std::array<int, 3>   m_reelResult;   // final symbols
    std::array<int, 3>   m_reelDisplay;  // currently shown
    std::array<float, 3> m_reelTimer;
    std::array<float, 3> m_reelInterval;
    std::array<int,   3> m_reelStep;
    std::array<bool,  3> m_reelStopped;
    int                  m_totalSteps;

    std::string m_resultMsg;
    sf::Color   m_resultColor;

    std::mt19937 m_rng;

    std::vector<std::unique_ptr<Button>> m_betAmountBtns;
    std::unique_ptr<Button> m_spinBtn;
    std::unique_ptr<Button> m_backBtn;
    std::unique_ptr<Button> m_nextBtn;

    void buildButtons();
    void startSpin();
    void updateSpin(float dt);
    void applyResult();

    const char* symbolName(int s) const;
    sf::Color   symbolColor(int s) const;
    float       calculatePayout(float bet) const;
};
