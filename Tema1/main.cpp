#include <glew.h>
#include <freeglut.h>
#include <SOIL.h>
#include <cmath>
#include <cstdio>

constexpr float pi = 3.14159265f;

constexpr int initial_window_width = 800;
constexpr int initial_window_height = 450;
constexpr int window_position_x = 100;
constexpr int window_position_y = 100;

constexpr float skybox_size = 500.0f;
constexpr float terrain_step = 5.0f;

constexpr float initial_camera_x = 0.0f;
constexpr float initial_camera_y = -430.0f;
constexpr float initial_camera_z = 0.0f;

constexpr float initial_look_x = 0.0f;
constexpr float initial_look_y = -430.0f;
constexpr float initial_look_z = 0.0f;

constexpr float initial_yaw = -90.0f;
constexpr float initial_pitch = 0.0f;

constexpr float default_movement_speed = 1.5f;
constexpr float mouse_sensitivity = 0.05f;
constexpr float max_pitch = 89.0f;
constexpr float min_pitch = -89.0f;

constexpr int num_skybox_textures = 6;

namespace
{
    int width = initial_window_width;
    int height = initial_window_height;

    float camera_x = initial_camera_x;
    float camera_y = initial_camera_y;
    float camera_z = initial_camera_z;

    float look_x = initial_look_x;
    float look_y = initial_look_y;
    float look_z = initial_look_z;

    float yaw = initial_yaw;
    float pitch = initial_pitch;

    float movement_speed = default_movement_speed;

    bool keys[256]{};
    int last_mouse_x = initial_window_width / 2;
    int last_mouse_y = initial_window_height / 2;

    GLuint skybox_textures[num_skybox_textures]{};

    GLuint load_texture(const char* filename)
    {
        const GLuint id = SOIL_load_OGL_texture(
            filename,
            SOIL_LOAD_AUTO,
            SOIL_CREATE_NEW_ID,
            SOIL_FLAG_MIPMAPS | SOIL_FLAG_INVERT_Y | SOIL_FLAG_NTSC_SAFE_RGB | SOIL_FLAG_COMPRESS_TO_DXT
        );

        if (!id)
        {
            printf("SOIL loading error: '%s', filename: %s\n", SOIL_last_result(), filename);
        }

        return id;
    }

