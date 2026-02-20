#include "Button.h"

Button::Button(float x, float y, float width, float height,
               const std::string& label, const sf::Font& font,
               sf::Color normalColor, sf::Color hoverColor, sf::Color textColor)
    : m_normalColor(normalColor),
      m_hoverColor(hoverColor),
      m_disabledColor(sf::Color(60, 60, 60)),
      m_enabled(true)
{
    m_rect.setPosition(x, y);
    m_rect.setSize(sf::Vector2f(width, height));
    m_rect.setFillColor(normalColor);

    m_text.setFont(font);
    m_text.setString(label);
    m_text.setCharacterSize(18);
    m_text.setFillColor(textColor);

    // Centre text inside rectangle
    sf::FloatRect tb = m_text.getLocalBounds();
    m_text.setOrigin(tb.left + tb.width / 2.f, tb.top + tb.height / 2.f);
    m_text.setPosition(x + width / 2.f, y + height / 2.f);
}

void Button::draw(sf::RenderWindow& window)
{
    window.draw(m_rect);
    window.draw(m_text);
}

void Button::update(sf::Vector2i mousePos)
{
    if (!m_enabled) {
        m_rect.setFillColor(m_disabledColor);
        return;
    }
    if (m_rect.getGlobalBounds().contains(static_cast<float>(mousePos.x),
                                           static_cast<float>(mousePos.y))) {
        m_rect.setFillColor(m_hoverColor);
    } else {
        m_rect.setFillColor(m_normalColor);
    }
}

bool Button::isClicked(sf::Vector2i mousePos, const sf::Event& event) const
{
    if (!m_enabled) return false;
    return event.type == sf::Event::MouseButtonPressed &&
           event.mouseButton.button == sf::Mouse::Left &&
           m_rect.getGlobalBounds().contains(static_cast<float>(mousePos.x),
                                              static_cast<float>(mousePos.y));
}

void Button::setEnabled(bool enabled)
{
    m_enabled = enabled;
    m_rect.setFillColor(enabled ? m_normalColor : m_disabledColor);
}

void Button::setLabel(const std::string& label)
{
    m_text.setString(label);
    sf::FloatRect tb = m_text.getLocalBounds();
    m_text.setOrigin(tb.left + tb.width / 2.f, tb.top + tb.height / 2.f);
    sf::FloatRect rb = m_rect.getGlobalBounds();
    m_text.setPosition(rb.left + rb.width / 2.f, rb.top + rb.height / 2.f);
}

sf::FloatRect Button::getBounds() const
{
    return m_rect.getGlobalBounds();
}
