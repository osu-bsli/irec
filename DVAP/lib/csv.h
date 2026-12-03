#ifndef CSV_READER_H
#define CSV_READER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

typedef struct {
    unsigned int cols; // Number going across x-axis -- FOR THE WHOLE FILE
    unsigned int rows; // Number going across y-axis -- FOR THE WHOLE FILE

    char** headers; // The names defined at the top of the csv file
    unsigned int num_headers; // Should be the same as data_cols;

    double** data; // data[row][col].
    unsigned int data_cols; // Number across x-axis
    unsigned int data_rows; // Number across y-axis -- IGNORES HEADER ROW

    // Remember:
    // names[10][20] has 10 names -- each name has 20 characters
} CSV;

#define REALLOC_SIZE 1000

CSV csv_init();
void csv_cleanup(CSV*);
void csv_read(CSV*, const char*);
double* csv_getColumn(CSV*, const char*);
double* csv_getColumnNum(CSV*, unsigned int);

CSV csv_init() {
    CSV c = { 0 };
    return c;
}

void csv_cleanup(CSV* csv) {
    // Free headers
    for (int i = 0; i < csv->num_headers; ++i) {
        free(csv->headers[i]);
        csv->headers[i] = NULL;
    }
    free(csv->headers);
    csv->headers = NULL;

    // Free data
    for (int i = 0; i < csv->data_rows; ++i) {
        free(csv->data[i]);
        csv->data[i] = NULL;
    }
    free(csv->data);
    csv->data = NULL;

    // Set the rows and cols to 0
    csv->rows = 0;
    csv->cols = 0;
}

void csv_read(CSV* csv, const char* path) {
    // Open the file
    FILE* file = fopen(path, "r");
    if (file == NULL) {
        printf("Error: In function csv_read: Unable to find csv file");
        return;
    }

    const uint32_t MAX_FILE_SIZE = 60 * 1024 * 1024;
    uint8_t file_buffer[MAX_FILE_SIZE] = { 0 };

    // Read file
    int c = '\0';
    uint32_t file_size = 0;
    unsigned int chars_in_first_row = 0; // Used for the headers later
    while (c = getc(file) && file_size < MAX_FILE_SIZE && c != EOF) {
        file_buffer[file_size] = c;
        file_size += 1;
    }

    uint32_t num_columns = 0;
    c = '\0';
    int32_t i = 0;
    while (c != '\n') {
        c = file_buffer[i];
        if (file_buffer[i] == ',')
        {
            num_columns += 1;
        }
        i += 1;
    }

    //++csv->cols; // Because there is one extra at the end - i.e. a,b,c,d has 4 but 3 commas

    // The number of headers and number of data_colums are the same as the csv->cols
    csv->num_headers = csv->cols;
    csv->data_cols = csv->cols;

    // Set the names of the headers
    // Get the first row of the csv file
    char* row_one = (char*)calloc(chars_in_first_row, sizeof(char));
    size_t size = chars_in_first_row;
    //row_one[chars_in_first_row] = '\0'; // Remember to terminate the string
    // Reset the file poitner
    rewind(file);
    // Copy the first string into row_one
    unsigned int index = 0;
    while ((c = getc(file)) != '\n' && c != EOF) {
        row_one[index] = (char)c;
        ++index;
    }
    // Copy the names from row one into the the csv headers
    // Make sure to allocate memory for the headers
    csv->headers = (char**)calloc(csv->num_headers, sizeof(char*));
    // csv->headers = (char**)malloc(sizeof(char) * csv->num_headers);
    char* token = strtok(row_one, ",");
    index = 0;
    while (token != NULL && index < csv->num_headers) {
        csv->headers[index] = (char*)malloc(sizeof(char) * strlen(token) + 1);
        strcpy(csv->headers[index], token);
        token = strtok(NULL, ",");
        ++index;
    }


    // Now that we have the headers, We can copy data to the colums
    // First calculate the number of rows/lines TOTAL in the file
    // Thank you Gemini ;)
    rewind(file); // Start at beginning of file
    unsigned char buf[65536];
    size_t n;
    unsigned long rows = 0;
    int last_char = '\n';
    while ((n = fread(buf, 1, sizeof(buf), file)) > 0) {
        for (size_t i = 0; i < n; i++) {
            if (buf[i] == '\n') rows++;
        }
        last_char = buf[n - 1];
    }
    // Account for final line without a \n
    if (last_char != '\n') {
        rows++;
    }

    csv->rows = rows;
    csv->data_rows = rows - 1;

    // Now allocate memory for the data
    // And copy the data from the csv file into the data
    csv->data = (double**)malloc(sizeof(double*) * csv->data_rows);
    for (int r = 0; r < csv->data_rows; ++r) {
        // Allocate each column
        csv->data[r] = (double*)malloc(sizeof(double) * csv->data_cols);
    }

    // Copy the data from the CSV file
    // I hate using buffers but I dont really want to alloc memory
    char line[1024];
    // Rewind to start of second row
    unsigned int second_row_start_num = chars_in_first_row + 1;

    fseek(file, sizeof(char) * (second_row_start_num), SEEK_SET);
    unsigned int row = 0;
    unsigned int col = 0;
    while (fgets(line, 1024, file) != NULL) {
        char* tok = strtok(line, ",");
        col = 0;

        while (tok && col < csv->data_cols) {
            const double val = strtod(tok, NULL); // Convert to double
            csv->data[row][col] = val;
            tok = strtok(NULL, ",");

            if (row == 1) {
                printf("%lf\n", csv->data[row][col]);
            }

            ++col;
        }
        ++row;
    }

    // Close the file and free any unfreed memory
    free(row_one);
    fclose(file);
}

// Return a pointer containing data of the column
double* csv_getColumnNum(CSV* csv, unsigned int c) {
    if (csv == NULL || csv->data == NULL || csv->num_headers == 0 || csv->data_rows == 0 || csv->data_cols == 0 || c >= csv->num_headers) return NULL;

    double* data = (double*)malloc(sizeof(double) * csv->data_rows);
    if (data == NULL) {
        printf("Error: In function csv_getColumnNum: Unable to allocate memory for data\n");
        return NULL;
    }

    // Copy the data
    for (unsigned int r = 0; r < csv->data_rows; ++r) {
        data[r] = csv->data[r][c];
    }
    return data;
}

// Return a pointer containing data of the column
double* csv_getColumn(CSV* csv, const char* header) {
    for (unsigned int i = 0; i < csv->num_headers; ++i) {
        if (strcmp(header, csv->headers[i]) == 0) {
            return csv_getColumnNum(csv, i);
        }
    }
    return NULL;
}

#endif // CSV_READER_H