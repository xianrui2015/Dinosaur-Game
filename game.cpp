#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <random>
#include <learnopengl/load_text.h>
#include <learnopengl/matplot.h>
#include <stb_image.h>
#include <thread>
#include <chrono>

int matchnum = 1000, SCR_WIDTH = 800, SCR_HEIGHT = 600;
// 获取矩形的边界
struct AABB
{
    float minX, maxX;
    float minY, maxY;
};

AABB getAABB(float vertices[8])
{
    AABB box;
    box.minX = min(vertices[0], min(vertices[2], min(vertices[4], vertices[6])));
    box.maxX = max(vertices[0], max(vertices[2], max(vertices[4], vertices[6])));
    box.minY = min(vertices[1], min(vertices[3], min(vertices[5], vertices[7])));
    box.maxY = max(vertices[1], max(vertices[3], max(vertices[5], vertices[7])));
    return box;
}

bool CheckAABB(AABB a, AABB b)
{
    return (a.minX <= b.maxX && a.maxX >= b.minX) &&
        (a.minY <= b.maxY && a.maxY >= b.minY);
}

class Button
{
public:
    AABB pos;
    void init(AABB p, glm::vec4 color)
    {
        pos = p;
        std::vector<float>v =
        {
            p.minX,p.minY,  //bottom left
            p.maxX,p.minY,  //bottom right
            p.minX,p.maxY,  //top left
            p.maxX,p.maxY   //top right
        };
        matplot::plot(v, color, 1, GL_TRIANGLE_STRIP);
    }
    //you need to show matplot and render text when run
    bool check(float x, float y)
    {
        return (x <= pos.maxX) && (x >= pos.minX) && (y >= pos.minY) && (y <= pos.maxY);
    }
};

double x, y;
bool call = false;
// 鼠标按钮回调中使用存储的最新位置
void mouse_button_callback(GLFWwindow* window, int button, int action, int mods)
{
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE)
    {
        glfwGetCursorPos(window, &x, &y);
        // 将屏幕坐标转换到 OpenGL 的 NDC 坐标
        // x: [0, SCR_WIDTH] -> [-1, 1]
        x = (x / SCR_WIDTH) * 2.0 - 1.0;
        // y: [0, SCR_HEIGHT] -> [1, -1] (注意Y轴方向相反)
        y = 1.0 - (y / SCR_HEIGHT) * 2.0;

        call = true;
    }
}

GLuint load_texture(string file)
{
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    // set the texture wrapping parameters
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);	// set texture wrapping to GL_REPEAT (default wrapping method)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    // set texture filtering parameters
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    // load image, create texture and generate mipmaps
    int width, height, nrChannels;
    unsigned char* data = stbi_load(file.c_str(), &width, &height, &nrChannels, 0);
    if (data)
    {
        if(nrChannels==4)
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
        else
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);

        glGenerateMipmap(GL_TEXTURE_2D);
    }
    else
    {
        std::cout << "Failed to load texture" << std::endl;
    }
    stbi_image_free(data);
    return texture;
}
class Dinosaur
{
private:
    const char* vscode = "#version 330 core\n"
        "layout (location = 0) in vec4 aPosTex;\n"
        "uniform vec2 offset;\n"
        "uniform bool isdown;\n"
        "out vec2 TexCoord;\n"
        "void main()\n"
        "{\n"
        "    if(!isdown)\n"
        "       gl_Position = vec4(aPosTex.xy + offset, 0.0, 1.0);\n"
        "    else\n"
        "       gl_Position = vec4(aPosTex.xy / 2 - vec2(0.4, 0.35), 0.0, 1.0);\n"
        "    TexCoord = aPosTex.zw;\n"
        "}\0";

