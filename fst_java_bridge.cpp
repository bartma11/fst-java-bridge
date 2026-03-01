/*
  fst_bridge - C wrapper around fstlib for Java Panama FFI

  Implements the flat C API declared in fst_java_bridge.h by using
  fstlib's FstStore and the fsttable adapters (IntVectorAdapter,
  DoubleVectorAdapter, etc.) that are part of fstlib's own test infrastructure.
*/

#include <cstring>
#include <memory>
#include <string>
#include <vector>
#include <stdexcept>

#include <interface/fststore.h>
#include <interface/fstdefines.h>
#include <interface/icolumnfactory.h>
#include <interface/ifstcolumn.h>
#include <interface/ifsttable.h>
#include <interface/istringwriter.h>

#include <fsttable.h>
#include <columnfactory.h>

#include "fst_java_bridge.h"


// ============================================================
// Thread-local error handling
// ============================================================

static thread_local std::string g_last_error;

static void set_error(const char* msg) {
    g_last_error = msg;
}

static void clear_error() {
    g_last_error.clear();
}


// ============================================================
// FstReadResult: holds all data from a read operation
// ============================================================

struct FstReadResult {
    FstTable table;
    std::vector<std::string> colNames;
    std::vector<FstColumnType> colTypes;
    std::vector<short int> colScales;
    std::vector<std::string> colAnnotations;
    std::vector<std::shared_ptr<DestructableObject>> columns;
    long long nrOfRows;
    int nrOfCols;
};


// ============================================================
// FstMetaResult: holds metadata from a meta-only read
// ============================================================

struct FstMetaResult {
    std::vector<std::string> colNames;
    std::vector<int> colBaseTypes;
    long long nrOfRows;
    int nrOfCols;
};


// ============================================================
// C API Implementation
// ============================================================

