#include "../include/components.h"
#include "../include/thread_pool.h"

// For posted receives
R_Node* create_R_Node(Receive *receive) {
    R_Node *new_node = (R_Node*) malloc(sizeof(R_Node));
    if (new_node == NULL) {
        fprintf(stderr, "Memory allocation failed for R_Node\n");
        exit(EXIT_FAILURE);
    }

    new_node -> receive = receive;
    new_node -> next = NULL;
    return new_node;
}

R_LinkedList* R_LL_create() {
    R_LinkedList *linkedList = (R_LinkedList*) malloc(sizeof(R_LinkedList));
    if (linkedList == NULL) {
        fprintf(stderr, "Memory allocation failed for Receive Linked List\n");
        exit(EXIT_FAILURE);
    }
    
    R_LL_init(linkedList);
    return linkedList;
}

void R_LL_init(R_LinkedList *linkedList) {
    if (linkedList == NULL) return;
    linkedList -> head = linkedList -> tail = NULL;
}

void R_LL_insert(R_LinkedList *linkedList, Receive *receive) {
    if (linkedList == NULL || receive == NULL) return;

    R_Node *new_node = create_R_Node(receive);
    if (linkedList -> head == NULL) linkedList -> tail = linkedList -> head = new_node;
    else linkedList -> tail = linkedList -> tail -> next = new_node;
}

R_Node* R_LL_find(R_LinkedList *linkedList, int source, int tag) {
    if (linkedList == NULL || linkedList -> head == NULL) return NULL;
    
    R_Node *curr_node = linkedList -> head;
    while (curr_node != NULL) {
        if (curr_node -> receive -> source == source && curr_node -> receive -> tag == tag) return curr_node;
        curr_node = curr_node -> next;
    }
    return NULL;
}

R_Node* R_LL_find_using_hash(R_LinkedList *linkedList, unsigned int hash) {
    if (linkedList == NULL || linkedList -> head == NULL) return NULL;
    
    R_Node *curr_node = linkedList -> head;
    while (curr_node != NULL) {
        if (hashFunction(curr_node -> receive -> source, curr_node -> receive -> tag) == hash) return curr_node;
        curr_node = curr_node -> next;
    }
    return NULL;
}

void R_LL_delete(R_LinkedList *linkedList, Receive *receive) {
    if (linkedList == NULL || linkedList -> head == NULL) return;

    bool found = false;
    R_Node *curr_node = linkedList -> head, *prev_node = NULL;
    while (curr_node != NULL) {
        if (curr_node -> receive == receive) {
            found = true;
            break;
        }
        prev_node = curr_node;
        curr_node = curr_node -> next;
    }
    
    if (found) {
        if (prev_node != NULL) prev_node -> next = curr_node -> next;
        else linkedList -> head = curr_node -> next;

        if (curr_node -> next == NULL) linkedList -> tail = prev_node;
        if (linkedList -> head == NULL) linkedList -> tail = NULL;

        free(curr_node);
    } else {
        fprintf(stderr, "Warning: Couldn't find provided receive in the list\n");
        return;
    }
}

void R_LL_display(R_LinkedList *linkedList, ThreadPool *pool) {
    if (linkedList == NULL || linkedList -> head == NULL) return;

    // pthread_mutex_lock(&pool -> mutex);
    printf("\t> LL: ");
    R_Node *currNode = linkedList -> head;
    while (currNode != NULL) {
        printf("%s ", ReceiveInfo(currNode -> receive));
        currNode = currNode -> next;
    }
    printf("\n");
    // pthread_mutex_unlock(&pool -> mutex);
}

// For unexpected messages
M_Node* create_M_Node(Message *message) {
    M_Node *new_node = (M_Node*) malloc(sizeof(M_Node));
    if (new_node == NULL) {
        fprintf(stderr, "Memory allocation failed for M_Node\n");
        exit(EXIT_FAILURE);
    }

    new_node -> message = message;
    new_node -> next = NULL;
    return new_node;
}

M_LinkedList* M_LL_create() {
    M_LinkedList *linkedList = (M_LinkedList*) malloc(sizeof(M_LinkedList));
    if (linkedList == NULL) {
        fprintf(stderr, "Memory allocation failed for Message Linked List\n");
        exit(EXIT_FAILURE);
    }
    
    M_LL_init(linkedList);
    return linkedList;
}

void M_LL_init(M_LinkedList *linkedList) {
    if (linkedList == NULL) return;
    linkedList -> head = linkedList -> tail = NULL;
}

void M_LL_insert(M_LinkedList *linkedList, Message *message) {
    if (linkedList == NULL || message == NULL) return;

    M_Node *new_node = create_M_Node(message);
    if (linkedList -> head == NULL) linkedList -> tail = linkedList -> head = new_node;
    else linkedList -> tail = linkedList -> tail -> next = new_node;
}

Message* M_LL_find(M_LinkedList *linkedList, int source, int tag) {
    if (linkedList == NULL || linkedList -> head == NULL) return NULL;
    
    M_Node *curr_node = linkedList -> head;
    while (curr_node != NULL) {
        if (curr_node -> message -> source == source && curr_node -> message -> tag == tag) return curr_node -> message;
        curr_node = curr_node -> next;
    }
    return NULL;
}

Message* M_LL_find_using_hash(M_LinkedList *linkedList, unsigned int hash) {
    if (linkedList == NULL || linkedList -> head == NULL) return NULL;
    
    M_Node *curr_node = linkedList -> head;
    while (curr_node != NULL) {
        if (hashFunction(curr_node -> message -> source, curr_node -> message -> tag) == hash) return curr_node -> message;
        curr_node = curr_node -> next;
    }
    return NULL;
}

void M_LL_delete(M_LinkedList *linkedList, Message *message) {
    if (linkedList == NULL || linkedList -> head == NULL) return;

    bool found = false;
    M_Node *curr_node = linkedList -> head, *prev_node = NULL;
    while (curr_node != NULL) {
        if (curr_node -> message == message) {
            found = true;
            break;
        }
        prev_node = curr_node;
        curr_node = curr_node -> next;
    }
    
    if (found) {
        if (prev_node != NULL) prev_node -> next = curr_node -> next;
        else linkedList -> head = curr_node -> next;

        if (curr_node -> next == NULL) linkedList -> tail = prev_node;
        if (linkedList -> head == NULL) linkedList -> tail = NULL;

        free(curr_node);
    } else {
        fprintf(stderr, "Warning: Couldn't find provided message in the list\n");
        return;
    }
}

void M_LL_display(M_LinkedList *linkedList, ThreadPool *pool) {
    if (linkedList == NULL || linkedList -> head == NULL) return;

    printf("> UMQ: ");
    M_Node *currNode = linkedList -> head;
    while (currNode != NULL) {
        printf("%s ", MessageInfo(currNode -> message));
        currNode = currNode -> next;
    }
    printf("\n");
}