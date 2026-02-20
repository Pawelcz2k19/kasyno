#include "SlotMachine.h"
#include <sstream>
#include <iomanip>
#include <chrono>

static const sf::Color SMS(15, 15, 35);
static const sf::Color SMG(255, 215, 0);

static sf::Text makeST(const std::string& s, const sf::Font& f, unsigned sz, sf::Color c)
{
    sf::Text t;
    t.setFont(f);
    t.setString(s);
    t.setCharacterSize(sz);
    t.setFillColor(c);
    return t;
}

SlotMachine::SlotMachine(sf::Font& font, float& balance)
    : m_font(font), m_balance(balance),
      m_state(SlotState::IDLE), m_bet(0.f),
      m_reelResult{0, 0, 0},
      m_reelDisplay{0, 0, 0},
      m_reelTimer{0.f, 0.f, 0.f},
      m_reelInterval{0.05f, 0.05f, 0.05f},
      m_reelStep{0, 0, 0},
      m_reelStopped{false, false, false},
      m_totalSteps(60),
      m_rng(static_cast<unsigned>(
            std::chrono::steady_clock::now().time_since_epoch().count()))
{
    buildButtons();
}

const char* SlotMachine::symbolName(int s) const
{
    switch (s) {
        case 0: return "CH";  // Cherry
        case 1: return "LE";  // Lemon
        case 2: return "BE";  // Bell
        case 3: return "ST";  // Star
        case 4: return "DI";  // Diamond
        case 5: return " 7";  // Seven
        default: return "?";
    }
}

sf::Color SlotMachine::symbolColor(int s) const
{
    switch (s) {
        case 0: return sf::Color(220, 30, 30);   // Cherry - red
        case 1: return sf::Color(220, 220, 0);   // Lemon  - yellow
        case 2: return sf::Color(200, 160, 0);   // Bell   - golden
        case 3: return sf::Color(100, 180, 255); // Star   - light blue
        case 4: return sf::Color(180, 220, 255); // Diamond - pale blue
        case 5: return sf::Color(255, 50, 50);   // Seven  - bright red
        default: return sf::Color::White;
    }
}

void SlotMachine::buildButtons()
{
    float bw = 90.f, bh = 40.f, startX = 20.f, y = 630.f;
    const char* labels[] = {"$10","$25","$50","$100","$250","$500"};
    for (int i = 0; i < 6; ++i) {
        m_betAmountBtns.push_back(std::make_unique<Button>(
            startX + static_cast<float>(i) * (bw + 8.f), y, bw, bh, labels[i], m_font));
    }
    m_betAmountBtns.push_back(std::make_unique<Button>(
        startX + 6.f * (bw + 8.f), y, bw + 20.f, bh, "ALL-IN", m_font,
        sf::Color(180, 30, 30), sf::Color(233, 69, 96)));

    m_spinBtn = std::make_unique<Button>(560.f, 570.f, 160.f, 55.f, "SPIN", m_font,
                    sf::Color(15, 100, 15), sf::Color(30, 160, 30));
    m_backBtn = std::make_unique<Button>(20.f,  670.f, 150.f, 45.f, "BACK TO MENU", m_font,
                    sf::Color(80, 30, 30), sf::Color(180, 30, 30));
    m_nextBtn = std::make_unique<Button>(560.f, 490.f, 200.f, 50.f, "SPIN AGAIN", m_font,
                    sf::Color(15, 52, 96), sf::Color(83, 52, 131));
}

void SlotMachine::startSpin()
{
    std::uniform_int_distribution<int> dist(0, SYMBOL_COUNT - 1);
    for (int i = 0; i < 3; ++i) {
        m_reelResult[static_cast<size_t>(i)]   = dist(m_rng);
        m_reelDisplay[static_cast<size_t>(i)]  = dist(m_rng);
        m_reelTimer[static_cast<size_t>(i)]    = 0.f;
        m_reelInterval[static_cast<size_t>(i)] = 0.04f;
        m_reelStep[static_cast<size_t>(i)]     = 0;
        m_reelStopped[static_cast<size_t>(i)]  = false;
    }
    // reels stop at different times: 40, 55, 70 steps
    int stopSteps[] = {40, 55, 70};
    m_totalSteps = stopSteps[2];
    // store stop step per reel (using step count)
    (void)stopSteps;
    m_state = SlotState::SPINNING;
}

