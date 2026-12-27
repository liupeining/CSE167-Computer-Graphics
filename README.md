# CSE 167: Computer Graphics

I took [CSE 167](https://cseweb.ucsd.edu/~tzli/cse167/) at UC San Diego in fall 2023. The homework starts with one circle on a gray background and ends with a 3D viewer that shows models I made myself. This repo has my homework 1 to 4, plus the notes and animations I made while going back over the course.

| My version of *Girl with a Pearl Earring* | A donut, of course |
|:---:|:---:|
| <img src="images/hw4-pearl-earring.gif" width="390" alt="A cartoon Girl with a Pearl Earring turning around in the homework 3 viewer"> | <img src="images/hw4-donut.png" width="390" alt="A pink donut with sprinkles"> |

I modeled both in Blender for homework 4, and they are drawn by the renderer from homework 3.

## Who wrote what

The code is built on [balboa](https://github.com/BachiLi/balboa_public), the course codebase by Tzu-Mao Li. Its commit history and license are kept here.

| From the course | From me |
|---|---|
| Window and image libraries, vector and matrix types, scene file loading, handouts, most of the scenes | The rendering code in [hw1.cpp](src/hw1.cpp), [hw2.cpp](src/hw2.cpp) and [hw3.cpp](src/hw3.cpp), the transforms in the three `*_scenes.cpp` files, the [bear](scenes/hw1/csebear.json), the [icosahedron](scenes/hw2/icosahedron.json) and the [Blender models](scenes/hw4) |

The first commit after the course history is my 2023 homework. The next one is a cleanup from 2026: shared code instead of copies, and the fixes that turned up along the way.

| | Topic | What I implemented |
|---|---|---|
| Homework 1 | 2D graphics | Circles, rectangles and triangles, transforms, antialiasing, transparency. Extra: bounding boxes, animated transforms |
| Homework 2 | 3D on the CPU | Projection, depth buffer, color interpolation, camera and model transforms. Extra: near plane clipping |
| Homework 3 | 3D on the GPU | OpenGL window, shaders, a camera you can move, Phong lighting. Extra: textures, a moving light, point light and spotlight |
| Homework 4 | 3D modeling | A donut and a non-donut |

Homework 5 was a flocking simulation on Shadertoy and is not in this repo.

## What I learned

### Homework 1: drawing in 2D

**Drawing a shape means asking every pixel a question: are you inside?** For a circle, compare a distance. For a triangle, check three edges.

That question gets awkward once the shape is rotated or stretched. The trick is to leave the shape alone and move the pixel with the inverse matrix.

| **Is a point inside a triangle?** | **Is a pixel inside a rotated shape?** |
|:---:|:---:|
| <img src="images/guide/point-in-triangle.gif" width="390" alt="Animation: a point is inside when it lies on the left of all three edges"> | <img src="images/guide/inverse-transform.gif" width="390" alt="Animation: rotating the pixel back makes the rectangle straight, so the test is two comparisons"> |

A yes or no per pixel gives jagged edges. Asking at 16 points inside each pixel and averaging the answers makes them smooth. The animation shows the same idea with 4 points.

Transparency is an average too, between a shape and whatever is behind it. That is why the drawing order matters.

| **Smoother edges** | **How transparent colors stack up** |
|:---:|:---:|
| <img src="images/guide/msaa.gif" width="390" alt="Animation: four samples per pixel give partial coverage along the edge"> | <img src="images/guide/alpha-blending.gif" width="390" alt="Animation: half-transparent red and blue give different colors depending on which is on top"> |

For my own scene I drew the stone bear in front of the CSE building on an iPad. My script [pic2triangle](https://github.com/liupeining/pic2triangle) turned the drawing into triangles, and the renderer above drew them.

<img src="images/hw1-bear.png" width="300" alt="The UCSD stone bear made of yellow triangles">

### Homework 2: the same thing in 3D, by hand

**Once 3D points are projected onto the screen, they are 2D triangles again,** so homework 1 still works. Two things are new: far objects look smaller, and triangles can hide each other.

| **Why distant objects look smaller** | **Which triangle is in front?** |
|:---:|:---:|
| <img src="images/guide/perspective-projection.gif" width="390" alt="Animation: the view frustum is squeezed into a box, which shrinks the far pole"> | <img src="images/guide/depth-buffer.gif" width="390" alt="Animation: a depth buffer keeps the closest triangle for every pixel"> |

Both come from dividing by depth, and that division has two side effects. Colors can no longer be blended evenly across the screen, because the middle of an edge on screen is not its middle in 3D. And a corner behind the camera has a negative depth, so the triangle has to be cut before it is projected.

| **Why interpolation needs perspective correction** | **What if a triangle reaches behind the camera?** |
|:---:|:---:|
| <img src="images/guide/perspective-correction.gif" width="390" alt="Animation: the midpoint on screen is not the midpoint in 3D, so weights are corrected by depth"> | <img src="images/guide/near-plane-clipping.gif" width="390" alt="Animation: a triangle is cut at the near plane and the rest is split into two triangles"> |

A scene places every object and the camera with a chain of matrices. The order of the chain matters.

| **Why the order of transforms matters** | **My scene: an icosahedron** |
|:---:|:---:|
| <img src="images/guide/transform-order.gif" width="390" alt="Animation: rotating then translating a point gives a different result from translating then rotating"> | <img src="images/hw2-icosahedron.png" width="390" alt="A 20-sided shape with a different color at every corner"> |

### Homework 3: handing the work to the GPU

**OpenGL does the steps of homework 2 for you:** clipping, dividing by depth, the depth buffer, and perspective-correct interpolation. What is left to write are two small programs. The vertex shader moves the corners, and the fragment shader picks a color for each pixel.

| Homework 2, my loop on the CPU | Homework 3, OpenGL on the GPU |
|---|---|
| Multiply every vertex by a matrix | Vertex shader |
| Cut at the near plane, divide by depth | Built in |
| Find the covered samples, keep the closest | Built in (`GL_DEPTH_TEST`) |
| Blend the three corner colors | Built in (`out` in one shader, `in` in the next) |
| Write a color | Fragment shader |

The interesting part becomes the light. A surface is brighter when it faces the light, and shiny where it reflects the light into your eyes. Computing this for every pixel, not just at the corners, keeps the highlights sharp.

| **How a surface gets its brightness** | **Per face, per corner, or per pixel?** |
|:---:|:---:|
| <img src="images/guide/blinn-phong.gif" width="390" alt="Animation: diffuse, specular and ambient light change as the light moves"> | <img src="images/guide/shading-frequency.gif" width="390" alt="Animation: flat, Gouraud and Phong shading compute color once per face, per vertex and per pixel"> |

The first animation shows Blinn-Phong. My shader uses the original Phong model, which measures the highlight from the mirror direction instead of the halfway direction. The idea is the same.

Brightness depends on the normal, the direction the surface faces. Stretch a model, and its normals need a different matrix than its points.

| **Why normals need a different matrix** | **When a texture is too small or too large** |
|:---:|:---:|
| <img src="images/guide/normal-transform.gif" width="390" alt="Animation: under a stretch, normals stay perpendicular only with the inverse transpose matrix"> | <img src="images/guide/texture-filtering.gif" width="390" alt="Animation: bilinear interpolation smooths an enlarged texture, and mipmaps remove noise in the distance"> |

Three kinds of light are available: a sun, a sun that moves in a circle, and a lamp with a spotlight.

| **A moving light** | **A lamp and a spotlight** |
|:---:|:---:|
| <img src="images/hw3-moving-light.gif" width="390" alt="The Stanford bunny with light circling around it"> | <img src="images/hw3-point-and-spot.png" width="390" alt="The Stanford bunny lit by a lamp and a spotlight"> |

### Homework 4: making something to draw

**A model is only points, triangles, and an image wrapped around them.** Blender materials do not survive the export, so I baked the colors into a texture first. The renderer then needs nothing more than a mesh and that image.

## Build and run

You need CMake and a C++17 compiler. Everything else comes with the repo. On Linux, GLFW also needs the [X11 or Wayland development packages](https://www.glfw.org/docs/latest/compile_guide.html).

```bash
git clone --recurse-submodules https://github.com/liupeining/CSE167-Computer-Graphics
cd CSE167-Computer-Graphics
mkdir build && cd build
cmake ..
make -j
```

Run the program from inside `build`. Homework 1 and 2 save a picture such as `hw_1_5.png`:

```bash
./balboa -hw 1_5 ../scenes/hw1/csebear.json
./balboa -hw 1_6 ../scenes/hw1/alpha_circles.json
./balboa -hw 2_4 ../scenes/hw2/icosahedron.json
```

Homework 3 and 4 open a window. Move with W, A, S and D, and press Esc to quit:

```bash
./balboa -hw 3_4 ../scenes/hw4/pearl_earring.json -texture ../scenes/hw4/pearl_earring.jpg
./balboa -hw 3_4 ../scenes/hw3/bunny.json -light point_spot
```

| Option | Works with | What it does |
|---|---|---|
| `-animate 24` | `1_4` | Also saves 24 frames that move the shapes back to where they started |
| `-texture <image>` | `3_3`, `3_4` | Uses an image instead of the vertex colors |
| `-light sun`, `moving` or `point_spot` | `3_4` | Chooses the light |
| `-screenshot <png>` | `3_1` to `3_4` | Saves one frame instead of opening a window |
| `-time <seconds>` | with `-screenshot` | Chooses the moment to save |

## Known limitations

- The light goes through objects: there are no shadows.
- The camera moves but does not turn.
- The CPU renderer runs on a single thread.

## Credits

- Course, code base, handouts and most scenes: [Tzu-Mao Li](https://cseweb.ucsd.edu/~tzli/) and [balboa](https://github.com/BachiLi/balboa_public), under the [MIT license](LICENSE). The original README is in [README_balboa.md](README_balboa.md).
- The donut follows Blender Guru's [donut tutorial](https://www.youtube.com/playlist?list=PLjEaoINr3zgFX8ZsChQVQsuDSjEqdWMAD). The girl is based on the painting by Johannes Vermeer.
- Matrix math in homework 3: [GLM](https://github.com/g-truc/glm). Bunny, buddha and their textures: see [README_balboa.md](README_balboa.md).
- I made the animations. Ten of them come from my [GAMES101 notes](https://github.com/liupeining/Games_101), where the same ideas appear.

If you are taking CSE 167, please write your own version first. It is much more fun that way.
