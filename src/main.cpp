#include <GLFW/glfw3.h>
#include <OpenGL/gl3.h>

#include <iostream>
#include <vector>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <algorithm>

std::string readFile(const std::string& path)
{
    std::ifstream file(path);

    if (!file.is_open()) {
        std::cout << "Failed to open: " << path << "\n";
        return "";
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

GLuint compileShader(GLenum type, const char* src)
{
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);

    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);

    if (!ok) {
        char log[4096];
        glGetShaderInfoLog(shader, 4096, nullptr, log);
        std::cout << "Shader compile error:\n" << log << "\n";
    }

    return shader;
}

GLuint createProgram(const std::string& vertPath, const std::string& fragPath)
{
    std::string vertCode = readFile(vertPath);
    std::string fragCode = readFile(fragPath);

    const char* vertSrc = vertCode.c_str();
    const char* fragSrc = fragCode.c_str();

    GLuint vs = compileShader(GL_VERTEX_SHADER, vertSrc);
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, fragSrc);

    GLuint program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);

    GLint ok = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);

    if (!ok) {
        char log[4096];
        glGetProgramInfoLog(program, 4096, nullptr, log);
        std::cout << "Program link error:\n" << log << "\n";
    }

    glDeleteShader(vs);
    glDeleteShader(fs);

    return program;
}

GLuint createMaskTexture(int width, int height)
{
    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_R8UI,
        width,
        height,
        0,
        GL_RED_INTEGER,
        GL_UNSIGNED_BYTE,
        nullptr
    );

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    return tex;
}

int main()
{
    if (!glfwInit()) {
        std::cout << "Failed to init GLFW\n";
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    int startWidth = 1200;
    int startHeight = 800;

    GLFWwindow* window = glfwCreateWindow(
        startWidth,
        startHeight,
        "GPU Sand",
        nullptr,
        nullptr
    );

    if (!window) {
        std::cout << "Failed to create window\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    glViewport(0, 0, width, height);

    GLuint vao;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    GLuint updateProgram = createProgram(
        "shaders/fullscreen.vert",
        "shaders/update.frag"
    );

    GLuint displayProgram = createProgram(
        "shaders/fullscreen.vert",
        "shaders/display.frag"
    );

    GLuint maskTexA = createMaskTexture(width, height);
    GLuint maskTexB = createMaskTexture(width, height);

    std::vector<uint8_t> mask(width * height, 0);

    glBindTexture(GL_TEXTURE_2D, maskTexA);
    glTexSubImage2D(
        GL_TEXTURE_2D,
        0,
        0,
        0,
        width,
        height,
        GL_RED_INTEGER,
        GL_UNSIGNED_BYTE,
        mask.data()
    );

    glBindTexture(GL_TEXTURE_2D, maskTexB);
    glTexSubImage2D(
        GL_TEXTURE_2D,
        0,
        0,
        0,
        width,
        height,
        GL_RED_INTEGER,
        GL_UNSIGNED_BYTE,
        mask.data()
    );

    GLuint fbo;
    glGenFramebuffers(1, &fbo);

    int frame = 0;
    int stepsPerFrame = 64;

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        double mouseX, mouseY;
        glfwGetCursorPos(window, &mouseX, &mouseY);

        int winW, winH;
        glfwGetWindowSize(window, &winW, &winH);

        int mx = int(mouseX * double(width) / double(winW));
        int my = int((double(winH) - mouseY) * double(height) / double(winH));

        bool leftPressed =
            glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;

        bool rightPressed =
            glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;

        bool shiftPressed =
            glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS ||
            glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS;

        int sandDown = leftPressed && !shiftPressed;
        int wallDown = rightPressed && !shiftPressed;
        int eraseDown = leftPressed && shiftPressed;

        for (int step = 0; step < stepsPerFrame; step++) {
            glBindFramebuffer(GL_FRAMEBUFFER, fbo);

            glFramebufferTexture2D(
                GL_FRAMEBUFFER,
                GL_COLOR_ATTACHMENT0,
                GL_TEXTURE_2D,
                maskTexB,
                0
            );

            GLenum drawBuffer = GL_COLOR_ATTACHMENT0;
            glDrawBuffers(1, &drawBuffer);

            if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
                std::cout << "FBO incomplete\n";
                return -1;
            }

            glViewport(0, 0, width, height);

            glUseProgram(updateProgram);

            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, maskTexA);

            glUniform1i(glGetUniformLocation(updateProgram, "maskTex"), 0);
            glUniform2i(glGetUniformLocation(updateProgram, "resolution"), width, height);
            glUniform2i(glGetUniformLocation(updateProgram, "mousePos"), mx, my);

            glUniform1i(glGetUniformLocation(updateProgram, "mouseDown"), sandDown);
            glUniform1i(glGetUniformLocation(updateProgram, "wallDown"), wallDown);
            glUniform1i(glGetUniformLocation(updateProgram, "eraseDown"), eraseDown);

            glUniform1i(glGetUniformLocation(updateProgram, "brushRadius"), 25);
            glUniform1i(glGetUniformLocation(updateProgram, "frame"), frame + step);

            glDrawArrays(GL_TRIANGLES, 0, 6);

            std::swap(maskTexA, maskTexB);
        }

        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        glViewport(0, 0, width, height);
        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(displayProgram);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, maskTexA);

        glUniform1i(glGetUniformLocation(displayProgram, "maskTex"), 0);

        glDrawArrays(GL_TRIANGLES, 0, 6);

        glfwSwapBuffers(window);

        frame++;
    }

    glDeleteFramebuffers(1, &fbo);
    glDeleteTextures(1, &maskTexA);
    glDeleteTextures(1, &maskTexB);
    glDeleteProgram(updateProgram);
    glDeleteProgram(displayProgram);
    glDeleteVertexArrays(1, &vao);

    glfwTerminate();
    return 0;
}