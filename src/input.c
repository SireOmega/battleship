/**
 * @file input.c
 * @brief Author 2 — Safe line-based stdin reading and coordinate/orientation parsing.
 */

#include "input.h"
#include "board.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

/**
 * Internal helper that discards remaining characters up to the next newline or EOF
 * when a line exceeds the caller's fgets() buffer.
 */
static void drain_stdin_line(void) {
    int ch = 0;
    /* Consume characters until the end of the current line or stream EOF. */
    while ((ch = getchar()) != '\n' && ch != EOF) {
        /* Discard overflow characters to keep the next prompt clean. */
    }
}

/*
 * Reads a single line from stdin into buf, strips trailing CR/LF line endings,
 * and drains any excess characters if the input exceeded size - 1 bytes.
 */
InputStatus input_read_line(char *buf, size_t size) {
    /* Require a valid buffer capable of holding at least 1 character + NUL. */
    if (buf == NULL || size < 2) {
        return INPUT_ERR_FORMAT;
    }

    /* Read up to size - 1 characters from stdin; handle EOF or read errors. */
    if (fgets(buf, (int)size, stdin) == NULL) {
        buf[0] = '\0';
        return INPUT_ERR_EOF;
    }

    /* Inspect whether fgets() captured the terminating newline within the buffer. */
    size_t len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        /* Strip '\n' and any preceding '\r' (Windows CRLF line endings). */
        buf[len - 1] = '\0';
        len--;
        if (len > 0 && buf[len - 1] == '\r') {
            buf[len - 1] = '\0';
        }
    } else {
        /* No newline found before buffer end: drain remainder of the line. */
        drain_stdin_line();
    }

    return INPUT_OK;
}

/*
 * Parses a coordinate token (e.g., "A1" .. "J10") into zero-based (row, col).
 * Accepts surrounding whitespace and case-insensitive column letters, but
 * rejects empty input, out-of-range values, and trailing non-space characters.
 */
InputStatus input_parse_coord(const char *str, int *out_row, int *out_col) {
    /* Validate required input and output pointers. */
    if (str == NULL || out_row == NULL || out_col == NULL) {
        return INPUT_ERR_FORMAT;
    }

    /* Skip leading whitespace; return INPUT_ERR_EMPTY if nothing remains. */
    const char *p = str;
    while (*p != '\0' && isspace((unsigned char)*p)) {
        p++;
    }
    if (*p == '\0') {
        return INPUT_ERR_EMPTY;
    }

    /* Parse column letter A-J (case-insensitive) and verify grid bounds. */
    char col_ch = (char)toupper((unsigned char)*p);
    if (col_ch < 'A' || col_ch >= 'A' + BOARD_SIZE) {
        return INPUT_ERR_FORMAT;
    }
    p++;

    /* Require at least one digit immediately following the column letter. */
    if (!isdigit((unsigned char)*p)) {
        return INPUT_ERR_FORMAT;
    }

    /* Accumulate decimal row digits while short-circuiting values > BOARD_SIZE. */
    int row_val = 0;
    while (isdigit((unsigned char)*p)) {
        row_val = row_val * 10 + (*p - '0');
        if (row_val > BOARD_SIZE) {
            return INPUT_ERR_FORMAT;
        }
        p++;
    }

    /* Ensure the parsed 1-based row number lies within [1, BOARD_SIZE]. */
    if (row_val < 1 || row_val > BOARD_SIZE) {
        return INPUT_ERR_FORMAT;
    }

    /* Skip trailing whitespace and reject any leftover unexpected characters. */
    while (*p != '\0' && isspace((unsigned char)*p)) {
        p++;
    }
    if (*p != '\0') {
        return INPUT_ERR_FORMAT;
    }

    /* Convert 1-based letter/number coordinates into zero-based array indices. */
    *out_col = col_ch - 'A';
    *out_row = row_val - 1;
    return INPUT_OK;
}

