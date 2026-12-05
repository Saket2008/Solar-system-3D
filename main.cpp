#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <cmath>
#include <vector>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
using namespace std;

const double PI = 3.14159265f;
const double G = 0.6f;
const float C = 20.0f;   // speed of light, in our units

struct Engine {
    GLFWwindow* window;
    int WIDTH = 800, HEIGHT = 600;

    // where the camera sits, as angles around the middle
    float yaw = 0.0f;      // left and right
    float pitch = 0.5f;    // up and down
    float dist = 725.0f;   // how far back

    Engine() {
        // wake up GLFW
        if (!glfwInit()) {
            cerr << "glfw didn't start" << endl;
            exit(EXIT_FAILURE);
        }

        // ask the operating system for a window
        window = glfwCreateWindow(WIDTH, HEIGHT, "my solar system", nullptr, nullptr);
        if (!window) {
            cerr << "no window for you" << endl;
            glfwTerminate();
            exit(EXIT_FAILURE);
        }

        // point every future drawing command at this window
        glfwMakeContextCurrent(window);
        glewInit();

        // one frame per screen refresh, usually 60 a second
        glfwSwapInterval(1);

        int fbWidth, fbHeight;
        glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
        glViewport(0, 0, fbWidth, fbHeight);
    }

    // this runs once per frame
    void run() {
        // wipe the colours and the depth
        glClearColor(0.05f, 0.05f, 0.08f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST);

        // keys move the camera
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) yaw -= 0.02f;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) yaw += 0.02f;
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) pitch += 0.02f;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) pitch -= 0.02f;
        if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) dist -= 5.0f;
        if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) dist += 5.0f;
        pitch = glm::clamp(pitch, -1.5f, 1.5f);

        // perspective: far away things look smaller
        glm::mat4 projection = glm::perspective(glm::radians(45.0f), (float)WIDTH / HEIGHT, 1.0f, 5000.0f);
        glMatrixMode(GL_PROJECTION);
        glLoadMatrixf(glm::value_ptr(projection));

        // the camera: where it is, what it looks at, which way is up
        glm::vec3 eye(dist * cos(pitch) * sin(yaw), dist * sin(pitch), dist * cos(pitch) * cos(yaw));
        glm::mat4 view = glm::lookAt(eye, glm::vec3(0, 0, 0), glm::vec3(0, 1, 0));
        glMatrixMode(GL_MODELVIEW);
        glLoadMatrixf(glm::value_ptr(view));
    }
};

struct Planet{
    float x, y, z;
    float vx, vy, vz;
    float r;
    float m;
    float cr, cg, cb;
};

void drawCircle(float cx, float cy, float r){
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx,cy);
    float ang = 0.0f; 
    while (ang < 2*PI){
        glVertex2f(cx + r*cos(ang), cy + r*sin(ang));
        ang = ang + (PI/32);
    }
    glEnd();
};

// one point on a sphere: theta goes top to bottom, phi goes around
void spherePoint(const Planet& p, float theta, float phi, glm::vec3 toSun) {
    float x = sin(theta) * cos(phi);
    float y = cos(theta);
    float z = sin(theta) * sin(phi);

    // how much this bit of surface faces the sun
    float light = 1.0f;   // the sun lights itself
    if (glm::length(toSun) > 0) {
        float facing = glm::dot(glm::vec3(x, y, z), glm::normalize(toSun));
        light = 0.15f + 0.85f * fmax(facing, 0.0f);
    }

    glColor3f(p.cr * light, p.cg * light, p.cb * light);
    glVertex3f(p.x + p.r * x, p.y + p.r * y, p.z + p.r * z);
}

void drawSphere(const Planet& p, const Planet& sun) {
    int stacks = 20, slices = 30;
    glm::vec3 toSun(sun.x - p.x, sun.y - p.y, sun.z - p.z);

    for (int i = 0; i < stacks; i++) {
        float theta1 = PI * i / stacks;         // this ring
        float theta2 = PI * (i + 1) / stacks;   // the ring below it

        glBegin(GL_TRIANGLE_STRIP);
        for (int j = 0; j <= slices; j++) {
            float phi = 2.0f * PI * j / slices;
            spherePoint(p, theta1, phi, toSun);
            spherePoint(p, theta2, phi, toSun);
        }
        glEnd();
    }
}

// how high the grid sits at (x, z)
float gridHeight(float x, float z, const std::vector<Planet>& planets) {
    float y = -150.0f;
    for (auto& p : planets) {
        float dx = x - p.x;
        float dz = z - p.z;
        float r = sqrt(dx * dx + dz * dz);

        float rs = 2.0f * G * p.m / (C * C);   // Schwarzschild radius
        if (r < rs) r = rs;                     // the formula stops at rs

        y += 2.0f * sqrt(rs * (r - rs));        // Flamm's paraboloid
    }
    return y;
}

void drawGrid(const std::vector<Planet>& planets) {
    glColor3f(0.3f, 0.3f, 0.36f);
    for (int i = -400; i <= 400; i += 40) {
        glBegin(GL_LINE_STRIP);   // a line going back
        for (int k = -400; k <= 400; k += 10) {
            glVertex3f(i, gridHeight(i, k, planets), k);
        }
        glEnd();

        glBegin(GL_LINE_STRIP);   // a line going across
        for (int k = -400; k <= 400; k += 10) {
            glVertex3f(k, gridHeight(k, i, planets), i);
        }
        glEnd();
    }
}

std::vector<Planet> planets = {
    //    x  y     z    vx   vy    vz   r     m    cr    cg    cb
    {    0, 0,    0,  0.0, 0.0,  0.0, 40, 4000, 1.00, 0.78, 0.25 }, // sun
    {  140, 0,    0,  0.0, 0.0,  4.1, 16,   20, 0.35, 0.62, 1.00 }, // earth
    { -160, 0, -160,  2.3, 0.0, -2.3, 12,   12, 0.90, 0.38, 0.24 }, // mars
    { -170, 0,  170, -2.2, 0.6, -2.2, 14,   14, 0.70, 0.55, 1.00 }, // jupiter
};

int main() {
    Engine engine;

    // keep going until someone closes the window
    while (!glfwWindowShouldClose(engine.window)) {
        engine.run();
        drawGrid(planets);

        //Every acceleration gets worked out before anything moves. 
        //Otherwise planets later in the list would feel the others after they'd already moved.
        //Hence we are using two different loops
        for (auto& p : planets) {
                float ax = 0, ay = 0, az = 0;

            for (auto& other : planets) {
                if (&other == &p) continue;   // a planet doesn't pull itself

                float dx = other.x - p.x;
                float dy = other.y - p.y;
                float dz = other.z - p.z;
                float r2 = dx * dx + dy * dy + dz * dz + 25.0f; //25 is added to avoid 0 (softening)
                float r = sqrt(r2);

                float a = G * other.m / r2;
                ax += a * dx / r;
                ay += a * dy / r;
                az += a * dz / r;
            }

            p.vx += ax;
            p.vy += ay;
            p.vz += az;
        };

        for (auto& p : planets) {
            p.x += p.vx;
            p.y += p.vy;
            p.z += p.vz;

            //glColor3f(p.cr, p.cg, p.cb);
            drawSphere(p, planets[0]);
        }

        glfwSwapBuffers(engine.window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
