#include "Blackjack.h"
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <chrono>

static const sf::Color BJB(15, 15, 35);
static const sf::Color BJG(255, 215, 0);

static sf::Text makeB(const std::string& s, const sf::Font& f, unsigned sz, sf::Color c)
{
    sf::Text t;
    t.setFont(f);
    t.setString(s);
    t.setCharacterSize(sz);
    t.setFillColor(c);
    return t;
}

Blackjack::Blackjack(sf::Font& font, float& balance)
    : m_font(font), m_balance(balance),
      m_state(BlackjackState::BETTING),
      m_bet(0.f), m_dealerFaceUp(false),
      m_rng(static_cast<unsigned>(
            std::chrono::steady_clock::now().time_since_epoch().count()))
{
    buildDeck();
    buildButtons();
}

void Blackjack::buildButtons()
{
    float bw = 90.f, bh = 40.f, startX = 20.f, y = 650.f;
    const char* labels[] = {"$10","$25","$50","$100","$250","$500"};
    for (int i = 0; i < 6; ++i) {
        m_betAmountBtns.push_back(std::make_unique<Button>(
            startX + static_cast<float>(i) * (bw + 8.f), y, bw, bh, labels[i], m_font));
    }
    m_betAmountBtns.push_back(std::make_unique<Button>(
        startX + 6.f * (bw + 8.f), y, bw + 20.f, bh, "ALL-IN", m_font,
        sf::Color(180, 30, 30), sf::Color(233, 69, 96)));

    m_dealBtn   = std::make_unique<Button>(560.f, 640.f, 150.f, 50.f, "DEAL", m_font,
                      sf::Color(15, 100, 15), sf::Color(30, 160, 30));
    m_hitBtn    = std::make_unique<Button>(560.f, 640.f, 120.f, 50.f, "HIT",  m_font,
                      sf::Color(15, 100, 15), sf::Color(30, 160, 30));
    m_standBtn  = std::make_unique<Button>(700.f, 640.f, 120.f, 50.f, "STAND", m_font,
                      sf::Color(180, 100, 0), sf::Color(233, 150, 0));
    m_doubleBtn = std::make_unique<Button>(840.f, 640.f, 160.f, 50.f, "DOUBLE DOWN", m_font,
                      sf::Color(80, 0, 100), sf::Color(130, 0, 180));
    m_backBtn   = std::make_unique<Button>(20.f,  670.f, 150.f, 45.f, "BACK TO MENU", m_font,
                      sf::Color(80, 30, 30), sf::Color(180, 30, 30));
    m_nextBtn   = std::make_unique<Button>(560.f, 580.f, 200.f, 50.f, "PLAY AGAIN", m_font,
                      sf::Color(15, 52, 96), sf::Color(83, 52, 131));
}

void Blackjack::buildDeck()
{
    m_deck.clear();
    for (int s = 0; s < 4; ++s)
        for (int v = 1; v <= 13; ++v)
            m_deck.push_back({v, s});
    std::shuffle(m_deck.begin(), m_deck.end(), m_rng);
}

Card Blackjack::dealCard()
{
    if (m_deck.empty()) buildDeck();
    Card c = m_deck.back();
    m_deck.pop_back();
    return c;
}

int Blackjack::handValue(const std::vector<Card>& hand) const
{
    int total = 0, aces = 0;
    for (auto& c : hand) {
        if (c.value == 1) { ++aces; total += 11; }
        else if (c.value >= 10) total += 10;
        else total += c.value;
    }
    while (total > 21 && aces > 0) { total -= 10; --aces; }
    return total;
}

void Blackjack::runDealerTurn()
{
    m_dealerFaceUp = true;
    while (handValue(m_dealerHand) <= 16)
        m_dealerHand.push_back(dealCard());
    evaluateResult();
    m_state = BlackjackState::RESULT;
}

void Blackjack::evaluateResult()
{
    int p = handValue(m_playerHand);
    int d = handValue(m_dealerHand);
    bool pBJ = (p == 21 && m_playerHand.size() == 2);
    bool dBJ = (d == 21 && m_dealerHand.size() == 2);

    if (p > 21) {
        m_resultMsg   = "BUST! You lose  -$" + [&]{ std::ostringstream o; o << std::fixed << std::setprecision(2) << m_bet; return o.str(); }();
        m_resultColor = sf::Color(220, 50, 50);
    } else if (dBJ && !pBJ) {
        m_resultMsg   = "Dealer Blackjack! You lose  -$" + [&]{ std::ostringstream o; o << std::fixed << std::setprecision(2) << m_bet; return o.str(); }();
        m_resultColor = sf::Color(220, 50, 50);
    } else if (pBJ && !dBJ) {
        float win = m_bet * 1.5f;
        m_balance += m_bet + win;
        std::ostringstream o; o << std::fixed << std::setprecision(2) << win;
        m_resultMsg   = "BLACKJACK! You win  +$" + o.str();
        m_resultColor = sf::Color(50, 200, 50);
    } else if (d > 21 || p > d) {
        m_balance += m_bet * 2.f;
        std::ostringstream o; o << std::fixed << std::setprecision(2) << m_bet;
        m_resultMsg   = "You win!  +$" + o.str();
        m_resultColor = sf::Color(50, 200, 50);
    } else if (p == d) {
        m_balance += m_bet;
        m_resultMsg   = "Push — bet returned";
        m_resultColor = sf::Color(200, 200, 50);
    } else {
        std::ostringstream o; o << std::fixed << std::setprecision(2) << m_bet;
        m_resultMsg   = "Dealer wins  -$" + o.str();
        m_resultColor = sf::Color(220, 50, 50);
    }
}

