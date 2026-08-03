#include <SFML/Graphics.hpp>
#include "Wheel.h"

#include <iostream>
#include <vector>
#include <string>
#include <limits>

int main()
{
    int numberOfOptions;

    std::cout << "How many options? ";

    // Validate that we got a real number >= 2
    while (!(std::cin >> numberOfOptions) || numberOfOptions < 2)
    {
        std::cout << "Please enter a whole number of 2 or more: ";

        std::cin.clear();
        std::cin.ignore(
            std::numeric_limits<std::streamsize>::max(), '\n'
        );
    }

    std::cin.ignore();

    std::vector<std::string> choices;

    for (int i = 0; i < numberOfOptions; i++)
    {
        std::string option;

        std::cout << "Option " << i + 1 << ": ";

        std::getline(std::cin, option);

        choices.push_back(option);
    }

    sf::RenderWindow window(
        sf::VideoMode({ 800, 600 }),
        "Wheel Randomizer"
    );

    // Cap the frame rate so spin speed/deceleration feel the
    // same on every machine, regardless of monitor refresh rate.
    window.setFramerateLimit(60);

    Wheel wheel;
    wheel.setOptions(choices);

    sf::ConvexShape pointer;

    pointer.setPointCount(3);

    pointer.setPoint(0, { -20.f, 0.f });
    pointer.setPoint(1, { 20.f, 0.f });
    pointer.setPoint(2, { 0.f, 40.f });

    pointer.setFillColor(sf::Color::Black);
    pointer.setPosition({ 400.f, 20.f });

    while (window.isOpen())
    {
        while (const auto event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
            {
                window.close();
            }

            if (const auto* mousePressed =
                event->getIf<sf::Event::MouseButtonPressed>())
            {
                if (mousePressed->button == sf::Mouse::Button::Left)
                {
                    sf::Vector2f mousePosition =
                        window.mapPixelToCoords(
                            sf::Mouse::getPosition(window));

                    if (wheel.isButtonClicked(mousePosition))
                    {
                        wheel.startSpin();
                    }
                }
            }
        }

        wheel.update();

        window.clear(sf::Color::White);

        wheel.draw(window);
        window.draw(pointer);

        window.display();
    }

    return 0;
}