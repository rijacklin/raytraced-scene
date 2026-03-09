/**
 * Name:				Richard Jacklin
 * Student ID:			3113256
 * Assignment Number:	Final Project
 * Description:
 *
 */

#include "../include/utils.h"

// MENUS
int menu;
int ambientSubMenu;
int diffuseSubMenu;
int specularSubMenu;
int shadowSubMenu;

// LIGHT SOURCES
float light1x = 10.0f, light1y = 5.0f, light1z = 2.0f;
float light2x = -10.0f, light2y = 5.0f, light2z = 5.0f;

// Used to remove "shadow ance" effect
// Reference: https://graphicscompendium.com/raytracing/06-lighting
const float EPSILON = 0.001f;

// DISPLAY RESOLUTION
int WIDTH = 600;
int HEIGHT = 600;

// VIEW VECTORS
vector3 viewer(0.0f, 1.0f, -2.5f);
vector3 center(0.0f, 0.0f, 0.0f);
vector3 up(0.0f, 1.0f, 0.0f);

// COLOURS
vector3 black(0.0f, 0.0f, 0.0f);
vector3 white(1.0f, 1.0f, 1.0f);
vector3 grey(0.3f, 0.3f, 0.3f);
vector3 sky(137.0f / 255.0f, 207.0f / 255.0f, 240.0f / 255.0f);

// LIGHTING COEFFICIENTS
float ambient_coef = 0.2;
float diffuse_coef = 0.6;
float specular_coef = 0.3;
float shadow_coef = 0.8f;
float shininess = 32.0f;

// NORMALS
vector3 floorNormal(0.0f, 1.0f, 0.0f);

void Sphere::load_texture(const char *filename) {
  // Attempt to load the texture
  unsigned char *data =
      stbi_load(filename, &tex_width, &tex_height, &tex_channels, 0);
  if (!data) {
    printf("Failed to load texture\n");
    return;
  }

  // Assign loaded texture data to sphere object's texture property
  texture = data;

  // Set flag to indicate sphere object has a texture
  has_texture = true;
}

vector3 Sphere::get_texture_color(float u, float v) {
  if (!has_texture) {
    return colour;
  }

  // Convert UV to pixel coordinates
  int x = static_cast<int>(u * (tex_width - 1));
  int y = static_cast<int>(v * (tex_height - 1));

  // Get pixel from texture
  int idx = (y * tex_width + x) * tex_channels;
  return vector3(texture[idx] / 255.0f, texture[idx + 1] / 255.0f,
                 texture[idx + 2] / 255.0f);
}

/*
 * Check if a ray intersects with the sphere
 *
 * @param ray   Reference to a Ray object (storing origin and direction)
 * @param s     Reference to scalar distance along the ray to the intersection
 * point
 *
 * @return      Boolean representing whether the ray intersects the sphere
 */
bool Sphere::intersect(Ray &ray, float &s) {
  // Sphere equation (textbook equation 21-6)
  vector3 deltaP = center.subtract(ray.origin);

  // Quadratic equation (textbook equation 21-9)
  float uDotDeltaP = ray.direction.dot(deltaP);
  float deltaPSquared = deltaP.dot(deltaP);

  // Optimizations to avoid precision errors in discriminant calculation
  // Step 1: Calculate (u * deltaP)u
  vector3 uDotDeltaPScalarU = ray.direction.scalar(uDotDeltaP);
  // Step 2: Subtract from deltaP: deltaP - (u * deltaP)u
  vector3 diff = deltaP.subtract(uDotDeltaPScalarU);
  // Step 3: Calculate the squared magnitude: |deltaP - (u * deltaP)u|^2
  float diffSquared = diff.dot(diff);
  // Step 4: Discriminant calculation: r^2 - |deltaP - (u * deltaP)u|^2
  float discriminant = radius * radius - diffSquared;

  // Check if discriminant is negative (i.e., ray doesn't intersect sphere)
  if (discriminant < 0) {
    return false;
  }

  // Calculate intersection distance (textbook equation 21-10)
  float sqrtDiscriminant = sqrt(discriminant);
  float temp_s = uDotDeltaP - sqrtDiscriminant;

  // Check if nearest intersection point is behind ray origin
  if (temp_s < 0) {
    // If this point is behind the ray, try the exit intersection point of the
    // ray
    temp_s = uDotDeltaP + sqrtDiscriminant;

    // If both intersection points are behind the ray, return false as sphere
    // isn't visible from ray
    if (temp_s < 0) {
      return false;
    }
  }

  // Update sphere intersection distance with calculated value
  s = temp_s;

  // Return true as ray has intersected sphere at updated distance value
  return true;
}