    const char* fscode = "#version 330 core\n"
        "out vec4 FragColor;\n"
        "in vec2 TexCoord;\n"
        "uniform sampler2D Texture;\n"
        "void main()\n"
        "{\n"
        "    FragColor = texture(Texture, vec2(TexCoord.x, 1.0f - TexCoord.y));\n"
        "}\0";
    GLuint shaderProgram;
public:
    GLuint VAO, VBO;
    glm::vec2 pos;
    GLfloat r;
    bool isjump, isdown, isfire;
    double hight, canfiretime;
    unsigned int texture1, texture2, texture3, texture4;
    double timeV, jumptime, lasttime;

    void init()
    {
        shaderProgram = glCreateProgram();
        isjump = false;
        isdown = false;
        jumptime = 0;
        hight = 0.0f;
        canfiretime = 5.0;
        lasttime = 0;
        r = 0.15;
        pos = glm::vec2(-0.65, -0.55);


        // build and compile our shader program
        // ------------------------------------
        // vertex shader
        unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(vertexShader, 1, &vscode, NULL);
        glCompileShader(vertexShader);
        // check for shader compile errors
        int success;
        char infoLog[512];
        glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
        if (!success)
        {
            glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
            std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
        }
        // fragment shader
        unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(fragmentShader, 1, &fscode, NULL);
        glCompileShader(fragmentShader);
        // check for shader compile errors
        glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
        if (!success)
        {
            glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
            std::cout << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
        }
        // link shaders
        glAttachShader(shaderProgram, vertexShader);
        glAttachShader(shaderProgram, fragmentShader);
        glLinkProgram(shaderProgram);
        // check for linking errors
        glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
        if (!success)
        {
            glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
            std::cout << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
        }
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);


        float vertices[] =
        {
            -0.5f, -0.4f, 1.0f, 1.0f, // top right
            -0.5f, -0.7f, 1.0f, 0.0f, // bottom right
            -0.8f, -0.4f, 0.0f, 1.0f, // top left
            -0.8f, -0.7f, 0.0f, 0.0f  // bottom left
        };
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);

        glBindVertexArray(VAO);

        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

        glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
    }

    ~Dinosaur()
    {
        glDeleteVertexArrays(1, &VAO);
        glDeleteBuffers(1, &VBO);
        glDeleteProgram(shaderProgram);
    }

    void load()
    {
        //texture1
        texture1 = load_texture("dinosaur.png");
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, texture1);

        //texture2

        texture2 = load_texture("fire-dinosaur.png");
        glActiveTexture(GL_TEXTURE5);
        glBindTexture(GL_TEXTURE_2D, texture2);
        //texture3
        texture3 = load_texture("match-dinosaur.png");
        glActiveTexture(GL_TEXTURE9);
        glBindTexture(GL_TEXTURE_2D, texture3);
        //texture4
        texture4 = load_texture("match-fire-dinosaur.png");
        glActiveTexture(GL_TEXTURE10);
        glBindTexture(GL_TEXTURE_2D, texture4);
    }

    void processInput(GLFWwindow* window, bool over)
    {
        if (!over)
        {
            isjump = 1;
            //isjump = glfwGetKey(window, GLFW_KEY_UP);
            isfire = glfwGetKey(window, GLFW_KEY_SPACE) && (canfiretime > 0);

            isdown = false;
            if (glfwGetKey(window, GLFW_KEY_DOWN))
            {
                hight = 0.0;
                isjump = false;
                isdown = true;
            }
        }
    }

    void run(bool over)
    {
        glUseProgram(shaderProgram);
        glBindVertexArray(VAO);
        if (matchnum == 0)
        {
            if (isfire)
            {
                glActiveTexture(GL_TEXTURE5);  // 使用纹理单元5
                glBindTexture(GL_TEXTURE_2D, texture2);
                glUniform1i(glGetUniformLocation(shaderProgram, "Texture"), 5);
            }
            else
            {
                glActiveTexture(GL_TEXTURE1);  // 使用纹理单元1
                glBindTexture(GL_TEXTURE_2D, texture1);
                glUniform1i(glGetUniformLocation(shaderProgram, "Texture"), 1);
            }
        }
        else
        {
            if (isfire)
            {
                glActiveTexture(GL_TEXTURE10);  // 使用纹理单元5
                glBindTexture(GL_TEXTURE_2D, texture4);
                glUniform1i(glGetUniformLocation(shaderProgram, "Texture"), 10);
            }
            else
            {
                glActiveTexture(GL_TEXTURE9);  // 使用纹理单元1
                glBindTexture(GL_TEXTURE_2D, texture3);
                glUniform1i(glGetUniformLocation(shaderProgram, "Texture"), 9);
            }
        }
        lasttime = timeV;
        timeV = glfwGetTime();
        if (isfire && !over)
            canfiretime -= timeV - lasttime;
        if (!isjump && (abs(hight) < 0.05))
            jumptime = timeV;
        if (!over)
            hight = abs(sin((jumptime - timeV) * 2));
        // update shader uniform
        int offsetLocation = glGetUniformLocation(shaderProgram, "offset");
        glUniform2f(offsetLocation, 0.0f, hight);
        int isdownLocation = glGetUniformLocation(shaderProgram, "isdown");
        glUniform1i(isdownLocation, (int)isdown);



        // render the triangle
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        if (!isdown)
        {
            r = 0.15;
            pos = glm::vec2(-0.65f, -0.55f + hight);
        }
        else
        {
            r = 0.075;
            pos = glm::vec2(-0.8f + r, -0.7f + r);
        }
        // 恢复默认状态
        glUseProgram(0);  // 或者恢复之前保存的 shader
    }
};


