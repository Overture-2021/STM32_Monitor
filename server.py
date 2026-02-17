import signal
import socket

HOST = "0.0.0.0"
PORT = 5000
BUFFER_SIZE = 1024
SOCKET_TIMEOUT_S = 1.0

RUNNING = True


def get_local_ipv4() -> str:
    try:
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
            probe.connect(("8.8.8.8", 80))
            return probe.getsockname()[0]
    except OSError:
        return socket.gethostbyname(socket.gethostname())


def handle_sigint(signum, frame) -> None:
    del signum, frame
    global RUNNING
    RUNNING = False
    print("\nCtrl+C received, shutting down...")


def main() -> None:
    signal.signal(signal.SIGINT, handle_sigint)

    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as server:
        server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        server.bind((HOST, PORT))
        server.listen(1)
        server.settimeout(SOCKET_TIMEOUT_S)

        listen_ip = get_local_ipv4()
        print(f"Listening on {HOST}:{PORT}")
        print(f"Server IP for MCU: {listen_ip}:{PORT}")
        print("Press Ctrl+C to stop.")

        while RUNNING:
            try:
                conn, addr = server.accept()
            except socket.timeout:
                continue
            except OSError as exc:
                if RUNNING:
                    print(f"Accept error: {exc}")
                break

            print(f"Client connected: {addr[0]}:{addr[1]}")

            with conn:
                conn.settimeout(SOCKET_TIMEOUT_S)
                while RUNNING:
                    try:
                        data = conn.recv(BUFFER_SIZE)
                    except socket.timeout:
                        continue
                    except ConnectionResetError:
                        print(f"Client reset connection: {addr[0]}:{addr[1]}")
                        break

                    if not data:
                        print(f"Client disconnected: {addr[0]}:{addr[1]}")
                        break

                    text = data.decode("utf-8", errors="replace")
                    print(f"Received ({len(data)} bytes): {text}")

    print("Server stopped.")


if __name__ == "__main__":
    main()
