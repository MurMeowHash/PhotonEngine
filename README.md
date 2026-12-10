# Photon Engine

Photon Engine is intended to be a high-performance rendering system. That is why it is built on a low-level graphics API (Vulkan), designed with future multithreading support in mind, and its codebase relies heavily on custom allocators and pools. It is built on ideas from Unreal Engine, borrowing its concepts of the RHI and render architecture. Currently, it supports rendering small to medium-sized scenes with opaque geometry and skybox passes.

![Backrooms scene](.github/Media/Backrooms_scene_1.png)
![Backrooms scene in split-screen](.github/Media/Backrooms_scene_split_1.png)

## Features

### Rendering
- **Render proxies:** the render layer represents meshes, materials, textures and objects as proxies that own all render-side state, separated from game objects, so rendering can later move to a dedicated render thread. Each proxy tracks its own changes and commits them to the GPU only when something changed.
- **Materials:** a material combines constant parameters and textures in one object and can provide different shaders per geometry pass, so the same material works across passes.
- **Stateless render pipeline:** the pipeline is created every frame from a `RenderScene` and a set of views and records opaque geometry and skybox passes. It keeps no state between frames, so it is simply a snapshot of the commands for the current scene.
- **Draw sorting:** geometry is ordered by a sort key (currently the pipeline) to minimise pipeline switches.
- **Render target pooling:** intermediate render targets are reused across passes and frames instead of being recreated.
- **Multi-view rendering:** any number of cameras can render into regions of one render target, which enables split-screen or several editor viewports.

### RHI
- **RHI command buffer:** all rendering is recorded through a single RHI command buffer, which hides Vulkan from higher-level code. It supports:
  - render passes, pipeline binding, viewport and scissor state, and indexed and non-indexed draws;
  - binding uniform buffers, textures and samplers per shader or pipeline-wide by shader resource name, plus a global uniform buffer for per-frame data;
  - writing buffers and uniform buffers directly, and writing textures by layer, by mip or by texel;
  - transitioning textures by declaring their old and new usage, which the RHI turns into Synchronization2 barriers, including queue family ownership transfers between the graphics, compute and transfer queues.
- **Command batches:** command buffers are grouped into batches for queue submission, and any binary or timeline semaphore can be inserted between batches, so work is synchronised exactly where it's needed.
- **Deferred deletion:** GPU resources are released only after every queue that used them has passed its timeline semaphore value, so a resource is never destroyed while the GPU still reads it.

### GPU resources and memory
- **Buffer write frequencies:** GPU buffers provide three write frequencies, which tell the RHI which memory allocation strategy to use for the best performance:
  - **Static:** data is updated rarely, so the RHI uses the fastest-access persistent allocation, uploaded through staging.
  - **Dynamic:** data is updated once every several frames. The RHI keeps the allocation until the next write, then safely renames it on write.
  - **Volatile:** data is updated several times per frame. The RHI uses temporary allocations from a bump buffer allocator, so writing is extremely cheap, but the contents are only guaranteed to last one frame.
- **Uniform buffers with resources:** a uniform buffer carries constants together with textures and samplers, so one buffer can represent a whole entity, such as a material, and bind it with a single call.
- **Vertex streams:** vertex data can be split into separate streams (for example position and UV) or interleaved for attributes that always come together. Passes read only the streams they need, and each stream can have its own write frequency.
- **Vulkan memory allocator:** small resources are sub-allocated from pooled memory pages per memory type, and large resources get dedicated allocations. This keeps the number of Vulkan allocations low and avoids costly driver and kernel allocations at runtime.
- **Staging allocator:** temporary upload memory is provided for static buffers and textures.

### Shaders
- **Runtime HLSL compilation:** shaders are written in HLSL and compiled to SPIR-V with DXC when the engine loads them.
- **SPIR-V reflection:** pipeline layouts are generated directly from the compiled shaders, so resources never have to be described by hand.
- **Binding remapping:** shader bindings are rewritten so that each shader stage gets its own descriptor set with bindings ordered from 0 to n, which makes allocating a descriptor set per stage simple.
- **Pipeline and image view caching:** these objects are created on first use and reused for every later request with the same description.

