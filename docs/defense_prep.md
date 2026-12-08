# Team Defense Preparation Guide

Use this guide during pair code reviews and mock defenses so all four team members can explain every part of the codebase confidently.

---

## 1. How Data Flows From Vertex Buffer to Pixel

1. **CPU Geometry (`SphereGenerator::generate`):** Produces `std::vector<Vertex>` (`position`, `normal`, `uv`, `tangent`) and `std::vector<unsigned int>` indices.
2. **GPU Upload (`Mesh::upload`):** Creates and binds a VAO, uploads vertices to `GL_ARRAY_BUFFER` (VBO) and indices to `GL_ELEMENT_ARRAY_BUFFER` (EBO), and binds attributes `0`–`3` via `glVertexAttribPointer`.
3. **Draw Call (`Mesh::draw` / `drawInstanced`):** Binds the VAO and issues `glDrawElements` (or `glDrawElementsInstanced` for the 2,200 asteroids).
4. **Vertex Shader (`blinn_phong.vert`):** Transforms object-space `aPos` to world space (`uModel * vec4(aPos, 1.0)`) and clip space (`uProj * uView * worldPos`), and transforms normals by `uNormalMatrix`.
5. **Rasterization & Interpolation:** OpenGL performs perspective divide (`gl_Position.xyz / gl_Position.w`), viewport mapping, triangle setup, and perspective-correct interpolation of `vWorldPos`, `vNormal`, and `vTexCoord`.
6. **Fragment Shader (`blinn_phong.frag`):** Samples textures (`uDiffuseMap`, `uSpecularMap`, `uNightMap`), evaluates Blinn-Phong lighting in linear space, gamma-encodes (`pow(..., vec3(1.0 / 2.2))`), and writes `FragColor` (subject to depth test and optional alpha blending).

---

## 2. Core Defense Questions & Exact Answers

### Transformations & Hierarchy
* **Q: Why is the matrix order `Translate * RotateTilt * RotateSpin * Scale`?**  
  In column-major GLM (`M * v`), the rightmost matrix applies first: first scale the unit sphere to its radius, then spin around its local Y axis, then tilt its axis around Z, and finally translate it to its world orbit position.
