#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL2_gfxPrimitives.h>
#include "glad/gl.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>


typedef int8_t i8;
typedef int16_t i16;
typedef int32_t i32;
typedef int64_t i64;

typedef uint8_t ui8;
typedef uint16_t ui16;
typedef uint32_t ui32;
typedef uint64_t ui64;

typedef float f32;

const char *vertSrc = R"(
#version 330 core
layout(location = 0) in vec3 aPos;

uniform mat4 uMVP;
uniform float uTime;



vec2 hash2(vec2 p) {
    p = vec2(dot(p, vec2(127.1, 311.7)), dot(p, vec2(269.5, 183.3)));
    return fract(sin(p) * 43758.5453);
}

float noise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    vec2 u = f * f * (3.0 - 2.0 * f); // smoothstep

    float a = dot(hash2(i),               f);
    float b = dot(hash2(i + vec2(1,0)),   f - vec2(1,0));
    float c = dot(hash2(i + vec2(0,1)),   f - vec2(0,1));
    float d = dot(hash2(i + vec2(1,1)),   f - vec2(1,1));

    return mix(mix(a, b, u.x), mix(c, d, u.x), u.y);
}

float fbm(vec2 p) {
    float v = 0.0;
    float amp = 0.5;
    float freq = 1.0;
    for (int i = 0; i < 25; i++) {
        v   += amp  * noise(p * freq + vec2(float(i) * 1.7, float(i) * 9.2));
        amp  *= 0.5;
        freq *= 2.7;
    }
    return v;
}

out float vHeight;

void main() {
    vec2 p     = aPos.xz * 0.5;
    vec2 flow1 = p + vec2(uTime * 0.3, uTime * 0.2);
    vec2 flow2 = p + vec2(-uTime * 0.15, uTime * 0.1);

    float h = (fbm(flow1) + 0.5 * fbm(flow2)) * 1.5f; 

    vHeight = h;
    gl_Position = uMVP * vec4(aPos.x, h, aPos.z, 1.0);
}
)";

const char *fragSrc = R"(
#version 330 core
in float vHeight;
out vec4 FragColor;

void main() {
    // Color the water by wave height
    vec3 deep    = vec3(0.03, 0.1, 0.3); // base water color
    vec3 shallow = vec3(0.1,  0.5, 0.6); 
    vec3 crest   = vec3(0.8,  0.9, 1.0); // white wave color

    float t = clamp(vHeight * 2.0, 0.0, 1.0);
    vec3 color = mix(deep, shallow, t);
    color = mix(color, crest, pow(t, 4.0)); // bright crests

    FragColor = vec4(color, 1.0);
}
)";

ui32 VAO, VBO, EBO, shaderProgram;

static ui32 buildShaderProgram(void)
{
	int success;
	char log[512];


	ui32 vertexShader;
	vertexShader = glCreateShader(GL_VERTEX_SHADER);
	glShaderSource(vertexShader, 1, &vertSrc, NULL);
	glCompileShader(vertexShader);
	glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    if (!success) { glGetShaderInfoLog(vertexShader, 512, NULL, log); printf("VERT: %s\n", log); }

	ui32 fragmentShader;
	fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
	glShaderSource(fragmentShader, 1, &fragSrc, NULL);
	glCompileShader(fragmentShader);
	glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if (!success) { glGetShaderInfoLog(fragmentShader, 512, NULL, log); printf("FRAG: %s\n", log); }
	
	ui32 prog = glCreateProgram();
	glAttachShader(prog, vertexShader);
	glAttachShader(prog, fragmentShader);
	glLinkProgram(prog);

	glGetProgramiv(prog, GL_LINK_STATUS, &success);
    if (!success) { glGetProgramInfoLog(prog, 512, NULL, log); printf("LINK: %s\n", log); }


	glDeleteShader(vertexShader);
	glDeleteShader(fragmentShader);

	return prog;
};

