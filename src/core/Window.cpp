#include "core/Window.h"
#include <iostream>

namespace solar {

namespace {

#ifndef __APPLE__
/**
 * OpenGL KHR_debug message handler printing driver warnings and errors to stderr.
 * Informational notifications are filtered out to keep console output clean.
 */
void APIENTRY glDebugOutput(GLenum source, GLenum type, GLuint id, GLenum severity,
                          GLsizei /*length*/, const GLchar* message, const void* /*userParam*/) {
    if (severity == GL_DEBUG_SEVERITY_NOTIFICATION) {
        return;
    }
    std::cerr << "[OpenGL Debug] id=" << id
              << " source=0x" << std::hex << source
              << " type=0x" << type
              << " severity=0x" << severity << std::dec
              << "\n  " << message << "\n";
}
#endif

} // namespace

Window::~Window() {
    if (m_window) {
        glfwDestroyWindow(m_window);
        m_window = nullptr;
    }
    glfwTerminate();
}

bool Window::init(int width, int height, const std::string& title) {
    if (!glfwInit()) {
        std::cerr << "[Window] Failed to initialize GLFW\n";
        return false;
    }

    // Request OpenGL 3.3 Core profile across Windows, Linux, and macOS.
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    // macOS requires forward compatibility for OpenGL 3.3+ core contexts.
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#else
    glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GLFW_TRUE);
#endif
    glfwWindowHint(GLFW_SAMPLES, 4); // 4x MSAA on default framebuffer

    m_window = glfwCreateWindow(width, height, title.c_str(), nullptr, nullptr);
    if (!m_window) {
        std::cerr << "[Window] Failed to create GLFW window\n";
        glfwTerminate();
        return false;
    }

    glfwMakeContextCurrent(m_window);
    glfwSwapInterval(1); // Enable vsync so frame pacing matches monitor refresh

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        std::cerr << "[Window] Failed to initialize GLAD\n";
        glfwDestroyWindow(m_window);
        m_window = nullptr;
        glfwTerminate();
        return false;
    }

    glfwGetFramebufferSize(m_window, &m_width, &m_height);
    glViewport(0, 0, m_width, m_height);

    // Store `this` pointer in GLFW user data so static callbacks can update Window state.
    glfwSetWindowUserPointer(m_window, this);
    glfwSetFramebufferSizeCallback(m_window, framebufferSizeCallback);
    glfwSetCursorPosCallback(m_window, cursorPosCallback);
    glfwSetMouseButtonCallback(m_window, mouseButtonCallback);
    glfwSetScrollCallback(m_window, scrollCallback);
    glfwSetKeyCallback(m_window, keyCallback);

    setCursorCaptured(false);

#ifndef __APPLE__
    // KHR_debug is an extension on OpenGL 3.3 (core only from 4.3); register only if supported.
    if (GLAD_GL_KHR_debug) {
        glEnable(GL_DEBUG_OUTPUT);
        glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
        glDebugMessageCallback(glDebugOutput, nullptr);
        glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DONT_CARE, 0, nullptr, GL_TRUE);
    }
#endif

    std::cout << "[OpenGL] Renderer: " << glGetString(GL_RENDERER)
              << " | Version: " << glGetString(GL_VERSION) << "\n";
    return true;
}

void Window::pollEvents() {
    glfwPollEvents();
}

void Window::swapBuffers() {
    glfwSwapBuffers(m_window);
}

bool Window::shouldClose() const {
    return !m_window || glfwWindowShouldClose(m_window) != 0;
}

void Window::requestClose() {
    if (m_window) {
        glfwSetWindowShouldClose(m_window, GLFW_TRUE);
    }
}

float Window::aspectRatio() const {
    if (m_height <= 0) {
        return 1.0f;
    }
    return static_cast<float>(m_width) / static_cast<float>(m_height);
}