const char* obsvscode = "#version 330 core\n"
"layout (location = 0) in vec4 aPosTex;\n"
"uniform vec2 offset;\n"
"out vec2 Tex;\n"
"void main()\n"
"{\n"
"   gl_Position = vec4(aPosTex.xy + offset, 0.0, 1.0);\n"
"   Tex=aPosTex.zw;\n"
"}\0";

const char* obsfscode = "#version 330 core\n"
"out vec4 FragColor;\n"
"uniform sampler2D Texture;\n"
"in vec2 Tex;\n"
"void main()\n"
"{\n"
"   FragColor = texture(Texture,vec2(Tex.x, 1 - Tex.y));\n"
"}\0";
GLuint matchshaderProgram, matchtexture;
//1:tree,2:bird,3:star,4:TNT,5:explode
int matchoffsetLocation, matchtextureLocation;
void initmatch()
{
    // build and compile our shader program
    // ------------------------------------
    // vertex shader
    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &obsvscode, NULL);
    glCompileShader(vertexShader);
    // check for shader compile errors
    int success;
    char infoLog[512];
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
    }
    // fragment shader
    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &obsfscode, NULL);
    glCompileShader(fragmentShader);
    // check for shader compile errors
    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
    }
    // link shaders
    matchshaderProgram = glCreateProgram();
    glAttachShader(matchshaderProgram, vertexShader);
    glAttachShader(matchshaderProgram, fragmentShader);
    glLinkProgram(matchshaderProgram);
    // check for linking errors
    glGetProgramiv(matchshaderProgram, GL_LINK_STATUS, &success);
    if (!success)
    {
        glGetProgramInfoLog(matchshaderProgram, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
    }
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
}

void loadmatch()
{
    matchtexture = load_texture("fire-match2.png");
    glActiveTexture(GL_TEXTURE8);
    glBindTexture(GL_TEXTURE_2D, matchtexture);
}

class Match
{
private:
    GLuint VAO, VBO;
public:
    AABB pos;
    bool isfree;
    GLfloat x, y, by, bx;
    bool update;

    Match()
    {
        isfree = true;
        update = false;  // 添加初始化
    }

    ~Match()
    {
        glDeleteProgram(matchshaderProgram);
        glDeleteVertexArrays(1, &VAO);
        glDeleteBuffers(1, &VBO);
    }

    void init()
    {
        float vertices[] = {
             0.0f, 0.15f, 0.0f, 1.0f, // top left
             0.0f,  0.0f, 0.0f, 0.0f, // bottom left
             0.1f, 0.15f, 1.0f, 1.0f, // top right
             0.1f,  0.0f, 1.0f, 0.0f  // bottom right
        };
        pos = getAABB(vertices);


        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);