/*
 * Calculates colour of given ray. As there are multiple light sources in the
 * application, this method only calculates diffuse and specular contributions.
 * If it included ambient lighting, the ambient would be doubled (once for each
 * light source). But ambient light should only represent a single global
 * illumination effect.
 *
 * Based on "Basic Illumination Models" in Section 17-3 of textbook
 *
 * @param ray           Reference to a Ray object (storing origin and direction)
 * @param intersection  Point where ray intersects surface in scene
 * @param normalVec     Surface normal vector at intersection point
 * @param lightVec      Direction from intersection point to light source
 * @param localColour   Base colour of surface
 *
 * @return              The final colour contribution: I_diff + I_spec (textbook
 * equation 17-17)
 */
vector3 rayColour(Ray &ray, vector3 intersection, vector3 normalVec,
                  vector3 lightVec, vector3 localColour) {
  // Ensure cos of angle between N and L (i.e., dot product) is in range 0.0
  // to 1.0
  float diffuseFactor = std::max(0.0f, normalVec.dot(lightVec));

  // Calculate specular contribution using simplified Phong model
  vector3 viewVec = ray.origin.subtract(intersection).normalize();
  // vector3 viewVec = intersection.subtract(ray.origin).normalize();
  vector3 halfwayVec = lightVec.add(viewVec).normalize();

  // Ensure cos of angle between N and H (i.e., dot product) is in range 0.0
  // to 1.0
  float specularFactor =
      std::pow(std::max(0.0f, normalVec.dot(halfwayVec)), shininess);

  // Calculate total lighting intensity
  float totalIntensity =
      (diffuseFactor * diffuse_coef) + (specularFactor * specular_coef);

  // Scale factors if total would exceed 1.0
  if (totalIntensity > 1.0f) {
    float scale = 1.0f / totalIntensity;
    diffuseFactor *= scale;
    specularFactor *= scale;
  }

  // Calculate diffuse and specular lighting contributions
  vector3 diffuseContr = localColour.scalar(diffuseFactor * diffuse_coef);
  vector3 specularContr = white.scalar(specularFactor * specular_coef);

  // Return only diffuse and specular components
  return diffuseContr.add(specularContr);
}

// Helper function to get UV coordinates on a sphere
void get_sphere_uv(const vector3 &p, float &u, float &v) {
  // Convert point on sphere to UV coordinates
  float phi = atan2(p.z, p.x);
  float theta = asin(p.y);
  u = 1 - (phi + M_PI) / (2 * M_PI);
  v = (theta + M_PI / 2) / M_PI;
}

/*
 * Recursively calculates the ray traced colour contribution.
 *
 * @param ray       Reference to a Ray object (storing origin and direction).
 * @param spheres   Reference to list of Sphere objects in the scene.
 * @param depth     Depth (distance) of rays entering the scene.
 * @param numCalls  Count of number of times method has been recursively called.
 *
 * @return          The final colour contribution.
 */