void Window::setCursorCaptured(bool captured) {
    m_cursorCaptured = captured;
    m_firstMouse = true;
    if (m_window) {
        glfwSetInputMode(m_window, GLFW_CURSOR,
                         captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    }
}

glm::vec2 Window::cursorPosition() const {
    if (!m_window) {
        return glm::vec2(0.0f);
    }
    // Convert logical window coordinates to framebuffer pixel coordinates for HiDPI displays.
    int winW = 0;
    int winH = 0;
    glfwGetWindowSize(m_window, &winW, &winH);
    const float sx = (winW > 0) ? (static_cast<float>(m_width) / static_cast<float>(winW)) : 1.0f;
    const float sy = (winH > 0) ? (static_cast<float>(m_height) / static_cast<float>(winH)) : 1.0f;
    return glm::vec2(static_cast<float>(m_cursorX) * sx, static_cast<float>(m_cursorY) * sy);
}

bool Window::consumeLeftClick() {
    const bool clicked = m_leftClickPending;
    m_leftClickPending = false;
    return clicked;
}

InputState Window::consumeInput() {
    InputState state;
    if (!m_window) {
        return state;
    }

    state.forward = glfwGetKey(m_window, GLFW_KEY_W) == GLFW_PRESS;
    state.backward = glfwGetKey(m_window, GLFW_KEY_S) == GLFW_PRESS;
    state.left = glfwGetKey(m_window, GLFW_KEY_A) == GLFW_PRESS;
    state.right = glfwGetKey(m_window, GLFW_KEY_D) == GLFW_PRESS;
    state.up = glfwGetKey(m_window, GLFW_KEY_E) == GLFW_PRESS;
    state.down = glfwGetKey(m_window, GLFW_KEY_Q) == GLFW_PRESS;
    state.lookLeft = glfwGetKey(m_window, GLFW_KEY_LEFT) == GLFW_PRESS;
    state.lookRight = glfwGetKey(m_window, GLFW_KEY_RIGHT) == GLFW_PRESS;
    state.lookUp = glfwGetKey(m_window, GLFW_KEY_UP) == GLFW_PRESS;
    state.lookDown = glfwGetKey(m_window, GLFW_KEY_DOWN) == GLFW_PRESS;
    state.zoomIn = glfwGetKey(m_window, GLFW_KEY_EQUAL) == GLFW_PRESS ||
                   glfwGetKey(m_window, GLFW_KEY_KP_ADD) == GLFW_PRESS;
    state.zoomOut = glfwGetKey(m_window, GLFW_KEY_MINUS) == GLFW_PRESS ||
                    glfwGetKey(m_window, GLFW_KEY_KP_SUBTRACT) == GLFW_PRESS;
    state.boost = glfwGetKey(m_window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS;

    state.mouseDeltaX = m_mouseDeltaX;
    state.mouseDeltaY = m_mouseDeltaY;
    state.scrollDeltaY = m_scrollDeltaY;

    // Clear accumulated deltas so each movement is applied exactly once.
    m_mouseDeltaX = 0.0f;
    m_mouseDeltaY = 0.0f;
    m_scrollDeltaY = 0.0f;
    return state;
}

void Window::framebufferSizeCallback(GLFWwindow* window, int width, int height) {
    auto* self = static_cast<Window*>(glfwGetWindowUserPointer(window));
    if (self) {
        self->m_width = width;
        self->m_height = height;
    }
    if (width > 0 && height > 0) {
        glViewport(0, 0, width, height);
    }
}

void Window::cursorPosCallback(GLFWwindow* window, double xpos, double ypos) {
    auto* self = static_cast<Window*>(glfwGetWindowUserPointer(window));
    if (!self) {
        return;
    }
    self->m_cursorX = xpos;
    self->m_cursorY = ypos;

    const bool dragging =
        (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS && !self->m_dragBlocked) ||
        glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
    if (!self->m_cursorCaptured && !dragging) {
        // Reset firstMouse when not dragging so starting a new drag never causes a camera jump.
        self->m_firstMouse = true;
        return;
    }
    if (self->m_firstMouse) {
        self->m_lastMouseX = xpos;
        self->m_lastMouseY = ypos;
        self->m_firstMouse = false;
        return;
    }
    self->m_mouseDeltaX += static_cast<float>(xpos - self->m_lastMouseX);
    // Screen Y increases downward, whereas camera pitch increases upward.
    self->m_mouseDeltaY += static_cast<float>(self->m_lastMouseY - ypos);
    self->m_lastMouseX = xpos;
    self->m_lastMouseY = ypos;
}

void Window::mouseButtonCallback(GLFWwindow* window, int button, int action, int /*mods*/) {
    auto* self = static_cast<Window*>(glfwGetWindowUserPointer(window));
    if (!self) {
        return;
    }
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS && !self->m_cursorCaptured) {
        self->m_leftClickPending = true;
    }
}

void Window::scrollCallback(GLFWwindow* window, double /*xoffset*/, double yoffset) {
    auto* self = static_cast<Window*>(glfwGetWindowUserPointer(window));
    if (self) {
        self->m_scrollDeltaY += static_cast<float>(yoffset);
    }
}

void Window::keyCallback(GLFWwindow* window, int key, int /*scancode*/, int action, int /*mods*/) {
    auto* self = static_cast<Window*>(glfwGetWindowUserPointer(window));
    if (!self || action != GLFW_PRESS) {
        return;
    }
    if (key == GLFW_KEY_ESCAPE) {
        if (self->m_cursorCaptured) {
            self->setCursorCaptured(false);
        } else {
            self->requestClose();
        }
    } else if (key == GLFW_KEY_TAB) {
        self->setCursorCaptured(!self->m_cursorCaptured);
    }
}

} // namespace solar
