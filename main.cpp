#include "Renderer.h"
#include <iostream>

void displayCallback() {
    Rooftop::Renderer::renderScene();
}

void reshapeCallback(int width, int height) {
    Rooftop::Renderer::handleReshape(width, height);
    glutPostRedisplay();
}

void keyboardCallback(unsigned char key, int x, int y) {
    (void)x;
    (void)y;
    if (key == 27 || key == 'q' || key == 'Q') {
        glutLeaveMainLoop();
    }
}

void closeCallback() {
    std::cout << "[Rooftop Rebels] Window closed callback executed." << std::endl;
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(Rooftop::Renderer::VIRTUAL_WIDTH, Rooftop::Renderer::VIRTUAL_HEIGHT);
    glutInitWindowPosition(80, 60);

    int windowId = glutCreateWindow("Rooftop Rebels - Milestone 1: Rendering Foundation");
    if (windowId < 1) {
        std::cerr << "Error: Failed to create FreeGLUT window." << std::endl;
        return 1;
    }

    // Initialize renderer settings (blending, clear color, smoothing)
    Rooftop::Renderer::init();

    // Register callbacks
    glutDisplayFunc(displayCallback);
    glutReshapeFunc(reshapeCallback);
    glutKeyboardFunc(keyboardCallback);

    // Safe window-close handling: return cleanly from glutMainLoop
    glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_GLUTMAINLOOP_RETURNS);
    glutCloseFunc(closeCallback);

    std::cout << "==================================================" << std::endl;
    std::cout << "  ROOFTOP REBELS - Milestone 1: Rendering Scene   " << std::endl;
    std::cout << "==================================================" << std::endl;
    std::cout << "Virtual Resolution : " << Rooftop::Renderer::VIRTUAL_WIDTH << " x " << Rooftop::Renderer::VIRTUAL_HEIGHT << std::endl;
    std::cout << "OpenGL Vendor      : " << glGetString(GL_VENDOR) << std::endl;
    std::cout << "OpenGL Renderer    : " << glGetString(GL_RENDERER) << std::endl;
    std::cout << "OpenGL Version     : " << glGetString(GL_VERSION) << std::endl;
    std::cout << "Controls           : Press [ESC] or [Q] to quit." << std::endl;
    std::cout << "==================================================" << std::endl;

    glutMainLoop();

    std::cout << "[Rooftop Rebels] Main loop finished safely. Exiting." << std::endl;
    return 0;
}