void SlotMachine::updateSpin(float dt)
{
    int stopAt[] = {40, 55, 70};
    bool allStopped = true;

    for (int i = 0; i < 3; ++i) {
        size_t si = static_cast<size_t>(i);
        if (m_reelStopped[si]) continue;
        allStopped = false;

        m_reelTimer[si] += dt;
        float interval = m_reelInterval[si] + static_cast<float>(m_reelStep[si]) * 0.005f;
        if (m_reelTimer[si] >= interval) {
            m_reelTimer[si] = 0.f;
            ++m_reelStep[si];
            if (m_reelStep[si] >= stopAt[i]) {
                m_reelDisplay[si] = m_reelResult[si];
                m_reelStopped[si] = true;
            } else {
                std::uniform_int_distribution<int> dist(0, SYMBOL_COUNT - 1);
                m_reelDisplay[si] = dist(m_rng);
            }
        }
    }

    if (allStopped || (m_reelStopped[0] && m_reelStopped[1] && m_reelStopped[2])) {
        // Force all reels to show result
        for (int i = 0; i < 3; ++i)
            m_reelDisplay[static_cast<size_t>(i)] = m_reelResult[static_cast<size_t>(i)];
        applyResult();
        m_state = SlotState::RESULT;
    }
}

float SlotMachine::calculatePayout(float bet) const
{
    int a = m_reelResult[0], b = m_reelResult[1], c = m_reelResult[2];
    if (a == b && b == c) {
        // Three of a kind
        switch (a) {
            case 5: return bet * 50.f; // Sevens
            case 4: return bet * 25.f; // Diamonds
            case 3: return bet * 10.f; // Stars
            case 2: return bet *  5.f; // Bells
            case 0: return bet *  3.f; // Cherries
            case 1: return bet *  2.f; // Lemons
            default: return 0.f;
        }
    }
    // Two matching
    if (a == b || b == c || a == c) return bet;
    return 0.f;
}

void SlotMachine::applyResult()
{
    float payout = calculatePayout(m_bet);
    int a = m_reelResult[0], b = m_reelResult[1], c = m_reelResult[2];

    std::ostringstream oss;
    oss << symbolName(a) << " | " << symbolName(b) << " | " << symbolName(c) << "   ";

    if (payout > m_bet) {
        float profit = payout - m_bet;
        m_balance += payout;
        oss << "YOU WIN  +$" << std::fixed << std::setprecision(2) << profit;
        m_resultColor = sf::Color(50, 200, 50);
    } else if (payout == m_bet) {
        m_balance += payout;
        oss << "PUSH — bet returned";
        m_resultColor = sf::Color(200, 200, 50);
    } else {
        oss << "YOU LOSE  -$" << std::fixed << std::setprecision(2) << m_bet;
        m_resultColor = sf::Color(220, 50, 50);
    }
    m_resultMsg = oss.str();
}

bool SlotMachine::update(sf::RenderWindow& window, sf::Event& event)
{
    sf::Vector2i mp = sf::Mouse::getPosition(window);

    static sf::Clock clock;
    float dt = clock.restart().asSeconds();

    if (m_state == SlotState::SPINNING) {
        updateSpin(dt);
        return false;
    }

    m_backBtn->update(mp);
    if (m_state == SlotState::IDLE) {
        for (auto& b : m_betAmountBtns) b->update(mp);
        m_spinBtn->update(mp);
    } else if (m_state == SlotState::RESULT) {
        m_nextBtn->update(mp);
        for (auto& b : m_betAmountBtns) b->update(mp);
    }

    if (event.type == sf::Event::MouseButtonPressed &&
        event.mouseButton.button == sf::Mouse::Left)
    {
        if (m_backBtn->isClicked(mp, event)) return true;

        if (m_state == SlotState::IDLE || m_state == SlotState::RESULT) {
            float amounts[] = {10.f,25.f,50.f,100.f,250.f,500.f};
            for (int i = 0; i < 6; ++i)
                if (m_betAmountBtns[static_cast<size_t>(i)]->isClicked(mp, event))
                    if (amounts[i] <= m_balance) m_bet = amounts[i];
            if (m_betAmountBtns[6]->isClicked(mp, event)) m_bet = m_balance;

            if (m_state == SlotState::RESULT && m_nextBtn->isClicked(mp, event)) {
                m_state = SlotState::IDLE;
                m_resultMsg.clear();
            }
        }

        if (m_state == SlotState::IDLE) {
            if (m_spinBtn->isClicked(mp, event) && m_bet > 0.f && m_bet <= m_balance) {
                m_balance -= m_bet;
                startSpin();
            }
        }
    }

    return false;
}

