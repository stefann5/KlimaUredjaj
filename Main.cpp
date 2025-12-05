#include <GL/glew.h>
#include <GLFW/glfw3.h>

#define _USE_MATH_DEFINES
#include <cmath>
#include <algorithm>
#include <iostream>
#include <string>
#include "Util.h"

#define NUM_SLICES 40

int screenWidth = 800;
int screenHeight = 600;

// Frame limiter
const double TARGET_FPS = 75.0;
const double FRAME_TIME = 1.0 / TARGET_FPS;

bool isACOn = false;           
float ventOpenness = 0.0f;     
int desiredTemp = 24;      
float measuredTemp = 30.0f; 
float waterLevel = 0.0f; 
bool basinFull = false;   

// Brzine
const float VENT_SPEED = 0.5f;
const float TEMP_CHANGE_RATE = 1.0f;
const float WATER_FILL_RATE = 0.1f;

// Temperature granice
const int MIN_TEMP = -10;
const int MAX_TEMP = 40;

const float AC_Y = 0.6f;
const float INDICATOR_X = 0.3f;
const float INDICATOR_Y = AC_Y - 0.08f;
const float INDICATOR_RADIUS = 0.025f;

double lastFrameTime = 0.0;
double lastWaterTime = 0.0;


int endProgram(std::string message) {
    std::cout << message << std::endl;
    glfwTerminate();
    return -1;
}

void normalizeMousePos(double xpos, double ypos, float& normX, float& normY) {
    normX = (float)(xpos / screenWidth) * 2.0f - 1.0f;
    normY = -((float)(ypos / screenHeight) * 2.0f - 1.0f);
}

bool isPointInCircle(float px, float py, float cx, float cy, float radius) {
    float dx = px - cx;
    float dy = py - cy;
    return (dx * dx + dy * dy) <= (radius * radius);
}


void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, true);
    }

    if (action == GLFW_PRESS || action == GLFW_REPEAT) {
        if (isACOn) {
            if (key == GLFW_KEY_UP && desiredTemp < MAX_TEMP) {
                desiredTemp++;
            }
            if (key == GLFW_KEY_DOWN && desiredTemp > MIN_TEMP) {
                desiredTemp--;
            }
        }

        if (key == GLFW_KEY_SPACE) {
            waterLevel = 0.0f;
            basinFull = false;
        }
    }
}

void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        double xpos, ypos;
        glfwGetCursorPos(window, &xpos, &ypos);

        float normX, normY;
        normalizeMousePos(xpos, ypos, normX, normY);

        if (isPointInCircle(normX, normY, INDICATOR_X, INDICATOR_Y, INDICATOR_RADIUS * 1.5f)) {
            if (!isACOn && !basinFull) {
                isACOn = true;
            }
            else if (isACOn) {
                isACOn = false;
            }
        }
    }
}


void preprocessTexture(unsigned& texture, const char* filepath) {
    texture = loadImageToTexture(filepath);
    glBindTexture(GL_TEXTURE_2D, texture);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindTexture(GL_TEXTURE_2D, 0);
}


