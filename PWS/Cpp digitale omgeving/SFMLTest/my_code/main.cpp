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
#include <fstream>
#include <optional>
#include <pybind11/embed.h>
#include <pybind11/stl.h>

namespace py = pybind11;

sf::Clock klok;
float dt;
float pi = 3.14159265359;
sf::Vector2f screen = {2560.f/1.f, 1440.f/1.f};
sf::Mouse muis;
bool L_being_pressed=false;
bool R_being_pressed=false;
bool Z_pressed;
bool keys=true;
bool lijn=true;
bool convex=false;
bool random_squares=false;
bool debug=false;
bool AI=true;
bool drawing=true;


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

sf::Vector2f Vfloat(sf::Vector2i V)
{
    return {static_cast<float>(V.x), static_cast<float>(V.y)};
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

sf::Vector2f normalV(const sf::Vector2f& axis)
{
    return {-axis.y, axis.x};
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
    
    std::vector <sf::Vector2f> normV;

    for (int i=0; i < axis.size(); i++)
    {
        normV.push_back(normalV(axis[i]));
    }

    return normV;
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
    if (std::abs(d) < 0.0001f) {
    return {false, {0.f, 0.f}};
}
    float u = ((V3.x - V1.x) * r.y - (V3.y - V1.y) * r.x) / d;
    float t = ((V3.x - V1.x) * s.y - (V3.y - V1.y) * s.x) / d;
    return {(0<=u && u<=1 && 0<=t && t<=1), V1+t*r};
}

float random(int min, int max)
{  
    return to_float(rand() % (max - min + 1) + min);
}

sf::Vector2f get_circumcenter(sf::Vector2f A, sf::Vector2f B, sf::Vector2f C)
{
    sf::Vector2f side1 = B-A;
    sf::Vector2f side2 = C-A;
    
    sf::Vector2f mid1 = multV(A+B, {0.5,0.5});
    sf::Vector2f mid2 = multV(A+C, {0.5,0.5});

    sf::Vector2f normal1 = normalV(side1);
    sf::Vector2f normal2 = normalV(side2);

    return line_intersect(mid1, mid1+normal1, mid2, mid2+normal2).point; //may error if side B-A is verry small, but thats a problem for later
}

static void min_bound_impl(sf::CircleShape& circ, const sf::Vector2f* begin, const sf::Vector2f* end, const sf::Vector2f* pin1=nullptr, const sf::Vector2f* pin2=nullptr)
{
    auto current = begin;
    float r;
    if (pin1 && pin2) {
        r = pythagoras(*pin1, *pin2)/2.f;
        circ.setRadius(r); circ.setOrigin(r, r); circ.setPosition(multV(*pin1+*pin2, {0.5,0.5}));
    }
    else if (pin1){
        r = pythagoras(*pin1, *(current+1))/2.f;
        circ.setRadius(r); circ.setOrigin(r, r); circ.setPosition(multV(*pin1+*(current+1), {0.5,0.5}));
    }
    else {
        r = pythagoras(*current, *(current+1))/2.f;
        circ.setRadius(r); circ.setOrigin(r, r); circ.setPosition(multV(*current+*(current+1), {0.5,0.5}));
        current += 2;
    }

    while (current != end){
        if (pythagoras(circ.getPosition(), *current) > circ.getRadius()){
            if (pin1 && pin2){
                r = pythagoras(get_circumcenter(*pin1, *pin2, *current), *current);
                circ.setRadius(r); circ.setOrigin(r, r); circ.setPosition(multV(*pin1+*pin2+*current, {1.f/3.f,1.f/3.f}));
            }
            else if (pin1){
                min_bound_impl(circ, begin, current, pin1, current);
            }
            else{
                min_bound_impl(circ, begin, current, current);
            }
        }
        current++;
    }
}

sf::CircleShape smallest_bounding_circle(std::vector <sf::Vector2f> punten)
{
    if (punten.size() < 2) throw "to little points";

    sf::CircleShape circle;
    min_bound_impl(circle, punten.data(), punten.data() + punten.size()); //hij past circle direct aan, omdat ik een reference meestuur met &
    return circle;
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

vorm maak_lijn(sf::Vector2f begin, sf::Vector2f eind, sf::Color color=sf::Color::White)
{
    float thickness = 5.f;
    vorm lijn;
    lijn.Shape.setPointCount(4); lijn.Shape.setFillColor(color);
    lijn.Shape.setPoint(0, {begin.x, begin.y}); 
    lijn.Shape.setPoint(1, {eind.x, eind.y}); 
    lijn.Shape.setPoint(2, eind + multV({thickness, thickness},unitV(normalV(eind - begin))));
    lijn.Shape.setPoint(3, begin + multV({thickness, thickness},unitV(normalV(eind - begin)))); 

    for (int i=0; i<lijn.Shape.getPointCount(); i++){
        lijn.punten.push_back(lijn.Shape.getPoint(i));
    }

    return lijn;
}

muur maak_convex(const std::vector <sf::Vector2f>& punten, const std::string& naam="muur")
{
        muur convex;
        convex.vorm.Shape.setPointCount(punten.size());
        
        for (int i=0; i < punten.size(); i++){
            convex.vorm.Shape.setPoint(i, punten[i]);
            convex.vorm.punten.push_back(punten[i]);
        }

        sf::CircleShape bounding_circle = smallest_bounding_circle(punten);

        convex.eigenschappen.afmetingen = {NULL,NULL};
        convex.eigenschappen.positie = bounding_circle.getPosition();
        convex.eigenschappen.range = bounding_circle.getRadius();
        convex.eigenschappen.rotatie = NULL;

        return convex;
}

bool save_shapes(const std::vector <muur>& muren,const std::string& bestandnaam)
{
    std::ofstream bestand(bestandnaam);

    if (!bestand.is_open())
        return false;

    bestand << muren.size() << "\n";

    for (muur muur : muren)
    {
        bestand << muur.vorm.punten.size() << "\n";

        for (sf::Vector2f punt : muur.vorm.punten)
        {
            bestand << punt.x << " " << punt.y << "\n";
        }
    }
    return bestand.good();
}

bool load_shapes(std::vector <muur>& muren,const std::string& bestandnaam)
{
    std::ifstream bestand(bestandnaam);

    if (!bestand.is_open()) return false;

    std::size_t aantal_vormen;

    if (!(bestand >> aantal_vormen))
        return false;

    std::vector <muur> geladen_vormen;
    geladen_vormen.reserve(aantal_vormen);

    for (std::size_t i=0; i<aantal_vormen; i++){
        
        std::size_t aantal_punten;

        if (!(bestand >> aantal_punten) || aantal_punten < 3)   return false;

        std::vector<sf::Vector2f> punten;
        punten.reserve(aantal_punten);

        for (std::size_t j = 0; j < aantal_punten; j++)
        {
            float x, y;

            if (!(bestand >> x >> y))   return false;

            punten.push_back({x, y});
        }

        geladen_vormen.push_back(maak_convex(punten));
    }
    muren.swap(geladen_vormen);
    return true;
}

void draw_shapes(std::vector <muur>& muren, std::vector <sf::Vector2f>& punten, std::vector <sf::CircleShape>& huidige_punten, std::vector <vorm>& lijnen, vorm& last_first, sf::RenderWindow& window)
{
    if (muis.isButtonPressed(sf::Mouse::Button::Left) && !L_being_pressed && drawing){
        L_being_pressed=true;
        punten.push_back(Vfloat(muis.getPosition(window)));
        huidige_punten.push_back(maak_stip(Vfloat(muis.getPosition(window)), 10, true));
        if (convex){
            if (punten.size()>1) {
                lijnen.push_back(maak_lijn(punten[punten.size()-2], punten.back()));
                last_first = maak_lijn(punten[0], punten.back());
            }
        }
        if (lijn){
            if (punten.size()==2){
                muren.push_back(maak_convex(maak_lijn(punten[0], punten[1]).punten));
                punten.erase(punten.begin());
                huidige_punten.erase(huidige_punten.begin());
            }
        }
    }
    else if (!muis.isButtonPressed(sf::Mouse::Button::Left) && L_being_pressed) L_being_pressed=false;

    for (int i=0; i<huidige_punten.size(); i++){
        window.draw(huidige_punten[i]);
    }
    for (int i=0; i<lijnen.size(); i++){
        window.draw(lijnen[i].Shape);
    }
    
    window.draw(last_first.Shape);

    if (muis.isButtonPressed(sf::Mouse::Button::Right) && !R_being_pressed && drawing){
        R_being_pressed=true;
        if (convex){
            if (punten.size()>2){
                muur convex = maak_convex(punten);
                muren.push_back(convex);
                punten = {};
                huidige_punten = {};
                lijnen = {};
            }
            else{
                punten = {};
                huidige_punten = {};
                lijnen = {};
            }
        }
        if (lijn){
            punten = {};
            huidige_punten = {};
            lijnen = {};
        }
    }
    else if (!muis.isButtonPressed(sf::Mouse::Button::Right) && R_being_pressed) R_being_pressed=false;

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::C)){
        if (punten.size()==0) {convex = true; lijn = false;}
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::X)){
        if (punten.size()==0) {convex = false; lijn = true;}
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Z) && !Z_pressed && keys){
        Z_pressed=true;
        if (lijn){
            if (!muren.empty()) {muren.pop_back(); 
                if (!punten.empty()) punten.pop_back(); 
                if (!muren.empty()) punten.push_back(muren.back().vorm.punten[1]); 
                if (!huidige_punten.empty()) huidige_punten.pop_back();}
        }
        if (convex){
            if (!lijnen.empty()) {lijnen.pop_back(); punten.pop_back(); huidige_punten.pop_back();
                last_first = maak_lijn(punten[0], punten.back());
            }
            else if (!muren.empty()) {muren.pop_back();}
        }

    }
    if (!sf::Keyboard::isKeyPressed(sf::Keyboard::Z)) Z_pressed=false;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::S) && keys){
        save_shapes(muren, "vormen");
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::L) && keys){
        load_shapes(muren, "vormen");
    }
}

