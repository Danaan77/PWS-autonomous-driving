#include <SFML/Graphics.hpp>
#include <iostream>
#include <chrono>

int main()
{
    auto start = std::chrono::steady_clock::now();

    std::cout << "Programma gestart" << std::endl;

    sf::RenderWindow window(
        sf::VideoMode(800, 600),
        "Test"
    );

    auto einde = std::chrono::steady_clock::now();

    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        einde - start
    ).count();

    std::cout << "Window aangemaakt na "
              << ms << " ms" << std::endl;

    while (window.isOpen())
    {
        sf::Event event;

        while (window.pollEvent(event))
        {
            if (event.type == sf::Event::Closed)
                window.close();
        }

        window.clear();
        window.display();
    }
}