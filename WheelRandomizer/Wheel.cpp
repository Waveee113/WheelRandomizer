#include "Wheel.h"

#include <cmath>
#include <iostream>


const float PI = 3.14159265f;
const float WHEEL_RADIUS = 200.f;
const sf::Vector2f WHEEL_CENTER(400.f, 250.f);


//--------------------------------------
// Create one wheel slice
//--------------------------------------
sf::ConvexShape Wheel::createSlice(float radius,
    float startAngle,
    float endAngle)
{
    sf::ConvexShape slice;

    const int points = 32;

    slice.setPointCount(points + 2);

    // Center point
    slice.setPoint(0, { 0.f,0.f });


    for (int i = 0; i <= points; i++)
    {
        float angle =
            startAngle +
            (endAngle - startAngle) * i / points;


        float x = radius * std::cos(angle);
        float y = radius * std::sin(angle);


        slice.setPoint(i + 1, { x,y });
    }


    return slice;
}



//--------------------------------------
// Try a few likely locations for the font
// so it loads correctly no matter how the
// project is run (Visual Studio "Local
// Windows Debugger", double-clicking the
// .exe, running from a zipped submission).
//--------------------------------------
bool Wheel::loadFontRobust(const std::string& filename)
{
    std::vector<std::string> candidates =
    {
        filename,                       // working directory (normal case)
        "Fonts/" + filename,             // a "Fonts" subfolder next to the exe
        "../" + filename,                // one folder up
        "C:/Windows/Fonts/" + filename   // guaranteed fallback on Windows
    };


    for (const auto& path : candidates)
    {
        if (font.openFromFile(path))
        {
            std::cout
                << "Font loaded from: "
                << path
                << std::endl;

            return true;
        }
    }


    std::cout
        << "Font failed to load! Tried "
        << candidates.size()
        << " locations. Make sure arial.ttf is in your "
        << "project folder and that Project Properties > "
        << "Debugging > Working Directory is set to "
        << "$(ProjectDir)."
        << std::endl;

    return false;
}



//--------------------------------------
// Constructor
//--------------------------------------
Wheel::Wheel()
    : rng(std::random_device{}())   // seed the RNG once, from real entropy
{
    currentRotation = 0.f;


    // Load font (tries several fallback locations)
    loadFontRobust("arial.ttf");


    //----------------------------------
    // Sound effects
    //----------------------------------

    tickSoundLoaded = tickBuffer.loadFromFile("tick.wav");

    if (tickSoundLoaded)
    {
        tickSound.emplace(tickBuffer);
        tickSound->setVolume(60.f);
    }
    else
    {
        std::cout
            << "tick.wav not found - spinning will be silent. "
            << "Add a tick.wav file to the project folder to "
            << "enable it."
            << std::endl;
    }


    winSoundLoaded = winBuffer.loadFromFile("win.wav");

    if (winSoundLoaded)
    {
        winSound.emplace(winBuffer);
        winSound->setVolume(80.f);
    }
    else
    {
        std::cout
            << "win.wav not found - the winner chime will be "
            << "silent. Add a win.wav file to the project "
            << "folder to enable it."
            << std::endl;
    }



    //----------------------------------
    // Winner text
    //----------------------------------

    winnerText.emplace(font);

    winnerText->setCharacterSize(30);
    winnerText->setFillColor(sf::Color::Black);
    winnerText->setPosition({ 250.f,460.f });
    winnerText->setString("Winner: ");



    //----------------------------------
    // Spin button
    //----------------------------------

    spinButton.setSize({ 150.f,50.f });
    spinButton.setPosition({ 325.f,520.f });
    spinButton.setFillColor(sf::Color::Green);



    spinButtonText.emplace(font);

    spinButtonText->setCharacterSize(25);
    spinButtonText->setFillColor(sf::Color::Black);


    setSpinButtonLabel("SPIN");



    //----------------------------------
    // Default options
    //----------------------------------

    options =
    {
        "Pizza",
        "Burger",
        "Tacos",
        "Sushi"
    };


    buildWheel();
}




//--------------------------------------
// Draw everything
//--------------------------------------
void Wheel::draw(sf::RenderWindow& window)
{

    // Draw wheel slices
    for (auto& slice : slices)
    {
        window.draw(slice);
    }


    // Draw labels
    for (auto& label : labels)
    {
        window.draw(label);
    }



    // Draw winner
    if (winnerText)
    {
        window.draw(*winnerText);
    }



    // Draw button
    window.draw(spinButton);


    if (spinButtonText)
    {
        window.draw(*spinButtonText);
    }

}




