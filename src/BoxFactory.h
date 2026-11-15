// BoxFactory.h
#pragma once
#include <memory>
#include "Box.h"

class BoxFactory {
public:
    static std::unique_ptr<Box> createBox(int stickRate,
                                          int normalRatio = 100,
                                          int fragileRatio = 0,
                                          int frozenRatio = 0);
    static BoxColor getNormalColorForShape(int shape);
};