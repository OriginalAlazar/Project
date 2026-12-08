#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <string>

namespace solar {

/**
 * Per-frame snapshot of keyboard, mouse-drag, and scroll input consumed by Camera.
 */
struct InputState {
    bool forward = false;   ///< W key (fly forward / orbit zoom in)
    bool backward = false;  ///< S key (fly backward / orbit zoom out)
    bool left = false;      ///< A key (strafe left in fly mode)
    bool right = false;     ///< D key (strafe right in fly mode)
    bool up = false;        ///< E key (move along +Y in fly mode)
    bool down = false;      ///< Q key (move along -Y in fly mode)
    bool lookLeft = false;  ///< Left arrow (yaw left)
    bool lookRight = false; ///< Right arrow (yaw right)
    bool lookUp = false;    ///< Up arrow (pitch up)
    bool lookDown = false;  ///< Down arrow (pitch down)
    bool zoomIn = false;    ///< '=' or numpad '+' zoom in
    bool zoomOut = false;   ///< '-' or numpad '-' zoom out
    bool boost = false;     ///< Left Shift speed multiplier in fly mode
    float mouseDeltaX = 0.0f;  ///< Accumulated horizontal cursor movement (px)
    float mouseDeltaY = 0.0f;  ///< Accumulated vertical cursor movement (px, +Y up)
    float scrollDeltaY = 0.0f; ///< Accumulated vertical scroll-wheel delta
};

/**
 * Owns the GLFW window, OpenGL 3.3 Core context, GLAD function pointers,
 * optional KHR_debug callback, HiDPI cursor coordinates, and input callbacks.
 */
class Window {
public:
    Window() = default;
    /** Destroys the GLFW window (if created) and terminates GLFW. */
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    /**
     * Initializes GLFW, creates an OpenGL 3.3 Core window, loads GLAD,
     * registers input/resize callbacks, and enables KHR_debug if supported.
     */
    bool init(int width, int height, const std::string& title);

    /** Dispatches pending OS window and input events. */
    void pollEvents();
    /** Swaps front and back color buffers to present the rendered frame. */
    void swapBuffers();
    /** Returns true when the window has been closed or requested to close. */
    bool shouldClose() const;
    /** Flags the GLFW window to exit the main loop. */
    void requestClose();

    /** Current framebuffer width in pixels. */
    int width() const { return m_width; }
    /** Current framebuffer height in pixels. */
    int height() const { return m_height; }
    /** Returns framebuffer width / height (or 1.0f if height <= 0). */
    float aspectRatio() const;

    /** Returns true if cursor is currently locked for FPS-style fly look. */
    bool isCursorCaptured() const { return m_cursorCaptured; }
    /** Locks (GLFW_CURSOR_DISABLED) or unlocks (GLFW_CURSOR_NORMAL) the cursor. */
    void setCursorCaptured(bool captured);

    /** Returns cursor position scaled into framebuffer pixel coordinates (top-left origin). */
    glm::vec2 cursorPosition() const;
    /** Consumes and clears a pending left mouse-button click when cursor is unlocked. */
    bool consumeLeftClick();
    /** Prevents left-button dragging from orbiting the camera while hovering UI panels. */
    void setDragBlocked(bool blocked) { m_dragBlocked = blocked; }

    /** Reads held movement keys and resets accumulated mouse/scroll deltas for this frame. */
    InputState consumeInput();
    /** Returns the underlying GLFWwindow pointer for key-edge queries. */
    GLFWwindow* handle() const { return m_window; }

private:
    /** Updates stored framebuffer dimensions and resets glViewport on resize. */
    static void framebufferSizeCallback(GLFWwindow* window, int width, int height);
    /** Accumulates mouse movement deltas while captured or dragging outside UI. */
    static void cursorPosCallback(GLFWwindow* window, double xpos, double ypos);
    /** Records left-button press events for clickable HUD controls. */
    static void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
    /** Accumulates vertical mouse wheel scroll offsets. */
    static void scrollCallback(GLFWwindow* window, double xoffset, double yoffset);
    /** Handles Esc (release cursor / close) and Tab (toggle cursor capture). */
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
