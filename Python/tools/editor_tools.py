"""
Editor Tools for Unreal MCP.

This module provides tools for controlling the Unreal Editor viewport and other editor functionality.
"""

import logging
from typing import Dict, List, Any, Optional
from mcp.server.fastmcp import FastMCP, Context

# Get logger
logger = logging.getLogger("UnrealMCP")

def register_editor_tools(mcp: FastMCP):
    """Register editor tools with the MCP server."""
    
    @mcp.tool()
    def get_actors_in_level(ctx: Context) -> List[Dict[str, Any]]:
        """Get a list of all actors in the current level."""
        from unreal_mcp_server import get_unreal_connection
        
        try:
            unreal = get_unreal_connection()
            if not unreal:
                logger.warning("Failed to connect to Unreal Engine")
                return []
                
            response = unreal.send_command("get_actors_in_level", {})
            
            if not response:
                logger.warning("No response from Unreal Engine")
                return []
                
            # Log the complete response for debugging
            logger.info(f"Complete response from Unreal: {response}")
            
            # Check response format
            if "result" in response and "actors" in response["result"]:
                actors = response["result"]["actors"]
                logger.info(f"Found {len(actors)} actors in level")
                return actors
            elif "actors" in response:
                actors = response["actors"]
                logger.info(f"Found {len(actors)} actors in level")
                return actors
                
            logger.warning(f"Unexpected response format: {response}")
            return []
            
        except Exception as e:
            logger.error(f"Error getting actors: {e}")
            return []

    @mcp.tool()
    def find_actors_by_name(ctx: Context, pattern: str) -> List[str]:
        """Find actors by name pattern."""
        from unreal_mcp_server import get_unreal_connection
        
        try:
            unreal = get_unreal_connection()
            if not unreal:
                logger.warning("Failed to connect to Unreal Engine")
                return []
                
            response = unreal.send_command("find_actors_by_name", {
                "pattern": pattern
            })
            
            if not response:
                return []
                
            return response.get("actors", [])
            
        except Exception as e:
            logger.error(f"Error finding actors: {e}")
            return []
    
    @mcp.tool()
    def spawn_actor(
        ctx: Context,
        name: str,
        type: str,
        location: List[float] = [0.0, 0.0, 0.0],
        rotation: List[float] = [0.0, 0.0, 0.0]
    ) -> Dict[str, Any]:
        """Create a new actor in the current level.
        
        Args:
            ctx: The MCP context
            name: The name to give the new actor (must be unique)
            type: The type of actor to create (e.g. StaticMeshActor, PointLight)
            location: The [x, y, z] world location to spawn at
            rotation: The [pitch, yaw, roll] rotation in degrees
            
        Returns:
            Dict containing the created actor's properties
        """
        from unreal_mcp_server import get_unreal_connection
        
        try:
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            
            # Ensure all parameters are properly formatted
            params = {
                "name": name,
                "type": type.upper(),  # Make sure type is uppercase
                "location": location,
                "rotation": rotation
            }
            
            # Validate location and rotation formats
            for param_name in ["location", "rotation"]:
                param_value = params[param_name]
                if not isinstance(param_value, list) or len(param_value) != 3:
                    logger.error(f"Invalid {param_name} format: {param_value}. Must be a list of 3 float values.")
                    return {"success": False, "message": f"Invalid {param_name} format. Must be a list of 3 float values."}
                # Ensure all values are float
                params[param_name] = [float(val) for val in param_value]
            
            logger.info(f"Creating actor '{name}' of type '{type}' with params: {params}")
            response = unreal.send_command("spawn_actor", params)
            
            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}
            
            # Log the complete response for debugging
            logger.info(f"Actor creation response: {response}")
            
            # Handle error responses correctly
            if response.get("status") == "error":
                error_message = response.get("error", "Unknown error")
                logger.error(f"Error creating actor: {error_message}")
                return {"success": False, "message": error_message}
            
            return response
            
        except Exception as e:
            error_msg = f"Error creating actor: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}
    
    @mcp.tool()
    def delete_actor(ctx: Context, name: str) -> Dict[str, Any]:
        """Delete an actor by name."""
        from unreal_mcp_server import get_unreal_connection
        
        try:
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
                
            response = unreal.send_command("delete_actor", {
                "name": name
            })
            return response or {}
            
        except Exception as e:
            logger.error(f"Error deleting actor: {e}")
            return {}
    
    @mcp.tool()
    def set_actor_transform(
        ctx: Context,
        name: str,
        location: List[float]  = None,
        rotation: List[float]  = None,
        scale: List[float] = None
    ) -> Dict[str, Any]:
        """Set the transform of an actor."""
        from unreal_mcp_server import get_unreal_connection
        
        try:
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
                
            params = {"name": name}
            if location is not None:
                params["location"] = location
            if rotation is not None:
                params["rotation"] = rotation
            if scale is not None:
                params["scale"] = scale
                
            response = unreal.send_command("set_actor_transform", params)
            return response or {}
            
        except Exception as e:
            logger.error(f"Error setting transform: {e}")
            return {}
    
    @mcp.tool()
    def get_actor_properties(ctx: Context, name: str) -> Dict[str, Any]:
        """Get all properties of an actor."""
        from unreal_mcp_server import get_unreal_connection
        
        try:
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
                
            response = unreal.send_command("get_actor_properties", {
                "name": name
            })
            return response or {}
            
        except Exception as e:
            logger.error(f"Error getting properties: {e}")
            return {}

    @mcp.tool()
    def set_actor_property(
        ctx: Context,
        name: str,
        property_name: str,
        property_value,
    ) -> Dict[str, Any]:
        """
        Set a property on an actor.
        
        Args:
            name: Name of the actor
            property_name: Name of the property to set
            property_value: Value to set the property to
            
        Returns:
            Dict containing response from Unreal with operation status
        """
        from unreal_mcp_server import get_unreal_connection
        
        try:
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
                
            response = unreal.send_command("set_actor_property", {
                "name": name,
                "property_name": property_name,
                "property_value": property_value
            })
            
            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}
            
            logger.info(f"Set actor property response: {response}")
            return response
            
        except Exception as e:
            error_msg = f"Error setting actor property: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}

    # @mcp.tool() commented out because it's buggy
    def focus_viewport(
        ctx: Context,
        target: str = None,
        location: List[float] = None,
        distance: float = 1000.0,
        orientation: List[float] = None
    ) -> Dict[str, Any]:
        """
        Focus the viewport on a specific actor or location.
        
        Args:
            target: Name of the actor to focus on (if provided, location is ignored)
            location: [X, Y, Z] coordinates to focus on (used if target is None)
            distance: Distance from the target/location
            orientation: Optional [Pitch, Yaw, Roll] for the viewport camera
            
        Returns:
            Response from Unreal Engine
        """
        from unreal_mcp_server import get_unreal_connection
        
        try:
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
                
            params = {}
            if target:
                params["target"] = target
            elif location:
                params["location"] = location
            
            if distance:
                params["distance"] = distance
                
            if orientation:
                params["orientation"] = orientation
                
            response = unreal.send_command("focus_viewport", params)
            return response or {}
            
        except Exception as e:
            logger.error(f"Error focusing viewport: {e}")
            return {"status": "error", "message": str(e)}

    @mcp.tool()
    def spawn_blueprint_actor(
        ctx: Context,
        blueprint_name: str,
        actor_name: str,
        location: List[float] = [0.0, 0.0, 0.0],
        rotation: List[float] = [0.0, 0.0, 0.0]
    ) -> Dict[str, Any]:
        """Spawn an actor from a Blueprint.
        
        Args:
            ctx: The MCP context
            blueprint_name: Name of the Blueprint to spawn from
            actor_name: Name to give the spawned actor
            location: The [x, y, z] world location to spawn at
            rotation: The [pitch, yaw, roll] rotation in degrees
            
        Returns:
            Dict containing the spawned actor's properties
        """
        from unreal_mcp_server import get_unreal_connection
        
        try:
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            
            # Ensure all parameters are properly formatted
            params = {
                "blueprint_name": blueprint_name,
                "actor_name": actor_name,
                "location": location or [0.0, 0.0, 0.0],
                "rotation": rotation or [0.0, 0.0, 0.0]
            }
            
            # Validate location and rotation formats
            for param_name in ["location", "rotation"]:
                param_value = params[param_name]
                if not isinstance(param_value, list) or len(param_value) != 3:
                    logger.error(f"Invalid {param_name} format: {param_value}. Must be a list of 3 float values.")
                    return {"success": False, "message": f"Invalid {param_name} format. Must be a list of 3 float values."}
                # Ensure all values are float
                params[param_name] = [float(val) for val in param_value]
            
            logger.info(f"Spawning blueprint actor with params: {params}")
            response = unreal.send_command("spawn_blueprint_actor", params)
            
            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}
            
            logger.info(f"Spawn blueprint actor response: {response}")
            return response
            
        except Exception as e:
            error_msg = f"Error spawning blueprint actor: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}

    @mcp.tool()
    def save_all_dirty(ctx: Context) -> Dict[str, Any]:
        """
        Save all dirty packages (levels and content assets) without prompting.

        Returns:
            Response with 'saved' status
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            unreal = get_unreal_connection()
            if not unreal:
                return {"success": False, "message": "Failed to connect to Unreal Engine"}

            logger.info("Saving all dirty packages")
            response = unreal.send_command("save_all_dirty", {})
            if not response:
                return {"success": False, "message": "No response from Unreal Engine"}
            return response

        except Exception as e:
            error_msg = f"Error saving dirty packages: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}

    @mcp.tool()
    def set_render_target_size(
        ctx: Context,
        asset_path: str,
        size_x: int,
        size_y: int
    ) -> Dict[str, Any]:
        """
        Resize a TextureRenderTarget2D asset.

        Args:
            asset_path: Render target path, e.g. "/Game/MiniMap/RT_Minimap"
            size_x: New width in pixels (1..8192)
            size_y: New height in pixels (1..8192)

        Returns:
            Response with old and new sizes
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            params = {"asset_path": asset_path, "size_x": size_x, "size_y": size_y}

            unreal = get_unreal_connection()
            if not unreal:
                return {"success": False, "message": "Failed to connect to Unreal Engine"}

            logger.info(f"Resizing render target '{asset_path}' to {size_x}x{size_y}")
            response = unreal.send_command("set_render_target_size", params)
            if not response:
                return {"success": False, "message": "No response from Unreal Engine"}
            return response

        except Exception as e:
            error_msg = f"Error resizing render target: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}


    @mcp.tool()
    def get_editor_status(ctx: Context) -> Dict[str, Any]:
        """
        Get editor runtime status: PID, project name, PIE state, current level, pending screenshots.

        Returns:
            Dict with status fields (pid, project_name, is_playing_in_editor, current_level, screenshot_pending)
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            unreal = get_unreal_connection()
            if not unreal:
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            response = unreal.send_command("get_editor_status", {})
            return response or {}
        except Exception as e:
            logger.error(f"Error getting editor status: {e}")
            return {"success": False, "message": str(e)}

    @mcp.tool()
    def execute_console_command(ctx: Context, command: str) -> Dict[str, Any]:
        """
        Execute a console command (e.g. "stat fps", "r.ScreenPercentage 50") in the editor,
        or in the PIE game world when Play-In-Editor is active.

        Args:
            command: Console command string, without leading prefix. May contain arguments.

        Returns:
            Response with success status
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            unreal = get_unreal_connection()
            if not unreal:
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            response = unreal.send_command("execute_console_command", {"command": command})
            return response or {}
        except Exception as e:
            logger.error(f"Error executing console command: {e}")
            return {"success": False, "message": str(e)}

    @mcp.tool()
    def start_pie(ctx: Context) -> Dict[str, Any]:
        """
        Start Play-In-Editor (PIE) session. Asynchronous: use get_editor_status to poll
        is_playing_in_editor.

        Returns:
            Response with success status
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            unreal = get_unreal_connection()
            if not unreal:
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            response = unreal.send_command("start_pie", {})
            return response or {}
        except Exception as e:
            logger.error(f"Error starting PIE: {e}")
            return {"success": False, "message": str(e)}

    @mcp.tool()
    def stop_pie(ctx: Context) -> Dict[str, Any]:
        """
        Stop the running Play-In-Editor session. Asynchronous.

        Returns:
            Response with success status
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            unreal = get_unreal_connection()
            if not unreal:
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            response = unreal.send_command("stop_pie", {})
            return response or {}
        except Exception as e:
            logger.error(f"Error stopping PIE: {e}")
            return {"success": False, "message": str(e)}

    @mcp.tool()
    def simulate_input(ctx: Context, key: str, action: str = "press") -> Dict[str, Any]:
        """
        Simulate a key press/release into the PIE game viewport. Only works while PIE is running.
        Keys use UE names: SpaceBar, W, A, S, D, LeftMouseButton, Enter, Escape, etc.

        Args:
            key: UE key name (e.g. "SpaceBar", "LeftMouseButton", "W")
            action: "press" or "release"

        Returns:
            Response with success status
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            unreal = get_unreal_connection()
            if not unreal:
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            response = unreal.send_command("simulate_input", {"key": key, "action": action})
            return response or {}
        except Exception as e:
            logger.error(f"Error simulating input: {e}")
            return {"success": False, "message": str(e)}

    @mcp.tool()
    def take_screenshot(
        ctx: Context,
        filepath: str,
        camera_actor: str = None,
        view_location: List[float] = None,
        view_orientation: List[float] = None,
        show_ui: bool = False,
        timeout_seconds: float = 15.0
    ) -> Dict[str, Any]:
        """
        Take a screenshot from a specified viewpoint and wait until the file is written.

        Viewpoint selection (in priority order):
          - camera_actor: name of an actor whose transform is used as the view (e.g. a camera
            or a drone; view orientation follows the actor's forward direction)
          - view_location + view_orientation: explicit [X, Y, Z] location and [Pitch, Yaw, Roll]
            in degrees for the editor viewport camera
          - neither: current editor viewport / PIE game viewport as-is

        In editor mode the screenshot captures the editor viewport; during PIE it captures the
        game viewport. The call polls for the file to appear on disk (screenshot is async).

        Args:
            filepath: Absolute output path for the PNG, e.g. "F:/proj/Saved/MCPShots/shot.png"
            camera_actor: Optional actor name to borrow the view from
            view_location: Optional [X, Y, Z] view location
            view_orientation: Optional [Pitch, Yaw, Roll] view rotation in degrees
            show_ui: Whether to include UI in the screenshot
            timeout_seconds: How long to wait for the file to be written (default 15s)

        Returns:
            Dict with success, filepath and file_exists status
        """
        from unreal_mcp_server import get_unreal_connection
        import os
        import time as _time

        try:
            unreal = get_unreal_connection()
            if not unreal:
                return {"success": False, "message": "Failed to connect to Unreal Engine"}

            params = {"filepath": filepath, "show_ui": show_ui}
            if camera_actor:
                params["camera_actor"] = camera_actor
            if view_location is not None:
                params["view_location"] = [float(v) for v in view_location]
            if view_orientation is not None:
                params["view_orientation"] = [float(v) for v in view_orientation]

            response = unreal.send_command("take_screenshot", params)
            if not response:
                return {"success": False, "message": "No response from Unreal Engine"}
            if response.get("status") == "error":
                return response

            # The engine writes the file asynchronously; poll for it.
            deadline = _time.time() + timeout_seconds
            while _time.time() < deadline:
                if os.path.isfile(filepath) and os.path.getsize(filepath) > 0:
                    # give the writer a moment to finish flushing
                    prev_size = -1
                    while prev_size != os.path.getsize(filepath):
                        prev_size = os.path.getsize(filepath)
                        _time.sleep(0.25)
                    response["file_exists"] = True
                    response["filepath"] = filepath
                    return response
                _time.sleep(0.5)

            response["file_exists"] = False
            response["message"] = (response.get("message", "") +
                                   " Screenshot was requested but the file did not appear within timeout.")
            return response

        except Exception as e:
            logger.error(f"Error taking screenshot: {e}")
            return {"success": False, "message": str(e)}

    @mcp.tool()
    def call_function_on_actor(
        ctx: Context,
        actor_name: str,
        function_name: str,
        params: Dict[str, Any] = None
    ) -> Dict[str, Any]:
        """
        Call a Blueprint/C++ function on a live actor in the level (editor world or PIE world).
        Parameter and return values are converted automatically: bool/int/float/string/enum/
        Vector ([x,y,z])/Rotator ([pitch,yaw,roll])/object (actor name or asset path).
        Out parameters and the return value are read back into the response.

        Args:
            actor_name: Name of the actor in the level
            function_name: Function name (e.g. "SwitchToUnitCamera")
            params: Optional dict of parameter values

        Returns:
            Dict with success, return_value and out parameters
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            unreal = get_unreal_connection()
            if not unreal:
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            response = unreal.send_command("call_function_on_actor", {
                "actor_name": actor_name,
                "function_name": function_name,
                "params": params or {}
            })
            return response or {}
        except Exception as e:
            logger.error(f"Error calling function on actor: {e}")
            return {"success": False, "message": str(e)}

    @mcp.tool()
    def get_actor_components(ctx: Context, actor_name: str, component_name: str = None) -> Dict[str, Any]:
        """
        List an actor's components with diagnostics: name, class, relative transform, visibility,
        bounds origin/extent, and static mesh path. Useful for diagnosing pivot/bounds problems.

        Args:
            actor_name: Name of the actor
            component_name: Optional; return only this component's details

        Returns:
            Dict with components array
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            unreal = get_unreal_connection()
            if not unreal:
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            params = {"name": actor_name}
            if component_name:
                params["component_name"] = component_name
            response = unreal.send_command("get_actor_components", params)
            return response or {}
        except Exception as e:
            logger.error(f"Error getting actor components: {e}")
            return {"success": False, "message": str(e)}

    @mcp.tool()
    def set_actor_component_transform(
        ctx: Context,
        actor_name: str,
        component_name: str,
        relative_location: List[float] = None,
        relative_rotation: List[float] = None,
        relative_scale: List[float] = None
    ) -> Dict[str, Any]:
        """
        Set the relative transform of a named component on an actor. Use this to correct
        mesh pivot offsets without touching the asset.

        Args:
            actor_name: Name of the actor
            component_name: Name of the component
            relative_location: Optional [X, Y, Z]
            relative_rotation: Optional [Pitch, Yaw, Roll] in degrees
            relative_scale: Optional [X, Y, Z]

        Returns:
            Response with success status
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            unreal = get_unreal_connection()
            if not unreal:
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            params = {"name": actor_name, "component_name": component_name}
            if relative_location is not None:
                params["relative_location"] = [float(v) for v in relative_location]
            if relative_rotation is not None:
                params["relative_rotation"] = [float(v) for v in relative_rotation]
            if relative_scale is not None:
                params["relative_scale"] = [float(v) for v in relative_scale]
            response = unreal.send_command("set_actor_component_transform", params)
            return response or {}
        except Exception as e:
            logger.error(f"Error setting component transform: {e}")
            return {"success": False, "message": str(e)}

    @mcp.tool()
    def editor_undo(ctx: Context) -> Dict[str, Any]:
        """Undo the last editor transaction (blueprint edits made via MCP are transacted)."""
        from unreal_mcp_server import get_unreal_connection

        try:
            unreal = get_unreal_connection()
            if not unreal:
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            response = unreal.send_command("editor_undo", {})
            return response or {}
        except Exception as e:
            logger.error(f"Error undoing: {e}")
            return {"success": False, "message": str(e)}

    @mcp.tool()
    def editor_redo(ctx: Context) -> Dict[str, Any]:
        """Redo the last undone editor transaction."""
        from unreal_mcp_server import get_unreal_connection

        try:
            unreal = get_unreal_connection()
            if not unreal:
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            response = unreal.send_command("editor_redo", {})
            return response or {}
        except Exception as e:
            logger.error(f"Error redoing: {e}")
            return {"success": False, "message": str(e)}



    @mcp.tool()
    def get_output_log(
        ctx: Context,
        category: str = "",
        level: str = "all",
        tail_lines: int = 100
    ) -> Dict[str, Any]:
        """
        Read back the editor output log (newest first) from an in-memory ring buffer.
        Use this to debug: PIE runtime errors, blueprint runtime errors, LogTemp output.

        Args:
            category: Case-insensitive substring filter on the log category (e.g. "Blueprint", "LogTemp")
            level: "error", "warning", "log"/"display", or "all" (default)
            tail_lines: Max lines to return (1..2000, default 100)

        Returns:
            Dict with 'lines' array ({time, category, level, text}), newest first
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            unreal = get_unreal_connection()
            if not unreal:
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            response = unreal.send_command("get_output_log", {
                "category": category,
                "level": level,
                "tail_lines": tail_lines
            })
            return response or {}
        except Exception as e:
            logger.error(f"Error getting output log: {e}")
            return {"success": False, "message": str(e)}

    @mcp.tool()
    def list_assets(
        ctx: Context,
        path: str = "/Game",
        class_name: str = "",
        name_filter: str = "",
        max_results: int = 100
    ) -> Dict[str, Any]:
        """
        List content assets via the Asset Registry.

        Args:
            path: Content path root, default "/Game" (recursive)
            class_name: Optional asset class filter (e.g. "Blueprint", "WidgetBlueprint", "Material")
            name_filter: Optional case-insensitive substring filter on asset name
            max_results: Max results (default 100)

        Returns:
            Dict with assets array ({name, path, object_path, class}) and counts
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            unreal = get_unreal_connection()
            if not unreal:
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            response = unreal.send_command("list_assets", {
                "path": path,
                "class_name": class_name,
                "name_filter": name_filter,
                "max_results": max_results
            })
            return response or {}
        except Exception as e:
            logger.error(f"Error listing assets: {e}")
            return {"success": False, "message": str(e)}

    @mcp.tool()
    def delete_asset(ctx: Context, asset_path: str) -> Dict[str, Any]:
        """
        Delete a content asset (force delete, no confirmation).

        Args:
            asset_path: Full object path, e.g. "/Game/Blueprints/BP_Foo.BP_Foo"

        Returns:
            Response with 'deleted' status
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            unreal = get_unreal_connection()
            if not unreal:
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            response = unreal.send_command("delete_asset", {"asset_path": asset_path})
            return response or {}
        except Exception as e:
            logger.error(f"Error deleting asset: {e}")
            return {"success": False, "message": str(e)}

    @mcp.tool()
    def duplicate_asset(ctx: Context, source_path: str, destination_path: str) -> Dict[str, Any]:
        """
        Duplicate a content asset to a new path. The duplicate stays dirty in memory;
        call save_all_dirty to persist.

        Args:
            source_path: Full object path of the source asset
            destination_path: Full object path of the destination, e.g. "/Game/UI/BP_UI_Copy"

        Returns:
            Response with 'duplicated' status and the resulting path
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            unreal = get_unreal_connection()
            if not unreal:
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            response = unreal.send_command("duplicate_asset", {
                "source_path": source_path,
                "destination_path": destination_path
            })
            return response or {}
        except Exception as e:
            logger.error(f"Error duplicating asset: {e}")
            return {"success": False, "message": str(e)}

    @mcp.tool()
    def rename_asset(ctx: Context, source_path: str, destination_path: str) -> Dict[str, Any]:
        """
        Rename or move a content asset.

        Args:
            source_path: Current full object path
            destination_path: New full object path

        Returns:
            Response with 'renamed' status
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            unreal = get_unreal_connection()
            if not unreal:
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            response = unreal.send_command("rename_asset", {
                "source_path": source_path,
                "destination_path": destination_path
            })
            return response or {}
        except Exception as e:
            logger.error(f"Error renaming asset: {e}")
            return {"success": False, "message": str(e)}


    logger.info("Editor tools registered successfully")
