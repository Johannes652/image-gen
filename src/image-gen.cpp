#include "image-gen.h"
#include "icon-data.h"
#include <optional>
#include <iostream>
#include <filesystem>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <algorithm>
#include <unordered_map>
#include <string_view>

#define FRAMERATE 0

ImageGen::ImageGen(const sf::Image& image, const std::string& shapeType) :
    windowResolution(image.getSize()),
    sourceImage(image),
    sourceImageSize(image.getSize()),
    displayTexture(windowResolution),
    displaySprite(displayTexture)
{
    window.create(sf::VideoMode(windowResolution), "Image Gen", sf::Style::Titlebar | sf::Style::Close);
    window.setFramerateLimit(FRAMERATE);
    sf::Image icon;
    if (icon.loadFromMemory(image_gen_png, image_gen_png_len)) {
        window.setIcon(icon.getSize(), icon.getPixelsPtr());
    }

    // Initialize canvasPixels with opaque black pixels
    canvasPixels.resize(windowResolution.x * windowResolution.y * 4);
    for (size_t i = 3; i < canvasPixels.size(); i+=4) {
        canvasPixels[i] = 255;
    }

    static const std::unordered_map<std::string_view, MutationGenerator> generators = {
        {"rect",      &ImageGen::randomRect},
        {"rectangle", &ImageGen::randomRect},
        {"circle",    &ImageGen::randomCircle},
    };
    auto it = generators.find(shapeType);
    generateMutation = (it != generators.end()) ? it->second : &ImageGen::randomCircle; // default to circles
}

void ImageGen::loop() {
    std::mt19937 gen(std::random_device{}());

    while (window.isOpen()) {
        
        while(const std::optional event = window.pollEvent()) {
            
            if (event->is<sf::Event::Closed>()) {
                window.close();
                return;
            }
            else if (const auto* keyEvent = event->getIf<sf::Event::KeyPressed>()) {
                if (keyEvent->code == sf::Keyboard::Key::C && keyEvent->control) {
                    std::cout << "Ctrl+C detected. Saving image...\n";
                    sf::Image finalImage {windowResolution, canvasPixels.data()};

                    save(finalImage);

                    window.close();
                    return;
                }
            }
        }

        // Attempt a mutation
        Mutation m = (this->*generateMutation)(gen);
        if (evaluateDelta(m) < 0) {
            mutateCanvas(m);
            displayTexture.update(canvasPixels.data());
        }

        // Draw to window
        window.clear();
        window.draw(displaySprite);
        window.display();
    }
}

void ImageGen::mutateCanvas(const Mutation& m) {
    const int alpha = m.color.a;
    const int invAlpha = 255 - alpha;
    const int rAlpha = m.color.r * alpha;
    const int gAlpha = m.color.g * alpha;
    const int bAlpha = m.color.b * alpha;

    uint8_t* cur = canvasPixels.data();
    const int width = static_cast<int>(sourceImageSize.x);

    forEachSpan(m, [&](int y, int x0, int x1) {
        size_t idx = static_cast<size_t>(y * width + x0) * 4;
        for (int x = x0; x < x1; ++x, idx += 4) {
            cur[idx]     = static_cast<uint8_t>((rAlpha + cur[idx]     * invAlpha) / 255);
            cur[idx + 1] = static_cast<uint8_t>((gAlpha + cur[idx + 1] * invAlpha) / 255);
            cur[idx + 2] = static_cast<uint8_t>((bAlpha + cur[idx + 2] * invAlpha) / 255);
        }
    });
}

Mutation ImageGen::randomCircle(std::mt19937& gen) {
    // SIZE: 1 <= radius <= min(windowSize) / 4
    static int maxRadius = std::max(1, static_cast<int>(std::min(windowResolution.x, windowResolution.y) / 4));
    const int radius = std::uniform_int_distribution<int>{1, maxRadius}(gen);

    // POSITION: -2*radius <= pos <= windowSize + 2*radius
    const int minPos = -radius;
    const int maxXPos = static_cast<int>(windowResolution.x) + radius;
    const int maxYPos = static_cast<int>(windowResolution.y) + radius;
    const int xpos = std::uniform_int_distribution<int>{minPos, maxXPos}(gen);
    const int ypos = std::uniform_int_distribution<int>{minPos, maxYPos}(gen);

    return { CircleShape{xpos, ypos, radius}, randomColor(gen) };
}

