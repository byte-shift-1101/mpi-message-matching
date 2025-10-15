#include "../include/components.h"

Process* create_process(int rank) {
    Process* process = (Process*) malloc(sizeof(Process));
    if (process == NULL) {
        fprintf(stderr, "Memory allocation failed for Process\n");
        exit(EXIT_FAILURE);
    }

    process -> rank = rank;
    R_HT_init(&process -> noWildcardTable);
    R_HT_init(&process -> sourceWildcardTable);
    R_HT_init(&process -> tagWildcardTable);
    R_LL_init(&process -> bothWildcardList);
    M_LL_init(&process -> unexpectedMessages);

    return process;
}