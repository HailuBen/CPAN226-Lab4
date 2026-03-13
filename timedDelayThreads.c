/* Authorship: HailuBen
   Lab 4: Multithreaded Server 
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <time.h> // added to capture start and end times to aid visualization

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#define sleep(x) Sleep(1000 * (x))
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#endif

#define PORT 8080
#define TEST_BATCH_SIZE 5 // measure the time for 5 requests

// Struct to pass multiple values into the thread
typedef struct {
    SOCKET client_socket;
    int client_id;
} thread_args;

// Thread function
void* handle_client_thread(void* arg) {
    thread_args* data = (thread_args*)arg;
    SOCKET client_socket = data->client_socket;
    int client_id = data->client_id;

    free(data); // Free memory allocated in main

    char* message = "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nContent-Length: 13\r\nConnection: close\r\n\r\nHello Client!";

    printf("[Server] Handling client %d in a thread...\n", client_id);

    printf("[Server] Processing request for 5 seconds...\n");
    sleep(5);

    send(client_socket, message, (int)strlen(message), 0);
    printf("[Server] Response sent to client %d. Closing connection.\n", client_id);

#ifdef _WIN32
    closesocket(client_socket);
#else
    close(client_socket);
#endif

    return NULL;
}

int main() {
#ifdef _WIN32
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
#endif

    SOCKET server_socket, client_socket;
    struct sockaddr_in server_addr, client_addr;
    int addr_len = sizeof(client_addr);
    int client_count = 0;

    server_socket = socket(AF_INET, SOCK_STREAM, 0);

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    bind(server_socket, (struct sockaddr*)&server_addr, sizeof(server_addr));
    listen(server_socket, 5);

    printf("Server listening on port %d...\n", PORT);
    printf("MULTITHREADED VERSION: Each client is handled in a separate thread.\n\n", TEST_BATCH_SIZE);

    time_t start_time, end_time;
    int timer_started = 0;

    while (1) {
        client_socket = accept(server_socket, (struct sockaddr*)&client_addr, &addr_len);

        if (client_socket != INVALID_SOCKET) {
            // Start the timer when the first client of the batch connects
            if (!timer_started) {
                time(&start_time);
                timer_started = 1;
            }

            client_count++;
            // Allocate memory for thread arguments
            thread_args* args = malloc(sizeof(thread_args));
            args->client_socket = client_socket;
            args->client_id = client_count;

            pthread_t thread_id;
            pthread_create(&thread_id, NULL, handle_client_thread, args);
            pthread_detach(thread_id);

            // // Create the thread
            // if (pthread_create(&thread_id, NULL, handle_client_thread, args) != 0) {
            //     perror("Could not create thread");
            //     free(args);
            // }
            // // Detach so it cleans up automatically
            // pthread_detach(thread_id);

            // Once we hit the batch size, calculate and print the time
            if (client_count == TEST_BATCH_SIZE) {
                time(&end_time);
                double total_time = difftime(end_time, start_time);
                printf("\n>>> TOTAL ELAPSED TIME FOR %d REQUESTS: %.2f seconds <<<\n", TEST_BATCH_SIZE, total_time);
                printf("Note: The server is still running. You can close it with Ctrl+C.\n\n");
                
                // Reset for the next batch if you want to test again
                client_count = 0;
                timer_started = 0;
            }
        }
    }

#ifdef _WIN32
    closesocket(server_socket);
    WSACleanup();
#else
    close(server_socket);
#endif

    return 0;
}
