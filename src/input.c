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
    while ((ch = getchar()) != '\n' && ch != EOF) {
        /* Discard overflow characters to keep the next prompt clean. */
    }
}

InputStatus input_read_line(char *buf, size_t size) {
    if (buf == NULL || size < 2) {
        return INPUT_ERR_FORMAT;
    }

    if (fgets(buf, (int)size, stdin) == NULL) {
        buf[0] = '\0';
        return INPUT_ERR_EOF;
    }

    size_t len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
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

InputStatus input_parse_coord(const char *str, int *out_row, int *out_col) {
    if (str == NULL || out_row == NULL || out_col == NULL) {
        return INPUT_ERR_FORMAT;
    }

    const char *p = str;
    while (*p != '\0' && isspace((unsigned char)*p)) {
        p++;
    }
    if (*p == '\0') {
        return INPUT_ERR_EMPTY;
    }

    /* Parse column letter A-J (case-insensitive). */
    char col_ch = (char)toupper((unsigned char)*p);
    if (col_ch < 'A' || col_ch >= 'A' + BOARD_SIZE) {
        return INPUT_ERR_FORMAT;
    }
    p++;

    /* Parse 1-based row number 1-10 without permitting trailing garbage. */
    if (!isdigit((unsigned char)*p)) {
        return INPUT_ERR_FORMAT;
    }

    int row_val = 0;
    while (isdigit((unsigned char)*p)) {
        row_val = row_val * 10 + (*p - '0');
        if (row_val > BOARD_SIZE) {
            return INPUT_ERR_FORMAT;
        }
        p++;
    }

    if (row_val < 1 || row_val > BOARD_SIZE) {
        return INPUT_ERR_FORMAT;
    }

    while (*p != '\0' && isspace((unsigned char)*p)) {
        p++;
    }
    if (*p != '\0') {
        return INPUT_ERR_FORMAT;
    }

    *out_col = col_ch - 'A';
    *out_row = row_val - 1;
    return INPUT_OK;
}

InputStatus input_parse_orientation(const char *str, Orientation *out_orient) {
    if (str == NULL || out_orient == NULL) {
        return INPUT_ERR_FORMAT;
    }

    const char *p = str;
    while (*p != '\0' && isspace((unsigned char)*p)) {
        p++;
    }
    if (*p == '\0') {
        return INPUT_ERR_EMPTY;
    }

    char ch = (char)toupper((unsigned char)*p);
    p++;

    while (*p != '\0' && isspace((unsigned char)*p)) {
        p++;
    }
    if (*p != '\0') {
        return INPUT_ERR_FORMAT;
    }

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

bool input_prompt_coord(const char *prompt, int *out_row, int *out_col) {
    char buf[INPUT_BUF_SIZE];

    for (;;) {
        if (prompt != NULL) {
            fputs(prompt, stdout);
            fflush(stdout);
        }

        InputStatus read_status = input_read_line(buf, sizeof(buf));
        if (read_status == INPUT_ERR_EOF) {
            return false;
        }

        InputStatus parse_status = input_parse_coord(buf, out_row, out_col);
        if (parse_status == INPUT_OK) {
            return true;
        }

        puts("  Invalid coordinate. Enter column A-J followed by row 1-10 (e.g., B7).");
    }
}

bool input_prompt_orientation(const char *prompt, Orientation *out_orient) {
    char buf[INPUT_BUF_SIZE];

    for (;;) {
        if (prompt != NULL) {
            fputs(prompt, stdout);
            fflush(stdout);
        }

        InputStatus read_status = input_read_line(buf, sizeof(buf));
        if (read_status == INPUT_ERR_EOF) {
            return false;
        }

        InputStatus parse_status = input_parse_orientation(buf, out_orient);
        if (parse_status == INPUT_OK) {
            return true;
        }

        puts("  Invalid orientation. Enter H (horizontal) or V (vertical).");
    }
}

bool input_wait_enter(const char *prompt) {
    char buf[INPUT_BUF_SIZE];

    if (prompt != NULL && prompt[0] != '\0') {
        fputs(prompt, stdout);
        fflush(stdout);
    }

    return input_read_line(buf, sizeof(buf)) != INPUT_ERR_EOF;
}
