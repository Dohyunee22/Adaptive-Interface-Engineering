# Web Simulation Engineering

<!-- CURRENT_BUILD_SCOPE -->
## Current source-based build

The earlier development results below describe the
December 2 web milestone and its prebuilt engine.

The current public SIL uses a source-based WebAssembly
build with automated regression and browser tests.

From the repository root:

```bash
cd hardware-handover/web/white-studio-minimal
bash build.sh
bash test.sh
```

The historical browser engine and current SIL are
separate verification scopes.

## Accessible Dial — Bauhaus White Edition

**[Launch Live Demo](https://accessible-dial-white.netlify.app/)**

![Bauhaus Design Reference](../web/design-reference.png)

## 1. Development Objective

The objective was to develop a browser-based virtual
laboratory that demonstrates selected embedded software
behavior independently of physical hardware.

Rather than recreating all firmware algorithms in
JavaScript, the implementation reuses selected original
C++ modules through WebAssembly.

This approach reduces duplication between embedded
software logic and browser simulation.

## 2. Technical Stack

| Technology | Responsibility |
|---|---|
| C++ | Core software algorithms |
| Arduino compatibility layer | Browser build adaptation |
| Adafruit GFX | Native display rendering |
| Emscripten | WebAssembly compilation |
| WebAssembly | Browser execution of C++ logic |
| JavaScript | Interaction and simulation management |
| SVG | Resolution-independent display presentation |
| HTML | Application structure |
| CSS | Bauhaus visual design and responsive layout |
| Node.js | Engine regression verification |
| Python | Build and validation automation |
| Netlify | Static web deployment |
| GitHub | Source and technical documentation |

## 3. Software Architecture

```mermaid
flowchart TD
    A[Hardened Master C++ Modules]
    A --> B[Arduino Compatibility Layer]
    B --> C[Emscripten Compilation]
    C --> D[WebAssembly Engine]
    D --> E[Control and State Algorithms]
    D --> F[Native LCD Framebuffer]
    D --> G[C++ View Metadata]
    E --> H[JavaScript Interaction Layer]
    F --> I[Hardware View]
    G --> J[SVG Studio View]
    H --> K[Virtual Laboratory]
    I --> K
    J --> K
    K --> L[Netlify Deployment]
```

## 4. Original Source Reuse

Nine C++ source headers from the Hardened Master
were selected for the browser build.

The software modules cover:

- Rotary input logic.
- Interface state representation.
- LCD state and view models.
- Native LCD rendering.
- Logical LED Matrix rendering.
- Logical audio feedback patterns.
- Experimental context-aware display policy.

The original source headers were verified against
the Master archive before WebAssembly compilation.

The browser build does not represent a complete
hardware-ready firmware environment.

## 5. WebAssembly Integration

The selected C++ algorithms were compiled with
Emscripten and connected to JavaScript.

The browser integration exposes logical operations
for simulation and display presentation.

| Interface | Purpose |
|---|---|
| web_reset | Reset simulated software state |
| web_snapshot | Update the display model |
| web_action | Process interface actions |
| web_render | Render the LCD framebuffer |
| web_framebuffer | Access framebuffer data |
| web_info | Retrieve display text |
| web_view_data | Retrieve structured display metadata |
| web_angle | Process virtual rotary angle |
| web_move | Process logical adjustment |
| web_matrix | Generate logical matrix output |

These browser functions operate on simulated inputs
and software state.

## 6. Native LCD Hardware View

The Hardware View retains the original native rendering
path and displays its 240 x 240 RGB565 framebuffer.

This allows inspection of the original display logic
without replacing it with a separately authored
JavaScript representation.

Enlarging a small raster framebuffer can introduce
visible pixelation. This motivated a separate Studio
presentation layer.

## 7. SVG Studio View

The initial high-resolution presentation explored
vector reconstruction from rendered framebuffer data.

The final Bauhaus White Edition instead uses a
structured C++ view metadata bridge.

The bridge exposes information including:

- Selected visual theme.
- Glyph and icon type.
- Semantic status color.
- Footer color.
- Circular gauge properties.
- Display text-size preference.
- Graph sample values.
- Blank-screen state.

JavaScript consumes this metadata and presents it
through SVG typography and geometric shapes.

The Studio View is a resolution-independent visual
adaptation of the firmware model, rather than a
pixel-identical physical LCD reproduction.

## 8. Dual Rendering Architecture

```mermaid
flowchart LR
    A[C++ View Model] --> B[Original Renderer]
    A --> C[Metadata Bridge]
    B --> D[RGB565 Framebuffer]
    C --> E[JavaScript SVG Renderer]
    D --> F[Hardware View]
    E --> G[Studio View]
```

| Hardware View | Studio View |
|---|---|
| Original raster renderer | Scalable SVG presentation |
| Native display dimensions | Responsive browser display |
| Firmware rendering inspection | High-resolution visual communication |
| Framebuffer output | Structured view metadata |

Both views are connected to the simulated software
model, while their visual rendering paths differ.

## 9. Interactive Virtual Laboratory

The application includes a virtual rotary interface
and software controls for exploring display behavior.

The logical interaction workflow is:

1. Receive a virtual rotary input or user action.
2. Process the selected C++ control algorithm.
3. Update the requested logical value.
4. Simulate a communication response.
5. Update the software state model.
6. Generate display and feedback information.
7. Render the current application view.

Physical sensors, communication and outputs
are represented by simulated data.

## 10. Display and Feedback Coverage

### LCD

Thirteen interface pages support information
presentation and software diagnostics.

### LED Matrix

Fifteen logical display modes provide alternative
representations of brightness and system context.

### Audio

Logical audio feedback patterns include numeric
readback and change or endpoint notifications.

### Design Gallery

The gallery presents static design concepts
separately from live simulated device state.

## 11. System Lab and Exception Handling

The browser laboratory provides controls for exploring
selected exceptional software conditions.

Examples include:

- Pending confirmation.
- Incorrect confirmation values.
- Delayed or missing responses.
- Communication loss.
- Recovery scenarios.
- Stale environmental samples.
- Duplicate or outdated sensor data.
- Disabled recommendation behavior.

The browser response model is simulated and does
not measure real communication performance.

## 12. Bauhaus Visual Design

The interface uses geometric composition,
restrained typography and semantic color.

| Color | Design function |
|---|---|
| Ivory | Primary visual background |
| Cobalt blue | Information and interaction |
| Yellow | Attention and endpoint representation |
| Red | Fault and unavailable states |
| Green | Confirmed state |

Visual status is communicated using a combination
of text, symbols and color.

The design is accessibility-oriented but has not
yet undergone formal accessibility certification
or intended-user evaluation.

## 13. Development Challenges

### Challenge A — Browser Compatibility

The original C++ source depended on embedded APIs.

An Arduino compatibility layer was used to support
the selected software modules in the browser build.

A missing radians function was identified during
compilation and corrected in that compatibility layer.

### Challenge B — Build Script Reliability

An unintended recursive script execution problem
was identified through terminal diagnostics.

The build workflow was reorganized and the original
Master archive was retained unchanged.

### Challenge C — Display Resolution

Enlarging the native LCD framebuffer reduced
typographic and geometric clarity.

A structured metadata bridge and scalable SVG
renderer were introduced for the Studio View.

### Challenge D — Software Consistency

Separately implementing the firmware logic in
JavaScript could introduce behavioral differences.

Selected original C++ algorithms were reused
through WebAssembly instead.

### Challenge E — Experimental Feature Boundaries

The context-aware matrix policy remains separate
from the active firmware.

Its browser simulation is documented as experimental
rather than completed physical integration.

## 14. Software Verification

| Verification | Recorded result |
|---|---:|
| Master archive file integrity | 947 / 947 |
| Reused C++ headers verified | 9 |
| WebAssembly compilation | Passed |
| Basic engine checks | 1656 |
| View metadata cases | 42 |
| Bauhaus JavaScript syntax | Passed |
| Original JavaScript syntax | Passed |
| Original control identifiers | Preserved |
| Netlify deployment | Completed |

### Basic Engine Checks

| Category | Count |
|---|---:|
| LCD pages across three themes | 39 |
| Matrix modes across brightness values | 1515 |
| Numeric audio patterns | 101 |
| Basic rotary movement | 1 |
| Total | 1656 |

### View Metadata Checks

| Category | Count |
|---|---:|
| LCD pages and themes | 39 |
| Pending state | 1 |
| Unavailable state | 1 |
| Simulation state | 1 |
| Total | 42 |

The recorded checks were rerun successfully against
the portfolio's prebuilt browser engine.

These checks do not establish complete browser
interaction coverage or physical reliability.

## 15. Deployment

Deployment date: December 2, 2026.

The final application was deployed as a static
web application to the existing Netlify project.

The final deployment log reported nine files.

Production:

https://accessible-dial-white.netlify.app/

The original firmware archive and previous
Studio edition were retained separately.

## 16. Local Demonstration

From the repository root:

```bash
python3 -m http.server 8000 --bind 127.0.0.1 --directory web
```

Open:

http://127.0.0.1:8000

Stop the server with Ctrl+C.

## 17. Engine Regression Test

Requires Node.js.

```bash
node tests/test_engine.cjs "$PWD/web/engine.js"
```

Expected recorded output:

```text
PASS: Original 1656 engine checks
PASS: View metadata cases 42
ALL ENGINE TESTS PASSED
```

## 18. Source File Reference

| File | Responsibility |
|---|---|
| web/index.html | Application structure |
| web/bauhaus.css | Visual design and layout |
| web/bauhaus.js | Studio presentation and interaction |
| web/engine.js | Prebuilt WebAssembly-enabled engine |
| tools/web_engine.cpp | Browser C++ integration |
| tests/test_engine.cjs | Engine regression testing |
| web/BUILD_REPORT.json | Recorded build metadata |
| web/SOURCE_HASHES.txt | Original source hash metadata |
| web/THIRD_PARTY_LICENSES.txt | Dependency license information |

The repository includes selected source modules
and a prebuilt browser engine.

The complete original compilation environment,
compatibility layer and third-party build dependencies
are not included as a fully reproducible build package.

## 19. Individual Contribution

The software milestone was developed by the software
contributor within a two-person team project.

Responsibilities include:

- Software architecture and algorithms.
- Browser-compatible C++ integration.
- WebAssembly build and debugging.
- Native framebuffer visualization.
- SVG Studio presentation.
- Virtual laboratory interface.
- Bauhaus visual design.
- Software verification.
- Deployment and documentation.

The teammate contributed the initial project concept,
haptic feedback implementation and hardware control.

## 20. Remaining Work

- Physical system integration and validation.
- Haptic integration.
- Real communication measurements.
- Full browser interaction regression.
- Accessibility evaluation with intended users.
- Complete reproducible browser build packaging.

## Conclusion

The virtual laboratory demonstrates an approach to
connecting embedded C++ software with an interactive,
browser-based presentation layer.

It combines shared software logic, dual display
rendering, documented validation and web deployment
while maintaining explicit simulation boundaries.