extern "C" {


FstReadResult* fst_read(const char* path,
                        const char** col_names, int col_count,
                        long long start_row, long long end_row) {
    clear_error();

    try {
        std::string filePath(path);
        FstStore fstStore(filePath);
        ColumnFactory columnFactory;

        // Prepare column selection
        std::unique_ptr<StringArray> colSelection;
        if (col_names != nullptr && col_count > 0) {
            std::vector<std::string> selVec;
            for (int i = 0; i < col_count; i++) {
                selVec.push_back(std::string(col_names[i]));
            }
            colSelection = std::unique_ptr<StringArray>(new StringArray(selVec));
        }

        std::vector<int> keyIndex;
        StringArray selectedCols;
        FstTable tableRead;
        std::unique_ptr<StringColumn> col_names_col(new StringColumn());

        fstStore.fstRead(tableRead, colSelection.get(),
                         start_row, end_row,
                         &columnFactory, keyIndex,
                         &selectedCols, col_names_col.get());

        // Build the result
        FstReadResult* result = new FstReadResult();

        // Get number of columns from selectedCols
        int nCols = static_cast<int>(selectedCols.Length());
        result->nrOfCols = nCols;

        // Extract column data from the table
        for (int i = 0; i < nCols; i++) {
            std::shared_ptr<DestructableObject> column;
            FstColumnType type;
            std::string colName;
            short int colScale;
            std::string colAnnotation;

            tableRead.GetColumn(i, column, type, colName, colScale, colAnnotation);

            result->colNames.push_back(selectedCols.GetStringElement(i));
            result->colTypes.push_back(type);
            result->colScales.push_back(colScale);
            result->colAnnotations.push_back(colAnnotation);
            result->columns.push_back(column);
        }

        // Get number of rows - extract from one of the columns
        // The FstTable doesn't have a direct NrOfRows() for read results,
        // so we derive it from the column data
        // Actually FstTable stores nrOfRows from InitTable
        // Let's get it by looking at the data

        // We need to figure out nrOfRows from what fstRead set.
        // The FstTable.InitTable was called with nrOfRows.
        // We can access it via NrOfRows() if there are columns.
        if (nCols > 0) {
            result->nrOfRows = tableRead.NrOfRows();
        } else {
            result->nrOfRows = 0;
        }

        return result;

    } catch (const std::runtime_error& e) {
        set_error(e.what());
        return nullptr;
    } catch (...) {
        set_error("Unknown C++ error in fst_read");
        return nullptr;
    }
}


int fst_result_nr_of_cols(FstReadResult* result) {
    if (!result) return 0;
    return result->nrOfCols;
}


long long fst_result_nr_of_rows(FstReadResult* result) {
    if (!result) return 0;
    return result->nrOfRows;
}


const char* fst_result_col_name(FstReadResult* result, int col) {
    if (!result || col < 0 || col >= result->nrOfCols) return "";
    return result->colNames[col].c_str();
}


int fst_result_col_type(FstReadResult* result, int col) {
    if (!result || col < 0 || col >= result->nrOfCols) return 0;
    return static_cast<int>(result->colTypes[col]);
}


const int* fst_result_int_data(FstReadResult* result, int col) {
    if (!result || col < 0 || col >= result->nrOfCols) return nullptr;
    if (result->colTypes[col] != FstColumnType::INT_32) return nullptr;
    IntVector* vec = static_cast<IntVector*>(result->columns[col].get());
    return vec->Data();
}


const double* fst_result_double_data(FstReadResult* result, int col) {
    if (!result || col < 0 || col >= result->nrOfCols) return nullptr;
    if (result->colTypes[col] != FstColumnType::DOUBLE_64) return nullptr;
    DoubleVector* vec = static_cast<DoubleVector*>(result->columns[col].get());
    return vec->Data();
}


const long long* fst_result_int64_data(FstReadResult* result, int col) {
    if (!result || col < 0 || col >= result->nrOfCols) return nullptr;
    if (result->colTypes[col] != FstColumnType::INT_64) return nullptr;
    LongVector* vec = static_cast<LongVector*>(result->columns[col].get());
    return vec->Data();
}


const char* fst_result_byte_data(FstReadResult* result, int col) {
    if (!result || col < 0 || col >= result->nrOfCols) return nullptr;
    if (result->colTypes[col] != FstColumnType::BYTE) return nullptr;
    ByteVector* vec = static_cast<ByteVector*>(result->columns[col].get());
    return vec->Data();
}


const int* fst_result_logical_data(FstReadResult* result, int col) {
    if (!result || col < 0 || col >= result->nrOfCols) return nullptr;
    if (result->colTypes[col] != FstColumnType::BOOL_2) return nullptr;
    IntVector* vec = static_cast<IntVector*>(result->columns[col].get());
    return vec->Data();
}


const char* fst_result_string_element(FstReadResult* result, int col, long long row) {
    if (!result || col < 0 || col >= result->nrOfCols) return "";
    FstColumnType type = result->colTypes[col];

    if (type == FstColumnType::CHARACTER) {
        StringVector* vec = static_cast<StringVector*>(result->columns[col].get());
        if (row < 0 || row >= static_cast<long long>(vec->StrVec()->size())) return "";
        return (*vec->StrVec())[row].c_str();
    }

    if (type == FstColumnType::FACTOR) {
        FactorVector* vec = static_cast<FactorVector*>(result->columns[col].get());
        if (row < 0 || row >= result->nrOfRows) return "";
        // Factor data is 1-indexed integer pointing into levels
        int levelIndex = vec->Data()[row];
        if (levelIndex <= 0) return "";  // NA or invalid
        // Get level string
        return vec->Levels()->GetElement(levelIndex - 1);
    }

    return "";
}


int fst_result_string_count(FstReadResult* result, int col) {
    if (!result || col < 0 || col >= result->nrOfCols) return 0;
    FstColumnType type = result->colTypes[col];

    if (type == FstColumnType::CHARACTER) {
        StringVector* vec = static_cast<StringVector*>(result->columns[col].get());
        return static_cast<int>(vec->StrVec()->size());
    }
    if (type == FstColumnType::FACTOR) {
        return static_cast<int>(result->nrOfRows);
    }

    return 0;
}


void fst_free(FstReadResult* result) {
    delete result;
}


// ---------- Metadata-only functions ----------


FstMetaResult* fst_meta(const char* path) {
    clear_error();

    try {
        std::string filePath(path);
        FstStore fstStore(filePath);
        ColumnFactory columnFactory;

        std::unique_ptr<StringColumn> col_names(new StringColumn());

        fstStore.fstMeta(&columnFactory, col_names.get());

        FstMetaResult* result = new FstMetaResult();
        result->nrOfCols = fstStore.nrOfCols;
        result->nrOfRows = static_cast<long long>(*(fstStore.p_nrOfRows));

        for (int i = 0; i < fstStore.nrOfCols; i++) {
            result->colNames.push_back(std::string(col_names->GetElement(i)));
            result->colBaseTypes.push_back(static_cast<int>(fstStore.colBaseTypes[i]));
        }

        return result;

    } catch (const std::runtime_error& e) {
        set_error(e.what());
        return nullptr;
    } catch (...) {
        set_error("Unknown C++ error in fst_meta");
        return nullptr;
    }
}


int fst_meta_nr_of_cols(FstMetaResult* result) {
    if (!result) return 0;
    return result->nrOfCols;
}


long long fst_meta_nr_of_rows(FstMetaResult* result) {
    if (!result) return 0;
    return result->nrOfRows;
}


const char* fst_meta_col_name(FstMetaResult* result, int col) {
    if (!result || col < 0 || col >= result->nrOfCols) return "";
    return result->colNames[col].c_str();
}


int fst_meta_col_type(FstMetaResult* result, int col) {
    if (!result || col < 0 || col >= result->nrOfCols) return 0;
    return result->colBaseTypes[col];
}


void fst_meta_free(FstMetaResult* result) {
    delete result;
}


const char* fst_last_error() {
    if (g_last_error.empty()) return nullptr;
    return g_last_error.c_str();
}


}  // extern "C"
