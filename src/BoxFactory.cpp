// BoxFactory.cpp
#include "BoxFactory.h"
#include <cstdlib>

BoxColor BoxFactory::getNormalColorForShape(int shape) {
    switch (shape) {
        case 0: return BoxColor::RED;
        case 1: return BoxColor::BLUE;
        case 2: return BoxColor::SKY_BLUE;
        case 3: return BoxColor::WHITE;
        case 4: return BoxColor::YELLOW;
        case 5: return BoxColor::VIOLET;
        case 6: return BoxColor::GREEN;
        default: return BoxColor::GRAY;
    }
}

std::unique_ptr<Box> BoxFactory::createBox(int stickRate,
                                           int normalRatio,
                                           int fragileRatio,
                                           int frozenRatio) {
    int shapeRoll = std::rand() % 100;
    int shape = (shapeRoll < stickRate) ? 0 : (std::rand() % 6) + 1;

    int totalRatio = normalRatio + fragileRatio + frozenRatio;
    int typeRoll = (totalRatio > 0) ? (std::rand() % totalRatio) : 0;

    const int startX = 5;
    const int startY = -3;

    if (typeRoll < normalRatio) {
        return std::make_unique<NormalBox>(shape, getNormalColorForShape(shape), startX, startY);
    } else if (typeRoll < normalRatio + fragileRatio) {
        return std::make_unique<FragileBox>(shape, startX, startY);
    } else {
        return std::make_unique<FrozenBox>(shape, startX, startY);
    }
}