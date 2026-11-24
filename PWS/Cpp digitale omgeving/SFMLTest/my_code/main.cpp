#include <SFML/Graphics.hpp>
#include <iostream>
#include <filesystem>
#include <cmath>
#include <string>

sf::Clock klok;
float dt;


void maak_stip(std::string naam, sf::Vector2f positie, float radius, sf::RenderWindow& window)
    {
        sf::CircleShape stip;
        stip.setFillColor(sf::Color::Green);
        stip.setOrigin(positie);
        stip.setPosition(positie);
        stip.setRadius(radius);
        window.draw(stip);
    }

class Jeft_AI 
{
    private: //private is van het object zelf en die kan je alleen aanpassen met functies uit public
        sf::Texture Jeft_AI_texture;
        sf::Sprite Jeft_AI_sprite;
        sf::Vector2f position = {100.0f, 100.0f};
        float width; float wanted_width = 80.f;
        float height; float wanted_height = 230.f;
        float left_wheel_speed; float right_wheel_speed;
        sf::Vector2f wheel_left; sf::Vector2f wheel_right;
        float rotation;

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
            /*
            std::cout << width << "\n";
            std::cout << height << "\n";
            */
            Jeft_AI_sprite.setScale(sf::Vector2f(wanted_width/width, wanted_height/height)); // absolute scale factor
            width = bounds.width;
            height = bounds.height;
            /*
            std::cout << width << "\n";
            std::cout << height << "\n";
            */
            sf::Vector2f sprite_middle = position + sf::Vector2f {width/2,height/2};
            Jeft_AI_sprite.setOrigin(sf::Vector2f(sprite_middle)); //draaipunt
            Jeft_AI_sprite.setPosition(sf::Vector2f(sprite_middle)); //positie
            Jeft_AI_sprite.setRotation(0.f); 
            
        }

        void move(sf::RenderWindow& window)
        {
            position = Jeft_AI_sprite.getPosition();
            rotation = Jeft_AI_sprite.getRotation();
            wheel_left = position + sf::Vector2f{-0.5f * width * cos(Jeft_AI_sprite.getRotation()), -0.5f * height * sin(Jeft_AI_sprite.getRotation())};
            wheel_right = position + sf::Vector2f{0.5f * width * cos(Jeft_AI_sprite.getRotation()), -0.5f * height * sin(Jeft_AI_sprite.getRotation())}; 
            //std::cout << "positie: " << position.x << "   " << position.y << "\n" << "links: " << wheel_left.x << "   " << wheel_left.y << "\nrechts: " << wheel_right.x << "   " << wheel_right.y <<"\n";
            maak_stip("WL", sf::Vector2f{300,300}, 5000, window);
        }

        void draw_HIM(sf::RenderWindow& window)
        {
            window.draw(Jeft_AI_sprite);
        }
        void Rotate(float dt)
        { 
            Jeft_AI_sprite.rotate(dt);
        }

        float GetRotation()
        {
            return Jeft_AI_sprite.getRotation();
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
        raampje.clear();
        
        dt = klok.restart().asSeconds(); 
        Jeft_AI_obj.move(raampje);
        Jeft_AI_obj.Rotate(dt*10);
        //std::cout << "rotatie   " << Jeft_AI_obj.GetRotation() << "\n";

        //update game

        Jeft_AI_obj.draw_HIM(raampje);
        raampje.display();


    };
}