# DDC Editor — Design Plan

## Background

The existing editor (`fbpedit`) is a 2200-line ncurses application using forms, menus, and panels. It lives in `ddc_version1` and `ddc_version2` but was never ported to the current DDC codebase (the `DDC_BUILD_EDITOR` CMake option exists but the source file was never copied over).

The current DDC project already has:
- A JSON schema for program definitions (`schemas/ddc-program.json`)
- A JSON serializer using json-c (`src/serialize/serialize_json.c`)
- A complete block/IO type registry with string-based lookup
- A builder API for constructing programs programmatically

## Recommended Approach: CLI + Web Editor

### Phase 1: CLI Tool (`ddc`)

A command-line tool with subcommands that operates on JSON program files. The user edits JSON files in their preferred editor; the CLI handles validation, conversion, and execution.

**Designed commands:**

```
ddc new <file.json>                    # Create a new empty program
ddc add <file.json> <type> [options]   # Add a block (--io, --config, --sequence)
ddc remove <file.json> <sequence>      # Remove a block by sequence number
ddc validate <file.json>               # Validate against the schema + runtime
ddc run <file.json> [--iters N]        # Execute the program
ddc graph <file.json>                  # Generate a visual graph (graphviz DOT → SVG/PNG)
ddc convert <file> [--to json|raw]     # Convert between binary and JSON formats
```

**Implementation notes:**
- Written in C, links directly to the `libddc.a` library
- Reuses the JSON serializer for the primary file format
- `ddc new` creates a minimal `{"program": {"blocks": []}}`
- `ddc add` parses CLI args and directly manipulates the JSON file (or rebuilds via the builder)
- `ddc graph` generates a graphviz DOT file and invokes `dot` to render

### Phase 2: Web-Based Block Editor

A lightweight web app (Python Flask/FastAPI backend + HTML/JS frontend) providing a visual drag-and-drop block editor.

**Backend (Python):**
- Serves a REST API wrapping `ddc` CLI calls or the JSON serializer
- Or: call the C JSON serializer directly via subprocess or ctypes
- Endpoints: `GET /program`, `PUT /program`, `GET /blocks`, `POST /blocks`, `GET /graph`

**Frontend (HTML/JS):**
- Drag-and-drop block canvas using a JS library like:
  - [Blockly](https://developers.google.com/blockly) (Google, mature)
  - [Rete.js](https://rete.js.org/) (visual node editor)
  - [Joint.js](https://www.jointjs.com/) (diagramming library)
  - Custom SVG/Canvas for a simpler, domain-specific UI
- Displays blocks as boxes with input/output ports
- Click to connect ports (IO references)
- Editor panel for block config (sub_id for CALL, value for string/itoa)
- Sidebar with available block types (populated from the registry)
- Save/load via JSON files

**Implementation notes:**
- The frontend can be a single HTML file with embedded JS for simplicity
- Backend is optional if the frontend directly reads/writes JSON files (browser File API)
- The JSON schema enables frontend validation without a backend

## Rejected Approaches

### ncurses rewrite
The existing fbpedit is 2200 lines of forms/widget code and is clunky. A rewrite in ncurses would still be terminal-bound and harder to make visually intuitive for block editing.

### VS Code extension
Only works in VS Code, requires TypeScript knowledge, and locks the tool to one editor ecosystem.

### Electron/standalone desktop app
Heavy dependency (~200MB), overkill for what is fundamentally a developer tool.

### Modern C++ TUI (FTXUI)
C++ dependency, still terminal-bound, and block diagrams are inherently visual — better suited to a graphical/web medium.