//--------------------------------------
// Rotate wheel and labels
//--------------------------------------
void Wheel::rotate(float angle)
{
    currentRotation += angle;


    float textRadius = WHEEL_RADIUS * 0.60f;



    for (std::size_t i = 0; i < slices.size(); i++)
    {

        // Rotate slice
        slices[i].setRotation(
            sf::degrees(currentRotation)
        );



        // Move label with wheel
        float totalAngle =
            labelAngles[i] +
            currentRotation * PI / 180.f;



        float x =
            WHEEL_CENTER.x +
            textRadius * std::cos(totalAngle);


        float y =
            WHEEL_CENTER.y +
            textRadius * std::sin(totalAngle);



        labels[i].setPosition({ x,y });



        // Keep text readable
        labels[i].setRotation(
            sf::degrees(0.f)
        );
    }
}




//--------------------------------------
// Replace wheel options
//--------------------------------------
void Wheel::setOptions(
    const std::vector<std::string>& newOptions)
{
    options = newOptions;

    buildWheel();
}





//--------------------------------------
// Generate wheel
//--------------------------------------
void Wheel::buildWheel()
{

    slices.clear();
    labels.clear();
    labelAngles.clear();

    winningIndex = static_cast<std::size_t>(-1);
    lastTickIndex = static_cast<std::size_t>(-1);


    if (options.empty())
        return;



    std::vector<sf::Color> colors =
    {
        sf::Color::Red,
        sf::Color::Yellow,
        sf::Color::Green,
        sf::Color::Blue,
        sf::Color::Magenta,
        sf::Color::Cyan
    };



    std::size_t sliceCount = options.size();


    // Text radius used both for positioning labels and for
    // figuring out how much horizontal room each slice has
    float textRadius = WHEEL_RADIUS * 0.60f;

    // Straight-line distance across a slice at that radius.
    // This is the widest a label can be before it starts
    // spilling into the neighboring slice.
    float maxLabelWidth =
        2.f * textRadius * std::sin(PI / sliceCount) * 0.9f;



    for (std::size_t i = 0; i < sliceCount; i++)
    {

        float start =
            i * 2.f * PI / sliceCount;


        float end =
            (i + 1) * 2.f * PI / sliceCount;



        //----------------------------------
        // Create slice
        //----------------------------------

        sf::ConvexShape slice =
            createSlice(
                WHEEL_RADIUS,
                start,
                end
            );


        slice.setPosition(WHEEL_CENTER);


        slice.setFillColor(
            colors[i % colors.size()]
        );


        // No highlight outline until a winner is chosen
        slice.setOutlineThickness(0.f);


        slices.push_back(slice);




        //----------------------------------
        // Create label
        //----------------------------------

        sf::Text label(font);


        label.setString(options[i]);

        label.setFillColor(sf::Color::Black);


        // Start at a normal size, then shrink it down until
        // the text fits inside the slice's available width
        // (prevents long option names from overflowing into
        // neighboring slices)
        unsigned int charSize = 20;
        label.setCharacterSize(charSize);

        sf::FloatRect bounds = label.getLocalBounds();

        while (bounds.size.x > maxLabelWidth && charSize > 8)
        {
            charSize -= 1;
            label.setCharacterSize(charSize);
            bounds = label.getLocalBounds();
        }



        label.setOrigin(
            {
                bounds.position.x +
                bounds.size.x / 2.f,

                bounds.position.y +
                bounds.size.y / 2.f
            });



        float middleAngle =
            (start + end) / 2.f;


        labelAngles.push_back(middleAngle);



        float x =
            WHEEL_CENTER.x +
            textRadius *
            std::cos(middleAngle);



        float y =
            WHEEL_CENTER.y +
            textRadius *
            std::sin(middleAngle);



        label.setPosition({ x,y });


        labels.push_back(label);

    }
}





