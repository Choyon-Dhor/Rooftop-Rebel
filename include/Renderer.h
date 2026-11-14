#ifndef RENDERER_H
#define RENDERER_H

#include <GL/freeglut.h>

namespace Rooftop {

struct Color {
    float r, g, b, a;
    Color(float r = 1.0f, float g = 1.0f, float b = 1.0f, float a = 1.0f)
        : r(r), g(g), b(b), a(a) {}
};

class Renderer {
public:
    static const int VIRTUAL_WIDTH = 1000;
    static const int VIRTUAL_HEIGHT = 600;

    static void init();
    static void handleReshape(int width, int height);
    static void renderScene();

    // Reusable Primitive Drawers
    static void drawRect(float x, float y, float w, float h, const Color& color);
    static void drawRectOutline(float x, float y, float w, float h, const Color& color, float lineWidth = 1.0f);
    static void drawGradientRect(float x, float y, float w, float h, const Color& bottomColor, const Color& topColor);
    static void drawLine(float x1, float y1, float x2, float y2, const Color& color, float lineWidth = 1.0f);
    static void drawText(float x, float y, const char* text, void* font, const Color& color);

    // Architectural & Scene Components
    static void drawSkylineLayer(int layerIndex);
    static void drawBackground();
    static void drawGround();
    static void drawRooftop(float x, float y, float w, float h, 
                            const Color& topSurfaceColor, 
                            const Color& sideFaceColor, 
                            const Color& neonTrimColor);
    static void drawRooftops();
    static void drawPlayer(float x, float y);
    static void drawUI();

private:
    static int s_windowWidth;
    static int s_windowHeight;
    static int s_viewportX;
    static int s_viewportY;
    static int s_viewportWidth;
    static int s_viewportHeight;
};

} // namespace Rooftop

#endif // RENDERER_H
