#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <string>

namespace solar {

struct InputState {
    bool forward = false;
    bool backward = false;
    bool left = false;
    bool right = false;
    bool up = false;
    bool down = false;
    bool lookLeft = false;
    bool lookRight = false;
    bool lookUp = false;
    bool lookDown = false;
    bool zoomIn = false;
    bool zoomOut = false;
    bool boost = false;
    float mouseDeltaX = 0.0f;
    float mouseDeltaY = 0.0f;
    float scrollDeltaY = 0.0f;
};

/**
 * Owns the GLFW window, OpenGL 3.3 Core context, GLAD loading,
 * optional KHR_debug callback, and per-frame input polling.
 */
class Window {
public:
    Window() = default;
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    bool init(int width, int height, const std::string& title);
    void pollEvents();
    void swapBuffers();
    bool shouldClose() const;
    void requestClose();

    int width() const { return m_width; }
    int height() const { return m_height; }
    float aspectRatio() const;

    bool isCursorCaptured() const { return m_cursorCaptured; }
    void setCursorCaptured(bool captured);

    glm::vec2 cursorPosition() const;
    bool consumeLeftClick();
    void setDragBlocked(bool blocked) { m_dragBlocked = blocked; }

    InputState consumeInput();
    GLFWwindow* handle() const { return m_window; }

private:
    static void framebufferSizeCallback(GLFWwindow* window, int width, int height);
    static void cursorPosCallback(GLFWwindow* window, double xpos, double ypos);
    static void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
    static void scrollCallback(GLFWwindow* window, double xoffset, double yoffset);
    static void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);

    GLFWwindow* m_window = nullptr;
    int m_width = 0;
    int m_height = 0;
    bool m_cursorCaptured = false;
    bool m_firstMouse = true;
    bool m_dragBlocked = false;
    bool m_leftClickPending = false;
    double m_cursorX = 0.0;
    double m_cursorY = 0.0;
    double m_lastMouseX = 0.0;
    double m_lastMouseY = 0.0;
    float m_mouseDeltaX = 0.0f;
    float m_mouseDeltaY = 0.0f;
    float m_scrollDeltaY = 0.0f;
};

} // namespace solar