        glBindVertexArray(VAO);

        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

        glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);

        // be sure to activate the shader before any calls to glUniform
        glUseProgram(matchshaderProgram);
        matchoffsetLocation = glGetUniformLocation(matchshaderProgram, "offset");
        matchtextureLocation = glGetUniformLocation(matchshaderProgram, "Texture");
    }

    void run(bool gameover, double ux, double uy)
    {
        glUseProgram(matchshaderProgram);  // 先绑定shader
        glBindVertexArray(VAO);  // 绑定VAO
        glActiveTexture(GL_TEXTURE8);
        glBindTexture(GL_TEXTURE_2D, matchtexture);
        glUniform1i(matchtextureLocation, 8);
        if (isfree)
        {
            if(update && !gameover)
            {
                bx = x = ux;
                by = y = uy;
                isfree = false;
                pos.minX = x + 0.075;
                pos.minY = y + 0.1;
                pos.maxX = x + 0.1;
                pos.maxY = y + 0.15;
                update = false;  // 重置标志
            }
            return;
        }
        glUniform2f(matchoffsetLocation, x, y);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        pos.minX = x + 0.075;
        pos.minY = y + 0.1;
        pos.maxX = x + 0.1;
        pos.maxY = y + 0.15;
        if(!gameover)
        {
            x += 0.0004f;
            y = ((x - bx - 1) * (1 + bx - x) + by + 1) / 1.5 + by / 3;
        }
        if (y < -0.8 || x>1)
            isfree = true;
    }
};


void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    // make sure the viewport matches the new window dimensions; note that width and 
    // height will be significantly larger than specified on retina displays.
    glViewport(0, 0, width, height);
    SCR_WIDTH = width;
    SCR_HEIGHT = height;
}

GLuint obsshaderProgram, texture1, texture2, texture3, texture4, texture5, texture6;
//1:tree,2:bird,3:star,4:TNT,5:explode
int obsoffsetLocation, obstextureLocation;
double obsupdatetime;
void initobs()
{
    // build and compile our shader program
    // ------------------------------------
    // vertex shader
    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &obsvscode, NULL);
    glCompileShader(vertexShader);
    // check for shader compile errors
    int success;
    char infoLog[512];
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
    }
    // fragment shader
    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &obsfscode, NULL);
    glCompileShader(fragmentShader);
    // check for shader compile errors
    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
    }
    // link shaders
    obsshaderProgram = glCreateProgram();
    glAttachShader(obsshaderProgram, vertexShader);
    glAttachShader(obsshaderProgram, fragmentShader);
    glLinkProgram(obsshaderProgram);
    // check for linking errors
    glGetProgramiv(obsshaderProgram, GL_LINK_STATUS, &success);
    if (!success)
    {
        glGetProgramInfoLog(obsshaderProgram, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
    }
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
}

void loadobs()
{
    texture1 = load_texture("tree.png");
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, texture1);


    texture2 = load_texture("bird.png");
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, texture2);


    texture3 = load_texture("star.png");
    glActiveTexture(GL_TEXTURE4);
    glBindTexture(GL_TEXTURE_2D, texture3);


    texture4 = load_texture("TNT.png");
    glActiveTexture(GL_TEXTURE6);
    glBindTexture(GL_TEXTURE_2D, texture4);


    texture5 = load_texture("TNT-explode.png");
    glActiveTexture(GL_TEXTURE7);
    glBindTexture(GL_TEXTURE_2D, texture5);


    texture6 = load_texture("fire-match.png");
    glActiveTexture(GL_TEXTURE11);
    glBindTexture(GL_TEXTURE_2D, texture6);
}

class Obstacle
{
private:
    GLuint obsVAO, obsVBO;
    float offset;
    float speed;
public:
    AABB pos;
    bool isfree;
    int type;//1:tree,2:bird,3:plane,4:TNT,5:star,6:match
    bool isexplode;


