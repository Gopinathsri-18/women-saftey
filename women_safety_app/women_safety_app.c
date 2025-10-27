/*
 Women Safety App - Mini Project (C)

 Features:
  - Queue-based complaint logging (enqueue, dequeue/serve, view, search)
  - Graph-based location/contact model (adjacency list)
  - Graph analysis:
      * BFS shortest path (unweighted)
      * Connected components
      * Degree centrality (node degrees)
  - Simple analytics: complaints per location
  - Menu-driven interactive console program
  - No external libraries beyond stdio.h, stdlib.h, string.h

 Compile:
   gcc -o women_safety_app women_safety_app.c

 Run:
   ./women_safety_app
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LOCATIONS 100
#define NAME_LEN 64
#define MAX_COMPLAINTS 1000
#define QUEUE_SIZE 1000

/* ---------------------------
   Complaint Queue structures
   --------------------------- */
typedef struct {
    int id;
    char complainant_name[NAME_LEN];
    char description[256];
    int location_id; // where complaint originated
    char timestamp[32];
} Complaint;

typedef struct {
    Complaint items[QUEUE_SIZE];
    int front;
    int rear;
    int size;
    int next_id;
} ComplaintQueue;

void initQueue(ComplaintQueue *q) {
    q->front = 0;
    q->rear = -1;
    q->size = 0;
    q->next_id = 1;
}

int isQueueEmpty(ComplaintQueue *q) {
    return q->size == 0;
}

int isQueueFull(ComplaintQueue *q) {
    return q->size == QUEUE_SIZE;
}

int enqueueComplaint(ComplaintQueue *q, const char *name, const char *desc, int location_id, const char *timestamp) {
    if (isQueueFull(q)) return 0;
    q->rear = (q->rear + 1) % QUEUE_SIZE;
    Complaint *c = &q->items[q->rear];
    c->id = q->next_id++;
    strncpy(c->complainant_name, name, NAME_LEN-1); c->complainant_name[NAME_LEN-1] = '\0';
    strncpy(c->description, desc, sizeof(c->description)-1); c->description[sizeof(c->description)-1] = '\0';
    c->location_id = location_id;
    strncpy(c->timestamp, timestamp, sizeof(c->timestamp)-1); c->timestamp[sizeof(c->timestamp)-1] = '\0';
    q->size++;
    return c->id;
}

int dequeueComplaint(ComplaintQueue *q, Complaint *out) {
    if (isQueueEmpty(q)) return 0;
    if (out) *out = q->items[q->front];
    q->front = (q->front + 1) % QUEUE_SIZE;
    q->size--;
    return 1;
}

void viewQueue(ComplaintQueue *q) {
    if (isQueueEmpty(q)) {
        printf("No pending complaints in queue.\n");
        return;
    }
    printf("Pending complaints (oldest first):\n");
    int idx = q->front;
    for (int i = 0; i < q->size; ++i) {
        Complaint *c = &q->items[idx];
        printf("ID:%d | Name:%s | Loc:%d | Time:%s\n  Desc: %s\n", c->id, c->complainant_name, c->location_id, c->timestamp, c->description);
        idx = (idx + 1) % QUEUE_SIZE;
    }
}

Complaint* findComplaintByID(ComplaintQueue *q, int id) {
    if (isQueueEmpty(q)) return NULL;
    int idx = q->front;
    for (int i = 0; i < q->size; ++i) {
        if (q->items[idx].id == id) return &q->items[idx];
        idx = (idx + 1) % QUEUE_SIZE;
    }
    return NULL;
}

/* ---------------------------
   Graph structures & methods
   --------------------------- */
typedef struct AdjNode {
    int to;
    struct AdjNode *next;
} AdjNode;

typedef struct {
    char name[NAME_LEN]; // location or contact name
    int id; // 0..n-1
    int complaint_count; // number of complaints originated here
    AdjNode *head;
} LocationNode;

typedef struct {
    LocationNode nodes[MAX_LOCATIONS];
    int count;
} Graph;

void initGraph(Graph *g) {
    g->count = 0;
    for (int i = 0; i < MAX_LOCATIONS; ++i) {
        g->nodes[i].head = NULL;
        g->nodes[i].id = i;
        g->nodes[i].complaint_count = 0;
        g->nodes[i].name[0] = '\0';
    }
}

