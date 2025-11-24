// REFERENCES:
// https://en.wikipedia.org/wiki/Philo_Farnsworth
// https://stackoverflow.com/questions/596216/formula-to-determine-perceived-brightness-of-rgb-color
// https://scratchapixel.com/lessons/digital-imaging/digital-images/display-image-to-screen.html

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <assert.h>
#include <errno.h>
#include <string.h>
#include "stb_image.h"

#define SCALE 100
#define SCREEN_WIDTH 20*SCALE
#define SCREEN_HEIGHT 9*SCALE
#define SCREEN_TITLE "PHILO"

#define BLACK (Color){0, 0, 0, 255}

typedef struct {
    GLFWwindow *window;
} CGLW;

static CGLW state = {0};

typedef struct {
    unsigned char r,g,b,a;
} Color;

typedef struct {
    float x,y,z,w;
}Vec4;

typedef struct {
    unsigned int id;
} Shader;

typedef struct {
    unsigned char* data;
    int width, height, channels;
} Image;

Image LoadImage(const char* filepath)
{
    Image image = {0};
    stbi_set_flip_vertically_on_load(true);
    unsigned char *data = stbi_load(filepath, &image.width, &image.height, &image.channels, 4);
    if (data)
    {
        image.data = data;
        image.channels = 4;
    }
    else
    {
        fprintf(stderr, "ERROR: failed to load image %s\n", filepath);
    }
    return image;
}

void ToGrayscale(Image *image)
{
    int total_pixels = image->width * image->height;
    unsigned char *new_data = malloc(sizeof(unsigned char) * total_pixels);
    assert(new_data);
    for (int i = 0; i < total_pixels; i++)
    {
        int rgba_pos = i * 4;
        if (image->data == NULL) {
            fprintf(stderr, "ERROR: Image data is NULL in ToGrayscale.\n");
            free(new_data);
            return;
        }
        float r = image->data[rgba_pos + 0] / 255.0f;
        float g = image->data[rgba_pos + 1] / 255.0f;
        float b = image->data[rgba_pos + 2] / 255.0f;
        float gray = r * 0.299f + g * 0.587f + b * 0.114f;
        new_data[i] = (unsigned char)(gray * 255.0f);
    }

    free(image->data);
    image->data = new_data;
    image->channels = 1;
}

void FreeImage(Image image)
{
    free(image.data);
    memset(&image, 0, sizeof(image));
}

const char* read_file(const char* file_path)
{
    assert(file_path != NULL);
    FILE *file = fopen(file_path, "rb");
    if(file == NULL)
    {
        fprintf(stderr, "ERROR: could not open file %s because %s\n", file_path, strerror(errno));
        return NULL;
    }
    if(fseek(file, 0L, SEEK_END) < 0)
    {
        fclose(file);
        return NULL;
    }
    long file_size = ftell(file);
    if(file_size < 0)
    {
        fclose(file);
        return NULL;
    }
    if(fseek(file, 0L, SEEK_SET) < 0)
    {
        fclose(file);
        return NULL;
    }
    char* buffer = (char*) malloc(file_size + 1);
    if(buffer == NULL)
    {
        fclose(file);
        return NULL;
    }
    size_t read_bytes = fread(buffer, sizeof(char), file_size, file);
    if(read_bytes != (size_t) file_size)
    {
        free(buffer);
        fclose(file);
        fprintf(stderr, "failed to read all bytes of %s, expected: %zu but read %zu\n", file_path, (size_t)file_size, read_bytes);
        return NULL;
    }
    *(buffer+file_size) = '\0';
    fclose(file);
    return buffer;
}

Shader LoadShader(const char* vert_path, const char* frag_path)
{
    Shader shader = {0};
    const char* vert_shader_src = read_file(vert_path);
    if (!vert_shader_src) { return shader; }
    const char* frag_shader_src = read_file(frag_path);
    if (!frag_shader_src) { free((char*)vert_shader_src); return shader; }

    GLuint vertex, fragment;
    GLint success;
#define BUF_SIZE 512
    char info_log[BUF_SIZE];
    vertex = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertex, 1, &vert_shader_src, NULL);
    glCompileShader(vertex);
    glGetShaderiv(vertex, GL_COMPILE_STATUS, &success);
    if(!success)
    {
        glGetShaderInfoLog(vertex, BUF_SIZE, NULL, info_log);
        fprintf(stderr,"ERROR: SHADER::VERTEX::COMPILATION_FAILED\n%s\n",info_log);
    }
    fragment = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment, 1, &frag_shader_src, NULL);
    glCompileShader(fragment);
    glGetShaderiv(fragment, GL_COMPILE_STATUS, &success);
    if(!success)
    {
        glGetShaderInfoLog(fragment, BUF_SIZE, NULL, info_log);
        fprintf(stderr,"ERROR: SHADER::FRAGMENT::COMPILATION_FAILED\n%s\n",info_log);
    }
    shader.id = glCreateProgram();
    glAttachShader(shader.id, vertex);
    glAttachShader(shader.id, fragment);
    glLinkProgram(shader.id);
    glGetProgramiv(shader.id, GL_LINK_STATUS, &success);
    if(!success)
    {
        glGetProgramInfoLog(shader.id, 512, NULL, info_log);
        fprintf(stderr,"ERROR: SHADER::PROGRAM::LINKING_FAILED\n%s\n",info_log);
    }

    glDeleteShader(vertex);
    glDeleteShader(fragment);
    free((char*)vert_shader_src);
    free((char*)frag_shader_src);
    return shader;
