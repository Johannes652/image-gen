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

#define FRAMERATE 0

ImageGen::ImageGen(const sf::Image& image, const std::string& shapeType) :
    shapeType(shapeType),
    windowResolution(image.getSize()),
    sourceImage(image),
    sourceImageSize(image.getSize()),
    rng(std::random_device{}()),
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
    canvasPixels.reserve(windowResolution.x * windowResolution.y * 4);
    for (size_t i = 3; i < canvasPixels.size(); i+=4) {
        canvasPixels[i] = 255;
    }
}

void ImageGen::loop() {
    // canvas.clear(sf::Color::Black);
    // canvas.display();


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

        // Draw a random mutation and get its affected bounding box
        //auto coords = mutateCanvas()

        // // Convert window pixels to sf::Image
        // sf::Image baseImage = canvas.getTexture().copyToImage();

        // // Draw a random mutation and get its affected bounding box
        // auto coords = mutateCanvas(canvas);

        // // Calculate color error of baseImage in the affected region
        // size_t oldError = calculateColorError(baseImage, coords);
        
        // canvas.display();
        
        // // Calculate new color error after mutation
        // sf::Image mutatedImage = canvas.getTexture().copyToImage();
        // size_t newError = calculateColorError(mutatedImage, coords);

        // // Determine if new error is better than old error
        // if (newError >= oldError) {
        //     std::cout << "Old iteration was better!\n";
        //     // Old was better, restore previous canvas state
        //     sf::Texture baseTexture;
        //     if (baseTexture.loadFromImage(baseImage)) {
        //         sf::Sprite restoreSprite(baseTexture);
        //         canvas.draw(restoreSprite);
        //         canvas.display();
        //     }
        // }
        // else {
        //     std::cout << "New iteration is better!\n";
        // }

        // Draw to window
        displayTexture.update(canvasPixels.data());
        window.clear();
        window.draw(displaySprite);
        window.display();
    }
}

size_t ImageGen::calculateColorError(const sf::Image& image, const std::pair<sf::Vector2u, sf::Vector2u>& coords) const {
    if (sourceImage.getSize() != image.getSize()) {
        std::cout << "Images not equal size!";
        return 0;
    }

    auto startCoords = coords.first;
    auto endCoords = coords.second;

    size_t totalError {0};

    const uint8_t* sourceImagePixels = sourceImage.getPixelsPtr();
    const uint8_t* windowImagePixels = image.getPixelsPtr();

    size_t spliceWidthBytes = (endCoords.x - startCoords.x) * 4;
    size_t imageWidth = sourceImageSize.x;

    uint8_t redDifference{0}, greenDifference{0}, blueDifference{0};

    // Iterate row by row through the splice
    for (size_t y = startCoords.y; y < endCoords.y; ++y) {
        // Calculate the exact 1D byte index where this specific row starts in the image array
        size_t rowStartIndex = (y * imageWidth + startCoords.x) * 4;
        size_t rowEndIndex = rowStartIndex + spliceWidthBytes;

        // Now iterate through the pixels of the row
        for (size_t x = rowStartIndex; x < rowEndIndex; x += 4) {
            redDifference =     static_cast<uint8_t>(std::abs(sourceImagePixels[x]   - windowImagePixels[x]));
            greenDifference =   static_cast<uint8_t>(std::abs(sourceImagePixels[x+1] - windowImagePixels[x+1]));
            blueDifference =    static_cast<uint8_t>(std::abs(sourceImagePixels[x+2] - windowImagePixels[x+2]));

            totalError += (redDifference + greenDifference + blueDifference);
        }
    }

    return totalError;
}