int addLocation(Graph *g, const char *name) {
    if (g->count >= MAX_LOCATIONS) return -1;
    int id = g->count;
    strncpy(g->nodes[id].name, name, NAME_LEN-1);
    g->nodes[id].name[NAME_LEN-1] = '\0';
    g->nodes[id].head = NULL;
    g->nodes[id].complaint_count = 0;
    g->count++;
    return id;
}

void addEdge(Graph *g, int a, int b) {
    if (a < 0 || a >= g->count || b < 0 || b >= g->count) return;
    // avoid duplicate edge: simple check
    AdjNode *p = g->nodes[a].head;
    while (p) {
        if (p->to == b) return; // already exists
        p = p->next;
    }
    // add b to a's list
    AdjNode *n1 = (AdjNode*)malloc(sizeof(AdjNode));
    n1->to = b;
    n1->next = g->nodes[a].head;
    g->nodes[a].head = n1;
    // add a to b's list (undirected)
    AdjNode *n2 = (AdjNode*)malloc(sizeof(AdjNode));
    n2->to = a;
    n2->next = g->nodes[b].head;
    g->nodes[b].head = n2;
}

void displayGraph(Graph *g) {
    printf("Graph (Adjacency List):\n");
    for (int i = 0; i < g->count; ++i) {
        printf("[%d] %s (complaints: %d): ", i, g->nodes[i].name, g->nodes[i].complaint_count);
        AdjNode *p = g->nodes[i].head;
        while (p) {
            printf("%d(%s) -> ", p->to, g->nodes[p->to].name);
            p = p->next;
        }
        printf("NULL\n");
    }
}

/* BFS shortest path (unweighted) from src to dest.
   Returns 1 if found, fills path array (caller must free). */
int bfs_shortest_path(Graph *g, int src, int dest, int **out_path, int *out_len) {
    if (src < 0 || src >= g->count || dest < 0 || dest >= g->count) return 0;
    int n = g->count;
    int *visited = (int*)calloc(n, sizeof(int));
    int *parent = (int*)malloc(n * sizeof(int));
    for (int i = 0; i < n; ++i) parent[i] = -1;
    int *queue = (int*)malloc(n * sizeof(int));
    int qf = 0, qr = 0;
    queue[qr++] = src;
    visited[src] = 1;
    int found = 0;
    while (qf < qr) {
        int u = queue[qf++];
        if (u == dest) { found = 1; break; }
        AdjNode *p = g->nodes[u].head;
        while (p) {
            if (!visited[p->to]) {
                visited[p->to] = 1;
                parent[p->to] = u;
                queue[qr++] = p->to;
            }
            p = p->next;
        }
    }
    if (!found) {
        free(visited); free(parent); free(queue);
        return 0;
    }
    // reconstruct path
    int *rev = (int*)malloc(n * sizeof(int));
    int cur = dest, len = 0;
    while (cur != -1) {
        rev[len++] = cur;
        cur = parent[cur];
    }
    int *path = (int*)malloc(len * sizeof(int));
    for (int i = 0; i < len; ++i) path[i] = rev[len - 1 - i];
    *out_path = path;
    *out_len = len;
    free(rev); free(visited); free(parent); free(queue);
    return 1;
}

/* Connected components */
void graph_connected_components(Graph *g) {
    int n = g->count;
    int *vis = (int*)calloc(n, sizeof(int));
    int comp_id = 0;
    for (int i = 0; i < n; ++i) {
        if (!vis[i]) {
            // BFS/DFS from i
            comp_id++;
            int *stack = (int*)malloc(n * sizeof(int));
            int sp = 0;
            stack[sp++] = i;
            vis[i] = 1;
            printf("Component %d: ", comp_id);
            while (sp > 0) {
                int u = stack[--sp];
                printf("%d(%s) ", u, g->nodes[u].name);
                AdjNode *p = g->nodes[u].head;
                while (p) {
                    if (!vis[p->to]) {
                        vis[p->to] = 1;
                        stack[sp++] = p->to;
                    }
                    p = p->next;
                }
            }
            printf("\n");
            free(stack);
        }
    }
    free(vis);
}