sf::Vector2f screen_middle = multV(screen, sf::Vector2f{0.5f, 0.5f});

muur spawn_area1 = maak_vierkant(screen_middle, 0, {100, 100});
muur spawn_area2 = maak_vierkant({200,screen_middle.y}, 0, {100, 100});
muur spawn_area3 = maak_vierkant({screen.x-200, screen_middle.y}, 0, {100, 100});
std::vector <muur> my_spawn = {spawn_area1, spawn_area2, spawn_area3};
class Jeft_Agent
{
    private:
        py::object Agent;
    
    public:
        Jeft_Agent()
        {
            py::object AgentClass = py::module_::import("SAC_Network").attr("Agent");

            Agent = AgentClass(
                py::arg("input_dims") = std::vector<int>{8},
                py::arg("n_actions") = 2
            );
        }

        std::vector <float> choose_action(const std::vector <float>& observation)
        {
            std::vector <float> acties = Agent.attr("choose_action")(observation).cast<std::vector<float>>();
            //std::cout << acties[0] << "  " << acties[1] << "\n";
            return acties;
        }

        void remember(const std::vector <float>& state, const std::vector <float>& action, float reward, const std::vector <float>& new_state, bool done)
        {
            Agent.attr("remember")(state, action, reward, new_state, done);
        }

