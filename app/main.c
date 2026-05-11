#include "csv_reader.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char* argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <csv_file>\n", argv[0]);
        return 1;
    }
    
    CSVTable_t* table = CSV_Load(argv[1]);
    if (!table) {
        printf("Error: Failed to load '%s'\n", argv[1]);
        return 0;
    }
    
    if (CSV_Calculate(table) != 0) {
        printf("Error: Failed to calculate formulas\n");
        CSV_Free(table);
        return 0;
    }
    
    CSV_Print(table);
    CSV_Free(table);
    
    return 0;
}