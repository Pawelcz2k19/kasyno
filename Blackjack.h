#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include <memory>
#include <random>
#include "Button.h"

enum class BlackjackState { BETTING, PLAYER_TURN, DEALER_TURN, RESULT };

struct Card {
    int value; // 1-13  (1=A, 11=J, 12=Q, 13=K)
    int suit;  // 0=spades, 1=hearts, 2=diamonds, 3=clubs
};

class Blackjack {
public:
    Blackjack(sf::Font& font, float& balance);

    bool update(sf::RenderWindow& window, sf::Event& event);
    void draw(sf::RenderWindow& window);

private:
    sf::Font&  m_font;
    float&     m_balance;

    BlackjackState m_state;
    float          m_bet;

    std::vector<Card> m_deck;
    std::vector<Card> m_playerHand;
    std::vector<Card> m_dealerHand;
    bool              m_dealerFaceUp; // second dealer card visible

    std::string m_resultMsg;
    sf::Color   m_resultColor;

    std::mt19937 m_rng;

    // Buttons
    std::vector<std::unique_ptr<Button>> m_betAmountBtns;
    std::unique_ptr<Button> m_hitBtn;
    std::unique_ptr<Button> m_standBtn;
    std::unique_ptr<Button> m_doubleBtn;
    std::unique_ptr<Button> m_dealBtn;
    std::unique_ptr<Button> m_backBtn;
    std::unique_ptr<Button> m_nextBtn;

    void buildButtons();
    void buildDeck();
    Card dealCard();
    int  handValue(const std::vector<Card>& hand) const;
    void runDealerTurn();
    void evaluateResult();
    void drawCard(sf::RenderWindow& window, const Card& card,
                  float x, float y, bool faceDown = false);
    std::string rankStr(int v) const;
    std::string suitStr(int s) const;
};