        void update_network_parameters()
        {
            Agent.attr("update_network_parameters")();
        }

        void save_models()
        {
            Agent.attr("save_model")();
        }
        
        void special_save()
        {
            Agent.attr("save_model")(
                py::arg ("chkpt_dir") = "special_checkpoints"
            );
        }

        void load_models()
        {
            Agent.attr("load_models")();
        }

        void learn()
        {
            Agent.attr("learn")();
        }

};
class Jeft_AI
{
    private: //private is van het object zelf en die kan je alleen aanpassen met functies uit public
        sf::Texture Jeft_AI_texture; sf::Sprite Jeft_AI_sprite;
        muur spawn = my_spawn[to_int(random(0,10))%3];
        sf::Vector2f positie = screen_middle; float rotatie=0.f;
        const float wanted_width = 15.f; float width;
        const float wanted_height = 30.f; float height;
        sf::Vector2f afmetingen {width, height};
        sf::Vector2f TL, TR, BL, BR;
        sf::ConvexShape hitbox; float colide_check_range;
        std::vector <sf::Vector2f> punten = {TL, TR, BL, BR};
        sf::Vector2f WL; sf::Vector2f WR;
        float SL=0; float SR=0; float speed=100;
        float D; float r; float H; float dH; sf::Vector2f M;
        sf::Vector2f ER; sf::Vector2f EL;
        vorm Shape {hitbox, punten};
        properties eigenschappen {positie, rotatie, afmetingen, colide_check_range};
        std::vector <sensor> sensoren;
        speler player {Shape, eigenschappen, sensoren};
        std::vector <float> state;
        bool terminated=false; float reward=0.f; std::vector <sf::Vector2f> pos_his; int ago=0; int ago_amount=20;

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

            float left; float top;

