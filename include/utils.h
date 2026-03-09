#ifndef UTILS_H
#define UTILS_H

#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#include "../include/stb_image.h"
#include <iostream>
#include <math.h>
#include <vector>

// Declare texture identifiers.
extern GLuint brickTexture;
extern int texWidth, texHeight, nrChannels;

// GLOBAL MENU IDs
extern int menu;
extern int ambientSubMenu;
extern int diffuseSubMenu;
extern int specularSubMenu;
extern int shadowSubMenu;

// LIGHT SOURCES
extern float light1x, light1y, light1z;
extern float light2x, light2y, light2z;

// CONSTANTS
extern const float EPSILON;
extern int WIDTH;
extern int HEIGHT;

// Vector3 method declarations from Study Guide.
class vector3 {
public:
  // constructors
  vector3() : x(0.0f), y(0.0f), z(0.0f) {} // Updated default constructor
  vector3(float x1, float y1, float z1) : x(x1), y(y1), z(z1) {}

  // methods - vector
  vector3 normalize();
  vector3 add(vector3 v);
  vector3 subtract(vector3 v) const;
  vector3 scalar(float f);
  float dot(vector3 v);
  vector3 cross(vector3 v);
  vector3 reflect(vector3 norm);

  // method - geometry
  float distance(vector3 v);

  // data elements
  float x;
  float y;
  float z;
};

// VIEW VECTORS
extern vector3 viewer;
extern vector3 center;
extern vector3 up;

// COLOURS
extern vector3 sky;
extern vector3 grey;
extern vector3 black;
extern vector3 white;

// LIGHTING COEFFICIENTS
extern float ambient_coef;
extern float diffuse_coef;
extern float specular_coef;
extern float shadow_coef;
extern float shininess;

// NORMALS
extern vector3 floorNormal;

// MENU FUNCTIONS
void mouseFn(int button, int state, int x, int y);
void menuFn(GLint selectedOption);
void lightingMenu(void);
void lightMenuFn(GLint selectedOption);
void ambientMenuFn(GLint selectedOption);
void diffuseMenuFn(GLint selectedOption);
void specularMenuFn(GLint selectedOption);
void shadowMenuFn(GLint selectedOption);
void updateMenuLabels();

/*
 * Extremely simple implementation of a ray. Abstraction created to store ray
 * origin and direction (start, end) in a single object instead of needing to
 * pass them as two separate parameters to the recursive ray tracer.
 */
class Ray {
public:
  vector3 origin;
  vector3 direction;

  // Default constructor
  Ray(vector3 orig, vector3 dir) : origin(orig), direction(dir) {}
};

// Sphere
class Sphere {
public:
  // Sphere properties
  vector3 center;
  float radius;
  vector3 colour;
  float reflectivity;

  // Texture properties
  unsigned char *texture;
  int tex_width;
  int tex_height;
  int tex_channels;
  bool has_texture;

  // Default constructor
  Sphere(vector3 c, float r, vector3 col, float refl)
      : center(c), radius(r), colour(col), reflectivity(refl), texture(nullptr),
        tex_width(0), tex_height(0), tex_channels(0), has_texture(false) {}

  // Check if a ray intersects with the sphere
  bool intersect(Ray &ray, float &s);

  // Load texture
  void load_texture(const char *filename);

  // Get texture color at UV coordinates
  vector3 get_texture_color(float u, float v);

  // Free texture memory when sphere object is destroyed
  ~Sphere() {
    if (texture) {
      stbi_image_free(texture);
    }
  }
};

// Calculates light colour
vector3 rayColour(Ray &ray, vector3 intersection, vector3 normalVec,
                  vector3 lightVec, vector3 localColour);

// Recursive ray tracer
vector3 recursiveRayTracer(Ray &ray, std::vector<Sphere> &spheres,
                           int depth = 0, int numCalls = 0);

// Check for OpenGL errors
GLenum errorCheck(void);

#endif // UTILS_H
