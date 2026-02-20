#include "Roulette.h"
#include <sstream>
#include <iomanip>
#include <chrono>
#include <cmath>

static const sf::Color BG(15, 15, 35);
static const sf::Color GOLD(255, 215, 0);
static const sf::Color RED_COL(220, 40, 40);
static const sf::Color GREEN_COL(20, 160, 20);
static const sf::Color DARK_GREEN(15, 80, 15);

static const int RED_NUMBERS[] = {1,3,5,7,9,12,14,16,18,19,21,23,25,27,30,32,34,36};

static sf::Text makeRT(const std::string& s, const sf::Font& f, unsigned sz, sf::Color c)
{
    sf::Text t;
    t.setFont(f);
    t.setString(s);
    t.setCharacterSize(sz);
    t.setFillColor(c);
    return t;
}

Roulette::Roulette(sf::Font& font, float& balance)
    : m_font(font), m_balance(balance),
      m_state(RouletteState::BETTING),
      m_betType(BetType::NONE), m_betNumber(-1), m_bet(0.f),
      m_spinResult(0), m_spinDisplay(0),
      m_spinTimer(0.f), m_spinInterval(0.05f),
      m_spinSteps(60), m_spinStep(0),
      m_rng(static_cast<unsigned>(
            std::chrono::steady_clock::now().time_since_epoch().count()))
{
    buildButtons();
}

bool Roulette::isRed(int n) const
{
    if (n == 0) return false;
    for (int r : RED_NUMBERS)
        if (r == n) return true;
    return false;
}

float Roulette::betLimit() const { return m_balance; }

void Roulette::buildButtons()
{
    // ── Bet amount buttons ───────────────────────────────────────────────────
    const char* labels[] = {"$10","$25","$50","$100","$250","$500"};
    float bw = 90.f, bh = 40.f, startX = 20.f, y = 620.f;
    for (int i = 0; i < 6; ++i) {
        m_betAmountBtns.push_back(std::make_unique<Button>(
            startX + i * (bw + 8.f), y, bw, bh, labels[i], m_font));
    }
    m_betAmountBtns.push_back(std::make_unique<Button>(
        startX + 6 * (bw + 8.f), y, bw + 20.f, bh, "ALL-IN", m_font,
        sf::Color(180, 30, 30), sf::Color(233, 69, 96)));

    // ── Bet type buttons ─────────────────────────────────────────────────────
    struct TypeBtn { const char* lbl; float x; };
    TypeBtn types[] = {
        {"RED",   20.f},
        {"BLACK", 130.f},
        {"ODD",   240.f},
        {"EVEN",  350.f},
        {"1-18",  460.f},
        {"19-36", 570.f}
    };
    for (auto& tb : types) {
        m_betTypeBtns.push_back(std::make_unique<Button>(
            tb.x, 560.f, 100.f, 40.f, tb.lbl, m_font,
            sf::Color(15, 52, 96), sf::Color(83, 52, 131)));
    }

    // ── Number grid 0-36 ─────────────────────────────────────────────────────
    // 4 rows of numbers on the left side of the layout
    float nBW = 52.f, nBH = 36.f;
    // Row 0: 0 (green, spans)
    {
        sf::Color col = GREEN_COL;
        m_numberBtns.push_back(std::make_unique<Button>(
            20.f, 50.f, nBW, nBH * 3 + 8.f, "0", m_font, col, sf::Color(30, 200, 30)));
    }
    // Numbers 1-36 in 3 columns (standard layout)
    for (int row = 0; row < 12; ++row) {
        for (int col = 0; col < 3; ++col) {
            int num = row * 3 + col + 1;
            sf::Color btnCol = isRed(num) ? RED_COL : sf::Color(30, 30, 30);
            sf::Color hvCol  = isRed(num) ? sf::Color(255, 80, 80) : sf::Color(80, 80, 80);
            float bx = 80.f + col * (nBW + 4.f);
            float by = 50.f + row * (nBH + 4.f);
            std::string lbl = std::to_string(num);
            m_numberBtns.push_back(std::make_unique<Button>(
                bx, by, nBW, nBH, lbl, m_font, btnCol, hvCol));
        }
    }

    // ── SPIN / BACK / NEXT ───────────────────────────────────────────────────
    m_spinBtn = std::make_unique<Button>(1100.f, 600.f, 150.f, 55.f, "SPIN", m_font,
        sf::Color(15, 100, 15), sf::Color(30, 160, 30));
    m_backBtn = std::make_unique<Button>(20.f,   670.f, 150.f, 45.f, "BACK TO MENU", m_font,
        sf::Color(80, 30, 30), sf::Color(180, 30, 30));
    m_nextBtn = std::make_unique<Button>(560.f,  520.f, 200.f, 50.f, "PLACE NEW BET", m_font,
        sf::Color(15, 52, 96), sf::Color(83, 52, 131));
}