/* Degree centrality (print nodes sorted by degree) */
void print_degree_centrality(Graph *g) {
    int n = g->count;
    int *deg = (int*)malloc(n * sizeof(int));
    for (int i = 0; i < n; ++i) {
        int d = 0;
        AdjNode *p = g->nodes[i].head;
        while (p) { d++; p = p->next; }
        deg[i] = d;
    }
    // simple selection-sort by degree desc for display
    printf("Degree centrality (node:degree):\n");
    int *order = (int*)malloc(n * sizeof(int));
    for (int i = 0; i < n; ++i) order[i] = i;
    for (int i = 0; i < n-1; ++i) {
        int best = i;
        for (int j = i+1; j < n; ++j)
            if (deg[order[j]] > deg[order[best]]) best = j;
        int tmp = order[i]; order[i] = order[best]; order[best] = tmp;
    }
    for (int i = 0; i < n; ++i) {
        printf("%d(%s) : %d\n", order[i], g->nodes[order[i]].name, deg[order[i]]);
    }
    free(deg); free(order);
}

/* ---------------------------
   Utilities / Sample dataset
   --------------------------- */
void preload_sample_data(Graph *g, ComplaintQueue *q) {
    initGraph(g);
    initQueue(q);

    // Add sample locations/contacts
    int loc_home = addLocation(g, "Home");
    int loc_market = addLocation(g, "Market");
    int loc_station = addLocation(g, "Station");
    int loc_college = addLocation(g, "College");
    int loc_police = addLocation(g, "Police Station");
    int loc_friend = addLocation(g, "Friend A");

    // Edges: undirected connections / routes / known contacts
    addEdge(g, loc_home, loc_market);
    addEdge(g, loc_market, loc_station);
    addEdge(g, loc_station, loc_college);
    addEdge(g, loc_college, loc_friend);
    addEdge(g, loc_market, loc_police);
    addEdge(g, loc_friend, loc_police);

    // Preload some complaints
    enqueueComplaint(q, "Anjali", "Man following me", loc_market, "2025-10-27 10:15");
    g->nodes[loc_market].complaint_count++;
    enqueueComplaint(q, "Priya", "Harassment at bus stop", loc_station, "2025-10-27 11:00");
    g->nodes[loc_station].complaint_count++;
    enqueueComplaint(q, "Meena", "Threatening call from unknown", loc_home, "2025-10-27 12:30");
    g->nodes[loc_home].complaint_count++;
}

void print_help() {
    printf("\nWomen Safety App - Commands:\n");
    printf("1  - Add complaint (enqueue)\n");
    printf("2  - Serve next complaint (dequeue)\n");
    printf("3  - View pending complaints\n");
    printf("4  - Search complaint by ID\n");
    printf("10 - Display graph (locations & edges)\n");
    printf("11 - Add location\n");
    printf("12 - Add edge between locations\n");
    printf("13 - Find shortest path between locations (BFS)\n");
    printf("14 - Show connected components\n");
    printf("15 - Show degree centrality\n");
    printf("16 - Show complaints per location\n");
    printf("0  - Help\n");
    printf("99 - Exit\n\n");
}

/* ---------------------------
   Main interactive menu
   --------------------------- */

void show_complaints_per_location(Graph *g) {
    printf("Complaints per location:\n");
    for (int i = 0; i < g->count; ++i) {
        printf("[%d] %s : %d\n", i, g->nodes[i].name, g->nodes[i].complaint_count);
    }
}