Mutation ImageGen::randomRect(std::mt19937& gen) {
    // SIZE: 1 <= xsize <= windowx / 4, 1 <= ysize <= windowy / 4
    static int maxXSize = std::max(1, static_cast<int>(windowResolution.x / 4));
    static int maxYSize = std::max(1, static_cast<int>(windowResolution.y / 4));
    const int xsize = std::uniform_int_distribution<int>{1, maxXSize}(gen);
    const int ysize = std::uniform_int_distribution<int>{1, maxYSize}(gen);

    // POSITION: -size <= pos <= windowSize
    static int maxXPos = static_cast<int>(windowResolution.x);
    static int maxYPos = static_cast<int>(windowResolution.y);
    const int xpos = std::uniform_int_distribution<int>{-xsize, maxXPos}(gen);
    const int ypos = std::uniform_int_distribution<int>{-ysize, maxYPos}(gen);

    return { RectShape{xpos, ypos, xsize, ysize}, randomColor(gen) };
}

sf::Color ImageGen::randomColor(std::mt19937& gen) {
    std::uniform_int_distribution<int> colorDistrib(0, 255);
    return {
        static_cast<uint8_t>(colorDistrib(gen)),
        static_cast<uint8_t>(colorDistrib(gen)),
        static_cast<uint8_t>(colorDistrib(gen)),
        static_cast<uint8_t>(colorDistrib(gen))
    };
}

void ImageGen::save(const sf::Image& image) const {
    namespace fs = std::filesystem;

    // Define the output directory relative to where the executable is run
    fs::path outputDir = "outputs";

    // Create the directory if it doesn't exist
    if (!fs::exists(outputDir)) {
        fs::create_directory(outputDir);
    }

    // Generate a timestamp string (e.g., "20260516_214002")
    auto now = std::chrono::system_clock::now();
    std::time_t time = std::chrono::system_clock::to_time_t(now);
    
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time), "%Y%m%d_%H%M%S");
    
    // Construct the final file path
    std::string filename = "evolution_" + ss.str() + ".png";
    fs::path filePath = outputDir / filename;

    // Save the image
    if (image.saveToFile(filePath.string())) {
        std::cout << "Successfully saved image to: " << filePath.string() << "\n";
    } else {
        std::cerr << "Failed to save image.\n";
    }
}

ssize_t ImageGen::evaluateDelta(const Mutation& m) {
    const int alpha = m.color.a;
    const int invAlpha = 255-alpha;
    const int rAlpha = m.color.r * alpha;
    const int gAlpha = m.color.g * alpha;
    const int bAlpha = m.color.b * alpha;

    const uint8_t *src = sourceImage.getPixelsPtr();
    const uint8_t *cur = canvasPixels.data();
    const int width = static_cast<int>(sourceImageSize.x);

    ssize_t delta = 0;

    forEachSpan(m, [&](int y, int x0, int x1) {
        size_t idx = static_cast<size_t>(y * width + x0) * 4;
        for (int x = x0; x < x1; ++x, idx+=4) {
            const int curR = cur[idx], curG = cur[idx+1], curB = cur[idx+2];
            const int srcR = src[idx], srcG = src[idx+1], srcB = src[idx+2];

            const int newR = (rAlpha + curR * invAlpha) / 255;
            const int newG = (gAlpha + curG * invAlpha) / 255;
            const int newB = (bAlpha + curB * invAlpha) / 255;
    
            const int oldDiff = std::abs(srcR - curR) + std::abs(srcG - curG) + std::abs(srcB - curB);
            const int newDiff = std::abs(srcR - newR) + std::abs(srcG - newG) + std::abs(srcB - newB);
            delta += (newDiff - oldDiff);
        }
    });

    return delta;
}