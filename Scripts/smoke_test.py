"""
UnrealMCP smoke regression test.

Run after any change to the plugin or Python layer:
    python smoke_test.py

Exercises the full command surface against a running editor and reports pass/fail.
Exits 0 if all checks pass, 1 otherwise.
"""
import json
import socket
import sys
import time
import os

HOST = "127.0.0.1"
PORT = 55557
SHOT_DIR = r"F:/UE5Projects/test0609 (3)/Saved/MCPShots"

PASS = "PASS"
FAIL = "FAIL"
results = []


def send(cmd, params=None, timeout=60):
    s = socket.create_connection((HOST, PORT), timeout=timeout)
    s.settimeout(timeout)
    s.sendall((json.dumps({"type": cmd, "params": params or {}}) + "\n").encode())
    buf = b""
    while b"\n" not in buf:
        chunk = s.recv(65536)
        if not chunk:
            break
        buf += chunk
    s.close()
    return json.loads(buf.decode("utf-8", errors="replace").split("\n")[0])


def check(name, ok, detail=""):
    tag = PASS if ok else FAIL
    results.append((name, ok))
    print(f"[{tag}] {name}" + (f"  -- {detail}" if detail else ""))


def wait_file(path, timeout=10.0):
    deadline = time.time() + timeout
    while time.time() < deadline:
        if os.path.isfile(path) and os.path.getsize(path) > 0:
            return True
        time.sleep(0.5)
    return False


def main():
    # 1. connectivity
    r = send("ping")
    check("ping", r.get("status") == "success" and "pong" in json.dumps(r))

    # 2. editor status
    r = send("get_editor_status")
    st = r.get("result", {})
    check("get_editor_status", r.get("status") == "success" and "pid" in st, json.dumps(st)[:150])

    # 3. actors in level
    r = send("get_actors_in_level")
    actors = r.get("result", {}).get("actors", [])
    check("get_actors_in_level", len(actors) > 0, f"{len(actors)} actors")

    # 4. console command
    r = send("execute_console_command", {"command": "stat fps"})
    check("execute_console_command", r.get("status") == "success" and r.get("result", {}).get("recognized") is True)

    # 5. components diagnostics
    floor = next((a if isinstance(a, str) else a.get("name", "") for a in actors if "Floor" in (a if isinstance(a, str) else a.get("name", ""))), None)
    if floor:
        r = send("get_actor_components", {"name": floor})
        comps = r.get("result", {}).get("components", [])
        check("get_actor_components", len(comps) > 0 and "bounds_origin" in comps[0], f"{len(comps)} components on {floor}")
    else:
        check("get_actor_components", False, "no Floor actor found")

    # 6. call function with return value
    if floor:
        r = send("call_function_on_actor", {"actor_name": floor, "function_name": "K2_GetActorLocation", "params": {}})
        check("call_function_on_actor", r.get("status") == "success" and "return_value" in r.get("result", {}),
              json.dumps(r.get("result", {}))[:150])

    # 7. screenshot (editor viewport)
    shot = os.path.join(SHOT_DIR, "smoke_editor.png")
    if os.path.exists(shot):
        os.remove(shot)
    r = send("take_screenshot", {"filepath": shot})
    ok = r.get("status") == "success" and wait_file(shot)
    check("take_screenshot (editor)", ok, f"{os.path.getsize(shot)} bytes" if ok else "file not written")

    # 8. output log
    r = send("get_output_log", {"tail_lines": 20})
    lines = r.get("result", {}).get("lines", [])
    check("get_output_log", r.get("status") == "success" and isinstance(lines, list), f"{len(lines)} lines")

    # 9. asset list
    r = send("list_assets", {"path": "/Game", "class_name": "Blueprint", "max_results": 5})
    assets = r.get("result", {}).get("assets", [])
    check("list_assets", r.get("status") == "success" and len(assets) > 0, f"{len(assets)} blueprints")

    # 10. blueprint compile with structured messages
    if assets:
        bp = assets[0]["name"]
        r = send("compile_blueprint", {"blueprint_name": bp})
        res = r.get("result", {})
        check("compile_blueprint (structured)", r.get("status") == "success" and "num_errors" in res,
              f"{bp}: errors={res.get('num_errors')} warnings={res.get('num_warnings')}")

    # 11. undo/redo (no-op on empty stack is fine)
    r = send("editor_undo")
    check("editor_undo", r.get("status") == "success")
    r = send("editor_redo")
    check("editor_redo", r.get("status") == "success")

    failed = [n for n, ok in results if not ok]
    print()
    print(f"{len(results) - len(failed)}/{len(results)} passed")
    if failed:
        print("FAILED:", ", ".join(failed))
    return 0 if not failed else 1


if __name__ == "__main__":
    sys.exit(main())