vector3 recursiveRayTracer(Ray &ray, std::vector<Sphere> &spheres, int depth,
                           int numCalls) {
  // Set termination coefficients
  const int MAX_CALLS = 3;

  // Base case (terminate if too many calls to avoid blowing stack or ray
  // distance too far)
  if (numCalls > MAX_CALLS) {
    // No light contribution
    return black;
  }

  // Pointer to store which sphere (if any) was hit
  Sphere *hit_sphere = nullptr;

  // Store closest scalar intersection distance (starting at infinity)
  float closest_s = INFINITY;

  // Initialize vectors to store the intersection point and surface normal
  vector3 intersection = vector3(0.0, 0.0, 0.0);
  vector3 normalVec = vector3(0.0, 0.0, 0.0);

  // Track if ray hit checkered floor instead of scene objects
  bool isFloor = false;

  // RAY-SPHERE INTERSECTION
  // Iterate over spheres in scene
  for (Sphere &sphere : spheres) {
    // Initialize variable to store scalar distance to intersection point
    float s;

    // Check if ray intersects sphere and intersection is closer than previous
    // closest
    if (sphere.intersect(ray, s) && s < closest_s) {
      // Set new closest intersection distance
      closest_s = s;

      // Store pointer to the sphere object the ray intersected
      hit_sphere = &sphere;
    }
  }

  // RAY-FLOOR INTERSECTION
  // Calculate scalar distance (s) where ray intersects with floor
  float floor_s = -ray.origin.y / ray.direction.y;

  // If floor intersection is in front of ray and closer than previous closest
  if (floor_s > 0 && floor_s < closest_s) {
    // Calculate and store the actual ray-floor intersection point
    vector3 floorIntersect = ray.origin.add(ray.direction.scalar(floor_s));

    // Check if ray-floor interesction point is within floor bounds
    if (floorIntersect.x >= -12 && floorIntersect.x <= 12 &&
        floorIntersect.z >= -10 && floorIntersect.z <= 10) {
      // Update scalar distance and intersection point
      closest_s = floor_s;
      intersection = floorIntersect;

      // Floor normal always points up
      normalVec = floorNormal;

      // Update flag tracking if ray intersected floor
      isFloor = true;
    }
  }

  // If no scene object/floor intersection, return sky colour
  if (!hit_sphere && !isFloor) {
    return sky;
  }

  // Calculate final intersection point and surface normal if ray hits scene
  // object
  if (!isFloor) {
    // Compute intersection point using P = P0 + su (textbook equation 21-4)
    intersection = ray.origin.add(ray.direction.scalar(closest_s));

    // Get surface normal at intersection point
    normalVec = intersection.subtract(hit_sphere->center).normalize();
  }

  // Initialize vector to store surface colour at ray intersection point
  vector3 localColour = vector3(0, 0, 0);

  // Set local color based on whether we hit floor or sphere
  if (isFloor) {
    // Create checkered floor pattern
    int gridX = (int)floor(intersection.x);
    int gridZ = (int)floor(intersection.z);

    // Alternate checkered colours by setting colour based on even/odd grid
    // positions
    if ((gridX + gridZ) % 2 == 0) {
      // Even grid position, set checker to white
      localColour = white;
    } else {
      // Odd grid position, set checker to grey
      localColour = grey;
    }
  } else {
    // Handle sphere color/texture
    if (hit_sphere->has_texture) {
      // Calculate UV coordinates for sphere
      vector3 normalized_point = intersection.subtract(hit_sphere->center)
                                     .scalar(1.0f / hit_sphere->radius);
      float u, v;
      get_sphere_uv(normalized_point, u, v);
      localColour = hit_sphere->get_texture_color(u, v);
    } else {
      // Use sphere's base color
      localColour = hit_sphere->colour;
    }
  }

  // Initialize final colour starting with single ambient contribution
  vector3 finalColour = localColour.scalar(ambient_coef);

  // Collect the two light sources in the scene
  std::vector<vector3> lights = {vector3(light1x, light1y, light1z),
                                 vector3(light2x, light2y, light2z)};

  // Iterate over each light source to calculate their diffuse and specular
  // contributions
  for (const vector3 &light : lights) {
    // Calculate direction from point of intersection to light source
    vector3 lightVec = light.subtract(intersection).normalize();

    // Create secondary shadow ray (offset with epsilon constant)
    Ray shadowRay(intersection.add(normalVec.scalar(EPSILON)), lightVec);

    // Check if scene objects block light source, casting a shadow on the floor
    bool inShadow = false;

    // Iterate over spheres in scene
    for (Sphere &sphere : spheres) {
      // Initialize variable to store scalar distance to intersection point
      float s;

      // Check if shadow ray intersects any scene object
      if (sphere.intersect(shadowRay, s)) {
        // If shadow, set pixel as a shadow and break from iteration
        inShadow = true;
        break;
      }
    }

    // Calculate light source's contributions
    vector3 lightColour =
        rayColour(ray, intersection, normalVec, lightVec, localColour);

    // Calculate shadow colour for pixels in shadow area
    if (inShadow) {
      lightColour = lightColour.scalar(1.0f - shadow_coef);
    }

    // Add reflections on spheres
    if (!isFloor && hit_sphere && hit_sphere->reflectivity > 0) {
      // Calculate reflection direction
      vector3 reflectDir = ray.direction.reflect(normalVec);

      // Create reflection ray (slightly offset to prevent self-reflection)
      Ray reflectRay(intersection.add(normalVec.scalar(EPSILON)), reflectDir);

      // Recursively trace reflection ray
      vector3 reflectColour =
          recursiveRayTracer(reflectRay, spheres, depth + 1);

      // Blend between surface colour and reflection based on reflectivity
      lightColour = lightColour.scalar(1 - hit_sphere->reflectivity)
                        .add(reflectColour.scalar(hit_sphere->reflectivity));
    }

    // Add combined light source contributions to final colour
    finalColour = finalColour.add(lightColour);
  }

  // Return final pixel colour from ray
  return finalColour;
}

