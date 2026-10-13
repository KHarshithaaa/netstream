import socket
import threading

def handle_client(client_socket):
    request = client_socket.recv(1024).decode('utf-8')
    print(f"[SERVER] Received payload: {request}")
    client_socket.send(b"NETSTREAM-C ACK: Packet processed successfully.\n")
    client_socket.close()

def run_server():
    server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    server.setsockopt(socket.SOL_SOCKET, SO_REUSEADDR if 'SO_REUSEADDR' in globals() else socket.SO_REUSEADDR, 1)
    server.bind(('127.0.0.1', 9090))
    server.listen(5)
    print("[SERVER] NetStream-C Server started on port 8080...")
    while True:
        client, addr = server.accept()
        client_handler = threading.Thread(target=handle_client, args=(client,))
        client_handler.start()

if __name__ == '__main__':
    run_server()