bool Blackjack::update(sf::RenderWindow& window, sf::Event& event)
{
    sf::Vector2i mp = sf::Mouse::getPosition(window);

    m_backBtn->update(mp);

    if (m_state == BlackjackState::BETTING) {
        for (auto& b : m_betAmountBtns) b->update(mp);
        m_dealBtn->update(mp);
    } else if (m_state == BlackjackState::PLAYER_TURN) {
        m_hitBtn->update(mp);
        m_standBtn->update(mp);
        bool canDouble = (m_playerHand.size() == 2 && m_bet <= m_balance);
        m_doubleBtn->setEnabled(canDouble);
        m_doubleBtn->update(mp);
    } else if (m_state == BlackjackState::RESULT) {
        m_nextBtn->update(mp);
    }

    if (event.type == sf::Event::MouseButtonPressed &&
        event.mouseButton.button == sf::Mouse::Left)
    {
        if (m_backBtn->isClicked(mp, event)) return true;

        if (m_state == BlackjackState::BETTING) {
            float amounts[] = {10.f,25.f,50.f,100.f,250.f,500.f};
            for (int i = 0; i < 6; ++i)
                if (m_betAmountBtns[static_cast<size_t>(i)]->isClicked(mp, event))
                    if (amounts[i] <= m_balance) m_bet = amounts[i];
            if (m_betAmountBtns[6]->isClicked(mp, event)) m_bet = m_balance;

            if (m_dealBtn->isClicked(mp, event) && m_bet > 0.f) {
                m_balance -= m_bet;
                m_playerHand.clear();
                m_dealerHand.clear();
                m_playerHand.push_back(dealCard());
                m_dealerHand.push_back(dealCard());
                m_playerHand.push_back(dealCard());
                m_dealerHand.push_back(dealCard());
                m_dealerFaceUp = false;
                m_resultMsg.clear();
                m_state = BlackjackState::PLAYER_TURN;

                // Check natural blackjack
                if (handValue(m_playerHand) == 21) {
                    m_dealerFaceUp = true;
                    evaluateResult();
                    m_state = BlackjackState::RESULT;
                }
            }
        } else if (m_state == BlackjackState::PLAYER_TURN) {
            if (m_hitBtn->isClicked(mp, event)) {
                m_playerHand.push_back(dealCard());
                if (handValue(m_playerHand) > 21) {
                    m_dealerFaceUp = true;
                    evaluateResult();
                    m_state = BlackjackState::RESULT;
                }
            }
            if (m_standBtn->isClicked(mp, event)) {
                runDealerTurn();
            }
            if (m_doubleBtn->isClicked(mp, event) && m_playerHand.size() == 2) {
                if (m_bet <= m_balance) {
                    m_balance -= m_bet;
                    m_bet     *= 2.f;
                    m_playerHand.push_back(dealCard());
                    if (handValue(m_playerHand) > 21) {
                        m_dealerFaceUp = true;
                        evaluateResult();
                        m_state = BlackjackState::RESULT;
                    } else {
                        runDealerTurn();
                    }
                }
            }
        } else if (m_state == BlackjackState::RESULT) {
            if (m_nextBtn->isClicked(mp, event)) {
                m_state = BlackjackState::BETTING;
                m_bet   = 0.f;
                m_resultMsg.clear();
            }
        }
    }

    return false;
}

std::string Blackjack::rankStr(int v) const
{
    if (v == 1)  return "A";
    if (v == 11) return "J";
    if (v == 12) return "Q";
    if (v == 13) return "K";
    return std::to_string(v);
}

std::string Blackjack::suitStr(int s) const
{
    switch (s) {
        case 0: return "\xe2\x99\xa0"; // ♠
        case 1: return "\xe2\x99\xa5"; // ♥
        case 2: return "\xe2\x99\xa6"; // ♦
        case 3: return "\xe2\x99\xa3"; // ♣
        default: return "?";
    }
}