void Roulette::startSpin()
{
    std::uniform_int_distribution<int> dist(0, 36);
    m_spinResult   = dist(m_rng);
    m_spinDisplay  = dist(m_rng);
    m_spinTimer    = 0.f;
    m_spinInterval = 0.04f;
    m_spinSteps    = 80;
    m_spinStep     = 0;
    m_state        = RouletteState::SPINNING;
}

void Roulette::updateSpin(float dt)
{
    m_spinTimer += dt;
    float interval = m_spinInterval + static_cast<float>(m_spinStep) * 0.008f;
    if (m_spinTimer >= interval) {
        m_spinTimer = 0.f;
        ++m_spinStep;
        if (m_spinStep >= m_spinSteps) {
            m_spinDisplay = m_spinResult;
            m_state       = RouletteState::RESULT;
            applyResult();
        } else {
            std::uniform_int_distribution<int> dist(0, 36);
            m_spinDisplay = dist(m_rng);
        }
    }
}

void Roulette::applyResult()
{
    int n = m_spinResult;
    bool win = false;

    switch (m_betType) {
        case BetType::NUMBER:
            win = (n == m_betNumber);
            break;
        case BetType::RED:
            win = (n != 0 && isRed(n));
            break;
        case BetType::BLACK:
            win = (n != 0 && !isRed(n));
            break;
        case BetType::ODD:
            win = (n != 0 && n % 2 == 1);
            break;
        case BetType::EVEN:
            win = (n != 0 && n % 2 == 0);
            break;
        case BetType::LOW:
            win = (n >= 1 && n <= 18);
            break;
        case BetType::HIGH:
            win = (n >= 19 && n <= 36);
            break;
        case BetType::NONE:
            break;
    }

    float payout = 0.f;
    if (win) {
        if (m_betType == BetType::NUMBER)
            payout = m_bet * 35.f;
        else
            payout = m_bet;
    }

    std::ostringstream oss;
    std::string colorStr = (n == 0) ? "GREEN" : (isRed(n) ? "RED" : "BLACK");
    oss << "Result: " << n << "  (" << colorStr << ")   ";
    if (win) {
        oss << "YOU WIN  +$" << std::fixed << std::setprecision(2) << payout;
        m_balance += m_bet + payout;
        m_resultColor = sf::Color(50, 200, 50);
    } else {
        oss << "YOU LOSE  -$" << std::fixed << std::setprecision(2) << m_bet;
        m_resultColor = sf::Color(220, 50, 50);
    }
    m_resultMsg = oss.str();
}

bool Roulette::update(sf::RenderWindow& window, sf::Event& event)
{
    sf::Vector2i mp = sf::Mouse::getPosition(window);

    // Static clock for delta time
    static sf::Clock clock;
    float dt = clock.restart().asSeconds();

    if (m_state == RouletteState::SPINNING) {
        updateSpin(dt);
        return false;
    }

    // Update hover
    m_backBtn->update(mp);
    if (m_state == RouletteState::BETTING) {
        for (auto& b : m_betAmountBtns) b->update(mp);
        for (auto& b : m_betTypeBtns)   b->update(mp);
        for (auto& b : m_numberBtns)    b->update(mp);
        m_spinBtn->update(mp);
    } else if (m_state == RouletteState::RESULT) {
        m_nextBtn->update(mp);
    }

    if (event.type == sf::Event::MouseButtonPressed &&
        event.mouseButton.button == sf::Mouse::Left)
    {
        if (m_backBtn->isClicked(mp, event)) return true;

        if (m_state == RouletteState::BETTING) {
            // Bet amounts
            float amounts[] = {10.f,25.f,50.f,100.f,250.f,500.f};
            for (int i = 0; i < 6; ++i) {
                if (m_betAmountBtns[static_cast<size_t>(i)]->isClicked(mp, event)) {
                    if (amounts[i] <= m_balance) m_bet = amounts[i];
                }
            }
            // ALL-IN
            if (m_betAmountBtns[6]->isClicked(mp, event)) m_bet = m_balance;

            // Bet types
            BetType types[] = {BetType::RED, BetType::BLACK, BetType::ODD,
                                BetType::EVEN, BetType::LOW, BetType::HIGH};
            for (int i = 0; i < 6; ++i) {
                if (m_betTypeBtns[static_cast<size_t>(i)]->isClicked(mp, event)) {
                    m_betType   = types[i];
                    m_betNumber = -1;
                }
            }

            // Number buttons
            if (m_numberBtns[0]->isClicked(mp, event)) { m_betType = BetType::NUMBER; m_betNumber = 0; }
            for (int i = 1; i <= 36; ++i) {
                if (m_numberBtns[static_cast<size_t>(i)]->isClicked(mp, event)) {
                    m_betType   = BetType::NUMBER;
                    m_betNumber = i;
                }
            }

            // SPIN
            if (m_spinBtn->isClicked(mp, event)) {
                if (m_bet > 0.f && m_bet <= m_balance && m_betType != BetType::NONE) {
                    m_balance -= m_bet;
                    startSpin();
                }
            }
        } else if (m_state == RouletteState::RESULT) {
            if (m_nextBtn->isClicked(mp, event)) {
                m_state   = RouletteState::BETTING;
                m_bet     = 0.f;
                m_betType = BetType::NONE;
                m_betNumber = -1;
                m_resultMsg.clear();
            }
        }
    }

    return false;
}

