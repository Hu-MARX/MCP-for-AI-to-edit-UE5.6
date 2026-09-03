"""Typed Cesium for Unreal tools exposed through Unreal MCP."""

from typing import Any, Dict, List, Optional
from mcp.server.fastmcp import Context, FastMCP


def _send(command: str, params: Optional[Dict[str, Any]] = None) -> Dict[str, Any]:
    from unreal_mcp_server import get_unreal_connection

    unreal = get_unreal_connection()
    if not unreal:
        return {"status": "error", "error": "Failed to connect to Unreal Engine"}
    return unreal.send_command(command, params or {}) or {
        "status": "error",
        "error": "No response from Unreal Engine",
    }


def register_cesium_tools(mcp: FastMCP) -> None:
    """Register safe, typed Cesium controls."""

    @mcp.tool()
    def get_cesium_status(ctx: Context) -> Dict[str, Any]:
        """Report whether Cesium for Unreal is installed, enabled, and ready."""
        return _send("get_cesium_status")

    @mcp.tool()
    def list_cesium_objects(ctx: Context) -> Dict[str, Any]:
        """List Cesium georeferences, tilesets, and globe-anchored actors."""
        return _send("list_cesium_objects")

    @mcp.tool()
    def delete_cesium_object(ctx: Context, name: str) -> Dict[str, Any]:
        """Delete a CesiumGeoreference, Cesium3DTileset, or CesiumSunSky by editor label."""
        return _send("delete_cesium_object", {"name": name})

    @mcp.tool()
    def create_cesium_sun_sky(
        ctx: Context,
        name: str = "CesiumSunSky",
        time_zone: float = 8.0,
        solar_time: float = 14.0,
        day: int = 30,
        month: int = 7,
        year: int = 2026,
    ) -> Dict[str, Any]:
        """Create Cesium's globe-aware sun, skylight, and sky atmosphere."""
        return _send(
            "create_cesium_sun_sky",
            {
                "name": name,
                "time_zone": time_zone,
                "solar_time": solar_time,
                "day": day,
                "month": month,
                "year": year,
            },
        )

    @mcp.tool()
    def get_cesium_sun_sky(ctx: Context, name: str) -> Dict[str, Any]:
        """Read the date, time, and component state of a CesiumSunSky."""
        return _send("get_cesium_sun_sky", {"name": name})

    @mcp.tool()
    def create_cesium_georeference(
        ctx: Context,
        name: str = "CesiumGeoreference",
        longitude: float = 0.0,
        latitude: float = 0.0,
        height: float = 0.0,
    ) -> Dict[str, Any]:
        """Create a CesiumGeoreference with a cartographic origin."""
        return _send(
            "create_cesium_georeference",
            {
                "name": name,
                "longitude": longitude,
                "latitude": latitude,
                "height": height,
            },
        )

    @mcp.tool()
    def get_cesium_georeference(ctx: Context, name: str) -> Dict[str, Any]:
        """Read a CesiumGeoreference origin in LLH and ECEF coordinates."""
        return _send("get_cesium_georeference", {"name": name})

    @mcp.tool()
    def set_cesium_georeference(
        ctx: Context, name: str, longitude_latitude_height: List[float]
    ) -> Dict[str, Any]:
        """Set georeference origin as [longitude degrees, latitude degrees, height meters]."""
        return _send(
            "set_cesium_georeference",
            {"name": name, "longitude_latitude_height": longitude_latitude_height},
        )

    @mcp.tool()
    def transform_cesium_position(
        ctx: Context,
        georeference: str,
        direction: str,
        position: List[float],
    ) -> Dict[str, Any]:
        """Transform a position. Direction: llh_to_unreal, unreal_to_llh, ecef_to_unreal, or unreal_to_ecef."""
        return _send(
            "transform_cesium_position",
            {"georeference": georeference, "direction": direction, "position": position},
        )

    @mcp.tool()
    def create_cesium_tileset(
        ctx: Context,
        name: str,
        source: str = "ion",
        ion_asset_id: int = 0,
        url: str = "",
        ion_access_token: str = "",
        maximum_screen_space_error: float = 16.0,
    ) -> Dict[str, Any]:
        """Create a Cesium 3D Tileset from Cesium ion or a direct URL."""
        return _send(
            "create_cesium_tileset",
            {
                "name": name,
                "source": source,
                "ion_asset_id": ion_asset_id,
                "url": url,
                "ion_access_token": ion_access_token,
                "maximum_screen_space_error": maximum_screen_space_error,
            },
        )

    @mcp.tool()
    def get_cesium_tileset(ctx: Context, name: str) -> Dict[str, Any]:
        """Read source, quality, loading, and update state for a Cesium tileset."""
        return _send("get_cesium_tileset", {"name": name})

    @mcp.tool()
    def set_cesium_tileset(
        ctx: Context,
        name: str,
        source: Optional[str] = None,
        ion_asset_id: Optional[int] = None,
        url: Optional[str] = None,
        ion_access_token: Optional[str] = None,
        maximum_screen_space_error: Optional[float] = None,
        suspend_update: Optional[bool] = None,
        update_in_editor: Optional[bool] = None,
        preload_ancestors: Optional[bool] = None,
        preload_siblings: Optional[bool] = None,
        refresh: bool = True,
    ) -> Dict[str, Any]:
        """Update a Cesium tileset. Access tokens are write-only and never returned."""
        values = {
            "name": name,
            "source": source,
            "ion_asset_id": ion_asset_id,
            "url": url,
            "ion_access_token": ion_access_token,
            "maximum_screen_space_error": maximum_screen_space_error,
            "suspend_update": suspend_update,
            "update_in_editor": update_in_editor,
            "preload_ancestors": preload_ancestors,
            "preload_siblings": preload_siblings,
            "refresh": refresh,
        }
        return _send("set_cesium_tileset", {k: v for k, v in values.items() if v is not None})

    @mcp.tool()
    def refresh_cesium_tileset(ctx: Context, name: str) -> Dict[str, Any]:
        """Reload a Cesium tileset after source or rendering changes."""
        return _send("refresh_cesium_tileset", {"name": name})

    @mcp.tool()
    def get_cesium_globe_anchor(ctx: Context, actor: str) -> Dict[str, Any]:
        """Read an actor's cartographic and ECEF position."""
        return _send("get_cesium_globe_anchor", {"actor": actor})

    @mcp.tool()
    def set_cesium_globe_anchor(
        ctx: Context,
        actor: str,
        longitude_latitude_height: List[float],
        adjust_orientation_for_globe: bool = True,
        create_if_missing: bool = True,
    ) -> Dict[str, Any]:
        """Add/update a globe anchor and move an actor to longitude, latitude, height."""
        return _send(
            "set_cesium_globe_anchor",
            {
                "actor": actor,
                "longitude_latitude_height": longitude_latitude_height,
                "adjust_orientation_for_globe": adjust_orientation_for_globe,
                "create_if_missing": create_if_missing,
            },
        )

    @mcp.tool()
    def add_cesium_raster_overlay(
        ctx: Context,
        tileset: str,
        name: str,
        type: str,
        ion_asset_id: Optional[int] = None,
        url: Optional[str] = None,
        ion_access_token: Optional[str] = None,
        bing_maps_key: Optional[str] = None,
        map_style: Optional[str] = None,
        material_layer_key: str = "Overlay0",
    ) -> Dict[str, Any]:
        """Add an ion or URL-template raster overlay to a Cesium tileset."""
        values = {
            "tileset": tileset,
            "name": name,
            "type": type,
            "ion_asset_id": ion_asset_id,
            "url": url,
            "ion_access_token": ion_access_token,
            "bing_maps_key": bing_maps_key,
            "map_style": map_style,
            "material_layer_key": material_layer_key,
        }
        return _send("add_cesium_raster_overlay", {k: v for k, v in values.items() if v is not None})

    @mcp.tool()
    def list_cesium_raster_overlays(ctx: Context, tileset: str) -> Dict[str, Any]:
        """List raster overlay components attached to a Cesium tileset."""
        return _send("list_cesium_raster_overlays", {"tileset": tileset})

    @mcp.tool()
    def set_cesium_raster_overlay(
        ctx: Context,
        tileset: str,
        name: str,
        ion_asset_id: Optional[int] = None,
        url: Optional[str] = None,
        ion_access_token: Optional[str] = None,
        bing_maps_key: Optional[str] = None,
        map_style: Optional[str] = None,
        material_layer_key: Optional[str] = None,
        maximum_screen_space_error: Optional[float] = None,
        maximum_texture_size: Optional[int] = None,
        maximum_simultaneous_tile_loads: Optional[int] = None,
        active: Optional[bool] = None,
    ) -> Dict[str, Any]:
        """Update and refresh an existing Cesium raster overlay."""
        values = locals().copy()
        values.pop("ctx")
        return _send("set_cesium_raster_overlay", {k: v for k, v in values.items() if v is not None})

    @mcp.tool()
    def remove_cesium_raster_overlay(
        ctx: Context, tileset: str, name: str
    ) -> Dict[str, Any]:
        """Remove a raster overlay component from a Cesium tileset."""
        return _send("remove_cesium_raster_overlay", {"tileset": tileset, "name": name})