int main() {
    Graph graph;
    ComplaintQueue queue;
    preload_sample_data(&graph, &queue);

    printf("=== Women Safety App (C) ===\n");
    print_help();

    int choice;
    while (1) {
        printf("\nEnter command (0 for help): ");
        if (scanf("%d", &choice) != 1) {
            int ch; while ((ch = getchar()) != EOF && ch != '\n');
            printf("Invalid input.\n");
            continue;
        }
        if (choice == 99) {
            printf("Exiting. Stay safe!\n");
            break;
        }
        if (choice == 0) { print_help(); continue; }

        if (choice == 1) {
            char name[NAME_LEN], desc[256], time[32];
            int loc;
            while (getchar() != '\n'); // flush leftover newline
            printf("Complainant name: ");
            fgets(name, NAME_LEN, stdin); name[strcspn(name, "\n")] = '\0';
            printf("Description: ");
            fgets(desc, sizeof(desc), stdin); desc[strcspn(desc, "\n")] = '\0';
            printf("Location ID (0..%d): ", graph.count-1);
            if (scanf("%d", &loc) != 1) { printf("Invalid location.\n"); continue; }
            while (getchar() != '\n'); // flush
            printf("Timestamp (e.g. 2025-10-27 14:00): ");
            fgets(time, sizeof(time), stdin); time[strcspn(time, "\n")] = '\0';

            int id = enqueueComplaint(&queue, name, desc, loc, time);
            if (!id) {
                printf("Failed to enqueue complaint: queue full.\n");
            } else {
                if (loc >= 0 && loc < graph.count) graph.nodes[loc].complaint_count++;
                printf("Complaint added with ID %d\n", id);
            }
        } else if (choice == 2) {
            Complaint c;
            if (!dequeueComplaint(&queue, &c)) {
                printf("No pending complaints to serve.\n");
            } else {
                printf("Serving complaint ID %d\nName: %s\nDesc: %s\nLocation: %d\nTime: %s\n",
                       c.id, c.complainant_name, c.description, c.location_id, c.timestamp);
            }
        } else if (choice == 3) {
            viewQueue(&queue);
        } else if (choice == 4) {
            int id;
            printf("Enter complaint ID: ");
            if (scanf("%d", &id) != 1) { printf("Invalid input.\n"); continue; }
            Complaint *c = findComplaintByID(&queue, id);
            if (!c) printf("Complaint ID %d not found in queue.\n", id);
            else printf("Found - ID:%d Name:%s Loc:%d Time:%s\nDesc: %s\n", c->id, c->complainant_name, c->location_id, c->timestamp, c->description);
        } else if (choice == 10) {
            displayGraph(&graph);
        } else if (choice == 11) {
            char name[NAME_LEN];
            while (getchar() != '\n');
            printf("Enter new location name: ");
            fgets(name, NAME_LEN, stdin); name[strcspn(name, "\n")] = '\0';
            int nid = addLocation(&graph, name);
            if (nid < 0) printf("Failed to add location (limit reached).\n");
            else printf("Added location '%s' with ID %d\n", name, nid);
        } else if (choice == 12) {
            int a, b;
            printf("Enter location A id: ");
            if (scanf("%d", &a) != 1) { printf("Invalid input.\n"); continue; }
            printf("Enter location B id: ");
            if (scanf("%d", &b) != 1) { printf("Invalid input.\n"); continue; }
            if (a<0||a>=graph.count||b<0||b>=graph.count) { printf("Invalid location ids.\n"); continue; }
            addEdge(&graph, a, b);
            printf("Edge added between %d(%s) and %d(%s)\n", a, graph.nodes[a].name, b, graph.nodes[b].name);
        } else if (choice == 13) {
            int src, dest;
            printf("Enter source location id: ");
            if (scanf("%d", &src) != 1) { printf("Invalid input.\n"); continue; }
            printf("Enter destination location id: ");
            if (scanf("%d", &dest) != 1) { printf("Invalid input.\n"); continue; }
            int *path = NULL, len = 0;
            if (bfs_shortest_path(&graph, src, dest, &path, &len)) {
                printf("Shortest path (%d steps): ", len);
                for (int i = 0; i < len; ++i) {
                    printf("%d(%s)%s", path[i], graph.nodes[path[i]].name, (i==len-1)?"":" -> ");
                }
                printf("\n");
                free(path);
            } else {
                printf("No path found between %d and %d\n", src, dest);
            }
        } else if (choice == 14) {
            graph_connected_components(&graph);
        } else if (choice == 15) {
            print_degree_centrality(&graph);
        } else if (choice == 16) {
            show_complaints_per_location(&graph);
        } else {
            printf("Unknown command. Enter 0 for help.\n");
        }
    }

    // cleanup adjacency lists
    for (int i = 0; i < graph.count; ++i) {
        AdjNode *p = graph.nodes[i].head;
        while (p) {
            AdjNode *t = p;
            p = p->next;
            free(t);
        }
    }
    return 0;
}