#undef BUF_SIZE
}

void UseShader(Shader shader)
{
    glUseProgram(shader.id);
}

void framebuffer_size_callback(GLFWwindow *window, int width, int height)
{
    assert(window);
    glViewport(0, 0, width, height);
}

void process_input(GLFWwindow *window)
{
    assert(window);
    if(glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
    {
        glfwSetWindowShouldClose(window, true);
    }
}

void InitWindow(int width, int height, const char* title)
{
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    state.window = glfwCreateWindow(width, height, title, NULL, NULL);
    if(state.window == NULL)
    {
        fprintf(stderr,"Failed to create GLFW window\n");
        glfwTerminate();
        exit(1);
    }
    glfwMakeContextCurrent(state.window);
    if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        fprintf(stderr,"Failed to initialize GLAD\n");
        glfwTerminate();
        exit(1);
    }
    glViewport(0, 0, width, height);
    glfwSetFramebufferSizeCallback(state.window, framebuffer_size_callback);
}

bool WindowShouldClose(void)
{
    assert(state.window);
    return glfwWindowShouldClose(state.window);
}

void CloseWindow(void)
{
    glfwTerminate();
}

void BeginDrawing(void)
{
    assert(state.window);
    process_input(state.window);
}

void EndDrawing(void)
{
    assert(state.window);
    glfwSwapBuffers(state.window);
    glfwPollEvents();
}

Vec4 normalize_color(Color color)
{
    return (Vec4) {
        .x = color.r / 255.0f,
        .y = color.g / 255.0f,
        .z = color.b / 255.0f,
        .w = color.a / 255.0f,
    };
}

void ClearBackground(Color color)
{
    assert(state.window);
    Vec4 norm = normalize_color(color);
    glClearColor(norm.x, norm.y, norm.z, norm.w);
    glClear(GL_COLOR_BUFFER_BIT);
}

int main(int argc, char** argv)
{
    if(argc < 2)
    {
        fprintf(stderr, "ERROR: not enough arguements passed in program\n");
        fprintf(stderr, "Usage: philo path/to/image\n");
        return -1;
    }
    float vertices[] = {
        // positions (Full screen quad -0.5 to 0.5) // colors          // texture coords
        0.5f,  0.5f, 0.0f, 1.0f, 0.0f, 0.0f,   1.0f, 1.0f,    // top right
        0.5f, -0.5f, 0.0f, 0.0f, 1.0f, 0.0f,   1.0f, 0.0f,    // bottom right
        -0.5f, -0.5f, 0.0f, 0.0f, 0.0f, 1.0f,   0.0f, 0.0f,    // bottom left
        -0.5f,  0.5f, 0.0f, 1.0f, 1.0f, 0.0f,   0.0f, 1.0f     // top left
    };

    unsigned int indices[] = {
        0, 1, 3,    // first triangle
        1, 2, 3     // second triangle
    };

    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, SCREEN_TITLE);

    Image image = LoadImage(argv[1]);
    if(!image.data)
    {
        glfwTerminate();
        return -1;
    }
    unsigned int color_texture;
    glGenTextures(1, &color_texture);
    glBindTexture(GL_TEXTURE_2D, color_texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, image.width, image.height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image.data);
    glGenerateMipmap(GL_TEXTURE_2D);

    ToGrayscale(&image);

    unsigned int grayscale_texture;
    glGenTextures(1, &grayscale_texture);
    glBindTexture(GL_TEXTURE_2D, grayscale_texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_G, GL_RED);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_B, GL_RED);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, image.width, image.height, 0, GL_RED, GL_UNSIGNED_BYTE, image.data);
    glGenerateMipmap(GL_TEXTURE_2D);

    FreeImage(image);

    unsigned int VAO, VBO, EBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    Shader shader = LoadShader("vert.glsl", "frag.glsl");
    int transformLoc = glGetUniformLocation(shader.id, "transform");

    while(!WindowShouldClose())
    {
        BeginDrawing();
        ClearBackground(BLACK);
        UseShader(shader);
        glBindVertexArray(VAO);

        float color_transform[] = {
            1.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 1.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 1.0f, 0.0f,
            -0.5f, 0.0f, 0.0f, 1.0f
        };
        glUniformMatrix4fv(transformLoc, 1, GL_FALSE, color_transform);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, color_texture); 
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        float grayscale_transform[] = {
            1.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 1.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 1.0f, 0.0f,
            0.5f, 0.0f, 0.0f, 1.0f
        };
        glUniformMatrix4fv(transformLoc, 1, GL_FALSE, grayscale_transform);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, grayscale_texture); 
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        EndDrawing();
    }
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    glDeleteProgram(shader.id);
    glDeleteTextures(1, &color_texture);
    glDeleteTextures(1, &grayscale_texture);
    CloseWindow();
    return 0;
}
