#include "csv_reader.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LINE 65536

CSVTable_t *CSV_Load(const char *filename)
{
    FILE *file = fopen(filename, "r");
    if (!file)
    {
        return NULL;
    }

    // читаем названия стобцов
    char line[MAX_LINE];
    if (!fgets(line, MAX_LINE, file))
    {
        fclose(file);
        return NULL;
    }

    // Получаем кол-во столбцов
    int32_t ch;
    uint32_t i = 0;
    uint32_t count_cols = 0;
    while ((ch = line[i++]))
    {
        if (ch == ',')
        {
            ++count_cols;
        }
    }

    // Читаем заголовки в таблицу
    CSVTable_t *table = (CSVTable_t *)malloc(sizeof(CSVTable_t));
    table->headers = (char **)calloc(count_cols, sizeof(char *));
    table->cols = 0;
    i = 1;
    char col_name[1024];
    uint16_t col_name_index = 0;
    line[strcspn(line, "\r\n")] = '\0';
    if (line[0] != ',')
    {
        fclose(file);
        CSV_Free(table);
        return NULL; // формат заголовков начинается с ,
    }
    while ((ch = line[i++]))
    {
        
        if (ch == ',' && col_name_index != 0)
        {
            table->headers[table->cols] = (char *)malloc(col_name_index + 1);
            col_name[col_name_index] = '\0';
            memcpy(table->headers[table->cols++], col_name, col_name_index + 1);
            col_name_index = 0;
            continue;
        }
        if (col_name_index < 1024)
        {
            col_name[col_name_index++] = ch;
        }
        else
        {
            fclose(file);
            CSV_Free(table);
            return NULL;
        }
    }
    if (col_name_index != 0)
    {
        table->headers[table->cols] = (char *)malloc(col_name_index + 1);
        col_name[col_name_index] = '\0';
        memcpy(table->headers[table->cols++], col_name, col_name_index + 1);
    }

    // Создаем хеш-таблицу для столбцов
    uint32_t hash_size = count_cols << 1;
    if (hash_size < 16)
    {
        hash_size = 16;
    }

    table->hash_map = HashMap_Create(hash_size); // умножение на 2 во избежании частых коллизий
    for (uint32_t j = 0; j < table->cols; ++j)
    {
        if (HashMap_Put(table->hash_map, table->headers[j], j) != 0)
        {
            fclose(file);
            CSV_Free(table);
            return NULL;
        }
    }

    // Читаем кол-во строк и ищем максимальную метку строки
    uint32_t max_label = 0;
    while (fgets(line, MAX_LINE, file))
    {
        ++(table->rows);

        uint16_t len_label_row = 0;

        uint32_t result_label = 0;
        while (line[len_label_row] != ',' && len_label_row < 1024)
        {
            result_label *= 10;
            result_label += line[len_label_row++] - '0';
        }
        if (result_label > max_label)
        {
            max_label = result_label;
        }
    }

    table->max_label = max_label;
    // Выделяем память под "метки строк"
    table->row_labels_map = (uint32_t *)calloc(max_label + 1, sizeof(uint32_t));
    table->row_index = (uint32_t *)calloc(table->rows, sizeof(uint32_t));

    // Выделяем память под данные
    table->data = (char ***)malloc(table->rows * sizeof(char **));
    for (uint32_t k = 0; k < table->rows; ++k)
    {
        table->data[k] = (char **)malloc(table->cols * sizeof(char *));
    }

    // Читаем данные из файла
    rewind(file);
    if (!fgets(line, MAX_LINE, file))
    {
        fclose(file);
        CSV_Free(table);
        return NULL;
    }

    uint32_t rows_index = 0;
    while (fgets(line, MAX_LINE, file))
    {
        line[strcspn(line, "\r\n")] = '\0';
        int32_t ch;
        uint32_t i = 0;
        uint8_t brackets = 0;
        char row_data[1024];
        uint16_t row_data_index = 0;
        uint8_t row_label_read = 0;
        uint32_t cols_index = 0;
        while ((ch = line[i++]))
        {
            if (ch == '\"')
            {
                brackets = (brackets + 1) & 1;
            }
            if (ch == ',' && brackets == 0 && row_data_index != 0)
            {
                if (row_label_read == 0)
                {
                    uint32_t row_l_result = 0;
                    for (uint16_t k = 0; k < row_data_index; ++k)
                    {
                        row_l_result *= 10;
                        if (row_data[k] > '9' || row_data[k] < '0')
                        {
                            // метка строки может быть только натуральным числом
                            fclose(file);
                            CSV_Free(table);
                            return NULL;
                        }
                        row_l_result += row_data[k] - '0';
                    }
                    table->row_labels_map[row_l_result] = rows_index;
                    table->row_index[rows_index] = row_l_result;
                    row_label_read = 1;
                    row_data_index = 0;
                }
                else
                {
                    table->data[rows_index][cols_index] = (char *)malloc(row_data_index + 1);
                    row_data[row_data_index] = '\0';
                    memcpy(table->data[rows_index][cols_index++], row_data, row_data_index + 1);
                    row_data_index = 0;
                }
                continue;
            }
            if (ch == ' ')
            {
                continue;
            }
            if (row_data_index < 1024)
            {
                row_data[row_data_index++] = ch;
            }
            else
            {
                fclose(file);
                CSV_Free(table);
                return NULL;
            }
        }
        if (row_data_index != 0)
        {
            table->data[rows_index][cols_index] = (char *)malloc(row_data_index + 1);
            row_data[row_data_index] = '\0';
            memcpy(table->data[rows_index][cols_index++], row_data, row_data_index + 1);
        }
        if (cols_index != table->cols)
        {
            fclose(file);
            CSV_Free(table);
            return NULL;
        }
        rows_index++;
    }
    fclose(file);
    return table;
}