void formVAOs(
    float* verticesRect, size_t rectSize,
    float* verticesCirc, size_t circSize,
    float* verticesTex, size_t texSize,
    unsigned int& VAOrect, unsigned int& VAOcirc, unsigned int& VAOtex
) {
    unsigned int VBOrect;
    glGenVertexArrays(1, &VAOrect);
    glGenBuffers(1, &VBOrect);

    glBindVertexArray(VAOrect);
    glBindBuffer(GL_ARRAY_BUFFER, VBOrect);
    glBufferData(GL_ARRAY_BUFFER, rectSize, verticesRect, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    unsigned int VBOcirc;
    glGenVertexArrays(1, &VAOcirc);
    glGenBuffers(1, &VBOcirc);

    glBindVertexArray(VAOcirc);
    glBindBuffer(GL_ARRAY_BUFFER, VBOcirc);
    glBufferData(GL_ARRAY_BUFFER, circSize, verticesCirc, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    unsigned int VBOtex;
    glGenVertexArrays(1, &VAOtex);
    glGenBuffers(1, &VBOtex);

    glBindVertexArray(VAOtex);
    glBindBuffer(GL_ARRAY_BUFFER, VBOtex);
    glBufferData(GL_ARRAY_BUFFER, texSize, verticesTex, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);
}

void drawRect(unsigned int shader, unsigned int VAO, float x, float y, float w, float h, float r, float g, float b, float a, float alpha = 1.0f, float angle = 0.0f) {
    glUseProgram(shader);
    glUniform1f(glGetUniformLocation(shader, "uX"), x);
    glUniform1f(glGetUniformLocation(shader, "uY"), y);
    glUniform1f(glGetUniformLocation(shader, "uScaleX"), w);
    glUniform1f(glGetUniformLocation(shader, "uScaleY"), h);
    glUniform4f(glGetUniformLocation(shader, "uColor"), r, g, b, a);
    glUniform1f(glGetUniformLocation(shader, "uAlpha"), alpha);
    glUniform1f(glGetUniformLocation(shader, "uAngle"), angle);

    glBindVertexArray(VAO);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
}

void drawCircle(unsigned int shader, unsigned int VAO, float x, float y, float scale, float r, float g, float b, float a) {
    glUseProgram(shader);
    glUniform2f(glGetUniformLocation(shader, "uPos"), x, y);
    glUniform1f(glGetUniformLocation(shader, "uScale"), scale);

    glUniform4f(glGetUniformLocation(shader, "uColor"), r, g, b, a);

    glBindVertexArray(VAO);
    glDrawArrays(GL_TRIANGLE_FAN, 0, NUM_SLICES + 2);
}

void drawTexture(unsigned int shader, unsigned int VAO, unsigned int texture, float x, float y, float w, float h, float alpha) {
    glUseProgram(shader);
    glUniform1f(glGetUniformLocation(shader, "uX"), x);
    glUniform1f(glGetUniformLocation(shader, "uY"), y);
    glUniform1f(glGetUniformLocation(shader, "uScaleX"), w);
    glUniform1f(glGetUniformLocation(shader, "uScaleY"), h);
    glUniform1f(glGetUniformLocation(shader, "uAlpha"), alpha);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    glUniform1i(glGetUniformLocation(shader, "uTex"), 0);

    glBindVertexArray(VAO);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
}

void drawDigit(unsigned int shader, unsigned int VAO, int digit, float x, float y, float scale, float r, float g, float b) {
    float segW = 0.04f * scale;
    float segH = 0.012f * scale;
    float spacing = 0.03f * scale;

    bool segments[10][7] = {
        {1,1,1,0,1,1,1}, 
        {0,0,1,0,0,1,0}, 
        {1,0,1,1,1,0,1}, 
        {1,0,1,1,0,1,1},
        {0,1,1,1,0,1,0},
        {1,1,0,1,0,1,1},
        {1,1,0,1,1,1,1},
        {1,0,1,0,0,1,0},
        {1,1,1,1,1,1,1},
        {1,1,1,1,0,1,1}
    };

    if (digit < 0 || digit > 9) return;

    if (segments[digit][0])
        drawRect(shader, VAO, x, y + spacing, segW, segH, r, g, b, 1.0f);
    if (segments[digit][1])
        drawRect(shader, VAO, x - spacing * 0.6f, y + spacing * 0.5f, segH, segW * 0.7f, r, g, b, 1.0f);
    if (segments[digit][2])
        drawRect(shader, VAO, x + spacing * 0.6f, y + spacing * 0.5f, segH, segW * 0.7f, r, g, b, 1.0f);
    if (segments[digit][3])
        drawRect(shader, VAO, x, y, segW, segH, r, g, b, 1.0f);
    if (segments[digit][4])
        drawRect(shader, VAO, x - spacing * 0.6f, y - spacing * 0.5f, segH, segW * 0.7f, r, g, b, 1.0f);
    if (segments[digit][5])
        drawRect(shader, VAO, x + spacing * 0.6f, y - spacing * 0.5f, segH, segW * 0.7f, r, g, b, 1.0f);
    if (segments[digit][6])
        drawRect(shader, VAO, x, y - spacing, segW, segH, r, g, b, 1.0f);
}

// Crtanje temperature na ekranu
void drawTemperature(unsigned int shader, unsigned int VAOrect, unsigned int circleShader, unsigned int VAOcirc,
    int temp, float x, float y, float scale, float r, float g, float b) {
    float digitSpacing = 0.07f * scale;

    // minus
    if (temp < 0) {
        drawRect(shader, VAOrect, x - digitSpacing * 1.2f, y, 0.03f * scale, 0.008f * scale, r, g, b, 1.0f);
        temp = -temp;
    }

    // Cifre
    if (temp >= 10) {
        drawDigit(shader, VAOrect, temp / 10, x - digitSpacing * 0.4f, y, scale, r, g, b);
        drawDigit(shader, VAOrect, temp % 10, x + digitSpacing * 0.4f, y, scale, r, g, b);
    }
    else {
        drawDigit(shader, VAOrect, temp, x, y, scale, r, g, b);
    }

    // slovo c
    float cX = x + digitSpacing * 1.1f;
    drawRect(shader, VAOrect, cX, y + 0.02f * scale, 0.02f * scale, 0.006f * scale, r, g, b, 1.0f);
    drawRect(shader, VAOrect, cX - 0.012f * scale, y, 0.006f * scale, 0.05f * scale, r, g, b, 1.0f);
    drawRect(shader, VAOrect, cX, y - 0.02f * scale, 0.02f * scale, 0.006f * scale, r, g, b, 1.0f);
}


int main()
{
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(monitor);
    screenWidth = mode->width;
    screenHeight = mode->height;

    GLFWwindow* window = glfwCreateWindow(screenWidth, screenHeight, "Klima-uredjaj", monitor, NULL);
    if (window == NULL) return endProgram("Prozor nije uspeo da se kreira.");
    glfwMakeContextCurrent(window);

    glfwSetKeyCallback(window, keyCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);

    GLFWcursor* cursor = loadImageToCursor("cursor.png");
    if (cursor != nullptr) {
        glfwSetCursor(window, cursor);
    }

    if (glewInit() != GLEW_OK) return endProgram("GLEW nije uspeo da se inicijalizuje.");

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    unsigned int basicShader = createShader("basic.vert", "basic.frag");
    unsigned int circleShader = createShader("circle.vert", "circle.frag");
    unsigned int texShader = createShader("tex.vert", "tex.frag");

    glUseProgram(texShader);
    glUniform1i(glGetUniformLocation(texShader, "uTex"), 0);

    // Ucitavanje tekstura
    unsigned int nameTexture = 0;
    preprocessTexture(nameTexture, "ime.png");


    // Pravougaonik
    float verticesRect[] = {
        -0.5f,  0.5f,  1.0f, 1.0f, 1.0f, 1.0f,
        -0.5f, -0.5f,  1.0f, 1.0f, 1.0f, 1.0f,
         0.5f, -0.5f,  1.0f, 1.0f, 1.0f, 1.0f,
         0.5f,  0.5f,  1.0f, 1.0f, 1.0f, 1.0f, 
    };

    // Krug 
    float verticesCirc[(NUM_SLICES + 2) * 6];
    float xc = 0.0f, yc = 0.0f, r = 0.5f;

    verticesCirc[0] = xc;
    verticesCirc[1] = yc;
    verticesCirc[2] = 1.0f;
    verticesCirc[3] = 0.0f;
    verticesCirc[4] = 0.0f;
    verticesCirc[5] = 1.0f;

    for (int i = 1; i < NUM_SLICES + 2; ++i) {
        float angle = (float)i * 2.0f * M_PI / NUM_SLICES;
        verticesCirc[i * 6] = cos(angle) * r + xc;
        verticesCirc[i * 6 + 1] = sin(angle) * r + yc;
        verticesCirc[i * 6 + 2] = 1.0f;
        verticesCirc[i * 6 + 3] = 0.0f;
        verticesCirc[i * 6 + 4] = 0.0f;
        verticesCirc[i * 6 + 5] = 1.0f;
    }

    // Tekstura pravougaonik za slike
    float verticesTex[] = {
        -0.5f,  0.5f,  0.0f, 1.0f, 
        -0.5f, -0.5f,  0.0f, 0.0f, 
         0.5f, -0.5f,  1.0f, 0.0f, 
         0.5f,  0.5f,  1.0f, 1.0f, 
    };

    unsigned int VAOrect, VAOcirc, VAOtex;
    formVAOs(verticesRect, sizeof(verticesRect), verticesCirc, sizeof(verticesCirc),
        verticesTex, sizeof(verticesTex), VAOrect, VAOcirc, VAOtex);

    glClearColor(0.85f, 0.9f, 0.95f, 1.0f);

    lastFrameTime = glfwGetTime();
    lastWaterTime = glfwGetTime();

    while (!glfwWindowShouldClose(window))
    {
        double currentTime = glfwGetTime();
        double deltaTime = currentTime - lastFrameTime;

        if (deltaTime < FRAME_TIME) {
            continue;
        }
        lastFrameTime = currentTime;


        // Animacija precage
        if (isACOn) {
            if (ventOpenness < 1.0f) {
                ventOpenness += VENT_SPEED * (float)deltaTime;
                if (ventOpenness > 1.0f) ventOpenness = 1.0f;
            }
        }
        else {
            if (ventOpenness > 0.0f) {
                ventOpenness -= VENT_SPEED * (float)deltaTime;
                if (ventOpenness < 0.0f) ventOpenness = 0.0f;
            }
        }

        // Promena temperature
        if (isACOn) {
            if (measuredTemp < (float)desiredTemp) {
                measuredTemp += TEMP_CHANGE_RATE * (float)deltaTime;
                if (measuredTemp > (float)desiredTemp) measuredTemp = (float)desiredTemp;
            }
            else if (measuredTemp > (float)desiredTemp) {
                measuredTemp -= TEMP_CHANGE_RATE * (float)deltaTime;
                if (measuredTemp < (float)desiredTemp) measuredTemp = (float)desiredTemp;
            }
        }

        // Punjenje lavora
        if (isACOn) {
            waterLevel += WATER_FILL_RATE * (float)deltaTime;
            if (waterLevel >= 1.0f) {
                waterLevel = 1.0f;
                basinFull = true;
                isACOn = false;
            }
        }

        glClear(GL_COLOR_BUFFER_BIT);

        // Zid
        drawRect(basicShader, VAOrect, 0.0f, 0.2f, 2.0f, 1.6f, 0.6f, 0.9f, 0.75f, 1.0f);
        // Pod

        drawRect(basicShader, VAOrect, 0.0f, -0.7f, 2.0f, 0.6f, 0.64f, 0.53f, 0.39f, 1.0f);
        // klima uredjaj
        // Glavno telo (belo)
        drawRect(basicShader, VAOrect, 0.0f, AC_Y, 0.8f, 0.2f, 0.95f, 0.95f, 0.95f, 1.0f);
        // Gornji okvir
        drawRect(basicShader, VAOrect, 0.0f, AC_Y + 0.1f, 0.82f, 0.02f, 0.7f, 0.7f, 0.7f, 1.0f);
        // Levi okvir
        drawRect(basicShader, VAOrect, -0.41f, AC_Y, 0.02f, 0.2f, 0.7f, 0.7f, 0.7f, 1.0f);
        // Desni okvir 
        drawRect(basicShader, VAOrect, 0.41f, AC_Y, 0.02f, 0.2f, 0.7f, 0.7f, 0.7f, 1.0f);
        // Donji okvir
        drawRect(basicShader, VAOrect, 0.0f, AC_Y - 0.1f, 0.82f, 0.02f, 0.7f, 0.7f, 0.7f, 1.0f);
        // Precaga 
        float ventY = AC_Y - 0.12f - ventOpenness * 0.08f;
        drawRect(basicShader, VAOrect, 0.0f, ventY, 0.7f, 0.03f, 0.85f, 0.85f, 0.85f, 1.0f);

        

        // lampica
        if (isACOn) {
            // crvena
            drawCircle(circleShader, VAOcirc, INDICATOR_X, INDICATOR_Y, 0.06f, 1.0f, 0.0f, 0.0f, 1.0f);
        }
        else {
            // Siva (ugasena)
            drawCircle(circleShader, VAOcirc, INDICATOR_X, INDICATOR_Y, 0.06f, 0.4f, 0.4f, 0.4f, 1.0f);
        }

        // ekrani
        float screen1X = -0.2f;
        float screen2X = 0.0f;
        float screen3X = 0.2f;
        float screenY = AC_Y + 0.02f;

        // Pozadine ekrana 
        drawRect(basicShader, VAOrect, screen1X, screenY, 0.12f, 0.1f, 0.1f, 0.1f, 0.1f, 1.0f);
        drawRect(basicShader, VAOrect, screen2X, screenY, 0.12f, 0.1f, 0.1f, 0.1f, 0.1f, 1.0f);
        drawRect(basicShader, VAOrect, screen3X, screenY, 0.12f, 0.1f, 0.1f, 0.1f, 0.1f, 1.0f);

        if (isACOn) {
            // zeljena
            drawTemperature(basicShader, VAOrect, circleShader, VAOcirc, desiredTemp, screen1X, screenY, 0.6f, 0.0f, 1.0f, 0.0f);
            // izmerena
            drawTemperature(basicShader, VAOrect, circleShader, VAOcirc, (int)round(measuredTemp), screen2X, screenY, 0.6f, 0.0f, 1.0f, 1.0f);

            if (desiredTemp > (int)round(measuredTemp)) {
                // vatra
                drawRect(basicShader, VAOrect, screen3X, screenY - 0.01f, 0.05f, 0.05f, 1.0f, 0.2f, 0.0f, 1.0f, 1.0f, 45.0f);
                drawRect(basicShader, VAOrect, screen3X, screenY, 0.035f, 0.035f, 1.0f, 0.6f, 0.0f, 1.0f, 1.0f, 45.0f);
                drawRect(basicShader, VAOrect, screen3X, screenY + 0.01f, 0.02f, 0.02f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f, 45.0f);
            }
            else if (desiredTemp < (int)round(measuredTemp)) {
                // pahulja
                float size = 0.06f;
                float thickness = 0.008f;

                drawRect(basicShader, VAOrect, screen3X, screenY, thickness, size, 0.6f, 0.8f, 1.0f, 1.0f, 1.0f, 0.0f);
                drawRect(basicShader, VAOrect, screen3X, screenY, size, thickness, 0.6f, 0.8f, 1.0f, 1.0f, 1.0f, 0.0f);
                drawRect(basicShader, VAOrect, screen3X, screenY, thickness, size, 0.6f, 0.8f, 1.0f, 1.0f, 1.0f, 45.0f);
                drawRect(basicShader, VAOrect, screen3X, screenY, thickness, size, 0.6f, 0.8f, 1.0f, 1.0f, 1.0f, -45.0f);

            }
            else {
                // kukica
                drawRect(basicShader, VAOrect, screen3X - 0.015f, screenY - 0.01f, 0.01f, 0.035f, 0.2f, 1.0f, 0.2f, 1.0f, 1.0f, -45.0f);

                drawRect(basicShader, VAOrect, screen3X + 0.015f, screenY + 0.005f, 0.01f, 0.06f, 0.2f, 1.0f, 0.2f, 1.0f, 1.0f, 35.0f);
            }
        }

        // lavor
        float basinX = 0.0f;
        float basinY = -0.5f;
        float basinW = 0.4f;
        float basinH = 0.25f;

        // Voda u lavoru
        if (waterLevel > 0.0f) {
            float waterHeight = waterLevel * (basinH - 0.04f);
            float waterY = basinY - basinH / 2 + waterHeight / 2 + 0.02f;
            drawRect(basicShader, VAOrect, basinX, waterY, basinW - 0.04f, waterHeight, 0.4f, 0.7f, 0.95f, 0.95f);
        }
        drawRect(basicShader, VAOrect, basinX, basinY, basinW, basinH, 0.8f, 0.9f, 0.95f, 0.7f);


        // ime i indeks
        if (nameTexture != 0) {
            drawTexture(texShader, VAOtex, nameTexture, 0.75f, -0.85f, 0.4f, 0.15f, 0.5f);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // Cleanup
    glDeleteVertexArrays(1, &VAOrect);
    glDeleteVertexArrays(1, &VAOcirc);
    glDeleteVertexArrays(1, &VAOtex);
    glDeleteProgram(basicShader);
    glDeleteProgram(circleShader);
    glDeleteProgram(texShader);
    if (cursor != nullptr) glfwDestroyCursor(cursor);
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
