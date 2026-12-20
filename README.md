<div align="center">

# Model Context Protocol for Unreal Engine
<span style="color: #555555">unreal-mcp</span>

[![License: MITNC-1.0](https://img.shields.io/badge/License-MITNC--1.0-red.svg)](LICENSE) [![Upstream: MIT](https://img.shields.io/badge/Upstream-MIT-blue.svg)](LICENSE.upstream)
[![Unreal Engine](https://img.shields.io/badge/Unreal%20Engine-5.6-orange)](https://www.unrealengine.com)
[![Python](https://img.shields.io/badge/Python-3.12%2B-yellow)](https://www.python.org)
[![Status](https://img.shields.io/badge/Status-Experimental-red)](https://github.com/chongdashu/unreal-mcp)

</div>

This project enables AI assistant clients like Cursor, Windsurf, Claude Desktop and Kimi Code to control Unreal Engine through natural language using the Model Context Protocol (MCP).

> Fork of [chongdashu/unreal-mcp](https://github.com/chongdashu/unreal-mcp), adapted for **Unreal Engine 5.6** and heavily extended for agentic development: automated verification loops (PIE / screenshots / logs), fine-grained Blueprint editing, structured compile errors, and asset operations.

## ⚠️ Experimental Status

This project is currently in an **EXPERIMENTAL** state. The API, functionality, and implementation details are subject to significant changes. While we encourage testing and feedback, please be aware that:

- Breaking changes may occur without notice
- Features may be incomplete or unstable
- Documentation may be outdated or missing
- Production use is not recommended at this time

## 🌟 Overview

The Unreal MCP integration provides comprehensive tools for controlling Unreal Engine through natural language:

| Category | Capabilities |
|----------|-------------|
| **Actor Management** | • Create and delete actors (cubes, spheres, lights, cameras, etc.)<br>• Set actor transforms (position, rotation, scale)<br>• Query actor properties and find actors by name<br>• List all actors in the current level<br>• Component-level diagnostics: bounds, mesh path, visibility (pivot/rendering issue triage)<br>• Fix mesh pivot offsets via component-relative transforms |
| **Verification Loop** | • Run console commands in editor or PIE world<br>• Start/stop Play-In-Editor, simulate key input into the PIE viewport<br>• Screenshots from any viewpoint: actor transform, explicit location/rotation, or current view — waits for the file to land on disk<br>• Call Blueprint/C++ functions on live actors and read back return values<br>• Read back the editor Output Log (in-memory ring buffer, category/severity filters)<br>• Editor undo/redo for safe experimentation |
| **Blueprint Development** | • Create new Blueprint classes with custom components<br>• Add and configure components (mesh, camera, light, etc.)<br>• Set component properties and physics settings<br>• Compile Blueprints with **structured compiler feedback** (num_errors / num_warnings / messages[] with severity + text)<br>• Spawn Blueprint actors, create input mappings |
| **Blueprint Node Graph** | • Add event nodes (BeginPlay, Tick, etc.), input action nodes, function call nodes<br>• Connect nodes, **disconnect specific wires or all links on a pin**<br>• **Set literal default values on pins** (bool/int/float/string/enum/struct)<br>• **Move/reposition existing nodes**<br>• Add, rename and remove variables; delete nodes by GUID<br>• Read graphs back: summary / standard / full detail (nodes, edges, every pin with types and defaults) |
| **Asset Operations** | • Query the Asset Registry (path / class / name filters)<br>• Duplicate, rename/move, and force-delete content assets<br>• Path normalization: `/Game/Foo/Bar` and `/Game/Foo/Bar.Bar` both accepted<br>• Resize TextureRenderTarget2D assets, save all dirty packages |
| **UMG / Widgets** | • Create Widget Blueprints, add Text Blocks and Buttons<br>• Bind widget events (OnClicked, ...) and property bindings<br>• Inspect the full widget tree, remove widget subtrees |
| **Cesium for Unreal** | • Georeferences, 3D Tilesets (ion or URL), SunSky, raster overlays<br>• Globe anchors, LLH/ECEF/Unreal coordinate transforms<br>• Requires the Cesium for Unreal plugin |
| **Editor Control** | • Focus viewport on specific actors or locations<br>• Control viewport camera orientation and distance<br>• Editor status: PID, project, PIE state, current level, pending screenshots |

All these capabilities are accessible through natural language commands via AI assistants, making it easy to automate and control Unreal Engine workflows — including closed-loop "edit → compile → run PIE → screenshot/log verification → undo" agent workflows.

## 🧩 Components

### Sample Project (MCPGameProject) `MCPGameProject`
- Based off the Blank Project, but with the UnrealMCP plugin added.

### Plugin (UnrealMCP) `MCPGameProject/Plugins/UnrealMCP`
- Native TCP server for MCP communication (port 55557)
- Integrates with Unreal Editor subsystems
- Implements actor manipulation tools
- Handles command execution and response handling
- In-memory output-log capture (FOutputDevice ring buffer)
- Structured Blueprint compiler results capture (FCompilerResultsLog)

### Python MCP Server `Python/unreal_mcp_server.py`
- Implemented in `unreal_mcp_server.py`
- Manages TCP socket connections to the C++ plugin (port 55557)
- Handles command serialization and response parsing
- Provides error handling and connection management
- Loads and registers tool modules from the `tools` directory
- Uses the FastMCP library to implement the Model Context Protocol

### Automation Scripts `Scripts/`
- `build_and_restart_editor.ps1` - Save dirty packages, close the editor gracefully, rebuild the plugin via `Build.bat`, relaunch the editor and poll the TCP bridge until it answers — the reliable loop for C++ plugin changes
- `smoke_test.py` - Regression suite that exercises the full command surface against a running editor (ping, status, actors, console, components, screenshots, output log, assets, structured compile, undo/redo) and reports pass/fail

## 📂 Directory Structure

- **MCPGameProject/** - Example Unreal project
  - **Plugins/UnrealMCP/** - C++ plugin source
    - **Source/UnrealMCP/** - Plugin source code
    - **UnrealMCP.uplugin** - Plugin definition

- **Python/** - Python server and tools
  - **tools/** - Tool modules for actor, editor, blueprint, UMG and Cesium operations
  - **scripts/** - Example scripts and demos

- **Scripts/** - Build/restart automation and smoke regression tests

- **Docs/** - Comprehensive documentation
  - See [Docs/README.md](Docs/README.md) for documentation index

## 🚀 Quick Start Guide

### Prerequisites
- Unreal Engine 5.6
- Python 3.12+
- MCP Client (e.g., Claude Desktop, Cursor, Windsurf, Kimi Code)

### Sample project

For getting started quickly, feel free to use the starter project in `MCPGameProject`. This is a UE 5.6 Blank Starter Project with the `UnrealMCP.uplugin` already configured. 

1. **Prepare the project**
   - Right-click your .uproject file
   - Generate Visual Studio project files
2. **Build the project (including the plugin)**
   - Open solution (`.sln`)
   - Choose `Development Editor` as your target.
   - Build

### Plugin
Otherwise, if you want to use the plugin in your existing project:

1. **Copy the plugin to your project**
   - Copy `MCPGameProject/Plugins/UnrealMCP` to your project's Plugins folder

2. **Enable the plugin**
   - Edit > Plugins
   - Find "UnrealMCP" in Editor category
   - Enable the plugin
   - Restart editor when prompted

3. **Build the plugin**
   - Right-click your .uproject file
   - Generate Visual Studio project files
   - Open solution (`.sln)
   - Build with your target platform and output settings

### Python Server Setup

See [Python/README.md](Python/README.md) for detailed Python setup instructions, including:
- Setting up your Python environment
- Running the MCP server
- Using direct or server-based connections

### Configuring your MCP Client

Use the following JSON for your mcp configuration based on your MCP client.

```json
{
  "mcpServers": {
    "unrealMCP": {
      "command": "uv",
      "args": [
        "--directory",
        "<path/to/the/folder/PYTHON>",
        "run",
        "unreal_mcp_server.py"
      ]
    }
  }
}
```

An example is found in `mcp.json`

### MCP Configuration Locations

Depending on which MCP client you're using, the configuration file location will differ:

| MCP Client | Configuration File Location | Notes |
|------------|------------------------------|-------|
| Claude Desktop | `~/.config/claude-desktop/mcp.json` | On Windows: `%USERPROFILE%\.config\claude-desktop\mcp.json` |
| Cursor | `.cursor/mcp.json` | Located in your project root directory |
| Windsurf | `~/.config/windsurf/mcp.json` | On Windows: `%USERPROFILE%\.config\windsurf\mcp.json` |

Each client uses the same JSON format as shown in the example above. 
Simply place the configuration in the appropriate location for your MCP client.

## ✅ Verifying your setup

With the editor running and the plugin enabled:

```bash
python Scripts/smoke_test.py
```

All checks should print `[PASS]`. Note: screenshot checks require the editor window to be restored (not minimized).

## License

Hu-MARX’s original contributions to this fork are covered by the [MIT + NO CLAUDE License (MITNC-1.0)](LICENSE) to the extent Hu-MARX holds the necessary rights. Section 2 excludes Anthropic and the other parties defined there.

The [upstream Unreal MCP code](https://github.com/chongdashu/unreal-mcp/tree/4e5f00da50733190481311e254d16d137a84ef33) remains under the [MIT License](LICENSE.upstream). The exclusion does not apply to upstream material. Other third-party components retain their original terms.

## Questions

For questions about the upstream project, reach out on X/Twitter: [@chongdashu](https://www.x.com/chongdashu)
