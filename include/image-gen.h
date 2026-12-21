#pragma once

#include "shape-mutations.h"
#include <SFML/Graphics.hpp>
#include <SFML/System/Vector2.hpp>
#include <random>
#include <string>
#include <utility>
#include <stdint.h>
#include <vector>

class ImageGen {
public:
    ImageGen(const sf::Image& image, const std::string& shapeType);
    void loop();
    
private:
    std::string shapeType;

    sf::RenderWindow window;
    sf::Vector2u windowResolution;

    sf::Image sourceImage;
    sf::Vector2u sourceImageSize;

    std::mt19937 rng;

    std::string colorToString(const sf::Color color) const;
    size_t calculateColorError(const sf::Image& image, const std::pair<sf::Vector2u, sf::Vector2u>& coords) const;
    std::pair<sf::Vector2u, sf::Vector2u> mutateCanvas(sf::RenderTexture& canvas);
    sf::CircleShape createRandomCircle();
    sf::RectangleShape createRandomRect();
    sf::Color randomColor();
    void save(const sf::Image& image) const;

    std::vector<uint8_t> canvasPixels;
    sf::Texture displayTexture;
    sf::Sprite displaySprite;

    // ssize_t evaluateRectDelta(const RectMutation& m);
    // ssize_t evaluateCircleDelta(const CircleMutation& m);
    ssize_t evaluateDelta(const Mutation& m);
};