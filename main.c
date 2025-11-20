#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

// Structure for info array to reduce grid number
typedef struct {
    int dist;
    int parentX, parentY;
} NodeInfo;

// Heap node structure for easy function access
typedef struct {
    int cost;
    short int x, y;  
} HeapNode;

// Avoiding implicit declarations
void heapify_up(HeapNode* heap, int size);
void heapify_down(HeapNode* heap, int size, int index);

short int** read_file(char* fileName, short int* width, short int* height) {
    // Open file in binary
    FILE* f = fopen(fileName, "rb");
    if (!f) return NULL;

    // Read width and height into pointers
    fread(height, sizeof(short int), 1, f);
    fread(width, sizeof(short int), 1, f);

    // Read values
    short int** values = malloc(*height * sizeof(short int*));
    for (int i = 0; i < *height; i++) {
        values[i] = malloc(*width * sizeof(short int));
        fread(values[i], sizeof(short int), *width, f);
    }

    fclose(f);
    return values;
}

void push(HeapNode* heap, int* heapSize, short int x, short int y, int cost) {
    // Pushes value to the heap
    heap[*heapSize].cost = cost;
    heap[*heapSize].x = x;
    heap[*heapSize].y = y;

    // Heapify orders the heap correctly
    heapify_up(heap, *heapSize);

    // Increment heap size
    (*heapSize)++;
}

HeapNode pop(HeapNode* heap, int* heapSize) {
    // If theres no values in the heap, return empty heapnode
    if (*heapSize == 0) return (HeapNode) { .cost = -1, .x = -1, .y = -1};

    // Pops value from the heap
    HeapNode popped = heap[0];
    heap[0] = heap[*heapSize - 1];
    (*heapSize)--;

    // Heapify orders the heap correctly
    heapify_down(heap, *heapSize, 0);

    return popped;
}

void heapify_up(HeapNode* heap, int index) {
    // Heapify orders the heap correctly using i/2 relationship
    while(index > 0) {
        int parent = (index - 1) / 2;
        if (heap[parent].cost > heap[index].cost) {
            HeapNode temp = heap[parent];
            heap[parent] = heap[index];
            heap[index] = temp;
            index = parent;
        } else {
            break;
        }
    }
}

void heapify_down(HeapNode* heap, int heapSize, int i) {
    // Heapify orders the heap correctly using i/2 relationship
    while (true) {
        int left = 2 * i + 1;
        int right = 2 * i + 2;
        int smallest = i;

        if (left < heapSize && heap[left].cost < heap[smallest].cost) smallest = left;
        if (right < heapSize && heap[right].cost < heap[smallest].cost) smallest = right;

        if (smallest == i) break;

        HeapNode temp = heap[i];
        heap[i] = heap[smallest];
        heap[smallest] = temp;
        i = smallest;
    }
}

int find_path(short int** values, NodeInfo** info, short int width, short int height, bool singleShot, int startColumn) {
    // Create new heap
    HeapNode* heap = malloc(width * height * sizeof(HeapNode));
    int heapSize = 0;

    // Useful for either one column scan or entirety scan
    if (singleShot == true) {
        push(heap, &heapSize, 0, startColumn, values[0][startColumn]);
    } else {
        for (int y = 0; y < width; y++) {
            push(heap, &heapSize, 0, y, values[0][y]);
        }
    }

    // Directions for later use
    int dx[3] = {1, 0, 0};
    int dy[3] = {0, -1, 1};

    // Until the heap is empty
    while (heapSize > 0) {

        // Pop value from heap
        HeapNode current = pop(heap, &heapSize);
        int x = current.x;
        int y = current.y;
        int cost = current.cost;

        // If we have already found a better path, continue
        if (cost > info[x][y].dist) continue;

        // Check all 3 directions
        for (int d = 0; d < 3; d++) {
            int nx = x + dx[d];
            int ny = y + dy[d];

            if (nx < 0 || nx >= height || ny < 0 || ny >= width) continue;
        
            int newCost = info[x][y].dist + values[nx][ny];

            // If we find better path, update new value and push
            if (newCost < info[nx][ny].dist) {
                info[nx][ny].dist = newCost;
                info[nx][ny].parentX = x;
                info[nx][ny].parentY = y;
                push(heap, &heapSize, nx, ny, newCost);
            }
        }
    }
    // Free heap after use
    free(heap);

    // Finding minimum cost by scanning last row then returning, saves a function
    short int minCost = __SHRT_MAX__;
    for (int y = 0; y < width; y++) {
        if (info[height - 1][y].dist < minCost) {
            minCost = info[height - 1][y].dist;
        }
    }

    return minCost;
}