### Engine core
- **Host memory allocators:** linear, page and system allocators share common C++20 concepts, so systems can switch allocation strategies without code changes.
- **Pools:** object pools and cache pools reuse objects, or create them once per unique description, avoiding repeated allocation.
- **Win32 windowing:** native windows with custom event processors connect viewport input directly to the window.
- **Module system:** engine modules handle module-wide setup and give access to shared module resources, with ordered start-up and shutdown.

## Download

### Requirements
- Windows 10 or 11 (x64)
- A GPU and driver with Vulkan 1.3 support
- [Git LFS](https://git-lfs.com/): third-party libraries are stored in LFS
- A MinGW-w64 GCC toolchain with CMake 3.21+ and Ninja. [CLion](https://www.jetbrains.com/clion/) bundles all three, so nothing else is needed if you have it.
- Optional: the [Vulkan SDK](https://vulkan.lunarg.com/), for validation layers

MSVC (Visual Studio) builds are not supported yet.

### Clone
```powershell
git lfs install
git clone https://github.com/MurMeowHash/PhotonEngine.git
```

### Option A: CLion
1. Open the cloned `PhotonEngine` folder in CLion. It configures the project with its bundled toolchain.
2. Select the `LaunchModule` target and the Release profile, then build and run it.

### Option B: command line
MinGW GCC, CMake and Ninja must be on `PATH`. Then build and run:
```powershell
cd PhotonEngine
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
.\Binaries\Game\Release\PhotonEngine.exe
```

The executable is placed in `Binaries/Game/<BuildType>/`, and it finds engine assets and shaders relative to that folder, so keep it there. The Backrooms scene loads on startup.

## Controls

| Action                                      | Input                                               |
|---------------------------------------------|-----------------------------------------------------|
| Movement                                    | W/A/S/D, Q/E (down/up)                              |
| Move faster                                 | Hold Shift                                          |
| Look around                                 | Hold right mouse button + move mouse, or arrow keys |
| Split / unsplit the screen                  | Ctrl + S                                            |
| Switch which split view the camera controls | Tab                                                 |

## Devlog

### How it began
Photon Engine started as a successor to Rat Engine (another project of mine). During Rat Engine development I made a big mistake: I started by developing lots of engine-wide modules that were redundant at the time, such as multithreading or scene management. It ended up with me having some high-level parts but no visuals for a long time (spoiler: the engine was abandoned, and there is still no visual part), and in fact I never worked with the renderer or the graphics API itself. Rat Engine also had a lot of complications. Embedding multithreading from the start introduced a lot of complexity into the code and solved a problem I didn't have: how can I increase performance with multithreading if there is nothing to render and I don't even have engine benchmarks? The other problem was heavy reliance on interfaces and virtual functions. That would be okay in general places, but I introduced virtualization in a hot path, which decreased performance due to virtual call overhead. I wanted to harden my rendering skills and didn't even work on rendering in this engine, which was stupid. So at that moment I decided to pause Rat Engine and start developing Photon Engine, a simpler alternative where I could focus on graphics itself. At first I thought I would return to Rat Engine later, but early in Photon Engine development I realised that, thanks to the mistakes I made in Rat and their solutions in Photon, I could fully abandon Rat in favour of its successor.

### Design details
Unlike Rat, Photon Engine is designed bottom-up: first I write a lower layer and use its API straight from the tick loop to test how it works. Then I write a layer above the previous one and switch the loop to the higher-level layer to test its usage too. The best example: first I designed the Vulkan API primitives and the RHI, and used them straight from the `ViewportInteractor` class to draw the first triangle. The RHI layer was clean, but the code using it was not yet structured into a renderer or anything similar; RHI calls went directly from `ViewportInteractor` to test how it works.

### September 13, 2026
I transitioned some common modules from Rat Engine and made a Start/Tick/Exit core loop to set up the basic engine flow and at least run the engine with an empty window created with the GLFW library. Vulkan instance and device creation were also transitioned from Rat.

### October 2, 2026
I quit my gameplay programmer job, so from here on, active development of Photon Engine started :) I realised that GLFW windows would not be convenient for my intentions, so I built my own Win32 window entities. This allowed me to connect future viewport interaction straight to the window and write custom processors for window events.

### October 17, 2026
Finally, I rendered the first triangle. Things are looking promising: the triangle is rendered fully through the RHI, which gained a command buffer for submitting all rendering commands. This iteration also brought a full setup of the basic Vulkan flow, like swapchains and synchronisation, so now I am left with only extending existing functionality. The best part here is command contexts, which allow me to form batches of Vulkan commands for queue submissions and insert any kind of semaphore between batches to synchronise them if needed. But the triangle's vertex data is still hardcoded in the shader.

![First triangle](.github/Media/Devlog_triangle.png)

### October 27, 2026
I introduced RHI buffers, through which I was able to create vertex and index buffers to pass vertex data from the CPU to the shader. The cool thing here is the buffers themselves: they have a thing called an "update strategy", which abstracts the buffer's memory management approach away from the RHI primitive. This way I can hint to an RHI buffer how its data will be used, so that it uses buffer memory in the most efficient way. This iteration brought only the static update strategy, which uses a static memory allocation and writes the buffer through a staged copy.

I split vertex buffer bindings into streams, so that I can use different streams for vertex data, for example a separate position stream and a separate UV stream. Still, I left an option for interleaving data that always comes in pairs. The cool outcome of this separation is that passes that need a specific stream won't need to read all vertex data, so they use less memory bandwidth. Or I can give a stream a different buffer update strategy if, for example, it is written every frame, which is also more efficient than rewriting one whole interleaved buffer when, say, just the vertex colours change.

![Vertex buffers](.github/Media/Devlog_vertex_buffer.gif)

### November 5, 2026
I went 3D. Not much work was done since the last entry: I added uniform buffers and connected SPIR-V reflection to automatically deduce the resource layout of a pipeline and to reassign resource bindings inside the shader, so that each descriptor set matches a shader stage and the bindings inside a set are ordered from 0 to n for convenience. This way I could easily allocate a descriptor set per shader stage and pull resource binding indices from reflection.

![First 3D scene](.github/Media/Devlog_3D.png)

### November 12, 2026
The next step was textures. I made comprehensive RHI texture writing, which allows me to write texture data by layer, by mip and by texel. Just for fun, I ran an experiment of rendering without shaders and a pipeline, writing data straight into the back buffer. Each frame I wrote the container texture's data texel by texel into the frame's render target (the acquired swapchain image) and filled the rest of the area with a colour.

![Rendering without a pipeline](.github/Media/Devlog_render_without_pipeline.png)

### November 15, 2026
RHI uniform buffers got an upgrade: I made them capable of storing resources such as textures and samplers. This way a CPU uniform buffer can represent one entity, such as a material, which can contain, for example, both a base colour texture and a base colour value. Constant data is written straight into the buffer and resources are written into a resource table; when the uniform buffer is bound, both the constant data and the resources are bound with one command. I modified my dummy triangle shader to accept textures and samplers to texture a cube, and I also added skybox sampling, since it cost almost nothing.

![Textured scene with a skybox](.github/Media/Devlog_textured_scene.png)

### December 6, 2026
Until now, high-level rendering was spaghetti code issuing draw commands through the RHI command buffer, which allowed me to draw only one object and the skybox. It was very simple, but unfortunately it did not let me test the engine on bigger samples, so I refactored the render side. I made a new layer one level above the RHI, which introduced primitives such as `RenderObject`, `RenderTexture` and so on that abstract the client from calling the RHI. These primitives fully own render state, and I tried my best to create a convenient API for creating them, so that later it will be easy to introduce a separate render thread and make it own these primitives. Along with the proxies, I introduced a render pipeline, which takes the proxies as input through a `RenderScene`, also takes different views of the scene, and records opaque and skybox passes. For geometry, I added sorting by a key; so far, geometry is sorted only by pipeline. Thanks to the render scene and render target pools, the render pipeline can be stateless, so it is created per frame, just as a snapshot of the recorded commands for a scene.

![Backrooms scene](.github/Media/Devlog_backrooms_1.png)
![Backrooms scene](.github/Media/Devlog_backrooms_2.png)