std::pair<sf::Vector2u, sf::Vector2u> ImageGen::mutateCanvas(sf::RenderTexture& canvas) {
    auto applyShape = [&](sf::Shape& shape) -> std::pair<sf::Vector2u, sf::Vector2u> {
        shape.setFillColor(randomColor());
        canvas.draw(shape);

        const sf::FloatRect bounds = shape.getGlobalBounds();
        const int maxX = static_cast<int>(windowResolution.x);
        const int maxY = static_cast<int>(windowResolution.y);

        sf::Vector2u topLeft {
            static_cast<unsigned int>(std::clamp(static_cast<int>(std::floor(bounds.position.x)), 0, maxX)),
            static_cast<unsigned int>(std::clamp(static_cast<int>(std::floor(bounds.position.y)), 0, maxY))
        };
        sf::Vector2u bottomRight {
            static_cast<unsigned int>(std::clamp(static_cast<int>(std::ceil(bounds.position.x + bounds.size.x)), 0, maxX)),
            static_cast<unsigned int>(std::clamp(static_cast<int>(std::ceil(bounds.position.y + bounds.size.y)), 0, maxY))
        };
        return {topLeft, bottomRight};
    };

    if (shapeType == "rectangle" || shapeType == "rect") {
        sf::RectangleShape rect = createRandomRect();
        return applyShape(rect);
    }

    // Defaults to circle shapes
    sf::CircleShape circle = createRandomCircle();
    return applyShape(circle);
}

sf::CircleShape ImageGen::createRandomCircle() {
    sf::CircleShape circle;

    // SIZE: 1 <= radius <= min(windowSize) / 4
    int maxRadius = std::max(1, static_cast<int>(std::min(windowResolution.x, windowResolution.y) >> 2));
    int radius = std::uniform_int_distribution<int>{1, maxRadius}(rng);
    circle.setRadius(static_cast<float>(radius));

    // POSITION: -2*radius <= pos <= windowSize + 2*radius
    int minPos = -2 * radius;
    int maxXPos = static_cast<int>(windowResolution.x) + 2 * radius;
    int maxYPos = static_cast<int>(windowResolution.y) + 2 * radius;
    float xpos = static_cast<float>(std::uniform_int_distribution<int>{minPos, maxXPos}(rng));
    float ypos = static_cast<float>(std::uniform_int_distribution<int>{minPos, maxYPos}(rng));
    circle.setPosition({xpos, ypos});

    return circle;
}

sf::RectangleShape ImageGen::createRandomRect() {
    sf::RectangleShape rect;

    // SIZE: 1 <= xsize <= windowx / 4, 1 <= ysize <= windowy / 4
    int maxXSize = std::max(1, static_cast<int>(windowResolution.x >> 2));
    int maxYSize = std::max(1, static_cast<int>(windowResolution.y >> 2));
    int xsize = std::uniform_int_distribution<int>{1, maxXSize}(rng);
    int ysize = std::uniform_int_distribution<int>{1, maxYSize}(rng);
    rect.setSize({static_cast<float>(xsize), static_cast<float>(ysize)});

    // POSITION: -size <= pos <= windowSize
    int maxXPos = static_cast<int>(windowResolution.x);
    int maxYPos = static_cast<int>(windowResolution.y);
    float xpos = static_cast<float>(std::uniform_int_distribution<int>{-xsize, maxXPos}(rng));
    float ypos = static_cast<float>(std::uniform_int_distribution<int>{-ysize, maxYPos}(rng));
    rect.setPosition({xpos, ypos});

    return rect;
}

sf::Color ImageGen::randomColor() {
    std::uniform_int_distribution<int> colorDistrib(0, 255);
    return {
        static_cast<uint8_t>(colorDistrib(rng)),
        static_cast<uint8_t>(colorDistrib(rng)),
        static_cast<uint8_t>(colorDistrib(rng)),
        static_cast<uint8_t>(colorDistrib(rng))
    };
}

std::string ImageGen::colorToString(const sf::Color color) const {
    std::stringstream ss;
    ss << "R:"  << static_cast<int>(color.r) 
        << " G:" << static_cast<int>(color.g) 
        << " B:" << static_cast<int>(color.b);
    return ss.str();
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

    std::visit(overloaded{
        [&](const RectShape& s) {
            const int x0 = s.x;
            const int x1 = x0+s.width;
            const int y0 = s.y;
            const int y1 = y0+s.width;
            
            for (int y = y0; y < y1; ++y) {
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
            }
        },
        [&](const CircleShape& s) {
            // ...
        }
    }, m.shape);

    return delta;
}