    Obstacle()
    {
        isfree = true;
    }

    ~Obstacle()
    {
        glDeleteProgram(obsshaderProgram);
        glDeleteVertexArrays(1, &obsVAO);
        glDeleteBuffers(1, &obsVBO);
    }

    void init()
    {
        isexplode = false;
        float vertices[] = {
             0.8f,  0.6f, 0.0f, 1.0f, // top left
             0.8f,  0.3f, 0.0f, 0.0f, // bottom left
             1.0f,  0.6f, 1.0f, 1.0f, // top right
             1.0f,  0.3f, 1.0f, 0.0f  // bottom right
        };
        pos = getAABB(vertices);


        glGenVertexArrays(1, &obsVAO);
        glGenBuffers(1, &obsVBO);

        glBindVertexArray(obsVAO);

        glBindBuffer(GL_ARRAY_BUFFER, obsVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

        glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);

        // be sure to activate the shader before any calls to glUniform
        glUseProgram(obsshaderProgram);
        obsoffsetLocation = glGetUniformLocation(obsshaderProgram, "offset");
        obstextureLocation = glGetUniformLocation(obsshaderProgram, "Texture");
    }

    void run(bool gameover)
    {
        if (isfree)
        {
            if (rand() % 3000 == 107 && glfwGetTime() - obsupdatetime >= 1.4 && !gameover)
            {
                obsupdatetime = glfwGetTime();
                offset = 0;
                if (rand() % 10 == 5)
                    type = 6;
                else
                    type = (rand() % 9) / 2 + 1;
                speed = (rand() % 2 + 1.8f) * 0.00012 + 0.0002;
                isfree = false;
                pos.minX = 0.8;
                pos.maxX = 1.0;
                if (type >= 4)
                {
                    int temp = rand() % 3;
                    if (temp == 0)
                        pos.maxY = 0.6;
                    else if (temp == 2)
                        pos.maxY = -0.4;
                    else
                        pos.maxY = -0.2;
                    pos.minY = pos.maxY - 0.3;
                }
                else if (type == 2)
                {
                    pos.maxY = -0.2;
                    pos.minY = -0.5;
                }
                else if (type == 1)
                {
                    pos.maxY = -0.4;
                    pos.minY = -0.7;
                }
                else
                {
                    pos.maxY = 0.6;
                    pos.minY = 0.3;
                }
            }
            return;
        }
        if (offset > 2)
        {
            isfree = true;
            return;
        }
        glUseProgram(obsshaderProgram);
        glBindVertexArray(obsVAO);
        if (!gameover)
            offset += speed;
        glUniform2f(obsoffsetLocation, -offset, pos.maxY - 0.6);

        if (type == 1)//tree
        {
            glActiveTexture(GL_TEXTURE2);  // 使用纹理单元1
            glBindTexture(GL_TEXTURE_2D, texture1);
            glUniform1i(obstextureLocation, 2);
        }
        else if (type == 5)//star
        {
            glActiveTexture(GL_TEXTURE4);  // 使用纹理单元4
            glBindTexture(GL_TEXTURE_2D, texture3);
            glUniform1i(obstextureLocation, 4);
        }
        else if (type == 4)//TNT
        {
            if (isexplode)
            {
                glActiveTexture(GL_TEXTURE7);  // 使用纹理单元6
                glBindTexture(GL_TEXTURE_2D, texture5);
                glUniform1i(obstextureLocation, 7);
            }
            else
            {
                glActiveTexture(GL_TEXTURE6);  // 使用纹理单元6
                glBindTexture(GL_TEXTURE_2D, texture4);
                glUniform1i(obstextureLocation, 6);
            }
        }
        else if (type == 6)
        {
            glActiveTexture(GL_TEXTURE11);  // 使用纹理单元6
            glBindTexture(GL_TEXTURE_2D, texture6);
            glUniform1i(obstextureLocation, 11);
        }
        else
        {
            glActiveTexture(GL_TEXTURE3);  // 使用纹理单元6
            glBindTexture(GL_TEXTURE_2D, texture2);
            glUniform1i(obstextureLocation, 3);
        }
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        pos.minX = 0.8 - offset;
        pos.maxX = 1.0 - offset;
    }
};

