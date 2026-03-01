/*
  fst_bridge - C wrapper around fstlib for Java Panama FFI

  This header declares a flat C API that Java can call via Panama's
  Foreign Function Interface. The implementation internally uses fstlib's
  C++ FstStore::fstRead() and FstStore::fstMeta().
*/

#ifndef FST_JAVA_BRIDGE_H
#define FST_JAVA_BRIDGE_H

#ifdef __cplusplus
extern "C" {
#endif

/* ---------- Read result handle ---------- */

typedef struct FstReadResult FstReadResult;

/*
 * Read data from an fst file.
 *
 * path:       path to the .fst file
 * col_names:  array of column name strings to select (NULL = all columns)
 * col_count:  number of entries in col_names (0 = all columns)
 * start_row:  1-based start row (1 = first row)
 * end_row:    1-based end row (-1 = last row)
 *
 * Returns a handle on success, NULL on error.
 * Caller must free the result with fst_free().
 */
FstReadResult* fst_read(const char* path,
                        const char** col_names, int col_count,
                        long long start_row, long long end_row);

/* Number of columns in the result */
int fst_result_nr_of_cols(FstReadResult* result);

/* Number of rows in the result */
long long fst_result_nr_of_rows(FstReadResult* result);

/* Column name (0-indexed). Returns pointer valid until fst_free(). */
const char* fst_result_col_name(FstReadResult* result, int col);

/*
 * Column base type (0-indexed).
 * Returns FstColumnType enum value from fstlib:
 *   2=CHARACTER, 3=FACTOR, 4=INT_32, 5=DOUBLE_64,
 *   6=BOOL_2, 7=INT_64, 8=BYTE
 */
int fst_result_col_type(FstReadResult* result, int col);

/* Data access for numeric columns. Returns pointer valid until fst_free(). */
const int*       fst_result_int_data(FstReadResult* result, int col);
const double*    fst_result_double_data(FstReadResult* result, int col);
const long long* fst_result_int64_data(FstReadResult* result, int col);
const char*      fst_result_byte_data(FstReadResult* result, int col);
const int*       fst_result_logical_data(FstReadResult* result, int col);

/* String/factor column access */
const char* fst_result_string_element(FstReadResult* result, int col, long long row);
int         fst_result_string_count(FstReadResult* result, int col);

/* Free a read result */
void fst_free(FstReadResult* result);

/* ---------- Metadata-only handle ---------- */

typedef struct FstMetaResult FstMetaResult;

/* Read only metadata (column names, types, row count) from an fst file. */
FstMetaResult* fst_meta(const char* path);

int         fst_meta_nr_of_cols(FstMetaResult* result);
long long   fst_meta_nr_of_rows(FstMetaResult* result);
const char* fst_meta_col_name(FstMetaResult* result, int col);
int         fst_meta_col_type(FstMetaResult* result, int col);
void        fst_meta_free(FstMetaResult* result);

/* ---------- Error handling ---------- */

/* Returns the last error message, or NULL if no error. Thread-local. */
const char* fst_last_error();

#ifdef __cplusplus
}
#endif

#endif /* FST_JAVA_BRIDGE_H */
