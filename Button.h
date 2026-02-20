#pragma once
#include <SFML/Graphics.hpp>
#include <string>

class Button {
public:
    Button(float x, float y, float width, float height,
           const std::string& label, const sf::Font& font,
           sf::Color normalColor  = sf::Color(15, 52, 96),
           sf::Color hoverColor   = sf::Color(83, 52, 131),
           sf::Color textColor    = sf::Color::White);

    void draw(sf::RenderWindow& window);
    void update(sf::Vector2i mousePos);
    bool isClicked(sf::Vector2i mousePos, const sf::Event& event) const;
    void setEnabled(bool enabled);
    void setLabel(const std::string& label);
    sf::FloatRect getBounds() const;

private:
    sf::RectangleShape m_rect;
    sf::Text           m_text;
    sf::Color          m_normalColor;
    sf::Color          m_hoverColor;
    sf::Color          m_disabledColor;
    bool               m_enabled;
};
