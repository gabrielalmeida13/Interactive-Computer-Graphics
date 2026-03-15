# Assignment 2: Transforms and Shaders

This assignment introduces movement, transformations, and a simple orbit camera controlled via keyboard input. We also start to cover shaders and the OpenGL Shading Language (GLSL).

### Shaders and Graphics Pipelines

A graphics pipeline defines how the GPU processes primitives such as triangles. Key parts of graphics pipelines are so-called shaders. Shaders are small GPU programs that execute in a massively parallel way during stages of a pipeline, enabling real-time rendering.

Common shader types include:

- Vertex shaders
- Tessellation control shaders
- Tessellation evaluation shaders
- Geometry shaders
- Fragment shaders
- Task shaders
- Mesh shaders

This task focuses on the most common types - **vertex shaders** and **fragment shaders**. In the simplest pipeline for rendering triangle meshes, a vertex shader for every vertex and is responsible for computing their 2D position on the screen. The fragment shader is then executed for every pixel covered by the object and can be used to compute its color (e.g., illumination could be calculated there).

### Input Data
There are different ways to provide a shaders with data, two of which will be relevant for now:  

- **Input Buffers** _(also called vertex input attributes)_
	- Purpose: Allow for massively parallel computing
	- Stored in _vertex buffers_ and _index buffers_
	- Each parallel shader invocation reads a different portion of data
	- Typical contents: vertex positions `x, y, z`, surface normal direction
- **Uniform Buffers**
	- Purpose: Pass data from CPU to GPU
	- Data is constant for all parallel shader invocations
	- Typical contents: camera view and projection matrices, constants

**Important!** Shader locations on CPU and GPU must match.

## Task 2.0: Update the Project

