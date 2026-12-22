#pragma once
#include <SFML/Graphics.hpp>
#include <cstdint>
#include <variant>

template <class... Ts>
struct overloaded : Ts... { using Ts::operator()...; };

struct RectShape { int x, y, width, height; };
struct CircleShape { int cx, cy, radius; };

struct Mutation {
    std::variant<RectShape, CircleShape> shape;
    sf::Color color;
};

struct Candidate {
    Mutation mutation;
    int64_t fit = 0;
};