void Blackjack::drawCard(sf::RenderWindow& window, const Card& card,
                         float x, float y, bool faceDown)
{
    const float cw = 70.f, ch = 100.f;
    sf::RectangleShape bg(sf::Vector2f(cw, ch));
    bg.setPosition(x, y);

    if (faceDown) {
        bg.setFillColor(sf::Color(15, 52, 96));
        bg.setOutlineColor(sf::Color::White);
        bg.setOutlineThickness(2.f);
        window.draw(bg);
        // Cross hatch pattern
        sf::Text q = makeB("?", m_font, 36, sf::Color(100, 150, 200));
        q.setPosition(x + 22.f, y + 22.f);
        window.draw(q);
        return;
    }

    bg.setFillColor(sf::Color::White);
    bg.setOutlineColor(sf::Color(50, 50, 50));
    bg.setOutlineThickness(2.f);
    window.draw(bg);

    bool isRed = (card.suit == 1 || card.suit == 2);
    sf::Color col = isRed ? sf::Color(200, 20, 20) : sf::Color(10, 10, 10);

    std::string rank = rankStr(card.value);
    std::string suit = suitStr(card.suit);

    sf::Text rankTL = makeB(rank, m_font, 18, col);
    rankTL.setPosition(x + 4.f, y + 2.f);
    window.draw(rankTL);

    sf::Text suitTL = makeB(suit, m_font, 14, col);
    suitTL.setPosition(x + 4.f, y + 20.f);
    window.draw(suitTL);

    sf::Text suitC = makeB(suit, m_font, 36, col);
    sf::FloatRect sb = suitC.getLocalBounds();
    suitC.setOrigin(sb.left + sb.width / 2.f, sb.top + sb.height / 2.f);
    suitC.setPosition(x + cw / 2.f, y + ch / 2.f);
    window.draw(suitC);

    sf::Text rankBR = makeB(rank, m_font, 18, col);
    rankBR.setPosition(x + cw - 22.f, y + ch - 36.f);
    window.draw(rankBR);
}

void Blackjack::draw(sf::RenderWindow& window)
{
    const float W = 1280.f;

    // Title
    sf::Text title = makeB("BLACKJACK", m_font, 40, BJG);
    sf::FloatRect tb = title.getLocalBounds();
    title.setOrigin(tb.left + tb.width / 2.f, tb.top + tb.height / 2.f);
    title.setPosition(W / 2.f, 25.f);
    window.draw(title);

    // Balance
    std::ostringstream ossB;
    ossB << "Balance: $" << std::fixed << std::setprecision(2) << m_balance;
    sf::Text balTxt = makeB(ossB.str(), m_font, 22, sf::Color::White);
    balTxt.setPosition(900.f, 10.f);
    window.draw(balTxt);

    // Current bet
    std::ostringstream ossC;
    ossC << "Bet: $" << std::fixed << std::setprecision(2) << m_bet;
    sf::Text betTxt = makeB(ossC.str(), m_font, 20, BJG);
    betTxt.setPosition(20.f, 620.f);
    window.draw(betTxt);

    if (m_state == BlackjackState::BETTING) {
        sf::Text ins = makeB("Select a bet amount and press DEAL", m_font, 20,
                              sf::Color(200, 200, 200));
        ins.setPosition(20.f, 200.f);
        window.draw(ins);

        for (auto& b : m_betAmountBtns) b->draw(window);
        m_dealBtn->draw(window);
    } else {
        // Dealer area
        sf::Text dLbl = makeB("DEALER", m_font, 22, sf::Color(200, 200, 200));
        dLbl.setPosition(20.f, 80.f);
        window.draw(dLbl);

        int dVal = m_dealerFaceUp ? handValue(m_dealerHand) : 0;
        for (size_t i = 0; i < m_dealerHand.size(); ++i) {
            bool fd = (!m_dealerFaceUp && i == 1);
            drawCard(window, m_dealerHand[i],
                     20.f + static_cast<float>(i) * 80.f, 110.f, fd);
        }
        if (m_dealerFaceUp) {
            std::ostringstream o; o << "Value: " << dVal;
            sf::Text dvTxt = makeB(o.str(), m_font, 18, sf::Color::White);
            dvTxt.setPosition(20.f, 220.f);
            window.draw(dvTxt);
        }

        // Player area
        sf::Text pLbl = makeB("PLAYER", m_font, 22, sf::Color(200, 200, 200));
        pLbl.setPosition(20.f, 310.f);
        window.draw(pLbl);

        int pVal = handValue(m_playerHand);
        for (size_t i = 0; i < m_playerHand.size(); ++i) {
            drawCard(window, m_playerHand[i],
                     20.f + static_cast<float>(i) * 80.f, 340.f);
        }
        {
            std::ostringstream o; o << "Value: " << pVal;
            sf::Text pvTxt = makeB(o.str(), m_font, 18, sf::Color::White);
            pvTxt.setPosition(20.f, 450.f);
            window.draw(pvTxt);
        }

        if (m_state == BlackjackState::PLAYER_TURN) {
            m_hitBtn->draw(window);
            m_standBtn->draw(window);
            m_doubleBtn->draw(window);
        }

        if (m_state == BlackjackState::RESULT && !m_resultMsg.empty()) {
            sf::Text resTxt = makeB(m_resultMsg, m_font, 28, m_resultColor);
            sf::FloatRect rb = resTxt.getLocalBounds();
            resTxt.setOrigin(rb.left + rb.width / 2.f, rb.top + rb.height / 2.f);
            resTxt.setPosition(W / 2.f, 540.f);
            window.draw(resTxt);
            m_nextBtn->draw(window);
        }
    }

    m_backBtn->draw(window);
}