* **Q: Why doesn't the Moon shrink or spin wildly with Earth?**  
  `computeHierarchyTransforms` ([Planet.cpp](file:///c:/Users/Alazar/OneDrive/Documents/WIN2026/CG/Project/src/scene/Planet.cpp)) stores `worldPosition` separately from `modelMatrix`. Children (`Moon`, `Phobos`, `Io`, `Europa`, `Ganymede`, `Titan`, `Titania`, `Triton`) add their own XZ orbit offset to `parent.worldPosition`, never multiplying by `parent.modelMatrix`.
* **Q: Why are there two scale modes (`Friendly` and `LessCompressed`) instead of 1:1 true astronomical scale?**  
  In reality, Earth orbits at ~23,500 Earth radii from the Sun. A standard perspective camera + 24-bit depth buffer cannot keep both planets and their orbits visibly inspectable at true scale.

### Lighting & Color Space
* **Q: How does Blinn-Phong differ from Phong, and why use it?**  
  Phong computes `dot(R, V)` using the reflected light vector `R = reflect(-L, N)`. Blinn-Phong computes `dot(N, H)` using the half-vector `H = normalize(L + V)`, which is cheaper to evaluate, avoids harsh cutoffs when `dot(R, V)` flips negative at grazing angles, and produces smoother ocean highlights.
* **Q: Why pass `uNormalMatrix = inverseTranspose(mat3(uModel))` instead of `mat3(uModel)`?**  
  Translation does not affect direction vectors, and non-uniform scaling (e.g., on irregular asteroids) distorts perpendicularity if applied directly to normals. The inverse transpose preserves orthogonality between transformed surface tangents and normals.
* **Q: Why load diffuse/night maps as `GL_SRGB8` and specular/cloud maps as linear (`GL_RGB8`/`GL_RGBA8`)?**  
  Color textures are authored in gamma-encoded sRGB, so `GL_SRGB8` lets the GPU hardware linearize samples on fetch. Lighting math (`ambient + diffuse + specular`) is physically additive only in linear space; then `pow(..., vec3(1.0 / 2.2))` converts the final pixel back to sRGB for display. Data masks (specular roughness, cloud alpha) are already linear values and must not be gamma-decoded.

### Geometry, Texturing & Blending
* **Q: How is the sphere generated, and why duplicate vertices along the seam (`slices + 1`)?**  
  Latitudes (`phi` in `[0, π]`) and longitudes (`theta` in `[0, 2π]`) form a grid. On a unit sphere, `normal = normalize(position)`. The seam at `theta = 0` and `theta = 2π` shares the same 3D position (`u = 0.0` vs. `u = 1.0`). Duplicating that column of vertices prevents triangles on the last slice from interpolating UVs backward across the entire texture (`1.0 → 0.0`).
* **Q: Why do transparent objects (Saturn's rings, Earth's clouds) draw last, sorted back-to-front, with `glDepthMask(GL_FALSE)`?**  
  Alpha blending mixes the incoming fragment with the framebuffer's existing color (`srcAlpha * src + (1 - srcAlpha) * dst`). Drawing opaque planets first populates the depth buffer so pixels behind planets are rejected. Disabling depth writes (`glDepthMask(GL_FALSE)`) ensures a semi-transparent cloud or ring pixel never hides a transparent object behind it, while sorting back-to-front ensures correct blending order between Saturn's rings and Earth's clouds.

### Skybox, Instancing & HUD
* **Q: How does the skybox stay infinitely far away and behind all planets?**  
  `skybox.vert` strips translation with `mat4(mat3(uView))` so camera movement never shifts the stars, and sets `gl_Position = pos.xyww` so `z / w = 1.0` (exact far plane). `Skybox::draw` sets `glDepthFunc(GL_LEQUAL)` and `glDepthMask(GL_FALSE)` and renders after opaque geometry, so only background pixels (`depth == 1.0`) pass the depth test.
* **Q: How does `AsteroidBelt` draw 2,200 rocks in a single draw call?**  
  An instance VBO stores 2,200 `mat4` matrices. Because a `mat4` exceeds 4 floats, it binds to vertex attribute locations `4`, `5`, `6`, and `7` (one `vec4` column each) with `glVertexAttribDivisor(loc, 1)` so the GPU advances one matrix per instance instead of per vertex during `glDrawElementsInstanced`.
* **Q: How do 3D planet labels appear over planets without a GUI library?**  
  `Hud::drawLabels` calls `glm::project` to transform each body's 3D anchor (`worldPos + upOffset`) through `view`, `proj`, and `viewport` into 2D pixel coordinates, then `TextRenderer` draws textured quads indexed into a 16×16 monospace bitmap font atlas under `glm::ortho`.

---

## 3. Live Demo Script (~3 Minutes)

1. **System Overview (`0` / `Home`):** Show the Sun lighting all 8 planets, orbital paths, the 2,200-asteroid belt, and the Milky Way cubemap skybox. Press **`F1`** to show the underlying sphere and asteroid meshes in wireframe, then press **`F1`** again.
2. **Earth Close-Up (`3`):** Orbit slowly around Earth to show ocean specular highlights (`earth_specular.jpg`), rotating cloud shell (`earth_clouds.png`), night city lights (`earth_night.jpg`) across the terminator, and Earth's Moon orbiting Earth's live position.
3. **Saturn & Jupiter (`6`, then `5`):** Show Saturn's alpha-blended double-sided rings and Titan (`6`), then Jupiter's three Galilean moons (`5`).
4. **Controls & Scale Modes (`Pause`, `Rev`, `M`, `O`, `L`, `H`):** Click **`Rev`** and **`Fast+`** in the corner control panel, toggle **`Scale: Wide`** (`M`) to show `Friendly` vs. `LessCompressed`, and toggle orbits (`O`), labels (`L`), and panel collapse (`H`).