void print_fastest_path_file(NodeInfo** info, short int width, short int height, char* fileName) {
    // Setting variables for finding minimum cost
    int minCost = __INT_MAX__;
    int endY = height - 1;
    int endX = 0;

    // Scans the last row for the minimum cost
    for (int x = 0; x < width; x++) {
        if (info[endY][x].dist < minCost) {
            minCost = info[endY][x].dist;
            endX = x;
        }
    }

    // Setting up variables for reverse path walkthru
    int pathX[height * width];
    int pathY[height * width];
    int len = 0;
    int y = endX;
    int x = endY;
    int temp;


    // Reversing through and finding optimal path
    while (x != -1 && y != -1) {
        pathX[len] = x;
        pathY[len] = y;
        len++;
        temp = x;
        x = info[x][y].parentX;  // parent row
        y = info[temp][y].parentY;  // parent column
    }

    // Opening and writing to file
    FILE* f = fopen(fileName, "wb");
    if (!f) return;

    // Min Cost and Length
    fwrite(&minCost, sizeof(int), 1, f);
    fwrite(&len, sizeof(int), 1, f);

    // Actual path
    for (int i = len-1; i >= 0; i--) {
        fwrite(&pathX[i], sizeof(short int), 1, f);
        fwrite(&pathY[i], sizeof(short int), 1, f);
    }

    fclose(f);
}

void print_fastest_per_col_file(int* shortest_paths, short int width, char* fileName) {
    // Open file
    FILE* f = fopen(fileName, "wb");
    if (!f) return;

    // Write width, then shortest paths
    fwrite(&width, sizeof(short int), 1, f);
    fwrite(shortest_paths, sizeof(int), width, f);
    fclose(f);
}

void print_grid_file(short int** values, short int width, short int height, char* fileName) {
    // Open file
    FILE* f = fopen(fileName, "w");
    if (!f) return;

    // Write width and height
    fprintf(f, "%hd %hd\n", height, width);
    // Iterate and write all values
    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width; j++) {
            if (j != 0) fprintf(f, " ");
            fprintf(f, "%hd", values[i][j]);
        }
        fprintf(f, "\n");
    }
    fclose(f);
}

void reset_info(short int** values, NodeInfo** info, short int width, short int height) {
    // Resetting the info array so algorithm can reuse it
    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width; j++) {
            info[i][j].dist = (i == 0) ? values[i][j] : __SHRT_MAX__;
            info[i][j].parentX = -1;
            info[i][j].parentY = -1;
        }
    }
}

int main(int argc, char *argv[]) {
    if (argc != 5) {
        printf("Invalid number of arguments\n");
        return EXIT_FAILURE;
    }

    // Reading file, storing width and height for easier access
    short int width;
    short int height;

    short int** values = read_file(argv[1], &width, &height);
    if (!values) {
        return EXIT_FAILURE;
    }
    
    // Initialize parent/best distance array
    NodeInfo** info = malloc(height * sizeof(NodeInfo*));
    for (int i = 0; i < height; i++) info[i] = malloc(width * sizeof(NodeInfo));
    
    // Initialize shortest path array for each column
    int* shortest_paths = malloc(width * sizeof(int));

    // Finding shortest paths for each column
    for (int i = 0; i < width; i++) {
        reset_info(values, info, width, height);
        shortest_paths[i] = find_path(values, info, width, height, true, i);
    }
    // Finding shortest path for entire grid
    reset_info(values, info, width, height);
    find_path(values, info, width, height, false, 0);
    
    // Printing information to files
    print_grid_file(values, width, height, argv[2]);
    print_fastest_per_col_file(shortest_paths, width, argv[3]);
    print_fastest_path_file(info, width, height, argv[4]);


    // Freeing all memory from info, values, and shortest path arrays
    for (int i = 0; i < height; i++) {
        free(info[i]);
        free(values[i]);
    }
    free(info);
    free(values);
    free(shortest_paths);

    return EXIT_SUCCESS;
}