void SlotMachine::draw(sf::RenderWindow& window)
{
    const float W = 1280.f;

    // Title
    sf::Text title = makeST("SLOT MACHINE", m_font, 40, SMG);
    sf::FloatRect tb = title.getLocalBounds();
    title.setOrigin(tb.left + tb.width / 2.f, tb.top + tb.height / 2.f);
    title.setPosition(W / 2.f, 25.f);
    window.draw(title);

    // Balance / Bet
    std::ostringstream ossB;
    ossB << "Balance: $" << std::fixed << std::setprecision(2) << m_balance;
    sf::Text balTxt = makeST(ossB.str(), m_font, 22, sf::Color::White);
    balTxt.setPosition(900.f, 10.f);
    window.draw(balTxt);

    std::ostringstream ossC;
    ossC << "Bet: $" << std::fixed << std::setprecision(2) << m_bet;
    sf::Text betTxt = makeST(ossC.str(), m_font, 20, SMG);
    betTxt.setPosition(20.f, 600.f);
    window.draw(betTxt);

    // Payout table
    const char* paylines[] = {
        "Three 7s: 50x",
        "Three Diamonds: 25x",
        "Three Stars: 10x",
        "Three Bells: 5x",
        "Three Cherries: 3x",
        "Three Lemons: 2x",
        "Two matching: 1x (push)",
    };
    sf::Text payLbl = makeST("PAYOUTS:", m_font, 18, SMG);
    payLbl.setPosition(820.f, 80.f);
    window.draw(payLbl);
    for (int i = 0; i < 7; ++i) {
        sf::Text pt = makeST(paylines[i], m_font, 16, sf::Color(200, 200, 200));
        pt.setPosition(820.f, 110.f + static_cast<float>(i) * 24.f);
        window.draw(pt);
    }

    // Symbol legend
    const char* symFull[] = {"CH=Cherry","LE=Lemon","BE=Bell","ST=Star","DI=Diamond","7=Seven"};
    sf::Text legLbl = makeST("SYMBOLS:", m_font, 16, sf::Color(180,180,180));
    legLbl.setPosition(820.f, 310.f);
    window.draw(legLbl);
    for (int i = 0; i < SYMBOL_COUNT; ++i) {
        sf::Text sl = makeST(symFull[i], m_font, 15, symbolColor(i));
        sl.setPosition(820.f, 332.f + static_cast<float>(i) * 22.f);
        window.draw(sl);
    }

    // Machine frame
    sf::RectangleShape frame(sf::Vector2f(540.f, 220.f));
    frame.setFillColor(sf::Color(25, 25, 55));
    frame.setOutlineColor(SMG);
    frame.setOutlineThickness(4.f);
    frame.setPosition(200.f, 130.f);
    window.draw(frame);

    // Reels
    for (int i = 0; i < 3; ++i) {
        float rx = 220.f + static_cast<float>(i) * 170.f;
        float ry = 150.f;
        float rw = 140.f, rh = 180.f;

        sf::RectangleShape reel(sf::Vector2f(rw, rh));
        reel.setFillColor(sf::Color(10, 10, 25));
        reel.setOutlineColor(sf::Color(100, 100, 150));
        reel.setOutlineThickness(2.f);
        reel.setPosition(rx, ry);
        window.draw(reel);

        int sym = m_reelDisplay[static_cast<size_t>(i)];
        sf::Color sc = symbolColor(sym);

        // Symbol box
        sf::RectangleShape symBox(sf::Vector2f(100.f, 80.f));
        symBox.setFillColor(sf::Color(30, 30, 60));
        symBox.setOutlineColor(sc);
        symBox.setOutlineThickness(2.f);
        symBox.setPosition(rx + 20.f, ry + 50.f);
        window.draw(symBox);

        sf::Text symTxt = makeST(symbolName(sym), m_font, 42, sc);
        sf::FloatRect stb = symTxt.getLocalBounds();
        symTxt.setOrigin(stb.left + stb.width / 2.f, stb.top + stb.height / 2.f);
        symTxt.setPosition(rx + rw / 2.f, ry + rh / 2.f);
        window.draw(symTxt);
    }

    // Payline indicator
    sf::RectangleShape payline(sf::Vector2f(540.f, 4.f));
    payline.setFillColor(sf::Color(233, 69, 96, 180));
    payline.setPosition(200.f, 240.f);
    window.draw(payline);

    // Buttons
    for (auto& b : m_betAmountBtns) b->draw(window);

    if (m_state == SlotState::IDLE) {
        m_spinBtn->draw(window);
    } else if (m_state == SlotState::SPINNING) {
        sf::Text sp = makeST("SPINNING...", m_font, 24, SMG);
        sp.setPosition(510.f, 480.f);
        window.draw(sp);
    } else if (m_state == SlotState::RESULT) {
        if (!m_resultMsg.empty()) {
            sf::Text resTxt = makeST(m_resultMsg, m_font, 26, m_resultColor);
            sf::FloatRect rb = resTxt.getLocalBounds();
            resTxt.setOrigin(rb.left + rb.width / 2.f, rb.top + rb.height / 2.f);
            resTxt.setPosition(W / 2.f, 450.f);
            window.draw(resTxt);
        }
        m_nextBtn->draw(window);
    }

    m_backBtn->draw(window);
}