class Start
{
private:
    GLuint VAO, VBO, texture;
public:
    ~Start()
    {
        glDeleteVertexArrays(1, &VAO);
        glDeleteBuffers(1, &VBO);
    }

    void init()
    {
        float vertices[] = {
            -1.0f,  1.0f, 0.0f, 1.0f, // top left
            -1.0f, -1.0f, 0.0f, 0.0f, // bottom left
             1.0f,  1.0f, 1.0f, 1.0f, // top right
             1.0f, -1.0f, 1.0f, 0.0f  // bottom right
        };


        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);

        glBindVertexArray(VAO);

        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

        glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
    }

    void load()
    {
        texture = load_texture("start.png");
        glActiveTexture(GL_TEXTURE12);
        glBindTexture(GL_TEXTURE_2D, texture);
    }

    void run()
    {
        glUseProgram(obsshaderProgram);
        glBindVertexArray(VAO);
        glActiveTexture(GL_TEXTURE12);  // 使用纹理单元1
        glBindTexture(GL_TEXTURE_2D, texture);
        glUniform1i(obstextureLocation, 12);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    }
};

const int ms = 50,os=3;
bool win = false;
bool isrun = false;
bool gameOver = false;
Match mat[ms];
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mode)
{
    if (gameOver || win || matchnum <= 0)
        return;
    if (key == GLFW_KEY_RIGHT && action == GLFW_PRESS)
    {
        for (int i = 0;i < ms;++i)
        {
            if (mat[i].isfree)
            {
                mat[i].update = true;
                --matchnum;
                break;
            }
        }
    }
}

GLboolean CheckCollision(Dinosaur& one, AABB& two) // AABB - Circle collision
{
    // 获取圆的中心 
    glm::vec2 center(one.pos);
    // 计算AABB的信息（中心、半边长）
    glm::vec2 aabb_half_extents((two.maxX - two.minX) / 2, (two.maxY - two.minY) / 2);
    glm::vec2 aabb_center(
        two.minX + aabb_half_extents.x,
        two.minY + aabb_half_extents.y
    );
    // 获取两个中心的差矢量
    glm::vec2 difference = center - aabb_center;
    glm::vec2 clamped = glm::clamp(difference, -aabb_half_extents, aabb_half_extents);
    // AABB_center加上clamped这样就得到了碰撞箱上距离圆最近的点closest
    glm::vec2 closest = aabb_center + clamped;
    // 获得圆心center和最近点closest的矢量并判断是否 length <= radius
    difference = closest - center;
    return glm::length(difference) < one.r;
}

class Game
{
private:
    GLFWwindow* window;
    Obstacle obs[os];
    Dinosaur din;
    Button bu;
    Start s;
    bool isenglish;
    int type;//1:preparing,2:playing
    GLuint w, h;
public:
    Game(GLFWwindow* wwindow, GLint width, GLint height)
    {
        w = width;
        h = height;
        window = wwindow;
        type = 1;
        //glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
        srand(time(NULL));
        glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
        glfwSetKeyCallback(window, key_callback);
        glfwSetMouseButtonCallback(window, mouse_button_callback);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }

