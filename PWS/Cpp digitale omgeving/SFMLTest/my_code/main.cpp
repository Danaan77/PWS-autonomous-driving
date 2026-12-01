#include <SFML/Graphics.hpp>
#include <iostream>
#include <filesystem>
#include <cmath>
#include <string>
#include <chrono>
#include <ctime>
#include <vector>
#include <algorithm>
#include <cstdlib>

sf::Clock klok;
float dt;
float pi = 3.14159265359;
sf::Vector2f screen = {2560.f/1.f, 1440.f/1.f};
bool debug = false;


struct vorm
{
    sf::ConvexShape Shape;
    std::vector <sf::Vector2f> punten;
};
struct properties
{
    sf::Vector2f positie;
    float rotatie;
    sf::Vector2f afmetingen;
    float range;
};
struct muur
{
    vorm vorm;
    properties eigenschappen;
};
struct sensor
{
    sf::Vector2f positie;
    sf::Vector2f positie_relatief;
    float hoek_relatief;
};
struct speler
{
    vorm vorm;
    properties eigenschappen;
    std::vector <sensor> sensoren;
};
struct projectie
{
    float min;
    float max;
};
struct intersect
{
    bool coliding;
    sf::Vector2f point;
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

float pythagoras(const sf::Vector2f& V1, const sf::Vector2f& V2)
{
    return std::sqrt(std::pow((V1.x - V2.x),2) + std::pow((V1.y - V2.y),2));
}

sf::Vector2f multV(const sf::Vector2f& a, const sf::Vector2f& b)
{
    return {a.x * b.x,
            a.y * b.y};
}

sf::Vector2f screen_middle = multV(screen, sf::Vector2f{0.5f, 0.5f});

sf::Vector2f rotateV(const sf::Vector2f& V, const float& hoek)
{
    return {V.x * std::cos(hoek) - V.y * std::sin(hoek),
            V.x * std::sin(hoek) + V.y * std::cos(hoek)};
}

float dot(const sf::Vector2f& a, const sf::Vector2f& b)
{
    return a.x * b.x + a.y * b.y;
}

float cross(sf::Vector2f V1, sf::Vector2f V2)
{
    return V1.x * V2.y - V1.y * V2.x;
}

float magV(const sf::Vector2f& V)
{
    return std::sqrt(V.x * V.x + V.y * V.y);
}

sf::Vector2f unitV(const sf::Vector2f& V) 
{
    float magnitude = magV(V);
    
    if (magnitude > 0.f) {
        return sf::Vector2f(V.x / magnitude, V.y / magnitude);
    }
    
    return sf::Vector2f(0.f, 0.f);
}

std::vector <sf::Vector2f> normalV(const std::vector <sf::Vector2f>& axis)
{
    std::vector <sf::Vector2f> NormV(axis.size());
    for (int i=0; i < axis.size(); i++)
    {
        NormV[i] = {-axis[i].y, axis[i].x};
    }
    return NormV;
}

std::vector <sf::Vector2f> get_axis(const std::vector <sf::Vector2f>& S1, const std::vector <sf::Vector2f>& S2)
{
    std::vector <sf::Vector2f> axis(S2.size()+S1.size());

    for (int i=0; i < S1.size(); i++)
    {
        axis[i] = unitV(S1[i]-S1[(i+1) % S1.size()]);
    }

    for (int i=0; i < S2.size(); i++)
    {
        axis[i+S1.size()] = unitV(S2[i]-S2[(i+1) % S2.size()]);
    }

    return normalV(axis);
}

projectie project(const std::vector <sf::Vector2f>& points, const sf::Vector2f& axis) //je projecteert het op de normaal, ofterwijl de lijn waar het licht loodrecht opvalt wanneer het paralel langs het figuur valt
{
    float min = dot(points[0], axis); float max = min;

    for (int i=1; i < points.size(); i++)
    {
        float p = dot(points[i], axis);

        if (p > max) max = p;
        if (p < min) min = p;
    }

    return {min, max};
}

bool coliding(const muur& S1, const muur& S2)
{
    std::vector <sf::Vector2f> axis = get_axis(S1.vorm.punten, S2.vorm.punten);

    for (int i=0; i < axis.size(); i++)
    {
        projectie P_S1 = project(S1.vorm.punten, axis[i]);
        projectie P_S2 = project(S2.vorm.punten, axis[i]);

        if (P_S1.max < P_S2.min || P_S2.max < P_S1.min) return false;
    }
    return true;
}

intersect line_intersect(const sf::Vector2f& V1, const sf::Vector2f& V2, const sf::Vector2f& V3, const sf::Vector2f& V4)
{
    sf::Vector2f r = (V2 - V1);
    sf::Vector2f s = (V4 - V3);
    float d = cross(r, s);
    float u = ((V3.x - V1.x) * r.y - (V3.y - V1.y) * r.x) / d;
    float t = ((V3.x - V1.x) * s.y - (V3.y - V1.y) * s.x) / d;
    return {(0<=u && u<=1 && 0<=t && t<=1), V1+t*r};
}

float random(int min, int max)
{  
    return to_float(rand() % (max - min + 1) + min);
}

sf::CircleShape maak_stip(const sf::Vector2f& positie, float radius, bool fill, const std::string& naam="stip")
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
    return stip;
}

