#include <GL/glew.h>
#include <SFML/Window.hpp>
#include <iostream>
#include <vector>

const char* vertexSource = R"(
#version 330 core
in vec2 coord;
void main() {
    gl_Position = vec4(coord, 0.0, 1.0);
}
)";

const char* fragmentSource = R"(
#version 330 core
out vec4 color;
void main() {
    color = vec4(0.0, 1.0, 0.0, 1.0);
}
)";

bool checkOpenGLError() {
    bool ok = true;
    for (GLenum error; (error = glGetError()) != GL_NO_ERROR;) {
        std::cerr << "OpenGL error: " << error << '\n';
        ok = false;
    }
    return ok;
}

GLuint compileShader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    if (!shader) return 0;
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint status = GL_FALSE, length = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &status);
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
    if (length > 1) {
        std::vector<char> log(length);
        glGetShaderInfoLog(shader, length, nullptr, log.data());
        std::cerr << log.data() << '\n';
    }
    if (!status || !checkOpenGLError()) {
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

GLuint initProgram() {
    GLuint vertex = compileShader(GL_VERTEX_SHADER, vertexSource);
    GLuint fragment = compileShader(GL_FRAGMENT_SHADER, fragmentSource);
    if (!vertex || !fragment) {
        if (vertex) glDeleteShader(vertex);
        if (fragment) glDeleteShader(fragment);
        return 0;
    }
    GLuint program = glCreateProgram();
    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);
    GLint status = GL_FALSE, length = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &status);
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
    if (length > 1) {
        std::vector<char> log(length);
        glGetProgramInfoLog(program, length, nullptr, log.data());
        std::cerr << log.data() << '\n';
    }
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    if (!status || !checkOpenGLError()) {
        glDeleteProgram(program);
        return 0;
    }
    return program;
}

int main() {
    sf::ContextSettings settings;
    settings.majorVersion = 3;
    settings.minorVersion = 3;
    settings.attributeFlags = sf::ContextSettings::Core;
    sf::Window window(sf::VideoMode({600, 600}), "Green Triangle",
                      sf::Style::Default, sf::State::Windowed, settings);
    if (!window.setActive(true)) return 1;
    window.setVerticalSyncEnabled(true);
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) {
        std::cerr << "GLEW initialization failed\n";
        return 1;
    }
    // GLEW can leave a legacy-enum error in a core context.
    glGetError();
    if (!GLEW_VERSION_3_3) {
        std::cerr << "OpenGL 3.3 required\n";
        return 1;
    }
    GLuint program = initProgram();
    if (!program) return 1;
    GLint coord = glGetAttribLocation(program, "coord");
    if (coord == -1) {
        std::cerr << "Attribute coord not found\n";
        glDeleteProgram(program);
        return 1;
    }
    const GLfloat triangle[] = {
        -0.75f, -0.65f,
         0.75f, -0.65f,
         0.0f,   0.75f
    };
    GLuint vao = 0, vbo = 0;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(triangle), triangle, GL_STATIC_DRAW);
    glEnableVertexAttribArray(coord);
    glVertexAttribPointer(coord, 2, GL_FLOAT, GL_FALSE, 0, nullptr);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    glClearColor(0, 0, 0, 1);
    glViewport(0, 0, window.getSize().x, window.getSize().y);
    bool running = checkOpenGLError();
    int result = running ? 0 : 1;
    while (running) {
        while (const auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) running = false;
            else if (const auto* resized = event->getIf<sf::Event::Resized>())
                glViewport(0, 0, resized->size.x, resized->size.y);
        }
        if (!running) break;
        glClear(GL_COLOR_BUFFER_BIT);
        glUseProgram(program);
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glBindVertexArray(0);
        glUseProgram(0);
        if (!checkOpenGLError()) {
            result = 1;
            break;
        }
        window.display();
    }
    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);
    glDeleteProgram(program);
    if (!checkOpenGLError()) result = 1;
    window.close();
    return result;
}