void Roulette::draw(sf::RenderWindow& window)
{
    const float W = 1280.f;

    // Title
    sf::Text title = makeRT("ROULETTE", m_font, 40, GOLD);
    sf::FloatRect tb = title.getLocalBounds();
    title.setOrigin(tb.left + tb.width / 2.f, tb.top + tb.height / 2.f);
    title.setPosition(W / 2.f, 25.f);
    window.draw(title);

    // Balance
    std::ostringstream ossB;
    ossB << "Balance: $" << std::fixed << std::setprecision(2) << m_balance;
    sf::Text balTxt = makeRT(ossB.str(), m_font, 22, sf::Color::White);
    balTxt.setPosition(900.f, 10.f);
    window.draw(balTxt);

    // Current bet
    std::ostringstream ossC;
    ossC << "Current Bet: $" << std::fixed << std::setprecision(2) << m_bet;
    sf::Text betTxt = makeRT(ossC.str(), m_font, 20, GOLD);
    betTxt.setPosition(700.f, 560.f);
    window.draw(betTxt);

    // Bet type label
    std::string btLabel = "Bet: ";
    switch (m_betType) {
        case BetType::NONE:   btLabel += "None"; break;
        case BetType::NUMBER: btLabel += "Number " + std::to_string(m_betNumber); break;
        case BetType::RED:    btLabel += "Red";   break;
        case BetType::BLACK:  btLabel += "Black"; break;
        case BetType::ODD:    btLabel += "Odd";   break;
        case BetType::EVEN:   btLabel += "Even";  break;
        case BetType::LOW:    btLabel += "1-18";  break;
        case BetType::HIGH:   btLabel += "19-36"; break;
    }
    sf::Text btTxt = makeRT(btLabel, m_font, 20, sf::Color::White);
    btTxt.setPosition(700.f, 590.f);
    window.draw(btTxt);

    // Spin ball display area (right side)
    sf::RectangleShape ballArea(sf::Vector2f(300.f, 300.f));
    ballArea.setFillColor(DARK_GREEN);
    ballArea.setOutlineColor(sf::Color(200, 180, 0));
    ballArea.setOutlineThickness(3.f);
    ballArea.setPosition(820.f, 80.f);
    window.draw(ballArea);

    sf::Text spinLabel = makeRT("Roulette Wheel", m_font, 18, sf::Color(200, 200, 200));
    spinLabel.setPosition(855.f, 88.f);
    window.draw(spinLabel);

    // Show spinning number
    std::string numStr = std::to_string(m_spinDisplay);
    sf::Color numCol = (m_spinDisplay == 0) ? GREEN_COL
                      : (isRed(m_spinDisplay) ? RED_COL : sf::Color::White);
    sf::Text numTxt = makeRT(numStr, m_font, 96, numCol);
    sf::FloatRect nb = numTxt.getLocalBounds();
    numTxt.setOrigin(nb.left + nb.width / 2.f, nb.top + nb.height / 2.f);
    numTxt.setPosition(970.f, 240.f);
    window.draw(numTxt);

    // Spinning indicator
    if (m_state == RouletteState::SPINNING) {
        sf::Text spTxt = makeRT("SPINNING...", m_font, 22, GOLD);
        spTxt.setPosition(870.f, 360.f);
        window.draw(spTxt);
    }

    // Number grid buttons
    for (auto& b : m_numberBtns) b->draw(window);

    // Labels
    sf::Text gridLbl = makeRT("Pick a Number:", m_font, 18, sf::Color(200,200,200));
    gridLbl.setPosition(20.f, 28.f);
    window.draw(gridLbl);

    sf::Text typeLbl = makeRT("Or bet on:", m_font, 18, sf::Color(200,200,200));
    typeLbl.setPosition(20.f, 538.f);
    window.draw(typeLbl);

    // Bet type buttons
    for (auto& b : m_betTypeBtns) b->draw(window);

    // Bet amount buttons
    sf::Text amtLbl = makeRT("Bet Amount:", m_font, 18, sf::Color(200,200,200));
    amtLbl.setPosition(20.f, 598.f);
    window.draw(amtLbl);
    for (auto& b : m_betAmountBtns) b->draw(window);

    // SPIN button
    if (m_state == RouletteState::BETTING)  m_spinBtn->draw(window);

    // Result
    if (m_state == RouletteState::RESULT && !m_resultMsg.empty()) {
        sf::Text resTxt = makeRT(m_resultMsg, m_font, 24, m_resultColor);
        sf::FloatRect rb = resTxt.getLocalBounds();
        resTxt.setOrigin(rb.left + rb.width / 2.f, rb.top + rb.height / 2.f);
        resTxt.setPosition(W / 2.f, 490.f);
        window.draw(resTxt);
        m_nextBtn->draw(window);
    }

    m_backBtn->draw(window);
}