            sf::FloatRect bounds = Jeft_AI_sprite.getGlobalBounds();
            width = bounds.width;
            height = bounds.height;
            afmetingen = {width, height};
            left = bounds.left;
            top = bounds.top;

            TL = {left, top}; TR = {left+width, top}; BL = {left,top+height}; BR = {left+width,top+height};
            hitbox.setPointCount(4); hitbox.setFillColor(sf::Color::Red);
            hitbox.setPoint(0, TL); hitbox.setPoint(1, TR); hitbox.setPoint(2, BR); hitbox.setPoint(3, BL);

            for (int i=0; i < hitbox.getPointCount(); i++)
            {
                punten[i] = hitbox.getPoint(i);
            }

            int spawn_range_x = (to_int(spawn.eigenschappen.afmetingen.x) - height) /2;
            int spawn_range_y = (to_int(spawn.eigenschappen.afmetingen.y) - height) /2;

            positie = spawn.eigenschappen.positie + sf::Vector2f{random(-spawn_range_x, spawn_range_x), random(-spawn_range_y, spawn_range_y)};
            rotatie = random(-45+dt, 45+dt);

            Jeft_AI_sprite.setPosition(positie);
            Jeft_AI_sprite.setRotation(rotatie);

            colide_check_range = magV(TL) + 5; //distance to random point, same for all, because square

            D = width;
            
            WL = positie + rotateV({-D * 0.5f, -height * 0.5f}, to_rad(Jeft_AI_sprite.getRotation()));
            WR = positie + rotateV({D * 0.5f, -height * 0.5f}, to_rad(Jeft_AI_sprite.getRotation()));
           
            H = std::atan2(WR.y - WL.y,
                           WR.x - WL.x);
        
        Shape = {hitbox, punten};
        eigenschappen = {positie, rotatie, afmetingen, colide_check_range};
        sensoren = {
                {positie + rotateV(sf::Vector2f {0.f, -height / 2.f},rotatie), rotateV(sf::Vector2f {0.f, -height / 2.f},rotatie), -80.f},
                {positie + rotateV(sf::Vector2f {0.f, -height / 2.f},rotatie), rotateV(sf::Vector2f {0.f, -height / 2.f},rotatie), -25.f},
                {positie + rotateV(sf::Vector2f {0.f, -height / 2.f},rotatie), rotateV(sf::Vector2f {0.f, -height / 2.f},rotatie), 0.f},
                {positie + rotateV(sf::Vector2f {0.f, -height / 2.f},rotatie), rotateV(sf::Vector2f {0.f, -height / 2.f},rotatie), 25.f},
                {positie + rotateV(sf::Vector2f {0.f, -height / 2.f},rotatie), rotateV(sf::Vector2f {0.f, -height / 2.f},rotatie), 80.f},
                {positie + rotateV(sf::Vector2f {0.f, -height / 2.f},rotatie), rotateV(sf::Vector2f {0.f, -height / 2.f},rotatie), 180.f}
        };

        /*
        float sensoren_wanted = 40.f;
        for (int i=0; i<sensoren_wanted; i++){
            sensoren.push_back({positie + rotateV(sf::Vector2f {0.f, 0.f},rotatie), rotateV(sf::Vector2f {0.f, 0.f},rotatie), 360.f/sensoren_wanted*i});
        }
        */