    void set_texture_parameters(const GLint wrap_s, const GLint wrap_t)
    {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap_s);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap_t);
    }

    void update_look_at()
    {
        if (pitch > max_pitch) pitch = max_pitch;
        if (pitch < min_pitch) pitch = min_pitch;

        float yaw_rad = yaw * pi / 180.0f;
        float pitch_rad = pitch * pi / 180.0f;
        float cos_pitch = cosf(pitch_rad);

        look_x = camera_x + cosf(yaw_rad) * cos_pitch;
        look_y = camera_y + sinf(pitch_rad);
        look_z = camera_z + sinf(yaw_rad) * cos_pitch;
    }

    float get_terrain_height(const float x, const float z)
    {
        float height = 0.0f;
        float dist1 = sqrtf((x - 50) * (x - 50) + (z - 50) * (z - 50));
        height += 30.0f * expf(-dist1 * dist1 / 5000.0f);

        float dist2 = sqrtf((x + 100) * (x + 100) + (z + 80) * (z + 80));
        height += 45.0f * expf(-dist2 * dist2 / 8000.0f);

        float dist3 = sqrtf((x - 80) * (x - 80) + (z + 120) * (z + 120));
        height += 25.0f * expf(-dist3 * dist3 / 4000.0f);

        return height;
    }

    void draw_quad(
        const float x1, const float y1, const float z1,
        const float x2, const float y2, const float z2,
        const float x3, const float y3, const float z3,
        const float x4, const float y4, const float z4,
        const float u1 = 0.0f, const float v1 = 0.0f,
        const float u2 = 1.0f, const float v2 = 1.0f
    )
    {
        const float ux = x2 - x1;
        const float uy = y2 - y1;
        const float uz = z2 - z1;

        const float vx = x4 - x1;
        const float vy = y4 - y1;
        const float vz = z4 - z1;

        float nx = (uy * vz) - (uz * vy);
        float ny = (uz * vx) - (ux * vz);
        float nz = (ux * vy) - (uy * vx);

        const float length = sqrtf(nx * nx + ny * ny + nz * nz);
        if (length > 0.0f)
        {
            nx /= length;
            ny /= length;
            nz /= length;
        }

        glBegin(GL_QUADS);
        glNormal3f(nx, ny, nz);

        glTexCoord2f(u1, v1); glVertex3f(x1, y1, z1);
        glTexCoord2f(u2, v1); glVertex3f(x2, y2, z2);
        glTexCoord2f(u2, v2); glVertex3f(x3, y3, z3);
        glTexCoord2f(u1, v2); glVertex3f(x4, y4, z4);

        glEnd();
    }

    void init_scene()
    {
        const char* skybox_files[] = {
            "E:\\Facultate\\Sisteme_de_Prelucare_Grafica\\Tema1\\negx.jpg",
            "E:\\Facultate\\Sisteme_de_Prelucare_Grafica\\Tema1\\negy.jpg",
            "E:\\Facultate\\Sisteme_de_Prelucare_Grafica\\Tema1\\negz.jpg",
            "E:\\Facultate\\Sisteme_de_Prelucare_Grafica\\Tema1\\posx.jpg",
            "E:\\Facultate\\Sisteme_de_Prelucare_Grafica\\Tema1\\posy.jpg",
            "E:\\Facultate\\Sisteme_de_Prelucare_Grafica\\Tema1\\posz.jpg"
        };

        for (int i = 0; i < num_skybox_textures; i++)
        {
            skybox_textures[i] = load_texture(skybox_files[i]);
        }

        glEnable(GL_LIGHTING);
        glEnable(GL_LIGHT0);
        glEnable(GL_LIGHT1);

        GLfloat light0_position[] = { 0.0f, 200.0f, 0.0f, 0.0f };
        GLfloat light0_ambient[] = { 0.6f, 0.6f, 0.6f, 1.0f };
        GLfloat light0_diffuse[] = { 1.0f, 1.0f, 0.95f, 1.0f };
        GLfloat light0_specular[] = { 0.5f, 0.5f, 0.5f, 1.0f };

        glLightfv(GL_LIGHT0, GL_POSITION, light0_position);
        glLightfv(GL_LIGHT0, GL_AMBIENT, light0_ambient);
        glLightfv(GL_LIGHT0, GL_DIFFUSE, light0_diffuse);
        glLightfv(GL_LIGHT0, GL_SPECULAR, light0_specular);

        GLfloat global_ambient[] = { 0.5f, 0.5f, 0.5f, 1.0f };
        glLightModelfv(GL_LIGHT_MODEL_AMBIENT, global_ambient);

        GLfloat mat_ambient[] = { 0.5f, 0.5f, 0.5f, 1.0f };
        GLfloat mat_diffuse[] = { 0.9f, 0.9f, 0.9f, 1.0f };
        GLfloat mat_specular[] = { 0.1f, 0.1f, 0.1f, 1.0f };
        GLfloat mat_shininess[] = { 4.0f };

        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, mat_ambient);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, mat_diffuse);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, mat_specular);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, mat_shininess);

        update_look_at();
    }

    void draw_world()
    {
        glPushMatrix();
        glPushAttrib(GL_ALL_ATTRIB_BITS);

        glEnable(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        const float v[6][4][3] = {
            { {-skybox_size, -skybox_size,  skybox_size}, {-skybox_size, -skybox_size, -skybox_size}, {-skybox_size,  skybox_size, -skybox_size}, {-skybox_size,  skybox_size,  skybox_size} },
            { {-skybox_size, -skybox_size,  skybox_size}, { skybox_size, -skybox_size,  skybox_size}, { skybox_size, -skybox_size, -skybox_size}, {-skybox_size, -skybox_size, -skybox_size} },
            { {-skybox_size, -skybox_size, -skybox_size}, { skybox_size, -skybox_size, -skybox_size}, { skybox_size,  skybox_size, -skybox_size}, {-skybox_size,  skybox_size, -skybox_size} },
            { { skybox_size, -skybox_size, -skybox_size}, { skybox_size, -skybox_size,  skybox_size}, { skybox_size,  skybox_size,  skybox_size}, { skybox_size,  skybox_size, -skybox_size} },
            { {-skybox_size,  skybox_size, -skybox_size}, { skybox_size,  skybox_size, -skybox_size}, { skybox_size,  skybox_size,  skybox_size}, {-skybox_size,  skybox_size,  skybox_size} },
            { { skybox_size, -skybox_size,  skybox_size}, {-skybox_size, -skybox_size,  skybox_size}, {-skybox_size,  skybox_size,  skybox_size}, { skybox_size,  skybox_size,  skybox_size} }
        };

        glDisable(GL_LIGHTING);
        for (int i = 0; i < 6; i++)
        {
            if (i == 1) continue;

            glBindTexture(GL_TEXTURE_2D, skybox_textures[i]);
            draw_quad(
                v[i][0][0], v[i][0][1], v[i][0][2],
                v[i][1][0], v[i][1][1], v[i][1][2],
                v[i][2][0], v[i][2][1], v[i][2][2],
                v[i][3][0], v[i][3][1], v[i][3][2],
                1.0f, 0.0f, 0.0f, 1.0f
            );
        }

        glEnable(GL_LIGHTING);
        glBindTexture(GL_TEXTURE_2D, skybox_textures[1]);

        for (float x = -skybox_size; x < skybox_size; x += terrain_step)
        {
            for (float z = -skybox_size; z < skybox_size; z += terrain_step)
            {
                float x1 = x;
                float z1 = z;
                float x2 = x + terrain_step;
                float z2 = z;
                float x3 = x + terrain_step;
                float z3 = z + terrain_step;
                float x4 = x;
                float z4 = z + terrain_step;

                float y1 = -skybox_size + get_terrain_height(x1, z1);
                float y2 = -skybox_size + get_terrain_height(x2, z2);
                float y3 = -skybox_size + get_terrain_height(x3, z3);
                float y4 = -skybox_size + get_terrain_height(x4, z4);

                float u1 = (x1 + skybox_size) / (2.0f * skybox_size);
                float v1 = (skybox_size - z1) / (2.0f * skybox_size);

                float u2 = (x2 + skybox_size) / (2.0f * skybox_size);
                float v2 = (skybox_size - z4) / (2.0f * skybox_size);

                float ux = x2 - x1;
                float uy = y2 - y1;
                float uz = z2 - z1;

                float vx = x4 - x1;
                float vy = y4 - y1;
                float vz = z4 - z1;

                float nx = (uy * vz) - (uz * vy);
                float ny = (uz * vx) - (ux * vz);
                float nz = (ux * vy) - (uy * vx);

                float length = sqrtf(nx * nx + ny * ny + nz * nz);
                if (length > 0.0f)
                {
                    nx /= length;
                    ny /= length;
                    nz /= length;
                }

                glBegin(GL_QUADS);
                glNormal3f(nx, ny, nz);
                glTexCoord2f(u1, v1); glVertex3f(x1, y1, z1);
                glTexCoord2f(u2, v1); glVertex3f(x2, y2, z2);
                glTexCoord2f(u2, v2); glVertex3f(x3, y3, z3);
                glTexCoord2f(u1, v2); glVertex3f(x4, y4, z4);
                glEnd();
            }
        }

        glDisable(GL_TEXTURE_2D);
        glPopAttrib();
        glPopMatrix();
    }

    void update_movement()
    {
        const float camera_speed = movement_speed;
        float yaw_rad = yaw * pi / 180.0f;
        float forward_x = cosf(yaw_rad);
        float forward_z = sinf(yaw_rad);
        float strafe_x = sinf(yaw_rad);
        float strafe_z = -cosf(yaw_rad);

        if (keys['w'] || keys['W']) { camera_x += forward_x * camera_speed; camera_z += forward_z * camera_speed; }
        if (keys['s'] || keys['S']) { camera_x -= forward_x * camera_speed; camera_z -= forward_z * camera_speed; }
        if (keys['a'] || keys['A']) { camera_x -= strafe_x * camera_speed; camera_z -= strafe_z * camera_speed; }
        if (keys['d'] || keys['D']) { camera_x += strafe_x * camera_speed; camera_z += strafe_z * camera_speed; }
        if (keys['q'] || keys['Q']) { camera_y += camera_speed; }
        if (keys['e'] || keys['E']) { camera_y -= camera_speed; }

        update_look_at();
    }

    void display()
    {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glClearColor(0.53f, 0.81f, 0.92f, 1.0f);

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        gluLookAt(camera_x, camera_y, camera_z, look_x, look_y, look_z, 0, 1, 0);

        draw_world();

        glutSwapBuffers();
    }

    void reshape(const int w, const int h)
    {
        width = w;
        height = h;
        glViewport(0, 0, w, h);
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        gluPerspective(45.0, static_cast<double>(w) / static_cast<double>(h), 0.1, 2000.0);
        glMatrixMode(GL_MODELVIEW);
    }

    void keyboard(const unsigned char key, int, int)
    {
        if (key == 27) glutLeaveMainLoop();
        else keys[key] = true;
    }

    void keyboard_up(const unsigned char key, int, int)
    {
        keys[key] = false;
    }

    void mouse_move(const int x, const int y)
    {
        const int center_x = width / 2;
        const int center_y = height / 2;

        const float x_offset = (static_cast<float>(x) - static_cast<float>(center_x)) * mouse_sensitivity;
        const float y_offset = (static_cast<float>(center_y) - static_cast<float>(y)) * mouse_sensitivity;

        yaw += x_offset;
        pitch += y_offset;

        if (pitch > max_pitch) pitch = max_pitch;
        if (pitch < min_pitch) pitch = min_pitch;

        update_look_at();
        glutWarpPointer(center_x, center_y);
    }

    void timer(int value)
    {
        update_movement();
        glutPostRedisplay();
        glutTimerFunc(16, timer, 0);
    }
}

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(initial_window_width, initial_window_height);
    glutInitWindowPosition(window_position_x, window_position_y);
    glutCreateWindow("3D Scene");

    glewExperimental = GL_TRUE;
    glewInit();

    init_scene();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutKeyboardUpFunc(keyboard_up);
    glutPassiveMotionFunc(mouse_move);
    glutTimerFunc(16, timer, 0);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_NORMALIZE);

    glutSetCursor(GLUT_CURSOR_NONE);
    glutMainLoop();

    return 0;
}