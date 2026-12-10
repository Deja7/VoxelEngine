#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <iostream>
#include <cstdlib>
#include <ctime>
#include <vector>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "shader.h"
#include "timer.h"
#include "texture.h"
#include "textureDictionary.h"
#include "camera.h"
#include "chunk.h"
#include "mouseClickHandler.h"
#include "WaterRender.h"

using namespace std;

#define WIDTH 1920.f
#define HEIGHT 1080.f

void framebuffer_size_callback(GLFWwindow*, int width, int height) {
    glViewport(0, 0, width, height);
}

int choiceBlock = 1;

void processInput(GLFWwindow* window, Camera& camera, float delta) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    if (glfwGetKey(window, GLFW_KEY_M) == GLFW_PRESS) {
        if (glfwGetInputMode(window, GLFW_CURSOR) == GLFW_CURSOR_NORMAL)
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        else
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    }

    float cameraSpeed = 4.f * delta;
    if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS) cameraSpeed = 20.f * delta;

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        camera.pos += cameraSpeed * camera.front;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        camera.pos -= cameraSpeed * camera.front;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        camera.pos -= glm::normalize(glm::cross(camera.front, camera.up)) * cameraSpeed;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        camera.pos += glm::normalize(glm::cross(camera.front, camera.up)) * cameraSpeed;
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
        camera.pos += cameraSpeed * camera.up;
    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
        camera.pos -= cameraSpeed * camera.up;
    if (glfwGetKey(window, GLFW_KEY_P) == GLFW_PRESS)
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
}

void key_callback(GLFWwindow*, int key, int, int action, int) {
    if (key == GLFW_KEY_G && action == GLFW_PRESS) {
        choiceBlock++;
        if (choiceBlock > 8) choiceBlock -= 8;
    }
    if (key == GLFW_KEY_P && action == GLFW_PRESS)
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
}

float lastX = 400.0f, lastY = 300.0f;
bool firstMouse = true;
Camera camera;

void mouse_callback(GLFWwindow*, double xpos, double ypos) {
    float xf = static_cast<float>(xpos);
    float yf = static_cast<float>(ypos);
    if (firstMouse) {
        lastX = xf;
        lastY = yf;
        firstMouse = false;
    }
    float xoffset = xf - lastX;
    float yoffset = lastY - yf;
    lastX = xf;
    lastY = yf;

    float sensitivity = 0.5f;
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    camera.horizontal += xoffset;
    camera.vertical += yoffset;

    if (camera.vertical > 89.0f)
        camera.vertical = 89.0f;
    if (camera.vertical < -89.0f)
        camera.vertical = -89.0f;
}

MouseClickHandler mch;

void mouse_button_callback(GLFWwindow*, int button, int action, int) {
    if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS) {
        mch.rclick = true;
    }
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        mch.lclick = true;
    }
}

glm::vec3 lerp(glm::vec3 l, glm::vec3 r, float k) {
    glm::vec3 diff = r - l;
    return l + diff * k;
}

void updateSkyColor(float k, float fov, float* v, glm::vec3 bot, glm::vec3 top) {
    glm::vec3 B, T;
    float bk, tk;
    float angle = -asin(k);
    bk = (sin(angle - fov / 2) + 1) / 2;
    tk = (sin(angle + fov / 2) + 1) / 2;
    B = lerp(bot, top, bk);
    T = lerp(bot, top, tk);

    v[3] = B.x;
    v[4] = B.y;
    v[5] = B.z;

    v[9] = T.x;
    v[10] = T.y;
    v[11] = T.z;

    v[15] = T.x;
    v[16] = T.y;
    v[17] = T.z;

    v[21] = B.x;
    v[22] = B.y;
    v[23] = B.z;
}

