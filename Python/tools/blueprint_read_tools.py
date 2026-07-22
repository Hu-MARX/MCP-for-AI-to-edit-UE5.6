"""
Blueprint Read Tools for Unreal MCP.

Read-only inspection of Blueprint assets: graphs (nodes, pins, connections),
member variables, class details, and UMG widget trees.
"""

import logging
from typing import Dict, Any
from mcp.server.fastmcp import FastMCP, Context

# Get logger
logger = logging.getLogger("UnrealMCP")


def _send(command: str, params: Dict[str, Any]) -> Dict[str, Any]:
    """Helper to send a command through the shared Unreal connection."""
    from unreal_mcp_server import get_unreal_connection

    try:
        unreal = get_unreal_connection()
        if not unreal:
            logger.error("Failed to connect to Unreal Engine")
            return {"success": False, "message": "Failed to connect to Unreal Engine"}

        response = unreal.send_command(command, params)
        if not response:
            logger.error("No response from Unreal Engine")
            return {"success": False, "message": "No response from Unreal Engine"}
        return response or {}
    except Exception as e:
        error_msg = f"Error in {command}: {e}"
        logger.error(error_msg)
        return {"success": False, "message": error_msg}


def register_blueprint_read_tools(mcp: FastMCP):
    """Register read-only Blueprint inspection tools with the MCP server."""

    @mcp.tool()
    def list_blueprint_graphs(
        ctx: Context,
        blueprint_name: str
    ) -> Dict[str, Any]:
        """
        List all graphs (event graphs, functions, macros) in a Blueprint with node counts.

        Args:
            blueprint_name: Asset name (e.g. "BP_UI") or full path ("/Game/UI/BP_UI")
        """
        return _send("list_blueprint_graphs", {"blueprint_name": blueprint_name})

    @mcp.tool()
    def get_blueprint_graph(
        ctx: Context,
        blueprint_name: str,
        graph_name: str = "",
        detail: str = "standard"
    ) -> Dict[str, Any]:
        """
        Read a Blueprint graph: nodes with titles/positions, and pin-level connections.

        Args:
            blueprint_name: Asset name (e.g. "BP_UI") or full path ("/Game/UI/BP_UI")
            graph_name: Graph to read (e.g. "EventGraph" or a function name). Empty = first event graph.
            detail: "summary" (node class histogram), "standard" (nodes + edges),
                    or "full" (nodes + edges + every pin with type/defaults/links)
        """
        return _send("get_blueprint_graph", {
            "blueprint_name": blueprint_name,
            "graph_name": graph_name,
            "detail": detail
        })

    @mcp.tool()
    def get_blueprint_variables(
        ctx: Context,
        blueprint_name: str
    ) -> Dict[str, Any]:
        """
        List member variables of a Blueprint with types, categories and flags.

        Args:
            blueprint_name: Asset name (e.g. "BP_UI") or full path ("/Game/UI/BP_UI")
        """
        return _send("get_blueprint_variables", {"blueprint_name": blueprint_name})

    @mcp.tool()
    def get_blueprint_details(
        ctx: Context,
        blueprint_name: str
    ) -> Dict[str, Any]:
        """
        Get Blueprint class details: parent class, interfaces, compile status, counts.

        Args:
            blueprint_name: Asset name (e.g. "BP_UI") or full path ("/Game/UI/BP_UI")
        """
        return _send("get_blueprint_details", {"blueprint_name": blueprint_name})

    @mcp.tool()
    def get_widget_tree(
        ctx: Context,
        blueprint_name: str
    ) -> Dict[str, Any]:
        """
        Get the full UMG widget hierarchy of a Widget Blueprint (recursive, with slot info).

        Args:
            blueprint_name: Widget Blueprint asset name (e.g. "BP_UI") or full path
        """
        return _send("get_widget_tree", {"blueprint_name": blueprint_name})