muur maak_vierkant(const sf::Vector2f& positie, float rotatie, const sf::Vector2f& afmetingen, const std::string& naam="muur")
{
    sf::ConvexShape muur(4);

    float width = afmetingen.x;
    float height = afmetingen.y;
    float left = -width/2.f;
    float top = -height/2.f;

    sf::Vector2f TL = {left, top}; sf::Vector2f TR = {left+width, top}; sf::Vector2f BL = {left,top+height}; sf::Vector2f BR = {left+width,top+height};
    muur.setFillColor(sf::Color::White);

    muur.setPoint(0, rotateV(TL,rotatie)+positie); 
    muur.setPoint(1, rotateV(TR,rotatie)+positie); 
    muur.setPoint(2, rotateV(BR,rotatie)+positie); 
    muur.setPoint(3, rotateV(BL,rotatie)+positie);

    float range = std::max(std::max(magV(TL), magV(TR)), std::max(magV(BL), magV(BR))) + 5.f;

    properties eigenschappen = {positie, rotatie, afmetingen, range};
    
    std::vector <sf::Vector2f> punten(muur.getPointCount());
    for (int i=0; i < muur.getPointCount(); i++)
    {
        punten[i] = muur.getPoint(i);
    }

    vorm Shape = {muur, punten};

    return {Shape, eigenschappen};
}

muur maak_convex(const std::vector <sf::Vector2f>& punten, const std::string& naam="muur")
{
        muur convex;
        convex.vorm.Shape.setPointCount(punten.size());
        
        for (int i=0; i < punten.size(); i++){
            convex.vorm.Shape.setPoint(i, punten[i]);
            convex.vorm.punten.push_back(punten[i]);
        }
        return convex;
}
class Jeft_AI
{
    private: //private is van het object zelf en die kan je alleen aanpassen met functies uit public
        sf::Texture Jeft_AI_texture; sf::Sprite Jeft_AI_sprite;
        sf::Vector2f positie = screen_middle; float rotatie=0.f;
        const float wanted_width = 15.f; float width;
        const float wanted_height = 30.f; float height;
        sf::Vector2f afmetingen {width, height};
        sf::Vector2f TL, TR, BL, BR;
        sf::ConvexShape hitbox; float colide_check_range;
        std::vector <sf::Vector2f> punten = {TL, TR, BL, BR};
        sf::Vector2f WL; sf::Vector2f WR;
        float SL=0; float SR=0;
        float AL=0; float AR=0;
        float D; float r; float H; float dH; sf::Vector2f M;
        sf::Vector2f ER; sf::Vector2f EL;
        vorm Shape {hitbox, punten};
        properties eigenschappen {positie, rotatie, afmetingen, colide_check_range};
        std::vector <sensor> sensoren;
        speler player {Shape, eigenschappen, sensoren};

