/**
 * Name:              Richard Jacklin
 * Student ID:        3113256
 * Assignment Number: Final Project
 */

#include "./include/utils.h"

/*
 * Public domain, single-header image loading library.
 * This is used for loading texture image in Linux environment. The textbook
 * implementation is Windows-only.
 *
 * Source: https://github.com/nothings/stb#stb_libs
 */
#define STB_IMAGE_IMPLEMENTATION
#include "./include/stb_image.h"

void init(void) {
  // Set display window colour to white.
  glClearColor(1.0, 1.0, 1.0, 0.0);

  // Switch to projection matrix mode.
  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();
  glFrustum(-1.0, 1.0, -1.0, 1.0, 1.5, 200.0);

  // Check for errors
  errorCheck();
}

void display(void) {
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  // Load the identity matrix.
  glLoadIdentity();

  // Define a vector to store calculated frame buffer pixels.
  std::vector<vector3> frameBuffer(WIDTH * HEIGHT);

  // Set up the camera viewing transformation.
  gluLookAt(viewer.x, viewer.y, viewer.z, // Eye position
            center.x, center.y, center.z, // Look at point
            up.x, up.y, up.z              // Up vector
  );

  // Calculate fixed camera basis vectors (using right-handed coordinate system)
  vector3 forwardDir = center.subtract(viewer).normalize();
  vector3 rightDir = forwardDir.cross(up).normalize();
  vector3 upDir = rightDir.cross(forwardDir).normalize();

  // Setup scene objectsopengl
  std::vector<Sphere> spheres = {
      // Left, reflective grey sphere
      Sphere(vector3(1.5f, 0.5f, 0.0f), 0.5f, grey, 0.4f),

      // Right, textured sphere
      Sphere(vector3(-1.5f, 0.5f, 0.0f), 0.5f, white, 0.0f),
  };

  // Load texture for the right sphere
  spheres[1].load_texture("./wood.jpg");

  // Iterate over each pixel in the scene, calculating its colour and storing in
  // frame buffer.
  for (int y = 0; y < HEIGHT; y++) {
    for (int x = 0; x < WIDTH; x++) {
      // Convert pixel coordinates to normalized device coordinates
      float horizontal = (2.0f * x) / WIDTH - 1.0f;
      float vertical = (2.0f * y) / HEIGHT - 1.0f;

      // Store calculated ray direction
      vector3 direction = forwardDir.add(rightDir.scalar(horizontal))
                              .add(upDir.scalar(vertical))
                              .normalize();

      // Create ray
      Ray ray(viewer, direction);

      // Calculate colour
      vector3 colour = recursiveRayTracer(ray, spheres);

      // Store coloured pixel in frame buffer
      frameBuffer[y * WIDTH + x] = colour;
    }
  }

  // Draw the ray-traced image
  glDrawPixels(WIDTH, HEIGHT, GL_RGB, GL_FLOAT, frameBuffer.data());

  glutSwapBuffers();
}

/**
 * Callback function: Handles window resizing.
 *
 * @param w     new window width
 * @param h     new window height
 */
void reshape(int w, int h) {
  // Retrace each pixel when window is resized
  WIDTH = w;
  HEIGHT = h;

  // Set the viewport to cover the entire window
  glViewport(0, 0, (GLsizei)w, (GLsizei)h);

  // Switch to projection matrix mode
  glMatrixMode(GL_PROJECTION);

  // Load identity matrix.
  glLoadIdentity();

  // Set up perspective projection.
  glFrustum(-1.0, 1.0, -1.0, 1.0, 1.5, 200.0);

  // Switch back to modelview matrix for rendering
  glMatrixMode(GL_MODELVIEW);

  // Clear the colour bufer.
  glClear(GL_COLOR_BUFFER_BIT);
}

/**
 * Entry point of the program
 */
int main(int argc, char **argv) {
  // Initialize GLUT.
  glutInit(&argc, argv);

  // Set display mode (double buffer, RGB colour, depth).
  glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);

  // Set window size and position.
  glutInitWindowSize(WIDTH, HEIGHT);
  glutInitWindowPosition(100, 100);

  // Create the window.
  glutCreateWindow("COMP390 Final Project - Shadow Scene");

  // Call initialization routines.
  init();

  // Initiate mouse functionality.
  glutMouseFunc(mouseFn);

  // Initialize the lighting menu.
  lightingMenu();

  // Set the display and reshape functions.
  glutDisplayFunc(display);
  glutReshapeFunc(reshape);

  // Begin main loop (activates all display loops and their graphic content).
  glutMainLoop();

  return 0;
}
