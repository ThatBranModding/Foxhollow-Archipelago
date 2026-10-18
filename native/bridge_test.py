import argparse
import json
import socket


def read_message(stream):
    line = stream.readline(65537)
    if not line:
        raise ConnectionError("Foxhollow closed the connection")
    if len(line) > 65536 or not line.endswith(b"\n"):
        raise ValueError("Incomplete or oversized bridge response")
    message = json.loads(line)
    if not isinstance(message, dict):
        raise ValueError("Expected a JSON object from the bridge")
    if "error" in message:
        raise RuntimeError(message["error"])
    print("Foxhollow ->", message)
    return message


def main():
    parser = argparse.ArgumentParser(description="Read-only Foxhollow bridge smoke test")
    parser.add_argument("--port", type=int, default=38282)
    args = parser.parse_args()
    with socket.create_connection(("127.0.0.1", args.port), timeout=5) as connection:
        with connection.makefile("rb") as stream:
            if read_message(stream).get("type") != "ready":
                raise ValueError("Expected the ready banner")
            for command, expected in (
                ("ping", "hello"),
                ("state", "state"),
                ("capabilities", "capabilities"),
                ("routing_state", "routing_state"),
                ("position", "position"),
                ("get_bit 0x0EE", "bit"),
            ):
                print("Client    ->", command)
                connection.sendall((command + "\n").encode("ascii"))
                if read_message(stream).get("type") != expected:
                    raise ValueError(f"Unexpected response to {command}")
    print("Bridge test complete.")


if __name__ == "__main__":
    main()