    public: //functies uit public kunnen worden gecalld vanuit main()
        Jeft_AI() 
        {  //constructor: wordt automatisch gedaan bij het creëren van het object
            if (!Jeft_AI_texture.loadFromFile("images/Sexy.png"))
            {
                std::cout << "failed to load" << std::endl;
            }

            Jeft_AI_sprite.setTexture(Jeft_AI_texture);

            sf::FloatRect Loc_bounds = Jeft_AI_sprite.getLocalBounds();
            Jeft_AI_sprite.setScale(sf::Vector2f(wanted_width / Loc_bounds.width, wanted_height / Loc_bounds.height));
            
            sf::Vector2f sprite_middle = sf::Vector2f {Loc_bounds.width/2.f,Loc_bounds.height/2.f};
            Jeft_AI_sprite.setOrigin(sprite_middle);
            Jeft_AI_sprite.setPosition(positie);
            Jeft_AI_sprite.setRotation(rotatie); 

            float left; float top;

            sf::FloatRect bounds = Jeft_AI_sprite.getGlobalBounds();
            width = bounds.width;
            height = bounds.height;
            afmetingen = {width, height};
            left = bounds.left - positie.x;
            top = bounds.top - positie.y;

            TL = {left, top}; TR = {left+width, top}; BL = {left,top+height}; BR = {left+width,top+height};
            hitbox.setPointCount(4); hitbox.setFillColor(sf::Color::Red);
            hitbox.setPoint(0, TL); hitbox.setPoint(1, TR); hitbox.setPoint(2, BL); hitbox.setPoint(3, BR);

            for (int i=0; i < hitbox.getPointCount(); i++)
            {
                punten[i] = hitbox.getPoint(i);
            }

            colide_check_range = magV(TL) + 5; //distance to random point, same for all, because square

            D = width;
            
            WL = positie + rotateV({-D * 0.5f, -height * 0.5f}, to_rad(Jeft_AI_sprite.getRotation()));
            WR = positie + rotateV({D * 0.5f, -height * 0.5f}, to_rad(Jeft_AI_sprite.getRotation()));
           
            H = std::atan2(WR.y - WL.y,
                           WR.x - WL.x);
        
        Shape = {hitbox, punten};
        eigenschappen = {positie, rotatie, afmetingen, colide_check_range};
        sensoren = {
                //{sf::Vector2f {sprite_middle.x, sprite_middle.y-height/2.f}, 30.f},
                //{sf::Vector2f {sprite_middle.x, sprite_middle.y-height/2.f}, 70.f},
                {positie, sf::Vector2f {sprite_middle.x, sprite_middle.y-height/2.f}, 90.f}, // moet 110.f zijn
                //{sf::Vector2f {sprite_middle.x, sprite_middle.y-height/2.f}, 150.f},
                //{sf::Vector2f {sprite_middle.x, sprite_middle.y-height/2.f}, 180.f},
        };

        player = {Shape, eigenschappen, sensoren};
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

            positie = Jeft_AI_sprite.getPosition();

            D = width;

            dH = (AL - AR) / D;

            //std::cout << "SL: " << SL << " SR: " << SR << " dH: " << dH << " H: " << H << "\n";

            if (std::abs(dH) < 0.0001f)
            {
                positie += rotateV({0.f, -AL}, H);
            }
            else
            {
                r = AR / dH;

                M = WR + rotateV({r, 0.f}, H);

                ER = M + rotateV(WR - M, dH);
                EL = M + rotateV(WL - M, dH);

                H = std::atan2(ER.y - EL.y,
                               ER.x - EL.x);

                positie = multV(ER + EL, sf::Vector2f{0.5f,0.5f}) + rotateV({0.f, height * 0.5f}, H);
            }

            WL = positie + rotateV({-D * 0.5f, -height * 0.5f}, H);
            WR = positie + rotateV({D * 0.5f, -height * 0.5f}, H);

            Jeft_AI_sprite.setRotation(to_deg(H));
            Jeft_AI_sprite.setPosition(positie);

            hitbox.setPoint(0, rotateV(TL,H)+positie); hitbox.setPoint(1, rotateV(TR,H)+positie); hitbox.setPoint(2, rotateV(BR,H)+positie); hitbox.setPoint(3, rotateV(BL,H)+positie);
            window.draw(hitbox);

            window.draw(maak_stip(WL, 15, true, "WL"));
            window.draw(maak_stip(WR, 15, true, "WR"));

            for (int i=0; i < hitbox.getPointCount(); i++)
            {
                punten[i] = hitbox.getPoint(i);
            }


            Shape = {hitbox, punten};
            eigenschappen = {Jeft_AI_sprite.getPosition(), Jeft_AI_sprite.getRotation(), afmetingen, colide_check_range};

            for (int i=0; i<sensoren.size(); i++)
            {
                sensoren[i].positie = rotateV(sensoren[i].positie_relatief,H+to_rad(sensoren[i].hoek_relatief))+positie;
            }

            player = {Shape, eigenschappen, sensoren};
        }

