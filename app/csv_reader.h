#ifndef CSV_READER_H
#define CSV_READER_H

#include "hash_map.h"

typedef struct
{
    char ***data;             // матрица данных, хранящихся в виде строк
    char **headers;           // заголовки
    uint32_t *row_labels_map; // метки строк для поиска по "названию"
    uint32_t max_label;
    uint32_t *row_index; // метки строк для вывода по порядку
    HashMap_t *hash_map; // хеш-таблица для столбцов
    uint32_t rows;       // кол-во строк
    uint32_t cols;       // кол-во столбцов
} CSVTable_t;

CSVTable_t *CSV_Load(const char *filename);
uint8_t CSV_Calculate(CSVTable_t *table);
void CSV_Print(const CSVTable_t *table);
void CSV_Free(CSVTable_t *table);

#endif // CSV_READER_H