/**
 * @file input.h
 * @brief Author 2 — Line-buffered stdin reader and coordinate/orientation parsers.
 *
 * Uses safe fgets()-based input with residual line draining and pointer-based
 * string parsing so malformed entries never leave stale characters in stdin.
 */

/* Include guard prevents double-inclusion of input.h within a translation unit. */
#ifndef INPUT_H
#define INPUT_H

#include <stdbool.h>
#include <stddef.h>
#include "ship.h"

/* --------------------------------------------------------------------------
 * Input Buffer & Status Types
 * -------------------------------------------------------------------------- */

/** Fixed buffer size for a single line of terminal input. */
#define INPUT_BUF_SIZE 64

/**
 * @enum InputStatus
 * @brief Outcome codes for line reading and token parsing.
 */
typedef enum InputStatus {
    INPUT_OK = 0,     /**< Valid line or token parsed successfully */
    INPUT_ERR_EMPTY,  /**< Input contained only whitespace */
    INPUT_ERR_FORMAT, /**< Input did not match expected syntax or range */
    INPUT_ERR_EOF     /**< End-of-file or read error encountered on stdin */
} InputStatus;

/* --------------------------------------------------------------------------
 * Line Reading, Parsing & Interactive Prompt API
 * -------------------------------------------------------------------------- */

/**
 * @brief Reads one line from stdin into buf, stripping trailing newline and
 *        draining any overflow characters beyond size - 1.
 * @param buf  Non-NULL destination buffer.
 * @param size Capacity of buf in bytes (must be >= 2).
 * @return INPUT_OK on success, INPUT_ERR_EOF on EOF/stream error.
 */
InputStatus input_read_line(char *buf, size_t size);

/**
 * @brief Parses a board coordinate string (e.g., "A1", "b7", "J10") into
 *        zero-based (row, col) indices.
 *
 * Leading and trailing whitespace are ignored. Column letter A-J (case-insensitive)
 * maps to col 0..9; row integer 1-10 maps to row 0..9.
 *
 * @param str     Non-NULL NUL-terminated input string.
 * @param out_row Non-NULL out-parameter for zero-based row [0..9].
 * @param out_col Non-NULL out-parameter for zero-based column [0..9].
 * @return INPUT_OK, INPUT_ERR_EMPTY, or INPUT_ERR_FORMAT.
 */
InputStatus input_parse_coord(const char *str, int *out_row, int *out_col);

/**
 * @brief Parses a ship orientation string ("H"/"h" or "V"/"v").
 * @param str        Non-NULL NUL-terminated input string.
 * @param out_orient Non-NULL out-parameter for parsed Orientation.
 * @return INPUT_OK, INPUT_ERR_EMPTY, or INPUT_ERR_FORMAT.
 */
InputStatus input_parse_orientation(const char *str, Orientation *out_orient);

/**
 * @brief Repeatedly prompts the user until a valid coordinate is entered or EOF.
 * @param prompt  Prompt string printed before reading.
 * @param out_row Non-NULL out-parameter for zero-based row.
 * @param out_col Non-NULL out-parameter for zero-based column.
 * @return true if a valid coordinate was read, false on EOF.
 */
bool input_prompt_coord(const char *prompt, int *out_row, int *out_col);

/**
 * @brief Repeatedly prompts the user until 'H' or 'V' is entered or EOF.
 * @param prompt     Prompt string printed before reading.
 * @param out_orient Non-NULL out-parameter for Orientation.
 * @return true if a valid orientation was read, false on EOF.
 */
bool input_prompt_orientation(const char *prompt, Orientation *out_orient);

/**
 * @brief Displays a prompt and blocks until the user presses Enter (or EOF).
 * @param prompt Optional message to print before waiting (may be NULL or "").
 * @return true on Enter, false on EOF.
 */
bool input_wait_enter(const char *prompt);

#endif /* INPUT_H */