int gridN = 64;
int indexCount = 0;


static void initGroundGeometry(int N){
	std::vector<float> vertices;
	std::vector<unsigned int> indices;

	float size = 10.0f;

	for (int z = 0; z <= N; z++)
	{
		for (int x = 0; x <= N; x++)
		{
			float fx = (x / (float)N) * size - size * 0.5f;
			float fz = (z / (float)N) * size - size * 0.5f;
			vertices.push_back(fx);
			vertices.push_back(0.0f); // y value - shader displaces this 
			vertices.push_back(fz);
		}
	}

	for (int z = 0; z < N; z++)
	{
		for(int x = 0; x < N; x++)
		{
			int i = z * (N+1) + x;
			indices.push_back(i);
			indices.push_back(i + N + 1);
			indices.push_back(i + 1);
			indices.push_back(i + 1);
			indices.push_back(i + N + 1);
			indices.push_back(i + N + 2);
		}
	}

	indexCount = indices.size();

	glGenVertexArrays(1, &VAO);
	glGenBuffers(1, &VBO);
	glGenBuffers(1, &EBO);

	glBindVertexArray(VAO);
	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
	
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

	glVertexAttribPointer(0,3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);	
}

int main(int argc, char* const argv[]){
	printf("Starting Main...\n");


	SDL_Init(SDL_INIT_EVERYTHING);
	if (SDL_Init(SDL_INIT_VIDEO) != 0){
		printf("An error occured when opening window%s\n", SDL_GetError());
		return 1;
	}

	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);


	SDL_Window *window = SDL_CreateWindow("Window", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 600, 600, SDL_WINDOW_OPENGL);
    
	SDL_GLContext glCtx = SDL_GL_CreateContext(window);
    if (!glCtx) { printf("GL context error: %s\n", SDL_GetError()); return 1; }	
	
	if (!gladLoadGL((GLADloadfunc)SDL_GL_GetProcAddress)) {
        printf("Failed to load OpenGL via glad\n");
        return 1;
    }
    printf("OpenGL %s\n", glGetString(GL_VERSION));

	glViewport(0,0,600,600);
	shaderProgram = buildShaderProgram();

	initGroundGeometry(64);

	bool wireframe = true;
	bool state = true;
	// render loop
	SDL_Event event;
	while (state){
		while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) state = false;
            if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE)
                state = false;
			if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_w)
				wireframe = !wireframe;
        }

		// set bg
		glClearColor(0.03f, 0.05f, 0.12f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT);
		
		glUseProgram(shaderProgram);

		float t = SDL_GetTicks() / 1000.0f;
		glUniform1f(glGetUniformLocation(shaderProgram, "uTime"), t);

		glm::mat4 model = glm::mat4(1.0f);
		glm::mat4 view = glm::lookAt(
				glm::vec3(0.0f, 1.5f, 6.0f), // camera position  
				glm::vec3(0.0f, 0.0f, 0.0f), // FOV
				glm::vec3(0.0f, 1.0f, 0.0f) // Up vector DO NOT TOUCH
		);
		glm::mat4 proj = glm::perspective(
				glm::radians(45.0f),
				600.0f / 600.0f,
				0.1f, 100.0f
		);
		glm::mat4 MVP = proj * view * model;
		glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "uMVP"), 1, GL_FALSE, glm::value_ptr(MVP));

		if (wireframe)
			glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
		else
			glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

		glBindVertexArray(VAO);
		glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);
		
		SDL_GL_SwapWindow(window);
		SDL_Delay(16);
	}

	glDeleteVertexArrays(1, &VAO);
	glDeleteBuffers(1, &VBO);
	glDeleteBuffers(1, &EBO);
	glDeleteProgram(shaderProgram);
	SDL_GL_DeleteContext(glCtx);
	SDL_DestroyWindow(window);
	SDL_Quit();
	
	// SDL_Delay(3000);
	return 0;
}