// Vector3 method implementations from Study Guide.
vector3 vector3::normalize() {
  float length = sqrt((x * x) + (y * y) + (z * z));

  if ((length > -0.01) && (length < 0.01)) {
    return vector3(0.0, 0.0, 0.0);
  } else {
    return vector3((x / length), (y / length), (z / length));
  }
}

vector3 vector3::add(vector3 v) { return vector3(x + v.x, y + v.y, z + v.z); }

vector3 vector3::subtract(vector3 v) const {
  return vector3(x - v.x, y - v.y, z - v.z);
}

vector3 vector3::scalar(float f) { return vector3(x * f, y * f, z * f); }

float vector3::dot(vector3 v) { return ((x * v.x) + (y * v.y) + (z * v.z)); }

vector3 vector3::cross(vector3 v) {
  float x1 = (y * v.z) - (z * v.y);
  float y1 = (z * v.x) - (x * v.z);
  float z1 = (x * v.y) - (y * v.x);

  return vector3(x1, y1, z1);
}

vector3 vector3::reflect(vector3 norm) {
  // u = v - 2 * |Inc * Norm| * Norm
  vector3 n_inc = normalize();
  float term1 = 2 * n_inc.dot(norm);
  vector3 term2 = norm.scalar(term1);

  return vector3(n_inc.subtract(term2));
}

float vector3::distance(vector3 v) {
  float dx = v.x - x;
  float dy = v.y - y;
  float dz = v.z - z;

  return sqrt((dx * dx) + (dy * dy) + (dz * dz));
}

// Helper function to update menu labels with lighting coefficients
void updateMenuLabels() {
  // Generate updated labels
  char ambientLabel[50];
  sprintf(ambientLabel, "Ambient: Current (%.1f), Min/Max (0.1/0.5)",
          ambient_coef);
  char diffuseLabel[50];
  sprintf(diffuseLabel, "Diffuse: Current (%.1f), Min/Max (0.2/1.0)",
          diffuse_coef);
  char specularLabel[50];
  sprintf(specularLabel, "Specular: Current (%.1f), Min/Max (0.2/1.0)",
          specular_coef);
  char shadowLabel[50];
  sprintf(shadowLabel, "Shadow: Current (%.1f), Min/Max (0.0/1.0)",
          shadow_coef);

  // Update all submenu labels
  glutSetMenu(menu);
  glutChangeToSubMenu(1, ambientLabel, ambientSubMenu);
  glutChangeToSubMenu(2, diffuseLabel, diffuseSubMenu);
  glutChangeToSubMenu(3, specularLabel, specularSubMenu);
  glutChangeToSubMenu(4, shadowLabel, shadowSubMenu);
}

// Right mouse click functionlity (adapted from Study Guide).
void mouseFn(int button, int state, int x, int y) {
  switch (button) {
  case GLUT_RIGHT_BUTTON:
    break;
  default:
    break;
  }
}

/**
 * Defines main menu actions. Only the quit option is selected in this main menu
 * (the other menu options branch off to sub menus). Also handles triggering the
 * display redraw event.
 *
 * Adapted from section 20-7 of course textbook: "Computer Graphics with OpenGL"
 */
void menuFn(GLint selectedOption) {
  switch (selectedOption) {
  case 5:
    // Exit the program.
    exit(0);
    break;
  default:
    break;
  }

  // Trigger display redraw event.
  glutPostRedisplay();
}

/**
 * Defines ambient lighting submenu actions. Values are locked between 0.1 and
 * 0.5 to keep the scene looking reasonable.
 */
void ambientMenuFn(GLint selectedOption) {
  float step = 0.1f;

  // Increment or decrement ambient coefficient within defined bounds
  switch (selectedOption) {
  case 1:
    ambient_coef = std::min(0.5f, ambient_coef + step);
    break;
  case 2:
    ambient_coef = std::max(0.1f, ambient_coef - step);
    break;
  default:
    break;
  }

  // Update dynamic menu labels
  updateMenuLabels();

  // Trigger display redraw event.
  glutPostRedisplay();
}

/**
 * Defines diffuse lighting submenu actions. Values are locked between 0.2 and
 * 1.0 to keep the scene looking reasonable.
 */
