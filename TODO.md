Foundation:
- Log system
- Vulkan support
- Linux build
- Android build
- Skeletal Animation

Rendering:
- Anti-alliasing
- PBR (and PBR Materials support)
- Blending
- Stenciling
- Dynamic Indexing
- Instancing and Frustum Culling
- Picking
- Cube Mapping
- Normal Mapping
- Shadow Mapping
- Ambient Occlusion
- Tesselation

SDK GUI Applications:
- Asset Importer (based on cli importer). Functionality that needs to be added:
  - ability to preview imported resources before saving them as project assets
  - ability to convert all assets from a source directory into formats used by the engine, and to save the result into the project's asset folder while adhering to the directory structure for assets required by that engine
- Content Packer (base on cli converter). Functionality that needs to be added:
  - ability to bundle resources, entity descriptions, and scene descriptions together into a monolithic container with sequential data storage
  - ability to unpack any of the engine's binary data into JSON for manual editing
- Scene Editor. Functionality:
  - construct the scene: define entities as a collection of components (mesh, material, texture, animation, etc.)
  - position entities within the scene space
  - determine the set of resources required for the scene to function correctly
  - invoke the Asset Importer or Content Packer when necessary