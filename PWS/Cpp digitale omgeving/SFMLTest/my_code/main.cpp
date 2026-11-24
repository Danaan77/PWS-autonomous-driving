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
    return {a.x * b.x,
            a.y * b.y};
}

sf::Vector2f rotateV(sf::Vector2f V, float hoek)
{
    return {V.x * std::cos(hoek) - V.y * std::sin(hoek),
            V.x * std::sin(hoek) + V.y * std::cos(hoek)};
}

class Jeft_AI 
{
    private: //private is van het object zelf en die kan je alleen aanpassen met functies uit public
        sf::Texture Jeft_AI_texture;
        sf::Sprite Jeft_AI_sprite;
        sf::RectangleShape hitbox_rect;
        sf::Vector2f position = {500.0f, 800.0f};
        float Loc_width; float wanted_width = 30.f; float width;
        float Loc_height; float wanted_height = 90.f; float height;
        float left; float top;
        sf::Vector2f TL; sf::Vector2f TR; sf::Vector2f BL; sf::Vector2f BR;
        sf::ConvexShape hitbox; sf::ConvexShape rotated_hitbox;
        sf::Vector2f WL; sf::Vector2f WR;
        float SL=0; float SR=0;
        float AL=0; float AR=0;
        float D; float r; float H; float dH; sf::Vector2f M;
        sf::Vector2f ER; sf::Vector2f EL;

    public: //functies uit public kunnen worden gecalld vanuit main()
        Jeft_AI() 
        {  //constructor: wordt automatisch gedaan bij het creëren van het object
            if (!Jeft_AI_texture.loadFromFile("images/Sexy.png"))
            { // laad texture en als false, zend error
                std::cout << "failed to load" << std::endl;
            } 
            Jeft_AI_sprite.setTexture(Jeft_AI_texture);

            //dit voelt zo scuffed, maar het werkt en ik ben bang om het aan te raken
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
            left = bounds.left - position.x;
            top = bounds.top - position.y;

            hitbox_rect.setSize({width,height});

            TL = {left, top}; TR = {left+width, top}; BL = {left,top+height}; BR = {left+width,top+height};
            hitbox.setPointCount(4); hitbox.setFillColor(sf::Color::Red);

            H = std::atan2(WR.y - WL.y,
                           WR.x - WL.x);

            WL = position + rotateV({-D * 0.5f, -height * 0.5f}, H);
            WR = position + rotateV({D * 0.5f, -height * 0.5f}, H);

        }

        void move(sf::RenderWindow& window) //voor vrijving kan ik de rotatie van de auto vergelijken met dH en daarmee SR of SL verminderen
        {

            if (sf::Keyboard::isKeyPressed(sf::Keyboard::N))
            {SL = -20;}
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::J))
            {SL = -10;}
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::I))
            {SL = 10;}
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Num9))
            {SL = 30;}
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::M))
            {SR = -20;}
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::K))
            {SR = -10;}
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::O))
            {SR = 10;}
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Num0))
            {SR = 30;}            

            float dev_speed = 5;

            AL = SL * dev_speed * dt;
            AR = SR * dev_speed * dt;

            position = Jeft_AI_sprite.getPosition();

            D = width;

            dH = (AL - AR) / D;

            //std::cout << "SL: " << SL << " SR: " << SR << " dH: " << dH << " H: " << H << "\n";

            if (std::abs(dH) < 0.0001f)
            {
                position += rotateV({0.f, -AL}, H);
            }
            else
            {
                r = AR / dH;

                M = WR + rotateV({r, 0.f}, H);

                ER = M + rotateV(WR - M, dH);
                EL = M + rotateV(WL - M, dH);

                H = std::atan2(ER.y - EL.y,
                               ER.x - EL.x);

                position = multV(ER + EL, sf::Vector2f{0.5f,0.5f}) + rotateV({0.f, height * 0.5f}, H);
            }

            WL = position + rotateV({-D * 0.5f, -height * 0.5f}, H);
            WR = position + rotateV({D * 0.5f, -height * 0.5f}, H);

            Jeft_AI_sprite.setRotation(to_deg(H));
            Jeft_AI_sprite.setPosition(position);

            hitbox_rect.setPosition(position);
            hitbox_rect.setRotation(to_deg(H));

            hitbox.setPoint(0, rotateV(TL,H)+position); hitbox.setPoint(1, rotateV(TR,H)+position); hitbox.setPoint(2, rotateV(BR,H)+position); hitbox.setPoint(3, rotateV(BL,H)+position);
            window.draw(hitbox);

            maak_stip("WL", WL, 15, window);
            maak_stip("WR", WR, 15, window);
        }

        bool check_colision()
        {
            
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

        Jeft_AI_obj.draw_HIM(raampje);
        raampje.display();


    };
}