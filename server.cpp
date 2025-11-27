#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <time.h>

#define MAX_CLIENTS 100
#define BUFFER_SIZE 1024
#define CHANNEL_SIZE 50

const char* HELP_MSG = 
    "Available commands:\n"
    "/help - show this help\n"
    "/list - list all users\n"
    "/channels - list all channels\n"
    "/join <channel> - join channel\n"
    "/msg <nick> <message> - private message\n"
    "/quit - disconnect\n";

typedef struct {
    int socket;
    char nickname[32];
    char channel[CHANNEL_SIZE];
} client_t;

client_t *clients[MAX_CLIENTS];
pthread_mutex_t clients_mutex = PTHREAD_MUTEX_INITIALIZER;

void trim_newline(char *str) {
    char *pos;
    if ((pos = strchr(str, '\n')) != NULL) *pos = '\0';
}

void get_timestamp(char *buffer, size_t size) {
    time_t now = time(NULL);
    strftime(buffer, size, "%H:%M:%S", localtime(&now));
}

void send_message_to_channel(const char *channel, const char *message, int exclude_sock) {
    pthread_mutex_lock(&clients_mutex);
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i] && clients[i]->socket != exclude_sock && strcmp(clients[i]->channel, channel) == 0) {
            send(clients[i]->socket, message, strlen(message), 0);
        }
    }
    pthread_mutex_unlock(&clients_mutex);
}

void send_private_message(const char *target_nick, const char *msg_content, int sender_sock) {
    pthread_mutex_lock(&clients_mutex);
    char buffer[BUFFER_SIZE];
    char sender_nick[32] = "Unknown";
    int target_sock = -1;

    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (!clients[i]) continue;
        if (clients[i]->socket == sender_sock) strcpy(sender_nick, clients[i]->nickname);
        if (strcmp(clients[i]->nickname, target_nick) == 0) target_sock = clients[i]->socket;
    }

    if (target_sock != -1) {
        snprintf(buffer, sizeof(buffer), "[PRIVATE from %s] %s\n", sender_nick, msg_content);
        send(target_sock, buffer, strlen(buffer), 0);
    } else {
        snprintf(buffer, sizeof(buffer), "ERROR: User '%s' not found\n", target_nick);
        send(sender_sock, buffer, strlen(buffer), 0);
    }
    pthread_mutex_unlock(&clients_mutex);
}