        player = {Shape, eigenschappen, sensoren};
        }

        float move(const std::vector <float> actie, sf::RenderWindow& window) //voor vrijving kan ik de rotatie van de auto vergelijken met dH en daarmee SR of SL verminderen
        {
            if (!AI){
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
                if (sf::Keyboard::isKeyPressed(sf::Keyboard::H))
                {SR = 0; SL = 0;}        

                SL *= speed * dt;
                SR *= speed * dt;
            }
            else{
                SL = actie[0]*speed*dt; SR = SL + actie[1]*0.2*speed*dt;
            }

            positie = Jeft_AI_sprite.getPosition();
            H = to_rad(Jeft_AI_sprite.getRotation());

            D = width;

            dH = (SL - SR) / D;

            if (std::abs(dH) < 0.0001f)
            {
                positie += rotateV({0.f, -SL}, H);
            }
            else
            {
                r = SR / dH;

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
            
            if (debug){
                window.draw(hitbox);
                window.draw(maak_stip(WL, 15, true, "WL"));
                window.draw(maak_stip(WR, 15, true, "WR"));
            }

            for (int i=0; i < hitbox.getPointCount(); i++)
            {
                punten[i] = hitbox.getPoint(i);
            }


            Shape = {hitbox, punten};
            eigenschappen = {Jeft_AI_sprite.getPosition(), Jeft_AI_sprite.getRotation(), afmetingen, colide_check_range};

            for (int i=0; i<sensoren.size(); i++)
            {
                sensoren[i].positie = rotateV(sensoren[i].positie_relatief,H)+positie;
            }

            player = {Shape, eigenschappen, sensoren};


            if (pos_his.size() != ago_amount){
                for (int i=0; i<ago_amount; i++){
                    pos_his.push_back(positie);
                }
            }

            reward += (pythagoras(pos_his[ago], positie)/(speed*dt)/ago_amount)*3.5f;
            pos_his[ago] = positie;
            ago++;
            ago %= ago_amount;

            if (SR<0.75*speed*dt || SL<0.75*speed*dt) reward -= 1.5f;
            if (SR<0 || SL<0) reward -= 4.f;
            if (SR+0.01*speed*dt>SL && SR-0.01*speed*dt<SL) reward += 1.0f;

            return reward;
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
                        terminated=true;
                        reward -= 6.f;
                        return true;
                    }
                }
            }
            terminated=false;
            return false;
        }

        std::vector <float> raycast(const std::vector <muur>& muur, sf::RenderWindow& window)
        {
            std::vector <sf::Vector2f> colision_points;
            std::vector <float> state;
            intersect S_M;
            sf::Vector2f ray_einde;
            float sensor_range = 1000.f;
            float shortest_shortest_D=sensor_range;

            for (int i=0; i<sensoren.size(); i++){
                ray_einde = sensoren[i].positie + rotateV(sf::Vector2f {0.f, -sensor_range}, to_rad(sensoren[i].hoek_relatief+player.eigenschappen.rotatie));
                sf::Vector2f shortest_D=ray_einde;
                float D=sensor_range;
                for (int j=0; j<muur.size(); j++){
                    for (int k=0; k<muur[j].vorm.punten.size(); k++){
                        S_M = line_intersect(sensoren[i].positie, ray_einde, muur[j].vorm.punten[k], muur[j].vorm.punten[(k+1)%muur[j].vorm.punten.size()]);
                        if (S_M.coliding) {
                            float new_D = pythagoras(S_M.point, sensoren[i].positie);
                            if(new_D < D) {shortest_D = S_M.point; D = new_D;}
                        }
                    }
                }
                colision_points.push_back(shortest_D);
                state.push_back(D);
                if (D < shortest_shortest_D) shortest_shortest_D=D;
            }
            if (debug) for (int i=0; i<colision_points.size(); i++){
                    window.draw(maak_stip(colision_points[i],10,true));
                    window.draw(maak_lijn(sensoren[i].positie, colision_points[i], sf::Color::Red).Shape);
            }

            reward += std::min(shortest_shortest_D/sensor_range*2.f, 1.5f);

            return state;
        }

        std::vector <float> get_state(const std::vector<muur> &muur, sf::RenderWindow &window)
        {
            std::vector <float> sensoren = raycast(muur, window);
            std::vector <float> wiel_snelheden = {SR, SL};
            
            std::vector <float> state;
            state.insert(state.end(), sensoren.begin(), sensoren.end());
            state.insert(state.end(), wiel_snelheden.begin(), wiel_snelheden.end());

            return state;
        }

        void reset(sf::RenderWindow& window)
        {
            int spawn_range_x = (to_int(spawn.eigenschappen.afmetingen.x) - height) /2.f;
            int spawn_range_y = (to_int(spawn.eigenschappen.afmetingen.y) - height) /2.f;

            positie = spawn.eigenschappen.positie + sf::Vector2f{random(-spawn_range_x, spawn_range_x), random(-spawn_range_y, spawn_range_y)};
            rotatie = random(0, 360);

            Jeft_AI_sprite.setPosition(positie);
            Jeft_AI_sprite.setRotation(rotatie);

            move({0.f,0.f}, window);
            reward=0;
            terminated=false;
        }

        bool termiated()
        {
            return terminated;
        }

        void draw_HIM(sf::RenderWindow& window)
        {
            window.draw(Jeft_AI_sprite);
            if (debug) window.draw(maak_stip(Jeft_AI_sprite.getPosition(), colide_check_range, false));
            reward=0.f;
        }
};

