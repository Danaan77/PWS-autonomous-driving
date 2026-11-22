#include <SFML/Graphics.hpp>
#include <iostream>
#include <filesystem>

class Jeft_AI 
{
    private: //private is van het object zelf en die kan je alleen aanpassen met functies uit public
        sf::Texture Jeft_AI_texture;
        sf::Sprite Jeft_AI_sprite;
        sf::Vector2f position = {100.0f, 200.0f};
        float width; float wanted_width = 40.f;
        float height; float wanted_height = 100.f;

    public: //functies uit public kunnen worden gecalld vanuit main()
        Jeft_AI() 
        {  //constructor: wordt automatisch gedaan bij het creëren van het object
            if (!Jeft_AI_texture.loadFromFile("images/Sexy.png"))
            { // laad texture en als false, zend error
                std::cout << "failed to load" << std::endl;
            } 
            Jeft_AI_sprite.setTexture(Jeft_AI_texture);

            sf::FloatRect bounds = Jeft_AI_sprite.getGlobalBounds();
            width = bounds.width;
            height = bounds.height;
            std::cout << width << "\n";
            std::cout << height << "\n";
            Jeft_AI_sprite.setScale(sf::Vector2f(wanted_width/width, wanted_height/height)); // absolute scale factor
            sf::FloatRect new_bounds = Jeft_AI_sprite.getGlobalBounds();
            width = new_bounds.width;
            height = new_bounds.height;
            std::cout << width << "\n";
            std::cout << height << "\n";
            //Jeft_AI_sprite.setOrigin(sf::Vector2f(-position));
            //Jeft_AI_sprite.setPosition(sf::Vector2f(0.f, 0.f)); // absolute position
            //Jeft_AI_sprite.setRotation(10.f); // absolute angle
            
        }
        void draw_HIM(sf::RenderWindow& window)
        {
            window.draw(Jeft_AI_sprite);
        }
};


int main()
{
    sf::Event event;
    sf::RenderWindow raampje(
        sf::VideoMode(1800, 1200),
        "raampje"
    );
    Jeft_AI Jeft_AI_obj;

    while (raampje.isOpen())
    {
        while (raampje.pollEvent(event))
        {
            if (event.type == sf::Event::Closed)
                raampje.close();
        }

    //update game

    raampje.clear();
    Jeft_AI_obj.draw_HIM(raampje);
    raampje.display();


    };
}