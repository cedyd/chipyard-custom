typedef struct Node {
    struct Node *next;
    int value;
} Node;

// Node initialization must set up a linked list where next pointers are random/non-contiguous
Node *current = head;
while (current != NULL) {
    current = current->next; // Address of next access is dependent on data of current access
}