int main()
{
    py::scoped_interpreter guard{};
    py::module_ sys = py::module_::import("sys");
    sys.attr("path").attr("insert")(0, "../../DRL_python/SAC_LIB/src/SAC_necesities");
    py::module_ SAC = py::module_::import("SAC_Network");
    
    srand(static_cast<unsigned int>(time(nullptr)));
    sf::Event event;
    sf::RenderWindow raampje(
        sf::VideoMode(screen.x, screen.y),
        "raampje"
    );
    
int jefts_wanted = 100;

std::vector<Jeft_AI> Jeefts;
Jeefts.reserve(jefts_wanted);

for (int i=0; i < jefts_wanted; i++){
    Jeefts.emplace_back();
}

    Jeft_Agent Jeft_brain;
    float tijd=0.f;
    float iteratie=0.f;

    sf::Vector2f regios = {10.f, 10.f};
    int aantal_muren = regios.x * regios.y;
    sf::Vector2f regio = {screen.x/regios.x, screen.y/regios.y};

    std::vector <sf::Vector2f> points;
    std::vector <sf::CircleShape> huidige_points;
    std::vector <vorm> lijnen;
    vorm last_first;

    
    std::vector <muur> muren;
    muren.reserve(aantal_muren);
    std::vector <sf::CircleShape> bounding_stippen;
    bounding_stippen.reserve(aantal_muren);

    if (random_squares){
        for (float i=0; i < regios.x; i++)
        {
            for (float j=0; j<regios.y; j++)
            {
                sf::Vector2f positie = {i*regio.x + random(0, to_int(regio.x)),j*regio.y + random(0, to_int(regio.y))};
                float rotatie =  to_rad(random(0,0));
                sf::Vector2f afmeting = {random(10, to_int(regio.x *0.5)),random(10, to_int(regio.y *0.5))};

                muur muurtje = maak_vierkant(positie, rotatie, afmeting);

                for (muur spawn : my_spawn){ 
                    if (!coliding(spawn, muurtje)){
                        muren.push_back(muurtje);
                        bounding_stippen.push_back(maak_stip(muurtje.eigenschappen.positie, muurtje.eigenschappen.range, false));
                    }
                }
            }
        }
    }

    muren.push_back(maak_vierkant({0.f,-screen_middle.y}, 0.f, {-10.f, screen.y}));    //links
    muren.push_back(maak_vierkant({screen_middle.x,0.f}, 0.f, {screen.x, -10.f}));     //boven
    muren.push_back(maak_vierkant({screen.x,-screen_middle.y}, 0.f, {10.f, screen.y}));     //rechts
    muren.push_back(maak_vierkant({screen_middle.x,screen.y}, 0.f, {screen.x, 10.f}));      //onder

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
        }

        if (debug){
            for (int i=0; i < bounding_stippen.size(); i++){
                raampje.draw(bounding_stippen[i]);
            }
        }
 
        std::vector<float> state;
        std::vector<float> actie;
        float reward;
        std::vector<float> new_state;
        bool terminated;
        bool all_terminated=true;

        if (AI) for (Jeft_AI& Jeeft : Jeefts){
            if (!Jeeft.termiated()){
                state = Jeeft.get_state(muren, raampje);
                actie = Jeft_brain.choose_action(state);
                reward = Jeeft.move(actie, raampje);
                new_state = Jeeft.get_state(muren, raampje);
                terminated = Jeeft.check_colision(muren);
                Jeeft.draw_HIM(raampje);
                Jeft_brain.remember(state, actie, reward, new_state, terminated);
                all_terminated=false;
            }
        }
        Jeft_brain.learn();

        tijd += dt;
        if (tijd>120.f || all_terminated){
            tijd=0;
            iteratie+=1;
            if (iteratie > 3) Jeft_brain.save_models();
            if (AI) for (Jeft_AI& Jeeft : Jeefts){
                Jeeft.reset(raampje);
            }

        }

        if (sf::Keyboard::isKeyPressed(sf::Keyboard::F10)) keys=false;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::F8)) keys=true;

        if (keys == true){
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::D)) drawing=true;
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::E)) drawing=false;

            if (sf::Keyboard::isKeyPressed(sf::Keyboard::G)){
                Jeft_brain.save_models();
            }
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::H)){
                Jeft_brain.load_models();
            }
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::R)){
                if (AI) for (Jeft_AI& Jeeft : Jeefts){
                    Jeeft.reset(raampje);
                    iteratie+=1;
                }
            }
        }

        draw_shapes(muren, points, huidige_points, lijnen, last_first, raampje);

        raampje.display();
    };
}