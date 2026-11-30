#ifndef FRAGMENT_RENDERER_H
#define FRAGMENT_RENDERER_H

#include "CityRenderer.h"
#include "DataFragment.h"
#include "Level.h"

namespace Rooftop {

class FragmentRenderer {
public:
    static void draw(const DataFragmentManager& manager);
    static void drawHUD(const DataFragmentManager& manager, GameState state);

private:
    static void drawCrystal(const DataFragment& fragment, int index, float animTime);
    static void drawEffects(const DataFragmentManager& manager);
};

} // namespace Rooftop

#include "../src/FragmentRenderer.cpp"

#endif // FRAGMENT_RENDERER_H
