#include <SFML/Graphics.hpp>
#include <iostream>
#include <filesystem>
#include <cmath>
#include <string>
#include <chrono>

sf::Clock klok;
float dt;
float pi = 3.14159265359;


void maak_stip(std::string naam, sf::Vector2f positie, float radius, sf::RenderWindow& window)
    {
        sf::CircleShape stip(radius);
        stip.setFillColor(sf::Color::Green);
        stip.setOrigin(radius, radius);
        stip.setPosition(positie);
        window.draw(stip);
        //sf::Vector2f hier = stip.getOrigin();
        //std::cout << hier.x << "   " << hier.y << "\n";
    }

float to_rad(float degrees)
    {
        return degrees * pi / 180;
    }

float to_deg(float rad)
    {
        return rad / pi * 180;
    }

sf::Vector2f multV(sf::Vector2f a, sf::Vector2f b)
{
    return {
        a.x * b.x,
        a.y * b.y
    };
}
class Jeft_AI 
{
    private: //private is van het object zelf en die kan je alleen aanpassen met functies uit public
        sf::Texture Jeft_AI_texture;
        sf::Sprite Jeft_AI_sprite;
        sf::Vector2f position = {1400.0f, 800.0f};
        float Loc_width; float wanted_width = 80.f; float width;
        float Loc_height; float wanted_height = 230.f; float height;
        float left_wheel_speed; float right_wheel_speed;
        sf::Vector2f WL; sf::Vector2f WR;
        sf::Vector2f rotation;
        float SL; float SR;
        float D; float r; float H; sf::Vector2f M;
        sf::Vector2f ER; sf::Vector2f EL;

    public: //functies uit public kunnen worden gecalld vanuit main()
        Jeft_AI() 
        {  //constructor: wordt automatisch gedaan bij het creëren van het object
            if (!Jeft_AI_texture.loadFromFile("images/Sexy.png"))
            { // laad texture en als false, zend error
                std::cout << "failed to load" << std::endl;
            } 
            Jeft_AI_sprite.setTexture(Jeft_AI_texture);


            sf::FloatRect Loc_bounds = Jeft_AI_sprite.getLocalBounds();
            Loc_width = Loc_bounds.width;
            Loc_height = Loc_bounds.height;
            Jeft_AI_sprite.setScale(sf::Vector2f(wanted_width / Loc_width, wanted_height / Loc_height));
            sf::Vector2f sprite_middle = position + sf::Vector2f {Loc_width/2,Loc_height/2};
            Jeft_AI_sprite.setOrigin(Loc_bounds.left + Loc_width / 2.f, Loc_bounds.top + Loc_height / 2.f);
            Jeft_AI_sprite.setPosition(position);
            Jeft_AI_sprite.setRotation(0.f); 

            sf::FloatRect bounds = Jeft_AI_sprite.getGlobalBounds();
            width = bounds.width;
            height = bounds.height;

            WL = position + multV(sf::Vector2f{-0.5f * width, -0.5f * height}, rotation);
            WR = position + multV(sf::Vector2f{0.5f * width, -0.5f * height}, rotation);

            SL = 1;
            SR = 2;
        }

        void move(sf::RenderWindow& window)
        {
            position = Jeft_AI_sprite.getPosition();
            rotation = {cos(to_rad(Jeft_AI_sprite.getRotation())),sin(to_rad(Jeft_AI_sprite.getRotation())+pi/2)};
            
            D = sqrt(pow((WL.x-WR.x),2)+pow((WL.y-WR.y),2));
            r = SR * D / (SL - SR);
            H = std::atan((WL.y-WR.y)/(WL.x-WR.x));
            M = WR + sf::Vector2f(r*cos(H),r*sin(H));
            float negative_factor = (WR.x > WL.x ? -1 : 1);

            ER = M + multV(sf::Vector2f{r*cos(H-SR/r),r*sin(H-SR/r)}, (WR.x > WL.x ? sf::Vector2f{-1,-1} : sf::Vector2f{1,1}));
            EL = M + multV(sf::Vector2f{(r+D)*cos(H-SL/(r+D)),(r+D)*sin(H-SL/(r+D))}, (WR.x > WL.x ? sf::Vector2f{-1,-1} : sf::Vector2f{1,1}));

            rotation = sf::Vector2f{std::acos(to_deg(H)), std::asin(to_deg(H))};
            position = ER - multV((ER - EL), sf::Vector2f{0.5,0.5}) - multV(sf::Vector2f{0, height}, rotation);

            WL = position + multV(sf::Vector2f{-0.5f * width, -0.5f * height}, rotation);
            WR = position + multV(sf::Vector2f{0.5f * width, -0.5f * height}, rotation); 

            maak_stip("WL", WL, 20, window);
            maak_stip("WR", WR, 20, window);
            //Jeft_AI_sprite.rotate(dt*10);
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
        //std::cout << "rotatie   " << Jeft_AI_obj.GetRotation() << "\n";

        //update game

        Jeft_AI_obj.draw_HIM(raampje);
        raampje.display();


    };
}