void diffuseMenuFn(GLint selectedOption) {
  float step = 0.1f;

  // Increment or decrement diffuse coefficient within defined bounds
  switch (selectedOption) {
  case 1:
    diffuse_coef = std::min(1.0f, diffuse_coef + step);
    break;
  case 2:
    diffuse_coef = std::max(0.2f, diffuse_coef - step);
    break;
  default:
    break;
  }

  // Update dynamic menu labels
  updateMenuLabels();

  // Trigger display redraw event.
  glutPostRedisplay();
}

/**
 * Defines specular lighting submenu actions. Values are locked between 0.2 and
 * 1.0 to keep the scene looking reasonable.
 */
void specularMenuFn(GLint selectedOption) {
  float step = 0.1f;

  // Increment or decrement specular coefficient within defined bounds
  switch (selectedOption) {
  case 1:
    specular_coef = std::min(1.0f, specular_coef + step);
    break;
  case 2:
    specular_coef = std::max(0.0f, specular_coef - step);
    break;
  default:
    break;
  }

  // Update dynamic menu labels
  updateMenuLabels();

  // Trigger display redraw event.
  glutPostRedisplay();
}

/**
 * Defines shaodw intensity submenu actions. Values are locked between 0.0 and
 * 1.0.
 */
void shadowMenuFn(GLint selectedOption) {
  float step = 0.1f;

  // Increment or decrement shadow intensity within defined bounds
  switch (selectedOption) {
  case 1:
    shadow_coef = std::min(1.0f, shadow_coef + step);
    break;
  case 2:
    shadow_coef = std::max(0.0f, shadow_coef - step);
    break;
  default:
    break;
  }

  // Update menu labels
  updateMenuLabels();

  // Trigger display redraw event.
  glutPostRedisplay();
}

/**
 * Creates a menu to select lighting parameters.
 * Adapted from section 20-7 of course textbook: "Computer Graphics with OpenGL"
 */
void lightingMenu() {
  // Create ambient lighting sub-submenu.
  ambientSubMenu = glutCreateMenu(ambientMenuFn);
  glutAddMenuEntry("Increase", 1);
  glutAddMenuEntry("Decrease", 2);

  // Create diffuse lighting sub-submenu.
  diffuseSubMenu = glutCreateMenu(diffuseMenuFn);
  glutAddMenuEntry("Increase", 1);
  glutAddMenuEntry("Decrease", 2);

  // Create specular highlight sub-submenu.
  specularSubMenu = glutCreateMenu(specularMenuFn);
  glutAddMenuEntry("Increase", 1);
  glutAddMenuEntry("Decrease", 2);

  // Create shadows submenu.
  shadowSubMenu = glutCreateMenu(shadowMenuFn);
  glutAddMenuEntry("Increase", 1);
  glutAddMenuEntry("Decrease", 2);

  // Create main lighting selection menu.
  menu = glutCreateMenu(menuFn);
  // Creates and assigns initial dynamic menu labels
  char ambientLabel[50];
  sprintf(ambientLabel, "Ambient: Current (%.1f), Min/Max (0.1/0.5)",
          ambient_coef);
  glutAddSubMenu(ambientLabel, ambientSubMenu);

  char diffuseLabel[50];
  sprintf(diffuseLabel, "Diffuse: Current (%.1f), Min/Max (0.2/1.0)",
          diffuse_coef);
  glutAddSubMenu(diffuseLabel, diffuseSubMenu);

  char specularLabel[50];
  sprintf(specularLabel, "Specular: Current (%.1f), Min/Max (0.2/1.0)",
          specular_coef);
  glutAddSubMenu(specularLabel, specularSubMenu);

  char shadowLabel[50];
  sprintf(shadowLabel, "Shadow: Current (%.1f), Min/Max (0.0/1.0)",
          shadow_coef);
  glutAddSubMenu(shadowLabel, shadowSubMenu);

  glutAddMenuEntry("Quit", 5);

  // Assign menu click action to right mouse button.
  glutAttachMenu(GLUT_RIGHT_BUTTON);
}

/**
 * Checks for OpenGL errors and prints the error message to standard output.
 * Taken from Section 3-1 of course textbook: "Computer Graphics with OpenGL"
 */
GLenum errorCheck(void) {
  GLenum code;
  const GLubyte *string;

  code = glGetError();

  if (code != GL_NO_ERROR) {
    string = gluErrorString(code);
    std::cout << "OpenGL error: " << string << std::endl;
  }

  return code;
}