    void run()
    {
        isrun = false;
        isenglish = false;
        int a = 0, maxa = 0;
        bool temp;
        while (!glfwWindowShouldClose(window))
        {
            if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
                glfwSetWindowShouldClose(window, true);
            //glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
            glClearColor(0.6f, 0.6f, 0.6f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);

            if (type == 1)      //load DinosaurGame
            {
                loadtext::init(w, h);
                matplot::init2D();
                initobs();
                s.init();
                s.load();
                glClear(GL_COLOR_BUFFER_BIT);
                s.run();
                loadtext::RenderText(L"DinosaurGame",
                    -0.85f, 0.7f, 2.0f, glm::vec3(1.0f, 0.5f, 0.0f));
                glfwSwapBuffers(window);  // 立即交换缓冲区，显示画面
                glfwPollEvents();         // 处理窗口事件
                // 强制完成所有 OpenGL 命令
                glFinish();  // 等待所有 GPU 命令完成
                initmatch();
                for (int i = 0;i < ms;++i)
                    mat[i].init();
                loadmatch();
                for (int i = 0;i < os;++i)
                    obs[i].init();
                loadobs();
                din.init();
                din.load();
                matplot::plot({ -1,-0.7,1,-0.7 }, glm::vec4(0.0, 0.0, 0.0, 1.0), 3.0);
                bu.init({ 0.5,0.85,0.7,0.8 }, glm::vec4(0.7, 0, 0.5, 1));
                type = 2;
                continue;
            }

            din.processInput(window, gameOver || win);
            if (bu.check(x, y) && call)
            {
                isenglish = !isenglish;
            }
            call = false;
            for (int i = 0;i < ms;++i)
                mat[i].run(gameOver || win, din.pos.x + din.r, din.pos.y);
            if(isrun)
            {
                for (int i = 0;i < os;++i)
                    obs[i].run(gameOver || win);
                for (int i = 0;i < ms;++i)
                {
                    if (!mat[i].isfree)
                    {
                        for (int j = 0;j < os;++j)
                        {
                            if (!obs[j].isfree && CheckAABB(mat[i].pos, obs[j].pos))
                                obs[j].isfree = true;
                        }
                    }
                }
                if (!gameOver && !win)
                    ++a;
                maxa = max(maxa, a);
                for (int i = 0;i < os;++i)
                {
                    if (obs[i].isfree == false)
                    {
                        temp = CheckCollision(din, obs[i].pos);
                        if (temp && obs[i].type == 4)
                        {
                            obs[i].isexplode = true;
                            gameOver = true;
                            continue;
                        }
                        else if (obs[i].type == 5 && temp)//star
                        {
                            din.canfiretime += 1.5;
                            obs[i].isfree = true;
                            continue;
                        }
                        else if (obs[i].type == 6 && temp)//match
                        {
                            matchnum++;
                            obs[i].isfree = true;
                            continue;
                        }
                        if (din.isfire && temp)
                            obs[i].isfree = true;
                        else
                            gameOver = (gameOver || temp);
                    }
                }
                if (gameOver && !win)
                {
                    if (isenglish)
                    {
                        loadtext::RenderText(L"GAME OVER", -0.7f, 0.7f, 2.0f,
                            glm::vec3(1.0f, 0.5f, 0.0f));
                    }
                    else
                    {
                        loadtext::RenderText(L"你输了", -0.35f, 0.7f, 2.0f,
                            glm::vec3(1.0f, 0.5f, 0.0f));
                    }
                    if (glfwGetKey(window, GLFW_KEY_ENTER))
                    //if(1)
                    {
                        gameOver = false;
                        a = 0;
                        matchnum = 1000;
                        din.isfire = false;
                        din.isjump = false;
                        din.isdown = false;
                        din.jumptime = glfwGetTime();
                        din.hight = 0.0f;
                        din.canfiretime = 5.0;
                        din.lasttime = glfwGetTime();
                        for (int i = 0;i < os;++i)
                        {
                            obs[i].isfree = true;
                            obs[i].isexplode = false;
                            //obs[i].run(false);
                        }
                        for (int i = 0;i < ms;++i)
                            mat[i].isfree = true;
                    }
                }
                if (a / 170 >= 2000)
                {
                    win = true;
                    if (isenglish)
                    {
                        loadtext::RenderText(L"WIN", -0.25f, 0.7f, 2.0f,
                            glm::vec3(1.0f, 0.1f, 0.0f));
                    }
                    else
                    {
                        loadtext::RenderText(L"你赢了", -0.35f, 0.7f, 2.0f,
                            glm::vec3(1.0f, 0.1f, 0.0f));
                    }
                    gameOver = false;
                    if (glfwGetKey(window, GLFW_KEY_ENTER))
                    {
                        win = false;
                        a = 0;
                        matchnum = 1000;
                        din.isfire = false;
                        din.isjump = false;
                        din.isdown = false;
                        din.jumptime = glfwGetTime();
                        din.hight = 0.0f;
                        din.canfiretime = 5.0;
                        din.lasttime = glfwGetTime();
                        for (int i = 0;i < os;++i)
                        {
                            obs[i].isfree = true;
                            obs[i].isexplode = false;
                            //obs[i].run(false);
                        }
                        for (int i = 0;i < ms;++i)
                            mat[i].isfree = true;
                    }
                }
            }
            if (!isrun && glfwGetKey(window, GLFW_KEY_ENTER))
            {
                a = 0;
                matchnum = 1000;
                din.isjump = false;
                din.isdown = false;
                din.jumptime = glfwGetTime();
                din.hight = 0.0f;
                din.canfiretime = 5.0;
                din.lasttime = glfwGetTime();
                for (int i = 0;i < os;++i)
                {
                    obs[i].isfree = true;
                    obs[i].isexplode = false;
                    //obs[i].run(false);
                }
                for (int i = 0;i < ms;++i)
                    mat[i].isfree = true;
                isrun = true;
            }
            din.run(gameOver || win);
            if (isenglish)
            {
                loadtext::RenderText(L"score:" + std::to_wstring(a / 170)
                    + L"   high score:" + std::to_wstring(maxa / 170),
                    -0.8f, 0.86f, 0.5f, glm::vec3(0.0f, 0.0f, 0.0f));
                loadtext::RenderText(L"fire protection timer:" + std::to_wstring(max(din.canfiretime, 0.0)),
                    -0.8f, 0.76f, 0.5f, glm::vec3(0.0f, 0.0f, 0.0f));
                loadtext::RenderText(L"number of matches:" + std::to_wstring(matchnum),
                    -0.8f, 0.66f, 0.5f, glm::vec3(0.0f, 0.0f, 0.0f));
            }
            else
            {
                loadtext::RenderText(L"分数:" + std::to_wstring(a / 170)
                    + L"   最高分:" + std::to_wstring(maxa / 170),
                    -0.8f, 0.86f, 0.5f, glm::vec3(0.0f, 0.0f, 0.0f));
                loadtext::RenderText(L"火防护计时:" + std::to_wstring(max(din.canfiretime, 0.0)),
                    -0.8f, 0.76f, 0.5f, glm::vec3(0.0f, 0.0f, 0.0f));
                loadtext::RenderText(L"火柴数量:" + std::to_wstring(matchnum),
                    -0.8f, 0.66f, 0.5f, glm::vec3(0.0f, 0.0f, 0.0f));
            }
            matplot::show();
            if (isenglish)
            {
                loadtext::RenderText(L"使用中文", 0.55f, 0.72f, 0.5f,
                    glm::vec3(1.0f, 1.0f, 1.0f));
            }
            else
            {
                loadtext::RenderText(L"Use english", 0.51f, 0.72f, 0.5f,
                    glm::vec3(1.0f, 1.0f, 1.0f));
            }
            glfwSwapBuffers(window);
            glfwPollEvents();
            //std::this_thread::sleep_for(std::chrono::duration<double>(0.0000000003));
        }
    }
};

int main()
{
    // glfw: initialize and configure
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    GLFWwindow* window = glfwCreateWindow(800, 600, "Dinosaur Game", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    // 加载图标（需要用图像库，比如 stb_image）
    GLFWimage icons[1];
    icons[0].pixels = stbi_load("D:\\xianrui\\LearnOpenGL\\DinosaurGame\\start.ico",
        &icons[0].width, &icons[0].height, 0, 4);


    glfwSetWindowIcon(window, 1, icons);  // 设置窗口图标
    stbi_image_free(icons[0].pixels);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }
    Game g(window, 800, 600);
    g.run();
    glfwTerminate();
    loadtext::Terminate();
    matplot::Terminate();
    return 0;
}