static uint8_t get_value_cell(CSVTable_t *table, char *data, int64_t *result)
{
    if (!table || !data || !result)
        return 1;

    char col[1024];
    uint32_t row;

    if (sscanf(data, "%[A-Za-z]%u", col, &row) != 2)
    {
        if (sscanf(data, "%ld", (long *)result) == 1)
        {
            return 0;
        }
        return 1;
    }

    uint32_t index_col;
    if (HashMap_Get(table->hash_map, col, &index_col) != 0)
    {
        return 1;
    }

    if (row > table->max_label)
    {
        return 1;
    }
    uint32_t index_row = table->row_labels_map[row];

    char *cell = table->data[index_row][index_col];
    if (!cell)
        return 1;

    if (cell[0] == '=')
    {
        return 2;
    }

    if (sscanf(cell, "%ld", (long *)result) != 1)
    {
        return 1;
    }

    return 0;
}

static uint8_t formula_calculation(CSVTable_t *table, uint32_t row, uint32_t col)
{

    int64_t result = 0;
    char arg1[1024];
    char arg2[1024];
    char op;

    if ((sscanf(table->data[row][col], "=%[^+-/*]%c%s", arg1, &op, arg2)) != 3)
    {
        return 2;
    }

    int64_t val1;
    uint8_t bad = get_value_cell(table, arg1, &val1);
    if (bad == 1)
    {
        free(table->data[row][col]);
        table->data[row][col] = strdup("ERROR");
        return 0;
    }
    else if (bad == 2)
    {
        return 2;
    }
    int64_t val2;
    bad = get_value_cell(table, arg2, &val2);
    if (bad == 1)
    {
        free(table->data[row][col]);
        table->data[row][col] = strdup("ERROR");
        return 0;
    }
    else if (bad == 2)
    {
        return 2;
    }

    switch (op)
    {
    case '-':
        result = val1 - val2;
        break;
    case '+':
        result = val1 + val2;
        break;
    case '*':
        result = val1 * val2;
        break;
    case '/':
        if (val2 == 0)
        {
            free(table->data[row][col]);
            table->data[row][col] = strdup("DIV BY ZERO");
            return 0;
        }
        result = val1 / val2;
        break;
    default:
        return 1;
    }
    char result_str[64];
    snprintf(result_str, sizeof(result_str), "%ld", (long)result);
    if (strcmp(table->data[row][col], result_str) != 0)
    {
        free(table->data[row][col]);
        table->data[row][col] = strdup(result_str);
    }
    return 0;
}

uint8_t CSV_Calculate(CSVTable_t *table)
{
    uint8_t changed = 0;
    uint64_t iter = 0;
    uint64_t max_iter = table->cols * table->rows + 5;
    do
    {
        changed = 0;
        for (uint32_t i = 0; i < table->rows; ++i)
        {
            for (uint32_t j = 0; j < table->cols; ++j)
            {
                if (table->data[i][j][0] == '=')
                {
                    // формула -> попытка вычисления
                    uint8_t bad = formula_calculation(table, i, j);
                    if (bad == 0 || bad == 2)
                    {
                        changed = 1;
                    }
                    else
                    {
                        return 1;
                    }
                }
            }
        }
        ++iter;
    } while (changed != 0 && iter < max_iter);
    if (iter >= max_iter)
    {
        for (uint32_t i = 0; i < table->rows; ++i)
        {
            for (uint32_t j = 0; j < table->cols; ++j)
            {
                if (table->data[i][j][0] == '=')
                {
                    free(table->data[i][j]);
                    table->data[i][j] = strdup("ERROR");
                }
            }
        }
    }
    return 0;
}

void CSV_Print(const CSVTable_t *table)
{
    for (uint32_t i = 0; i < table->cols; ++i)
    {
        printf(",%s", table->headers[i]);
    }
    printf("\n");
    for (uint32_t i = 0; i < table->rows; ++i)
    {
        printf("%d,", table->row_index[i]);
        for (uint32_t j = 0; j < table->cols; ++j)
        {
            if (j == table->cols - 1)
            {
                printf("%s", table->data[i][j]);
            }
            else
            {
                printf("%s,", table->data[i][j]);
            }
        }
        if (i == table->rows - 1)
        {
            break;
        }
        printf("\n");
    }
}

void CSV_Free(CSVTable_t *table)
{
    if (!table)
        return;

    // Хеш-таблица
    if (table->hash_map)
    {
        HashMap_Free(table->hash_map);
        table->hash_map = NULL;
    }

    // Заголовки
    if (table->headers)
    {
        for (uint32_t i = 0; i < table->cols; i++)
        {
            free(table->headers[i]);
        }
        free(table->headers);
        table->headers = NULL;
    }

    // Метки строк
    if (table->row_labels_map)
    {
        free(table->row_labels_map);
        table->row_labels_map = NULL;
    }

    // Индексы строк
    if (table->row_index)
    {
        free(table->row_index);
        table->row_index = NULL;
    }

    // Данные
    if (table->data)
    {
        for (uint32_t i = 0; i < table->rows; i++)
        {
            if (table->data[i])
            {
                for (uint32_t j = 0; j < table->cols; j++)
                {
                    free(table->data[i][j]);
                }
                free(table->data[i]);
            }
        }
        free(table->data);
        table->data = NULL;
    }

    // Счетчики
    table->rows = 0;
    table->cols = 0;

    free(table);
}
