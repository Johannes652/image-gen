#pragma once

#include "shape-mutations.h"
#include <SFML/Graphics.hpp>
#include <SFML/System/Vector2.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <random>
#include <string>
#include <vector>
#include <thread>
#include <mutex> 
#include <atomic>

class ImageGen {
public:
    ImageGen(const sf::Image& image, const std::string& shapeType);
    void loop();
    
private:
    sf::RenderWindow window;
    sf::Vector2u windowResolution;

    const sf::Image sourceImage;
    const sf::Vector2u sourceImageSize;

    std::vector<uint8_t> canvasPixels;
    sf::Texture displayTexture;
    sf::Sprite displaySprite;

    void mutateCanvas(const Mutation& m);
    int64_t evaluateDelta(const Mutation& m) const;
    Mutation randomCircle(std::mt19937& gen) const;
    Mutation randomRect(std::mt19937& gen) const;
    sf::Color randomColor(std::mt19937& gen) const;
    void save(const sf::Image& image) const;

    template <typename Func>
    void forEachSpan(const Mutation& m, Func&& fn) const;

    using MutationGenerator = Mutation (ImageGen::*)(std::mt19937&) const;
    MutationGenerator generateMutation;

    std::vector<uint8_t> displayPixels;
    std::mutex displayMtx;
    bool frameDirty {false};
    std::atomic<bool> running{true};
    std::vector<std::thread> workers;
    std::vector<Candidate> candidates;
};

template <typename Func>
void ImageGen::forEachSpan(const Mutation& m, Func&& fn) const {
    const int imgW = static_cast<int>(sourceImageSize.x);
    const int imgH = static_cast<int>(sourceImageSize.y);

    std::visit(overloaded{
        [&](const RectShape& s) {
            const int x0 = std::clamp(s.x, 0, imgW);
            const int x1 = std::clamp(s.x + s.width, 0, imgW);
            const int y0 = std::clamp(s.y, 0, imgH);
            const int y1 = std::clamp(s.y + s.height, 0, imgH);
            if (x0 >= x1) return;
            for (int y = y0; y < y1; ++y) {
                fn(y, x0, x1);
            }
        },
        [&](const CircleShape& s) {
            const int rSq = s.radius * s.radius;
            const int y0 = std::clamp(s.cy - s.radius, 0, imgH);
            const int y1 = std::clamp(s.cy + s.radius + 1, 0, imgH);
            for (int y = y0; y < y1; ++y) {
                const int dy = y - s.cy;
                const int halfW = static_cast<int>(std::sqrt(rSq - dy * dy));
                const int x0 = std::clamp(s.cx - halfW, 0, imgW);
                const int x1 = std::clamp(s.cx + halfW + 1, 0, imgW);
                if (x0 < x1) fn(y, x0, x1);
            }
        }
    }, m.shape);
}