void *handle_client(void *arg) {
    client_t *client = (client_t *)arg;
    char buffer[BUFFER_SIZE];
    char msg_buf[BUFFER_SIZE + 128];

    snprintf(msg_buf, sizeof(msg_buf), "Welcome %s! You are on channel: %s\n%s", 
             client->nickname, client->channel, HELP_MSG);
    send(client->socket, msg_buf, strlen(msg_buf), 0);

    snprintf(msg_buf, sizeof(msg_buf), "*** %s joined channel %s\n", client->nickname, client->channel);
    send_message_to_channel(client->channel, msg_buf, client->socket);

    while (recv(client->socket, buffer, sizeof(buffer) - 1, 0) > 0) {
        trim_newline(buffer);
        if (strlen(buffer) == 0) continue;

        if (buffer[0] == '/') {
            if (strncmp(buffer, "/quit", 5) == 0) break;
            else if (strncmp(buffer, "/join ", 6) == 0) {
                char *new_chan = buffer + 6;
                if (strlen(new_chan) > 0) {
                    strncpy(client->channel, new_chan, CHANNEL_SIZE - 1);
                    client->channel[CHANNEL_SIZE - 1] = '\0';
                    
                    snprintf(msg_buf, sizeof(msg_buf), "*** %s joined channel %s\n", client->nickname, client->channel);
                    send_message_to_channel(client->channel, msg_buf, client->socket);
                    
                    snprintf(msg_buf, sizeof(msg_buf), "Joined: %s\n", client->channel);
                    send(client->socket, msg_buf, strlen(msg_buf), 0);
                }
            }
            else if (strncmp(buffer, "/msg ", 5) == 0) {
                char *space = strchr(buffer + 5, ' ');
                if (space) {
                    *space = '\0';
                    send_private_message(buffer + 5, space + 1, client->socket);
                }
            }
            else if (strcmp(buffer, "/list") == 0) {
                pthread_mutex_lock(&clients_mutex);
                send(client->socket, "Users:\n", 7, 0);
                for (int i = 0; i < MAX_CLIENTS; i++) {
                    if (clients[i]) {
                        snprintf(msg_buf, sizeof(msg_buf), "- %s (%s)\n", clients[i]->nickname, clients[i]->channel);
                        send(client->socket, msg_buf, strlen(msg_buf), 0);
                    }
                }
                pthread_mutex_unlock(&clients_mutex);
            }
            else if (strcmp(buffer, "/channels") == 0) {
                pthread_mutex_lock(&clients_mutex);
                send(client->socket, "Channels:\n", 10, 0);
                char seen[MAX_CLIENTS][CHANNEL_SIZE];
                int count = 0;
                for (int i = 0; i < MAX_CLIENTS; i++) {
                    if (!clients[i]) continue;
                    int found = 0;
                    for (int j = 0; j < count; j++) if (strcmp(seen[j], clients[i]->channel) == 0) found = 1;
                    if (!found) {
                        strcpy(seen[count++], clients[i]->channel);
                        snprintf(msg_buf, sizeof(msg_buf), "- %s\n", clients[i]->channel);
                        send(client->socket, msg_buf, strlen(msg_buf), 0);
                    }
                }
                pthread_mutex_unlock(&clients_mutex);
            }
            else if (strcmp(buffer, "/help") == 0) {
                send(client->socket, HELP_MSG, strlen(HELP_MSG), 0);
            }
        } else {
            char time_str[10];
            get_timestamp(time_str, sizeof(time_str));
            snprintf(msg_buf, sizeof(msg_buf), "[%s] %s: %s\n", time_str, client->nickname, buffer);
            send_message_to_channel(client->channel, msg_buf, client->socket);
        }
        memset(buffer, 0, sizeof(buffer));
    }

    snprintf(msg_buf, sizeof(msg_buf), "*** %s left\n", client->nickname);
    send_message_to_channel(client->channel, msg_buf, client->socket);
    
    close(client->socket);
    pthread_mutex_lock(&clients_mutex);
    for (int i = 0; i < MAX_CLIENTS; i++) if (clients[i] == client) clients[i] = NULL;
    pthread_mutex_unlock(&clients_mutex);
    
    delete client;
    return NULL;
}

int main(int argc, char *argv[]) {
    int server_fd, new_socket;
    struct sockaddr_in address;
    socklen_t addrlen = sizeof(address);
    int port = (argc == 2) ? atoi(argv[1]) : 8888;

    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) { perror("Socket failed"); exit(1); }
    
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) { perror("Bind failed"); exit(1); }
    if (listen(server_fd, 10) < 0) { perror("Listen failed"); exit(1); }

    printf("Server listening on port %d\n", port);

    while (1) {
        if ((new_socket = accept(server_fd, (struct sockaddr *)&address, &addrlen)) < 0) continue;

        pthread_mutex_lock(&clients_mutex);
        int slot = -1;
        for (int i = 0; i < MAX_CLIENTS; i++) if (clients[i] == NULL) { slot = i; break; }

        if (slot == -1) {
            send(new_socket, "Server full\n", 12, 0);
            close(new_socket);
            pthread_mutex_unlock(&clients_mutex);
            continue;
        }

        client_t *client = new client_t;
        client->socket = new_socket;
        
        send(new_socket, "Enter your nickname: ", 21, 0);
        char nick_buf[32];
        int len = recv(new_socket, nick_buf, sizeof(nick_buf)-1, 0);
        
        if (len <= 0) {
            delete client;
            close(new_socket);
            pthread_mutex_unlock(&clients_mutex);
            continue;
        }
        
        nick_buf[len] = '\0';
        trim_newline(nick_buf);
        strcpy(client->nickname, nick_buf);
        strcpy(client->channel, "general");
        
        clients[slot] = client;
        pthread_mutex_unlock(&clients_mutex);

        printf("New connection: %s\n", client->nickname);
        
        pthread_t thread_id;
        if (pthread_create(&thread_id, NULL, handle_client, (void*)client) != 0) {
            delete client;
        } else {
            pthread_detach(thread_id);
        }
    }
    return 0;
}
