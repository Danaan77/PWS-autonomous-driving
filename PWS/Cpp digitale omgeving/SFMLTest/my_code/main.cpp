#include <SFML/Graphics.hpp>
#include <iostream>
#include <filesystem>
#include <cmath>
#include <string>
#include <chrono>
#include <ctime>

sf::Clock klok;
float dt;
float pi = 3.14159265359;
sf::Vector2f screen = {1600.f, 1200.f};

struct muur_en_range 
{
    sf::ConvexShape muur;
    float range;
};

float to_rad(float degrees)
{
    return degrees * pi / 180;
}

float to_deg(float rad)
{
    return rad / pi * 180;
}

float to_float(int getal)
{
    return static_cast<float>(getal);
}

int to_int(float getal)
{
    return static_cast<int>(getal);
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

int dot(sf::Vector2f a,sf::Vector2f b)
{
    return a.x * b.x + a.y * b.y;
}

float magV(sf::Vector2f V)
{
    return std::sqrt(V.x * V.x + V.y * V.y);
}

sf::Vector2f unitV(sf::Vector2f V) 
{
    float magnitude = magV(V);
    
    if (magnitude > 0.f) {
        return sf::Vector2f(V.x / magnitude, V.y / magnitude);
    }
    
    return sf::Vector2f(0.f, 0.f);
}


std::vector <sf::Vector2f> get_axis_square(sf::Vector2f S1[4], sf::Vector2f S2[4])
{
    std::vector <sf::Vector2f> axis;
    axis[0] = unitV(S1[2]-S1[1]);
    axis[1] = unitV(S1[4]-S1[1]);
    axis[2] = unitV(S2[2]-S2[1]);
    axis[3] = unitV(S2[4]-S2[1]);
    return axis;
}

int random(int min, int max)
{  
    return rand() % (max - min + 1) + min;
}

void maak_stip(sf::Vector2f positie, float radius, bool fill, sf::RenderWindow& window, std::string naam="stip")
{
    sf::CircleShape stip(radius);
    float Thickness = 5;
    if (fill == true) 
    {stip.setFillColor(sf::Color::Green);
     stip.setOrigin(radius, radius);}
    else 
    {stip.setFillColor(sf::Color::Transparent); 
     stip.setOutlineColor(sf::Color::Green); 
     stip.setOutlineThickness(Thickness);
     stip.setRadius(radius-Thickness);
     stip.setOrigin(radius-Thickness, radius-Thickness);}

    stip.setPosition(positie);
    window.draw(stip);
}

muur_en_range maak_vierkant(sf::Vector2f positie, float rotatie, sf::Vector2f afmetingen, sf::RenderWindow& window, std::string naam="muur")
{
    sf::ConvexShape muur(4);

    float width = afmetingen.x;
    float height = afmetingen.y;
    float left = -width/2;
    float top = -height/2;

    sf::Vector2f TL = {left, top}; sf::Vector2f TR = {left+width, top}; sf::Vector2f BL = {left,top+height}; sf::Vector2f BR = {left+width,top+height};
    muur.setFillColor(sf::Color::White);

    muur.setPoint(0, rotateV(TL,rotatie)+positie); 
    muur.setPoint(1, rotateV(TR,rotatie)+positie); 
    muur.setPoint(2, rotateV(BR,rotatie)+positie); 
    muur.setPoint(3, rotateV(BL,rotatie)+positie);
    window.draw(muur);

    float range = std::max(std::max(magV(TL), magV(TR)), std::max(magV(BL), magV(BR))) + 5.f;

    maak_stip(positie, range, false, window);

    return {muur, range};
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

            maak_stip(WL, 15, true, window, "WL");
            maak_stip(WR, 15, true, window, "WR");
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
    srand(static_cast<unsigned int>(time(nullptr)));
    sf::Event event;
    sf::RenderWindow raampje(
        sf::VideoMode(screen.x, screen.y),
        "raampje"
    );
    Jeft_AI Jeft_AI_obj;

    sf::Vector2f regios = {5.f, 4.f};
    int muren = regios.x * regios.y;
    sf::Vector2f regio = {screen.x/regios.x, screen.y/regios.y};

    for (float i=0; i < regios.x; i++)
    {
        for (float j=0; j<regios.y; j++)
        {
            sf::Vector2f positie = {i*regio.x + random(0, to_int(regio.x)),j*regio.y + random(0, to_int(regio.y))};
            float rotatie =  to_rad(random(0,360));
            sf::Vector2f afmeting = {random(0, to_int(regio.x *0.5)),random(0, to_int(regio.y *0.5))};

            maak_vierkant(positie, rotatie, afmeting, raampje);
        }
    }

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