        bool check_colision(const std::vector <muur>& colidebles)
        {
            for (int i=0; i < colidebles.size(); i++)
            {
                float distance = pythagoras(colidebles[i].eigenschappen.positie, player.eigenschappen.positie);
                if (colidebles[i].eigenschappen.range + player.eigenschappen.range >= distance)
                {
                    if (coliding(colidebles[i], muur {player.vorm, player.eigenschappen}) == true)
                    {
                        return true;
                    }
                }
            }
            return false;
        }

        std::vector <sf::Vector2f> raycast(const std::vector <muur>& muur, sf::RenderWindow& window)
        {
            std::vector <sf::Vector2f> colision_points;
            intersect S_M;
            sf::Vector2f ray_einde;
            float sensor_range = 200;

            for (int i=0; i<sensoren.size(); i++){
                ray_einde = sensoren[i].positie + rotateV(sf::Vector2f {sensor_range,0}, to_rad(sensoren[i].hoek_relatief+player.eigenschappen.rotatie));
                for (int j=0; j<muur.size(); j++){
                    for (int k=0; k<muur[j].vorm.punten.size(); k++){
                        S_M = line_intersect(sensoren[i].positie, ray_einde, muur[j].vorm.punten[k], muur[j].vorm.punten[(k+1)%muur[j].vorm.punten.size()]);
                        if (S_M.coliding) {
                            colision_points.push_back(S_M.point);
                            std::cout << "RAY HIT!: " << S_M.point.x << "   " << S_M.point.y << "\n"; 
                            break;
                        }
                    }
                    if (S_M.coliding) break;
                }
            }
            maak_stip(sensoren[0].positie,5,true);
            for (int i=0; i<colision_points.size(); i++)
            {
                window.draw(maak_stip(colision_points[i],10,true));
            }
            return colision_points;
        }

        void draw_HIM(sf::RenderWindow& window)
        {
            window.draw(Jeft_AI_sprite);
            window.draw(maak_stip(Jeft_AI_sprite.getPosition(), colide_check_range, false));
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

    sf::Vector2f regios = {10.f, 10.f};
    int aantal_muren = regios.x * regios.y;
    sf::Vector2f regio = {screen.x/regios.x, screen.y/regios.y};

    muur spawn_area = maak_vierkant(screen_middle, 0, {100, 100});

    std::vector <muur> muren;
    muren.reserve(aantal_muren);
    std::vector <sf::CircleShape> bounding_stippen;
    bounding_stippen.reserve(aantal_muren);

    for (float i=0; i < regios.x; i++)
    {
        for (float j=0; j<regios.y; j++)
        {
            sf::Vector2f positie = {i*regio.x + random(0, to_int(regio.x)),j*regio.y + random(0, to_int(regio.y))};
            float rotatie =  to_rad(random(0,0));
            sf::Vector2f afmeting = {random(10, to_int(regio.x *0.5)),random(10, to_int(regio.y *0.5))};

            muur muurtje = maak_vierkant(positie, rotatie, afmeting);

            if (!coliding(spawn_area, muurtje)) {
                muren.push_back(muurtje);
                bounding_stippen.push_back(maak_stip(muurtje.eigenschappen.positie, muurtje.eigenschappen.range, false));
            }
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
        
        for (int i=0; i < muren.size(); i++){
            raampje.draw(muren[i].vorm.Shape);
            if (debug) raampje.draw(bounding_stippen[i]);
        }
 
        Jeft_AI_obj.move(raampje);
    
        Jeft_AI_obj.check_colision(muren);
        Jeft_AI_obj.raycast(muren, raampje);
        Jeft_AI_obj.draw_HIM(raampje);
        raampje.display();
    };
}