To begin, start by moving the provided `Main.cpp`, `basic.vert` and `basic.frag` files into your [Vulkan Launchpad Starter](https://git.dei.uc.pt/jaliborc/VulkanLaunchpad/tree/main) `src` folder. Replace existing files.


## Task 2.1: Create a Custom Graphics Pipeline

Your first step is to inialize a custom Vulkan graphics pipeline using the `vklCreateGraphicsPipeline` function, which takes a `VklGraphicsPipelineConfig` as input. The required configuration proprieties are:

- Path to vertex shader (`.vert`), relative to root folder
- Path to fragment shader (`.frag`), relative to root folder
- One vertex buffer with position data
- Polygon mode set via `VkPolygonMode`
- Triangle culling disabled via `VkCullModeFlagBits`
- No descriptor layout (yet)

If you were successful, you will see the following image:
<p align="center">
<img src="2.1.webp" width="30%"></img>
<br>
This Result = 1 Point
</p>

## Task 2.2: Create two Uniform Buffers

So far, the fragment shader outputs a hard-coded color. In this task, your goal is to create two uniform buffers, which can be used to pass two different colors from the CPU to the GPU, one for each teapot we plan to render. First, you will need to:

- Create two `UniformData` and write the correct colors into them
- Create two corresponding buffers using `vklCreateHostCoherentBufferWithBackingMemory`
- Copy the data into the GPU using `vklCopyDataIntoHostCoherentBuffer`

Finally, you will need to update your pipeline:

- Add a matching `VkDescriptorSetLayoutBinding` to the graphics pipeline from Task 2.1.
- Declare a uniform buffer in the fragment shader that matches the `UniformData` struct (`binding = 0`)
- Use the uniform color instead of a hardcoded value

_Note:_ Expect validation errors until descriptors are properly bound.

## Task 2.3: Allocate and Write Descriptors

A GPU resource such as a uniform buffer needs to be described in order to be usable in shader programs with so called **descriptors**. Descriptors need to be allocated from a **descriptor pool**, and their **layout** must match the layout that is specified in shaders. More precisely, the layout must match _per set_, which is why it is called **descriptor set layout**. We will only use one set, namely `set = 0.` Therefore, the single used descriptor set layout corresponds to _all_ descriptors that are used in shaders in our case.

Your **objectives** for this task are:

- Create a descriptor pool via `vkCreateDescriptorPool`.
- Describe a descriptor set layout composed of exactly one uniform buffer at `binding = 0` and create the descriptor set layout using `vkCreateDescriptorSetLayout`
- Use `vkAllocateDescriptorSets` to allocate an actual descriptor set from the pool created before.
- We're not done yet because the descriptor set has only been allocated so far. It does not contain any useful/valid data. To fill it with data, create an `VkWriteDescriptorSet`, fill it with the appropriate data for our uniform buffer, and use `vkUpdateDescriptorSets` to fill the descriptor set on the GPU with the set data!

Finally, use the descriptor set during rendering loop with your custom pipeline by utilizing the `drawTeapot(VkPipeline, VkDescriptorSet)` overload.  
_Hint:_ The utility functions `allocDescriptorSet` and `writeDescriptorSet` could help you complete this task.

You should now have this image:
<p align="center">
<img src="2.3.webp" width="30%"></img>
<br>
3 Points
</p>

## Task 2.4: Create View and Projection Matrix

In this task, you will finally start doing algebra with matrices. Implement a camera by calculating the correct `view_matrix` and `projection_matrix`:

- The **view matrix** is applied as a first step and transforms the whole scene such that the coordinate origin of the transformed coordinates compensates for the camera position (we move the world in the opposite direction, not the camera).
- The **projection matrix**, which is  typically a perspective projection or an orthographic projection, is applied as a second step and defines how 3D points in the scene translate to 2D points on the screen.

All settings for the projection are provided, except for aspect ratio, which can be computed from the window dimentions. After computing these matrices, multiply them and copy the result through the uniform buffers. The resulting **view-projection matrix** can be used as a transform on vertex positions on the vertex shader. If you do that, you will get this result:

<p align="center">
<img src="2.4.webp" width="30%"></img>
<br>
4 Points
</p>

**Restriction!** Do not use `glm::lookAt` or `glm::yawPitchRoll` in any task.

## Task 2.5: Create Model Matrices

So far, we've only been able to see one teapot, because both are in the same position. Its time to give each teapot its own location. To do so, calculate the model matrix of each teapot according the the constants provided. You can now calculate a different **model-view-projection matrix** for each one.

The final result will be:
<p align="center">
<img src="2.5.webp" width="30%"></img>
<br>
5 Points
</p>

**Important!** You will need two descriptor sets, uniform buffers and `drawTeapot` calls.

## Task 2.6: Orbit Camera

An "orbit camera" (sometimes also called "arcball camera") is a useful tool to inspect an object. By interacting with it, the camera rotates on a sphere around the focused point. Your **objective** is to implement an orbit camera. Rotation must be controlled by using the _AWSD_ keys on the keyboard, where _D_ and _A_ increase/decrease the yaw angle of the camera, while _W_ and _S_ increase/decrease the pitch. 

To do so, listen to the keypresses. Then, update the `view_matrix` during the draw loop (do not forget to recalculate the uniform values and copy them to the GPU).

**Restriction!** Do not use `glm::lookAt` or `glm::yawPitchRoll` in any task.

## Task 2.7: Depth Test

By default, coloring of rasterized geometry is done in order, and new objects are simply painted over the previous ones.
To ensure that faces further away from the viewer are hidden by nearer surfaces, a depth-test (also called z-test) has to be performed. This can be done by the GPU within a graphics pipeline, but you have to provide the GPU with memory where it can store depth values to perform such a depth test. Memory for this purpose is provided as an additional image, which is called the __depth buffer__.

You will need to:

- Use `vklCreateDeviceLocalImageWithBackingMemory` to create an additional image.
	- Its dimensions must match the swapchain images.
	- Select a suitable format, which is one that offers space for a "depth component" by consulting [the specification](https://www.vulkan.org/learn) for `VkFormat`. There are multiple options. Prefer an option which is widely supported across different GPUs according to the documentation.
	- For image usage, specify the image is going to be used as a depth/stencil attachment.
- Set the `VkClearValue` and configure the depthStencil settings.
	- Depth: Set to $1.0$ (the furthest distance).
	- Stencil: Set to $0$.
- Go back to your `VklSwapchainConfig`. For every `VklSwapchainFramebufferComposition` entry, you need to add the depth buffer details alongside the existing color buffer ones.

Depending of whether you've implemented the depth test, rotating the camera will give you one of these images:
<p align="center">
<img src="2.6.webp" width="30%"></img>
<img src="2.7.webp" width="30%"></img>
<br>
Incorrect = 7/8 points
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;
Correct = 8/8 points
</p>

## Final Task: Delivery

Submit ⚠️ **only and exclusively** your completed `Main.cpp`, `basic.vert` and `basic.frag` files through Inforestudante before the deadline. Your grade will further depend on the midterm questionaire.  

> ⛔ Do **NOT** modify any other file besides these. ⛔ Do **NOT** submit a _.zip_ file.

_Note: The work will be tested on a virtual Windows environment with NVIDIA GPU passthrough on a clean copy of the DEI's Vulkan Launchpad Starter repository. All your files will be placed in the /src folder._

### Grading Policy

Submissions will be compiled and run automatically. It is the student's sole responsibility to ensure a successful submission. A grade of **0** will be automatically assigned, without exception, if:
* The submission contains missing or incorrect files, formats, or file names.
* The code fails to compile or execute correctly or contains malware.
* The submission is not received before the deadline.

Furthermore, your code is expected to compile **without warnings**.