int main() {
    srand(static_cast<unsigned int>(time(nullptr)));
    stbi_set_flip_vertically_on_load(true);

    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW\n";
        return -1;
    }
    glfwWindowHint(GLFW_SAMPLES, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    GLFWwindow* window = glfwCreateWindow(static_cast<int>(WIDTH), static_cast<int>(HEIGHT), "VoxelEngine", nullptr, nullptr);
    if (window == nullptr) {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cout << "Failed to initialize GLAD" << std::endl;
        glfwTerminate();
        return -1;
    }
    glViewport(0, 0, static_cast<GLsizei>(WIDTH), static_cast<GLsizei>(HEIGHT));
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetKeyCallback(window, key_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    {
        float screenVertices[] = {
            -1.f, -1.f, 0.f, 0.f, 0.f, 0.f,
            -1.f, 1.f, 0.f, 0.f, 0.f, 0.f,
            1.f, 1.f, 0.f, 0.f, 0.f, 0.f,
            1.f, -1.f, 0.f, 0.f, 0.f, 0.f
        };

        unsigned int screenIndices[] = {
            2, 1, 0,
            3, 2, 0
        };

        float cubeVertices[] = {
            -0.5f, -0.5f, -0.5f,
            0.5f, -0.5f, -0.5f,
            0.5f, -0.5f, 0.5f,
            -0.5f, -0.5f, 0.5f,
            -0.5f, 0.5f, -0.5f,
            0.5f, 0.5f, -0.5f,
            0.5f, 0.5f, 0.5f,
            -0.5f, 0.5f, 0.5f
        };

        unsigned int cubeIndices[] = {
            0, 4, 5,
            0, 5, 1,
            1, 5, 6,
            1, 6, 2,
            2, 6, 7,
            2, 7, 3,
            3, 7, 4,
            3, 4, 0,
            0, 2, 3,
            0, 1, 2,
            4, 7, 6,
            4, 6, 5
        };

        unsigned int oVAO = 0, oVBO = 0, oEBO = 0;

        glGenBuffers(1, &oVBO);
        glGenBuffers(1, &oEBO);
        glGenVertexArrays(1, &oVAO);

        glBindVertexArray(oVAO);
        glBindBuffer(GL_ARRAY_BUFFER, oVBO);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, oEBO);

        glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(cubeIndices), cubeIndices, GL_STATIC_DRAW);
        glBufferData(GL_ARRAY_BUFFER, sizeof(cubeVertices), cubeVertices, GL_STATIC_DRAW);

        GLsizei stride = 3 * sizeof(float);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, nullptr);
        glEnableVertexAttribArray(0);
        glBindVertexArray(0);

        TextureDictionary texDict;
        texDict.loadnames();
        texDict.loadfaces();

        TextureArray textures("assets/block/", ".png", texDict.names);

        Shader shader("vertex.glsl", "fragment.glsl");
        Shader skybox("screen.glsl", "skybox.glsl");
        Shader hoverOverlay("hoverVertex.glsl", "hoverFragment.glsl");
        Shader waterShader("waterVertex.glsl", "waterFragment.glsl");

        constexpr int LODS = 4;
        std::vector<World> worlds;
        worlds.reserve(LODS);
        for (int i = 0; i < LODS; i++) {
            worlds.emplace_back();
            worlds.back().lodL = i + 1;
            worlds.back().lodV = 1 << i;
        }

        glEnable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        unsigned int sVBO = 0, sEBO = 0, sVAO = 0;
        glGenBuffers(1, &sVBO);
        glGenBuffers(1, &sEBO);
        glGenVertexArrays(1, &sVAO);

        glBindVertexArray(sVAO);
        glBindBuffer(GL_ARRAY_BUFFER, sVBO);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sEBO);

        glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(screenIndices), screenIndices, GL_STATIC_DRAW);
        glBufferData(GL_ARRAY_BUFFER, sizeof(screenVertices), screenVertices, GL_DYNAMIC_DRAW);

        stride = 6 * sizeof(float);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, nullptr);
        glEnableVertexAttribArray(0);

        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(3 * sizeof(float)));
        glEnableVertexAttribArray(1);
        glBindVertexArray(0);

        Timer timer;
        Timer tickTimer;
        int fps = 0;

        glEnable(GL_CULL_FACE);
        glEnable(GL_MULTISAMPLE);
        float dayTime = 3.14f / 2.0f;
        glm::vec3 sun = 1600.f * glm::normalize(glm::vec3(cos(dayTime), sin(dayTime), 0.f));

        WaterRender water;

        shader.use();
        shader.setVec3("sunPos", sun);
        while (!glfwWindowShouldClose(window)) {
            timer.use();
            dayTime += timer.deltaS() / 10.f;
            sun = glm::normalize(glm::vec3(cos(dayTime), sin(dayTime), 0.f));

            fps++;

            glm::mat4 model = glm::mat4(1.f);
            glm::mat4 view = camera.getViewMatrix();
            glm::mat4 projection = glm::perspective(glm::radians(80.f), WIDTH / HEIGHT, 0.1f, 10000.f);

            glClearColor(0.f, 0.f, 0.f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            skybox.use();
            skybox.setVec3("sun", sun);
            skybox.setVec3("front", camera.front);
            skybox.setMat4("rot", model);
            updateSkyColor(camera.front.y, 80.f, screenVertices, glm::vec3(12 / 255.f, 6 / 255.f, 69 / 255.f), glm::vec3(49 / 255.f, 184 / 255.f, 214 / 255.f));
            glBindVertexArray(sVAO);
            glBindBuffer(GL_ARRAY_BUFFER, sVBO);
            glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(screenVertices), screenVertices);
            glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);
            glBindVertexArray(0);
            glClear(GL_DEPTH_BUFFER_BIT);

            shader.use();
            shader.setVec3("sunPos", sun);
            shader.setMat4("model", model);
            shader.setMat4("view", view);
            shader.setMat4("projection", projection);
            shader.setVec3("center", camera.pos);

            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D_ARRAY, textures.ID);
            shader.setInt("textures", 0);
            for (int i = 0; i < LODS; i++) {
                worlds[static_cast<size_t>(i)].manageThreads(texDict, LODS);
                int lodScale = 1 << i;
                shader.setInt("slod", lodScale);
                glBindVertexArray(worlds[static_cast<size_t>(i)].wVAO);
                for (int x = -worlds[static_cast<size_t>(i)].radius + 1; x < worlds[static_cast<size_t>(i)].radius - 1; x++) {
                    for (int y = MINY + 1; y < MAXY - 1; y++) {
                        for (int z = -worlds[static_cast<size_t>(i)].radius + 1; z < worlds[static_cast<size_t>(i)].radius - 1; z++) {
                            if (i > 0 && x > -worlds[static_cast<size_t>(i)].radius / 2 && x < worlds[static_cast<size_t>(i)].radius / 2 - 1 && z > -worlds[static_cast<size_t>(i)].radius / 2 && z < worlds[static_cast<size_t>(i)].radius / 2 - 1) continue;
                            glm::ivec3 cpos(x, y, z);
                            cpos += glm::ivec3(camera.pos) / 16 / lodScale;
                            glm::vec3 chunkPos = cpos * lodScale * 16;
                            glm::vec4 transformed = projection * view * model * glm::vec4(chunkPos, 1.0f);
                            if (transformed.z < -16) continue;
                            const RenderChunk& current = worlds[static_cast<size_t>(i)].getRenderAt(cpos);
                            if (!current.ready || current.gpuSlot < 0 || current.faceCount == 0) continue;

                            glm::ivec3 chpos(x, y, z);
                            chpos *= lodScale;
                            chpos += glm::ivec3(camera.pos) / 16 / lodScale * lodScale;

                            shader.setVec3("chunkOffset", chpos);
                            glDrawArraysInstancedBaseInstance(
                                GL_TRIANGLE_STRIP,
                                0,
                                4,
                                current.faceCount,
                                static_cast<GLuint>(MAXV * current.gpuSlot)
                            );
                        }
                    }
                }
            }
            glBindVertexArray(0);

            camera.updateLookAtBlock(worlds[0]);

            if (camera.hasHit) {
                hoverOverlay.use();
                hoverOverlay.setVec3("globalPos", glm::vec3(camera.hoverGlobalPos));
                hoverOverlay.setVec3("localPos", glm::vec3(camera.hoverLocalPos));
                hoverOverlay.setMat4("model", model);
                hoverOverlay.setMat4("view", view);
                hoverOverlay.setMat4("projection", projection);
                hoverOverlay.setFloat("timeK", 1.06f + static_cast<float>(sin(glfwGetTime() * 4.0)) * 0.02f);

                glBindVertexArray(oVAO);
                glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, nullptr);
                glBindVertexArray(0);
            }

            waterShader.use();
            waterShader.setMat4("model", model);
            waterShader.setMat4("view", view);
            waterShader.setMat4("projection", projection);
            waterShader.setFloat("timeK", static_cast<float>(glfwGetTime() * 4.0));
            waterShader.setVec3("sunPos", sun);
            water.draw();

            if (mch.lclick) {
                mch.lclick = false;
                if (camera.hasHit) {
                    worlds[0].updateBlock(camera.hoverGlobalPos, camera.hoverLocalPos, 0, texDict);
                }
            }

            if (mch.rclick) {
                mch.rclick = false;
                if (camera.hasHit && camera.hasPlace) {
                    cout << choiceBlock << "\n";
                    worlds[0].updateBlock(camera.placeGlobalPos, camera.placeLocalPos, choiceBlock, texDict);
                }
            }

            processInput(window, camera, timer.deltaS());
            glfwSwapBuffers(window);
            glfwPollEvents();

            if (tickTimer.getElapsed() > 1.0f) {
                tickTimer.use();
                std::cout << "fps: " << fps << "\n";
                fps = 0;

                std::cout << camera.pos.x << " " << camera.pos.y << " " << camera.pos.z << "\n";
            }
        }

        glDeleteVertexArrays(1, &oVAO);
        glDeleteBuffers(1, &oVBO);
        glDeleteBuffers(1, &oEBO);
        glDeleteVertexArrays(1, &sVAO);
        glDeleteBuffers(1, &sVBO);
        glDeleteBuffers(1, &sEBO);
    }

    glfwTerminate();
    return 0;
}