//--------------------------------------
// Start spinning
//--------------------------------------
void Wheel::startSpin()
{
    if (!spinning)
    {
        spinning = true;

        // Randomize starting speed so each spin travels a
        // different total distance and lands unpredictably.
        std::uniform_real_distribution<float> speedDist(12.f, 24.f);
        spinSpeed = speedDist(rng);

        // Randomize the deceleration rate slightly too, so the
        // "feel" of each spin (how fast it slows down) varies.
        std::uniform_real_distribution<float> decelDist(0.03f, 0.07f);
        spinDeceleration = decelDist(rng);


        // Clear any highlight left over from the last spin
        if (winningIndex < slices.size())
        {
            slices[winningIndex].setOutlineThickness(0.f);
        }

        winningIndex = static_cast<std::size_t>(-1);
        lastTickIndex = static_cast<std::size_t>(-1);


        // Clear the old winner text while spinning
        if (winnerText)
        {
            winnerText->setString("Winner: ");
        }


        // Grey out the button and relabel it while it spins
        spinButton.setFillColor(sf::Color(150, 150, 150));
        setSpinButtonLabel("SPINNING...");
    }
}




//--------------------------------------
// Update spin physics
//--------------------------------------
void Wheel::update()
{

    if (!spinning)
        return;



    rotate(spinSpeed);



    //----------------------------------
    // Ticking sound as slices pass the pointer
    //----------------------------------

    if (!options.empty())
    {
        float degreesPerSlice = 360.f / options.size();

        float rotation = std::fmod(currentRotation, 360.f);

        if (rotation < 0)
            rotation += 360.f;

        float pointerAngle = 270.f;

        float wheelAngle = pointerAngle - rotation;

        if (wheelAngle < 0)
            wheelAngle += 360.f;

        std::size_t currentIndex =
            static_cast<std::size_t>(wheelAngle / degreesPerSlice);


        if (currentIndex != lastTickIndex)
        {
            lastTickIndex = currentIndex;

            if (tickSoundLoaded && tickSound)
            {
                tickSound->play();
            }
        }
    }



    // Slow down
    spinSpeed -= spinDeceleration;



    if (spinSpeed <= 0.f)
    {

        spinSpeed = 0.f;

        spinning = false;


        // Restore the button
        spinButton.setFillColor(sf::Color::Green);
        setSpinButtonLabel("SPIN AGAIN");



        if (options.empty())
            return;



        //----------------------------------
        // Calculate winner
        //----------------------------------

        float degreesPerSlice =
            360.f / options.size();



        float rotation =
            std::fmod(
                currentRotation,
                360.f
            );



        if (rotation < 0)
            rotation += 360.f;



        float pointerAngle = 270.f;



        float wheelAngle =
            pointerAngle - rotation;



        if (wheelAngle < 0)
            wheelAngle += 360.f;



        std::size_t index =
            static_cast<std::size_t>(
                wheelAngle / degreesPerSlice
                );



        winner =
            options[index];



        if (winnerText)
        {
            winnerText->setString(
                "Winner: " + winner
            );
        }


        // Highlight the winning slice
        winningIndex = index;

        if (winningIndex < slices.size())
        {
            slices[winningIndex].setOutlineThickness(4.f);
            slices[winningIndex].setOutlineColor(sf::Color::Black);
        }


        // Play the winner chime
        if (winSoundLoaded && winSound)
        {
            winSound->play();
        }



        std::cout
            << "Winner: "
            << winner
            << std::endl;

    }

}




//--------------------------------------
// Check spinning
//--------------------------------------
bool Wheel::isSpinning() const
{
    return spinning;
}




//--------------------------------------
// Return winner
//--------------------------------------
std::string Wheel::getWinner() const
{
    return winner;
}




//--------------------------------------
// Button click detection
//--------------------------------------
bool Wheel::isButtonClicked(
    sf::Vector2f mousePosition)
{

    sf::FloatRect bounds =
        spinButton.getGlobalBounds();


    return bounds.contains(mousePosition);
}




//--------------------------------------
// Set spin button label text and re-center it
//--------------------------------------
void Wheel::setSpinButtonLabel(const std::string& text)
{
    if (!spinButtonText)
        return;

    spinButtonText->setString(text);

    sf::FloatRect bounds = spinButtonText->getLocalBounds();

    spinButtonText->setOrigin(
        {
            bounds.position.x + bounds.size.x / 2.f,
            bounds.position.y + bounds.size.y / 2.f
        });

    spinButtonText->setPosition({ 400.f, 545.f });
}