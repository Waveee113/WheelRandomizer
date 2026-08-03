#pragma once

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>

#include <vector>
#include <string>
#include <optional>
#include <random>


class Wheel
{
public:

    Wheel();


    // Drawing
    void draw(sf::RenderWindow& window);


    // Wheel movement
    void rotate(float angle);


    // Options
    void setOptions(
        const std::vector<std::string>& newOptions
    );


    // Spinning
    void startSpin();

    void update();

    bool isSpinning() const;


    // Winner
    std::string getWinner() const;


    // Button
    bool isButtonClicked(
        sf::Vector2f mousePosition
    );


private:

    // Wheel pieces
    std::vector<sf::ConvexShape> slices;


    // Text options
    std::vector<std::string> options;


    // Labels
    std::vector<sf::Text> labels;

    std::vector<float> labelAngles;



    // Font
    sf::Font font;



    // SFML 3 requires optional for Text
    std::optional<sf::Text> winnerText;

    std::optional<sf::Text> spinButtonText;



    // Button
    sf::RectangleShape spinButton;



    // Rotation
    float currentRotation = 0.f;



    // Spin physics
    bool spinning = false;

    float spinSpeed = 0.f;
    float spinDeceleration = 0.05f;



    // Winner
    std::string winner;

    // Index of the slice currently highlighted as the winner
    // (SIZE_MAX means "no highlight yet")
    std::size_t winningIndex = static_cast<std::size_t>(-1);

    // Index of the slice currently under the pointer, tracked
    // every frame while spinning so we know when to play a tick
    std::size_t lastTickIndex = static_cast<std::size_t>(-1);



    // Random number generation
    // (mt19937 is a proper pseudo-random engine, seeded once from
    // a hardware random source so every run/spin is different)
    std::mt19937 rng;



    // Sound effects
    sf::SoundBuffer tickBuffer;
    sf::SoundBuffer winBuffer;

    std::optional<sf::Sound> tickSound;
    std::optional<sf::Sound> winSound;

    // Tracks whether each buffer actually loaded, so we don't
    // try to play a sound that was never successfully created
    bool tickSoundLoaded = false;
    bool winSoundLoaded = false;



    // Functions

    sf::ConvexShape createSlice(
        float radius,
        float startAngle,
        float endAngle
    );


    void buildWheel();

    // Loads a font, trying a few likely locations so the app
    // still works even if the working directory isn't set up
    // the way Visual Studio expects
    bool loadFontRobust(const std::string& filename);

    // Sets the spin button's label text and re-centers it
    void setSpinButtonLabel(const std::string& text);
};