/*
 * Parses a single-letter orientation token ('H' or 'V', case-insensitive)
 * surrounded by optional whitespace.
 */
InputStatus input_parse_orientation(const char *str, Orientation *out_orient) {
    /* Validate required input and output pointers. */
    if (str == NULL || out_orient == NULL) {
        return INPUT_ERR_FORMAT;
    }

    /* Advance past leading whitespace and detect blank lines. */
    const char *p = str;
    while (*p != '\0' && isspace((unsigned char)*p)) {
        p++;
    }
    if (*p == '\0') {
        return INPUT_ERR_EMPTY;
    }

    /* Normalize the single orientation character to uppercase. */
    char ch = (char)toupper((unsigned char)*p);
    p++;

    /* Skip trailing whitespace and reject multi-character tokens (e.g., "HV"). */
    while (*p != '\0' && isspace((unsigned char)*p)) {
        p++;
    }
    if (*p != '\0') {
        return INPUT_ERR_FORMAT;
    }

    /* Map 'H'/'V' to the Orientation enum; reject anything else. */
    if (ch == 'H') {
        *out_orient = ORIENT_HORIZONTAL;
        return INPUT_OK;
    }
    if (ch == 'V') {
        *out_orient = ORIENT_VERTICAL;
        return INPUT_OK;
    }

    return INPUT_ERR_FORMAT;
}

/*
 * Interactive loop prompting for a valid board coordinate until parsed or EOF.
 */
bool input_prompt_coord(const char *prompt, int *out_row, int *out_col) {
    char buf[INPUT_BUF_SIZE];

    /* Repeat prompt -> read -> parse until a valid coordinate or EOF is received. */
    for (;;) {
        if (prompt != NULL) {
            fputs(prompt, stdout);
            fflush(stdout);
        }

        /* Abort cleanly if stdin hits EOF. */
        InputStatus read_status = input_read_line(buf, sizeof(buf));
        if (read_status == INPUT_ERR_EOF) {
            return false;
        }

        /* Return parsed coordinates on success; otherwise display format hint. */
        InputStatus parse_status = input_parse_coord(buf, out_row, out_col);
        if (parse_status == INPUT_OK) {
            return true;
        }

        puts("  Invalid coordinate. Enter column A-J followed by row 1-10 (e.g., B7).");
    }
}

/*
 * Interactive loop prompting for a ship orientation ('H' or 'V') until valid or EOF.
 */
bool input_prompt_orientation(const char *prompt, Orientation *out_orient) {
    char buf[INPUT_BUF_SIZE];

    /* Repeat prompt -> read -> parse until 'H'/'V' or EOF is received. */
    for (;;) {
        if (prompt != NULL) {
            fputs(prompt, stdout);
            fflush(stdout);
        }

        /* Abort cleanly if stdin hits EOF. */
        InputStatus read_status = input_read_line(buf, sizeof(buf));
        if (read_status == INPUT_ERR_EOF) {
            return false;
        }

        /* Return parsed orientation on success; otherwise display format hint. */
        InputStatus parse_status = input_parse_orientation(buf, out_orient);
        if (parse_status == INPUT_OK) {
            return true;
        }

        puts("  Invalid orientation. Enter H (horizontal) or V (vertical).");
    }
}

/*
 * Pauses execution until the user presses Enter (used for hot-seat handoffs).
 * Returns false if stdin reaches EOF before a line is read.
 */
bool input_wait_enter(const char *prompt) {
    char buf[INPUT_BUF_SIZE];

    /* Print optional prompt and flush stdout so it appears before blocking. */
    if (prompt != NULL && prompt[0] != '\0') {
        fputs(prompt, stdout);
        fflush(stdout);
    }

    /* Read and discard the line; any non-EOF result counts as confirmation. */
    return input_read_line(buf, sizeof(buf)) != INPUT_ERR_EOF;
}
