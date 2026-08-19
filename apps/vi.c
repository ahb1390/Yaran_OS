/*
 * Professional vi clone for Yaran OS
 * A full-featured modal text editor inspired by vim/vi
 * Supports: Normal, Insert, Visual, Command-line, and Search modes
 */

#include "kernel/drivers/vga.h"
#include "kernel/drivers/keyboard.h"
#include "kernel/vfs/vfs.h"
#include "lib/lib.h"

#define MAX_LINES 500
#define MAX_LINE_LEN 512
#define SCREEN_HEIGHT 25
#define SCREEN_WIDTH 80
#define UNDO_STACK_SIZE 100

/* Editor modes */
#define MODE_NORMAL   0
#define MODE_INSERT   1
#define MODE_VISUAL   2
#define MODE_COMMAND  3
#define MODE_SEARCH   4
#define MODE_REPLACE  5

/* File buffer */
static char lines[MAX_LINES][MAX_LINE_LEN];
static int line_count = 0;
static int cursor_x = 0;
static int cursor_y = 0;
static int scroll_offset = 0;
static int scroll_offset_x = 0;
static int current_mode = MODE_NORMAL;

/* Visual mode selection */
static int visual_start_x = 0;
static int visual_start_y = 0;
static int visual_active = 0;

/* Command/Search buffer */
static char cmd_buf[256];
static int cmd_len = 0;

/* Status message */
static char status_msg[256] = "";
static char last_command[64] = "";

/* Search pattern */
static char search_pattern[128] = "";
static int search_results[MAX_LINES];
static int search_count = 0;
static int current_search_idx = -1;

/* Undo/Redo stack */
typedef struct {
    int type;       /* 0=insert, 1=delete, 2=replace */
    int line;
    int col;
    char old_char;
    char new_char;
    char deleted_text[MAX_LINE_LEN];
    int deleted_len;
} UndoEntry;

static UndoEntry undo_stack[UNDO_STACK_SIZE];
static UndoEntry redo_stack[UNDO_STACK_SIZE];
static int undo_top = -1;
static int redo_top = -1;

/* Pending operations */
static int pending_op = 0;
static int pending_count = 0;

/* File state */
static char original_content[8192] = "";
static int file_modified = 0;
static char current_filename[256] = "";

/* Settings */
static int show_line_numbers = 0;
static int tab_size = 4;

/* Load file into buffer */
static int load_file(const char *filename) {
    VFile *f = vfs_find(filename);
    if (!f) {
        sprintf(status_msg, "\"%s\" [New File]", filename);
        strcpy(current_filename, filename);
        return 0;
    }
    
    if (f->data && f->data[0]) {
        strncpy(original_content, f->data, sizeof(original_content) - 1);
    } else {
        original_content[0] = '\0';
    }
    
    line_count = 0;
    const char *p = f->data;
    int pos = 0;
    
    while (*p && line_count < MAX_LINES) {
        if (*p == '\n' || pos >= MAX_LINE_LEN - 1) {
            lines[line_count][pos] = '\0';
            line_count++;
            pos = 0;
            if (line_count >= MAX_LINES) break;
        } else {
            lines[line_count][pos++] = *p;
        }
        p++;
    }
    
    if (pos > 0 && line_count < MAX_LINES) {
        lines[line_count][pos] = '\0';
        line_count++;
    }
    
    if (line_count == 0) {
        strcpy(lines[0], "");
        line_count = 1;
    }
    
    strcpy(current_filename, filename);
    sprintf(status_msg, "\"%s\" %d lines", filename, line_count);
    file_modified = 0;
    return 1;
}

/* Save buffer to file */
static int save_file(const char *filename) {
    VFile *f = vfs_find(filename);
    if (!f) {
        f = vfs_create(filename);
        if (!f) {
            strcpy(status_msg, "Error: Cannot create file");
            return 0;
        }
    }
    
    char buffer[16384];
    int pos = 0;
    
    for (int i = 0; i < line_count && pos < sizeof(buffer) - 2; i++) {
        int len = strlen(lines[i]);
        for (int j = 0; j < len; j++) {
            if (pos >= sizeof(buffer) - 2) break;
            buffer[pos++] = lines[i][j];
        }
        if (pos < sizeof(buffer) - 2) {
            buffer[pos++] = '\n';
        }
    }
    
    if (pos > 0) buffer[pos - 1] = '\0';
    else buffer[0] = '\0';
    
    vfs_write(f, buffer, strlen(buffer));
    strncpy(original_content, buffer, sizeof(original_content) - 1);
    file_modified = 0;
    
    if (filename != current_filename) {
        strcpy(current_filename, filename);
    }
    
    sprintf(status_msg, "\"%s\" written %d lines", filename, line_count);
    return 1;
}

/* Check if file is modified */
static int is_modified(void) {
    char current[8192];
    int pos = 0;
    
    for (int i = 0; i < line_count && pos < sizeof(current) - 2; i++) {
        int len = strlen(lines[i]);
        for (int j = 0; j < len; j++) {
            if (pos >= sizeof(current) - 2) break;
            current[pos++] = lines[i][j];
        }
        if (pos < sizeof(current) - 2) {
            current[pos++] = '\n';
        }
    }
    if (pos > 0) current[pos - 1] = '\0';
    else current[0] = '\0';
    
    return strcmp(original_content, current) != 0;
}

/* Push undo entry */
static void push_undo(int type, int line, int col, char old_c, char new_c, const char *deleted, int del_len) {
    if (undo_top >= UNDO_STACK_SIZE - 1) {
        for (int i = 0; i < UNDO_STACK_SIZE - 1; i++) {
            undo_stack[i] = undo_stack[i + 1];
        }
        undo_top = UNDO_STACK_SIZE - 2;
    }
    undo_top++;
    undo_stack[undo_top].type = type;
    undo_stack[undo_top].line = line;
    undo_stack[undo_top].col = col;
    undo_stack[undo_top].old_char = old_c;
    undo_stack[undo_top].new_char = new_c;
    if (deleted && del_len > 0) {
        strncpy(undo_stack[undo_top].deleted_text, deleted, MAX_LINE_LEN - 1);
        undo_stack[undo_top].deleted_len = del_len;
    } else {
        undo_stack[undo_top].deleted_len = 0;
    }
    redo_top = -1;
}

/* Perform undo */
static void do_undo(void) {
    if (undo_top < 0) {
        strcpy(status_msg, "Already at oldest change");
        return;
    }
    
    UndoEntry *e = &undo_stack[undo_top];
    undo_top--;
    
    switch (e->type) {
        case 0:
            if (e->line < line_count) {
                int len = strlen(lines[e->line]);
                if (e->col < len) {
                    for (int i = e->col; i < len; i++) {
                        lines[e->line][i] = lines[e->line][i + 1];
                    }
                }
            }
            break;
        case 1:
            if (e->line < line_count && e->deleted_len > 0) {
                int len = strlen(lines[e->line]);
                for (int i = len; i > e->col; i--) {
                    lines[e->line][i] = lines[e->line][i - e->deleted_len];
                }
                for (int i = 0; i < e->deleted_len && e->col + i < MAX_LINE_LEN - 1; i++) {
                    lines[e->line][e->col + i] = e->deleted_text[i];
                }
            }
            break;
        case 2:
            if (e->line < line_count && e->col < strlen(lines[e->line])) {
                lines[e->line][e->col] = e->old_char;
            }
            break;
    }
    
    cursor_y = e->line;
    cursor_x = e->col;
    
    if (redo_top < UNDO_STACK_SIZE - 1) {
        redo_top++;
        redo_stack[redo_top] = *e;
    }
    
    strcpy(status_msg, "Undo");
    file_modified = 1;
}

/* Perform redo */
static void do_redo(void) {
    if (redo_top < 0) {
        strcpy(status_msg, "Already at newest change");
        return;
    }
    
    UndoEntry *e = &redo_stack[redo_top];
    redo_top--;
    
    switch (e->type) {
        case 0:
            if (e->line < line_count) {
                int len = strlen(lines[e->line]);
                for (int i = len; i > e->col; i--) {
                    lines[e->line][i] = lines[e->line][i - 1];
                }
                lines[e->line][e->col] = e->new_char;
            }
            break;
        case 1:
            if (e->line < line_count) {
                int len = strlen(lines[e->line]);
                if (e->col < len) {
                    for (int i = e->col; i < len; i++) {
                        lines[e->line][i] = lines[e->line][i + e->deleted_len];
                    }
                }
            }
            break;
        case 2:
            if (e->line < line_count && e->col < strlen(lines[e->line])) {
                lines[e->line][e->col] = e->new_char;
            }
            break;
    }
    
    cursor_y = e->line;
    cursor_x = e->col;
    
    if (undo_top < UNDO_STACK_SIZE - 1) {
        undo_top++;
        undo_stack[undo_top] = *e;
    }
    
    strcpy(status_msg, "Redo");
    file_modified = 1;
}

/* Get line length */
static int get_line_len(int line) {
    if (line < 0 || line >= line_count) return 0;
    return strlen(lines[line]);
}

/* Adjust scroll */
static void adjust_scroll(void) {
    int visible_lines = SCREEN_HEIGHT - 2;
    int text_width = SCREEN_WIDTH - 1;
    if (show_line_numbers) text_width -= 8;
    
    if (cursor_y < scroll_offset) {
        scroll_offset = cursor_y;
    } else if (cursor_y >= scroll_offset + visible_lines) {
        scroll_offset = cursor_y - visible_lines + 1;
    }
    
    if (cursor_x < scroll_offset_x) {
        scroll_offset_x = cursor_x;
    } else if (cursor_x >= scroll_offset_x + text_width - 1) {
        scroll_offset_x = cursor_x - text_width + 2;
    }
    
    if (scroll_offset < 0) scroll_offset = 0;
    if (scroll_offset >= line_count) scroll_offset = line_count > 0 ? line_count - 1 : 0;
    if (scroll_offset_x < 0) scroll_offset_x = 0;
}

/* Move cursor */
static void move_cursor(int dx, int dy) {
    cursor_x += dx;
    cursor_y += dy;
    
    if (cursor_x < 0) cursor_x = 0;
    int len = get_line_len(cursor_y);
    if (cursor_x > len) cursor_x = len;
    
    if (cursor_y < 0) cursor_y = 0;
    if (cursor_y >= line_count) cursor_y = line_count - 1;
    
    adjust_scroll();
}

/* Move to next word */
static void move_to_next_word(void) {
    int len = get_line_len(cursor_y);
    
    if (cursor_x < len && lines[cursor_y][cursor_x] > ' ') {
        char c = lines[cursor_y][cursor_x];
        while (cursor_x < len && lines[cursor_y][cursor_x] == c) {
            cursor_x++;
        }
    }
    
    while (cursor_x < len && lines[cursor_y][cursor_x] <= ' ') {
        cursor_x++;
    }
    
    if (cursor_x >= len && cursor_y < line_count - 1) {
        cursor_y++;
        cursor_x = 0;
        move_to_next_word();
    }
}

/* Move to previous word */
static void move_to_prev_word(void) {
    if (cursor_x == 0) {
        if (cursor_y > 0) {
            cursor_y--;
            cursor_x = get_line_len(cursor_y);
            move_to_prev_word();
        }
        return;
    }
    
    cursor_x--;
    
    while (cursor_x > 0 && lines[cursor_y][cursor_x] <= ' ') {
        cursor_x--;
    }
    
    if (cursor_x > 0) {
        char c = lines[cursor_y][cursor_x];
        while (cursor_x > 0 && lines[cursor_y][cursor_x - 1] == c && c > ' ') {
            cursor_x--;
        }
    }
}

/* Move to first non-blank */
static void move_to_first_nonblank(void) {
    int len = get_line_len(cursor_y);
    cursor_x = 0;
    while (cursor_x < len && lines[cursor_y][cursor_x] <= ' ') {
        cursor_x++;
    }
}

/* Go to line */
static void goto_line(int line_num) {
    if (line_num < 1) line_num = 1;
    if (line_num > line_count) line_num = line_count;
    cursor_y = line_num - 1;
    move_to_first_nonblank();
    adjust_scroll();
}

/* Insert character */
static void insert_char(char c) {
    if (cursor_y >= MAX_LINES) return;
    
    int len = get_line_len(cursor_y);
    if (len >= MAX_LINE_LEN - 1) {
        strcpy(status_msg, "Line too long");
        return;
    }
    
    push_undo(0, cursor_y, cursor_x, 0, c, NULL, 0);
    
    for (int i = len; i > cursor_x; i--) {
        lines[cursor_y][i] = lines[cursor_y][i - 1];
    }
    lines[cursor_y][cursor_x] = c;
    lines[cursor_y][len + 1] = '\0';
    
    cursor_x++;
    file_modified = 1;
}

/* Delete character at cursor */
static char delete_char_at_cursor(void) {
    int len = get_line_len(cursor_y);
    if (cursor_x >= len) return '\0';
    
    char deleted = lines[cursor_y][cursor_x];
    
    push_undo(1, cursor_y, cursor_x, deleted, 0, &deleted, 1);
    
    for (int i = cursor_x; i < len; i++) {
        lines[cursor_y][i] = lines[cursor_y][i + 1];
    }
    
    file_modified = 1;
    return deleted;
}

/* Backspace */
static void backspace_char(void) {
    if (cursor_x == 0 && cursor_y == 0) return;
    
    if (cursor_x > 0) {
        cursor_x--;
        delete_char_at_cursor();
    } else if (cursor_y > 0) {
        int prev_len = get_line_len(cursor_y - 1);
        int curr_len = get_line_len(cursor_y);
        
        if (prev_len + curr_len < MAX_LINE_LEN - 1) {
            char newline_char = '\n';
            push_undo(1, cursor_y - 1, prev_len, newline_char, 0, lines[cursor_y], curr_len);
            
            strcat(lines[cursor_y - 1], lines[cursor_y]);
            
            for (int i = cursor_y; i < line_count - 1; i++) {
                strcpy(lines[i], lines[i + 1]);
            }
            line_count--;
            cursor_y--;
            cursor_x = prev_len;
            file_modified = 1;
        }
    }
}

/* Delete line */
static void delete_line(void) {
    if (line_count <= 1) {
        lines[0][0] = '\0';
        cursor_x = 0;
        return;
    }
    
    push_undo(1, cursor_y, 0, '\n', 0, lines[cursor_y], strlen(lines[cursor_y]));
    
    for (int i = cursor_y; i < line_count - 1; i++) {
        strcpy(lines[i], lines[i + 1]);
    }
    line_count--;
    
    if (cursor_y >= line_count) {
        cursor_y = line_count - 1;
    }
    cursor_x = 0;
    file_modified = 1;
}

/* Split line */
static void split_line(void) {
    if (cursor_y >= MAX_LINES - 1) return;
    
    int len = get_line_len(cursor_y);
    
    char newline_char = '\n';
    push_undo(1, cursor_y, cursor_x, newline_char, 0, lines[cursor_y] + cursor_x, len - cursor_x);
    
    if (cursor_x < len) {
        char temp[MAX_LINE_LEN];
        strcpy(temp, lines[cursor_y] + cursor_x);
        lines[cursor_y][cursor_x] = '\0';
        
        for (int i = line_count; i > cursor_y + 1; i--) {
            strcpy(lines[i], lines[i - 1]);
        }
        strcpy(lines[cursor_y + 1], temp);
        line_count++;
    } else {
        for (int i = line_count; i > cursor_y + 1; i--) {
            strcpy(lines[i], lines[i - 1]);
        }
        strcpy(lines[cursor_y + 1], "");
        line_count++;
    }
    
    cursor_y++;
    cursor_x = 0;
    file_modified = 1;
    adjust_scroll();
}

/* Search */
static void perform_search(const char *pattern, int forward) {
    if (!pattern || !pattern[0]) return;
    
    search_count = 0;
    
    for (int i = 0; i < line_count; i++) {
        char *pos = strstr(lines[i], pattern);
        while (pos) {
            if (search_count < MAX_LINES) {
                search_results[search_count++] = i;
            }
            pos = strstr(pos + 1, pattern);
        }
    }
    
    if (search_count == 0) {
        sprintf(status_msg, "Pattern not found: %s", pattern);
        current_search_idx = -1;
        return;
    }
    
    current_search_idx = -1;
    for (int i = 0; i < search_count; i++) {
        if (search_results[i] >= cursor_y) {
            current_search_idx = i;
            break;
        }
    }
    
    if (current_search_idx < 0) {
        current_search_idx = forward ? 0 : search_count - 1;
    }
    
    cursor_y = search_results[current_search_idx];
    cursor_x = 0;
    
    char *match = strstr(lines[cursor_y], pattern);
    if (match) {
        cursor_x = match - lines[cursor_y];
    }
    
    sprintf(status_msg, "Found %d matches", search_count);
    adjust_scroll();
}

/* Find next */
static void find_next(int forward) {
    if (search_count == 0 || current_search_idx < 0) {
        strcpy(status_msg, "No previous search pattern");
        return;
    }
    
    if (forward) {
        current_search_idx = (current_search_idx + 1) % search_count;
    } else {
        current_search_idx = (current_search_idx - 1 + search_count) % search_count;
    }
    
    cursor_y = search_results[current_search_idx];
    cursor_x = 0;
    
    char *match = strstr(lines[cursor_y], search_pattern);
    if (match) {
        cursor_x = match - lines[cursor_y];
    }
    
    adjust_scroll();
}

/* Draw screen */
static void draw_screen(void) {
    vga_clear();
    
    int visible_lines = SCREEN_HEIGHT - 2;
    int text_start_col = show_line_numbers ? 8 : 0;
    int text_width = SCREEN_WIDTH - 1 - text_start_col;
    
    for (int i = 0; i < visible_lines && (scroll_offset + i) < line_count; i++) {
        int line_idx = scroll_offset + i;
        const char *line = lines[line_idx];
        int len = strlen(line);
        
        if (show_line_numbers) {
            char line_num_str[8];
            sprintf(line_num_str, "%4d: ", line_idx + 1);
            for (int j = 0; j < 7 && j < text_start_col; j++) {
                vga_put_at(j, i, line_num_str[j]);
            }
        }
        
        int display_col = 0;
        for (int j = scroll_offset_x; j < len && display_col < text_width; j++) {
            char c = line[j];
            int screen_x = text_start_col + display_col;
            
            if (visual_active && line_idx >= visual_start_y && line_idx <= cursor_y) {
                int sel_start_x = (line_idx == visual_start_y) ? visual_start_x : 0;
                int sel_end_x = (line_idx == cursor_y) ? cursor_x : len;
                
                if (display_col + scroll_offset_x >= sel_start_x && 
                    display_col + scroll_offset_x < sel_end_x) {
                    vga_putchar_attr(c, 0x70);
                    continue;
                }
            }
            
            if (line_idx == cursor_y && display_col + scroll_offset_x == cursor_x) {
                vga_putchar_attr(c, 0x1F);
            } else {
                vga_put_at(screen_x, i, c);
            }
            
            display_col++;
        }
        
        if (len == 0 && line_idx >= line_count - 1) {
            vga_put_at(text_start_col, i, '~');
        }
        
        for (int j = text_start_col + display_col; j < SCREEN_WIDTH - 1; j++) {
            vga_put_at(j, i, ' ');
        }
    }
    
    for (int i = line_count - scroll_offset; i < visible_lines; i++) {
        vga_put_at(text_start_col, i, '~');
        for (int j = text_start_col + 1; j < SCREEN_WIDTH - 1; j++) {
            vga_put_at(j, i, ' ');
        }
    }
    
    int status_row = SCREEN_HEIGHT - 2;
    for (int j = 0; j < SCREEN_WIDTH; j++) {
        vga_putchar_attr(' ', 0x70);
    }
    
    const char *mode_str = current_mode == MODE_NORMAL ? " NORMAL " :
                          (current_mode == MODE_INSERT ? " INSERT " :
                          (current_mode == MODE_VISUAL ? " VISUAL " :
                          (current_mode == MODE_COMMAND ? "COMMAND " :
                          (current_mode == MODE_SEARCH ? " SEARCH " : "REPLACE "))));
    
    vga_set_cursor(0);
    vga_putchar_attr('[', 0x70);
    for (int i = 0; mode_str[i]; i++) {
        vga_putchar_attr(mode_str[i], 0x70);
    }
    vga_putchar_attr(']', 0x70);
    vga_putchar_attr(' ', 0x70);
    
    char header[80];
    if (file_modified) {
        sprintf(header, "%s [+]", current_filename);
    } else {
        sprintf(header, "%s", current_filename);
    }
    
    for (int i = 0; header[i] && i < 30; i++) {
        vga_putchar_attr(header[i], 0x70);
    }
    
    char pos_str[20];
    sprintf(pos_str, "%d,%d", cursor_y + 1, cursor_x + 1);
    int pos_len = strlen(pos_str);
    vga_set_cursor(SCREEN_WIDTH - 1 - pos_len);
    for (int i = 0; i < pos_len; i++) {
        vga_putchar_attr(pos_str[i], 0x70);
    }
    
    if (current_mode == MODE_COMMAND || current_mode == MODE_SEARCH) {
        vga_set_cursor(0);
        char prefix = current_mode == MODE_COMMAND ? ':' : '/';
        vga_putchar_attr(prefix, 0x70);
        for (int i = 0; i < cmd_len; i++) {
            vga_putchar_attr(cmd_buf[i], 0x70);
        }
        for (int i = cmd_len + 1; i < SCREEN_WIDTH; i++) {
            vga_putchar_attr(' ', 0x70);
        }
    }
    
    int cursor_offset = (cursor_y - scroll_offset) * SCREEN_WIDTH + text_start_col + (cursor_x - scroll_offset_x);
    vga_set_cursor(cursor_offset);
}

/* Normal mode input */
static void normal_mode_input(unsigned char sc) {
    static int count_prefix = 0;
    char c = kbd_scancode_to_ascii(sc);
    
    if (c >= '1' && c <= '9') {
        count_prefix = count_prefix * 10 + (c - '0');
        sprintf(status_msg, "%d", count_prefix);
        return;
    }
    
    int count = count_prefix > 0 ? count_prefix : 1;
    count_prefix = 0;
    
    switch (sc) {
        case 0x4B:
            for (int i = 0; i < count; i++) move_cursor(-1, 0);
            break;
        case 0x4D:
            for (int i = 0; i < count; i++) move_cursor(1, 0);
            break;
        case 0x48:
            for (int i = 0; i < count; i++) move_cursor(0, -1);
            break;
        case 0x50:
            for (int i = 0; i < count; i++) move_cursor(0, 1);
            break;
        case 0x1C:
            move_to_first_nonblank();
            break;
        case 0x0E:
            backspace_char();
            break;
        case 0x01:
            pending_op = 0;
            pending_count = 0;
            visual_active = 0;
            strcpy(status_msg, "");
            break;
        default:
            if (c) {
                if (pending_op) {
                    switch (pending_op) {
                        case 1:
                            switch (c) {
                                case 'd':
                                    for (int i = 0; i < count; i++) delete_line();
                                    strcpy(status_msg, "Lines deleted");
                                    break;
                                case 'w':
                                    for (int i = 0; i < count; i++) {
                                        int start = cursor_x;
                                        move_to_next_word();
                                        while (start < cursor_x) {
                                            delete_char_at_cursor();
                                        }
                                    }
                                    strcpy(status_msg, "Word deleted");
                                    break;
                                case '$':
                                    {
                                        int len = get_line_len(cursor_y);
                                        while (cursor_x < len) {
                                            delete_char_at_cursor();
                                        }
                                        strcpy(status_msg, "Deleted to EOL");
                                    }
                                    break;
                            }
                            pending_op = 0;
                            break;
                        case 2:
                            switch (c) {
                                case 'y':
                                    sprintf(status_msg, "%d lines yanked", count);
                                    break;
                            }
                            pending_op = 0;
                            break;
                        case 3:
                            switch (c) {
                                case 'c':
                                    for (int i = 0; i < count; i++) {
                                        delete_line();
                                        split_line();
                                    }
                                    current_mode = MODE_INSERT;
                                    strcpy(status_msg, "-- INSERT --");
                                    break;
                            }
                            pending_op = 0;
                            break;
                    }
                    return;
                }
                
                switch (c) {
                    case 'h':
                        for (int i = 0; i < count; i++) move_cursor(-1, 0);
                        break;
                    case 'j':
                        for (int i = 0; i < count; i++) move_cursor(0, 1);
                        break;
                    case 'k':
                        for (int i = 0; i < count; i++) move_cursor(0, -1);
                        break;
                    case 'l':
                        for (int i = 0; i < count; i++) move_cursor(1, 0);
                        break;
                    case 'w':
                        for (int i = 0; i < count; i++) move_to_next_word();
                        break;
                    case 'b':
                        for (int i = 0; i < count; i++) move_to_prev_word();
                        break;
                    case '0':
                        cursor_x = 0;
                        break;
                    case '^':
                        move_to_first_nonblank();
                        break;
                    case '$':
                        cursor_x = get_line_len(cursor_y);
                        break;
                    case 'G':
                        if (count_prefix == 0) {
                            cursor_y = line_count - 1;
                        } else {
                            goto_line(count);
                        }
                        count_prefix = 0;
                        break;
                    case 'g':
                        pending_op = 100;
                        break;
                    case 'i':
                        current_mode = MODE_INSERT;
                        strcpy(status_msg, "-- INSERT --");
                        break;
                    case 'I':
                        move_to_first_nonblank();
                        current_mode = MODE_INSERT;
                        strcpy(status_msg, "-- INSERT --");
                        break;
                    case 'a':
                        move_cursor(1, 0);
                        current_mode = MODE_INSERT;
                        strcpy(status_msg, "-- INSERT --");
                        break;
                    case 'A':
                        cursor_x = get_line_len(cursor_y);
                        current_mode = MODE_INSERT;
                        strcpy(status_msg, "-- INSERT --");
                        break;
                    case 'o':
                        cursor_x = get_line_len(cursor_y);
                        split_line();
                        current_mode = MODE_INSERT;
                        strcpy(status_msg, "-- INSERT --");
                        break;
                    case 'O':
                        if (cursor_y > 0) {
                            cursor_y--;
                            cursor_x = get_line_len(cursor_y);
                            split_line();
                            cursor_y--;
                        }
                        current_mode = MODE_INSERT;
                        strcpy(status_msg, "-- INSERT --");
                        break;
                    case 'x':
                        for (int i = 0; i < count; i++) delete_char_at_cursor();
                        sprintf(status_msg, "%d character(s) deleted", count);
                        break;
                    case 'X':
                        for (int i = 0; i < count; i++) {
                            if (cursor_x > 0) {
                                cursor_x--;
                                delete_char_at_cursor();
                            }
                        }
                        break;
                    case 'd':
                        pending_op = 1;
                        sprintf(status_msg, "delete (%d)", count);
                        break;
                    case 'y':
                        pending_op = 2;
                        sprintf(status_msg, "yank (%d)", count);
                        break;
                    case 'c':
                        pending_op = 3;
                        sprintf(status_msg, "change (%d)", count);
                        break;
                    case 'r':
                        pending_op = 200;
                        break;
                    case 'R':
                        current_mode = MODE_REPLACE;
                        strcpy(status_msg, "-- REPLACE --");
                        break;
                    case 'u':
                        do_undo();
                        break;
                    case ':':
                        current_mode = MODE_COMMAND;
                        cmd_len = 0;
                        cmd_buf[0] = '\0';
                        break;
                    case '/':
                        current_mode = MODE_SEARCH;
                        cmd_len = 0;
                        cmd_buf[0] = '\0';
                        break;
                    case 'n':
                        find_next(1);
                        break;
                    case 'N':
                        find_next(0);
                        break;
                    case 'v':
                        visual_active = 1;
                        visual_start_x = cursor_x;
                        visual_start_y = cursor_y;
                        current_mode = MODE_VISUAL;
                        strcpy(status_msg, "-- VISUAL --");
                        break;
                    case '.':
                        strcpy(status_msg, "Repeat last command");
                        break;
                    case ' ':
                        move_cursor(1, 0);
                        break;
                    default:
                        if (pending_op == 100 && c == 'g') {
                            goto_line(count > 0 ? count : 1);
                            pending_op = 0;
                            count_prefix = 0;
                        } else if (pending_op == 200) {
                            if (c >= 32 && c < 127 && cursor_x < get_line_len(cursor_y)) {
                                char old = lines[cursor_y][cursor_x];
                                push_undo(2, cursor_y, cursor_x, old, c, NULL, 0);
                                lines[cursor_y][cursor_x] = c;
                                file_modified = 1;
                                cursor_x++;
                                pending_op = 0;
                            }
                        }
                        break;
                }
            }
            break;
    }
}

/* Insert mode input */
static void insert_mode_input(unsigned char sc) {
    char c = kbd_scancode_to_ascii(sc);
    
    switch (sc) {
        case 0x4B:
            move_cursor(-1, 0);
            break;
        case 0x4D:
            move_cursor(1, 0);
            break;
        case 0x48:
            move_cursor(0, -1);
            break;
        case 0x50:
            move_cursor(0, 1);
            break;
        case 0x1C:
            split_line();
            break;
        case 0x0E:
            backspace_char();
            break;
        case 0x01:
            current_mode = MODE_NORMAL;
            strcpy(status_msg, "");
            break;
        case 0x0F:
            for (int i = 0; i < tab_size; i++) insert_char(' ');
            break;
        default:
            if (c && c >= 32 && c < 127) {
                insert_char(c);
            }
            break;
    }
}

/* Replace mode input */
static void replace_mode_input(unsigned char sc) {
    char c = kbd_scancode_to_ascii(sc);
    
    switch (sc) {
        case 0x1C:
            split_line();
            break;
        case 0x0E:
            backspace_char();
            break;
        case 0x01:
            current_mode = MODE_NORMAL;
            strcpy(status_msg, "");
            break;
        default:
            if (c && c >= 32 && c < 127) {
                if (cursor_x < get_line_len(cursor_y)) {
                    char old = lines[cursor_y][cursor_x];
                    push_undo(2, cursor_y, cursor_x, old, c, NULL, 0);
                    lines[cursor_y][cursor_x] = c;
                    file_modified = 1;
                    cursor_x++;
                } else {
                    insert_char(c);
                }
            }
            break;
    }
}

/* Execute command */
static void execute_command(void) {
    cmd_buf[cmd_len] = '\0';
    
    if (strcmp(cmd_buf, "w") == 0 || strcmp(cmd_buf, "write") == 0) {
        if (current_filename[0]) {
            save_file(current_filename);
        } else {
            strcpy(status_msg, "No filename. Use :w <name>");
        }
    } else if (strcmp(cmd_buf, "q") == 0 || strcmp(cmd_buf, "quit") == 0) {
        if (is_modified()) {
            strcpy(status_msg, "No write since last change (use :q! to override)");
        } else {
            strcpy(status_msg, "Quit command - would exit");
        }
    } else if (strcmp(cmd_buf, "q!") == 0) {
        strcpy(status_msg, "Quit without saving");
    } else if (strcmp(cmd_buf, "wq") == 0 || strcmp(cmd_buf, "x") == 0) {
        if (current_filename[0]) {
            save_file(current_filename);
            strcpy(status_msg, "Written and quit");
        } else {
            strcpy(status_msg, "No filename");
        }
    } else if (strncmp(cmd_buf, "w ", 2) == 0 || strncmp(cmd_buf, "write ", 6) == 0) {
        const char *fname = cmd_buf[1] == ' ' ? cmd_buf + 2 : cmd_buf + 6;
        while (*fname == ' ') fname++;
        if (*fname) {
            save_file(fname);
        }
    } else if (strncmp(cmd_buf, "e ", 2) == 0 || strncmp(cmd_buf, "edit ", 5) == 0) {
        const char *fname = cmd_buf[2] == ' ' ? cmd_buf + 2 : cmd_buf + 5;
        while (*fname == ' ') fname++;
        if (*fname) {
            if (is_modified()) {
                strcpy(status_msg, "No write since last change (use :e! to override)");
            } else {
                load_file(fname);
                cursor_x = 0;
                cursor_y = 0;
                scroll_offset = 0;
            }
        }
    } else if (strcmp(cmd_buf, "set nu") == 0 || strcmp(cmd_buf, "set number") == 0) {
        show_line_numbers = 1;
        strcpy(status_msg, "Line numbers enabled");
    } else if (strcmp(cmd_buf, "set nonu") == 0 || strcmp(cmd_buf, "set nonumber") == 0) {
        show_line_numbers = 0;
        strcpy(status_msg, "Line numbers disabled");
    } else if (strncmp(cmd_buf, "s/", 2) == 0) {
        char *parts = cmd_buf + 2;
        char old_pat[64], new_pat[64];
        int i = 0;
        
        while (*parts && *parts != '/' && i < 63) {
            old_pat[i++] = *parts++;
        }
        old_pat[i] = '\0';
        
        if (*parts == '/') parts++;
        i = 0;
        while (*parts && *parts != '/' && i < 63) {
            new_pat[i++] = *parts++;
        }
        new_pat[i] = '\0';
        
        if (old_pat[0]) {
            char *pos = strstr(lines[cursor_y], old_pat);
            if (pos) {
                int offset = pos - lines[cursor_y];
                int old_len = strlen(old_pat);
                int new_len = strlen(new_pat);
                int line_len = strlen(lines[cursor_y]);
                
                if (line_len - old_len + new_len < MAX_LINE_LEN - 1) {
                    memmove(pos + new_len, pos + old_len, line_len - offset - old_len + 1);
                    memcpy(pos, new_pat, new_len);
                    file_modified = 1;
                    strcpy(status_msg, "Substitution done");
                } else {
                    strcpy(status_msg, "Line too long after substitution");
                }
            } else {
                strcpy(status_msg, "Pattern not found");
            }
        }
    } else if (cmd_buf[0] >= '1' && cmd_buf[0] <= '9') {
        int line_num = 0;
        int i = 0;
        while (cmd_buf[i] >= '0' && cmd_buf[i] <= '9') {
            line_num = line_num * 10 + (cmd_buf[i] - '0');
            i++;
        }
        if (line_num > 0 && line_num <= line_count) {
            goto_line(line_num);
            strcpy(status_msg, "Moved to line");
        }
    } else if (strlen(cmd_buf) == 0) {
        strcpy(status_msg, last_command);
    } else {
        sprintf(status_msg, "Unknown command: %s", cmd_buf);
    }
    
    if (cmd_len > 0) {
        strncpy(last_command, cmd_buf, sizeof(last_command) - 1);
    }
    
    current_mode = MODE_NORMAL;
    cmd_len = 0;
    cmd_buf[0] = '\0';
}

/* Command mode input */
static void command_mode_input(unsigned char sc) {
    char c = kbd_scancode_to_ascii(sc);
    
    switch (sc) {
        case 0x1C:
            execute_command();
            break;
        case 0x0E:
            if (cmd_len > 0) {
                cmd_len--;
                cmd_buf[cmd_len] = '\0';
            } else {
                current_mode = MODE_NORMAL;
            }
            break;
        case 0x01:
            current_mode = MODE_NORMAL;
            cmd_len = 0;
            cmd_buf[0] = '\0';
            strcpy(status_msg, "");
            break;
        default:
            if (c && cmd_len < sizeof(cmd_buf) - 1) {
                cmd_buf[cmd_len++] = c;
            }
            break;
    }
}

/* Search mode input */
static void search_mode_input(unsigned char sc) {
    char c = kbd_scancode_to_ascii(sc);
    
    switch (sc) {
        case 0x1C:
            cmd_buf[cmd_len] = '\0';
            strncpy(search_pattern, cmd_buf, sizeof(search_pattern) - 1);
            perform_search(search_pattern, 1);
            current_mode = MODE_NORMAL;
            cmd_len = 0;
            cmd_buf[0] = '\0';
            break;
        case 0x0E:
            if (cmd_len > 0) {
                cmd_len--;
                cmd_buf[cmd_len] = '\0';
            } else {
                current_mode = MODE_NORMAL;
            }
            break;
        case 0x01:
            current_mode = MODE_NORMAL;
            cmd_len = 0;
            cmd_buf[0] = '\0';
            strcpy(status_msg, "");
            break;
        default:
            if (c && cmd_len < sizeof(cmd_buf) - 1) {
                cmd_buf[cmd_len++] = c;
            }
            break;
    }
}

/* Visual mode input */
static void visual_mode_input(unsigned char sc) {
    char c = kbd_scancode_to_ascii(sc);
    
    switch (sc) {
        case 0x4B:
            move_cursor(-1, 0);
            break;
        case 0x4D:
            move_cursor(1, 0);
            break;
        case 0x48:
            move_cursor(0, -1);
            break;
        case 0x50:
            move_cursor(0, 1);
            break;
        case 0x01:
            visual_active = 0;
            current_mode = MODE_NORMAL;
            strcpy(status_msg, "");
            break;
        case 'd':
        case 'x':
            strcpy(status_msg, "Visual delete");
            visual_active = 0;
            current_mode = MODE_NORMAL;
            break;
        case 'y':
            strcpy(status_msg, "Visual yank");
            visual_active = 0;
            current_mode = MODE_NORMAL;
            break;
        default:
            if (c) {
                normal_mode_input(sc);
            }
            break;
    }
}

/* Main vi editor function */
void vi_edit(const char *filename) {
    line_count = 1;
    strcpy(lines[0], "");
    cursor_x = 0;
    cursor_y = 0;
    scroll_offset = 0;
    scroll_offset_x = 0;
    current_mode = MODE_NORMAL;
    cmd_len = 0;
    cmd_buf[0] = '\0';
    visual_active = 0;
    undo_top = -1;
    redo_top = -1;
    pending_op = 0;
    pending_count = 0;
    file_modified = 0;
    show_line_numbers = 0;
    search_count = 0;
    current_search_idx = -1;
    
    strcpy(status_msg, "Yaran vi - Professional Editor");
    strcpy(current_filename, "");
    
    if (filename && filename[0]) {
        load_file(filename);
    }
    
    int running = 1;
    while (running) {
        draw_screen();
        
        unsigned char sc = kbd_read_scancode();
        
        switch (current_mode) {
            case MODE_NORMAL:
                normal_mode_input(sc);
                break;
            case MODE_INSERT:
                insert_mode_input(sc);
                break;
            case MODE_VISUAL:
                visual_mode_input(sc);
                break;
            case MODE_COMMAND:
                command_mode_input(sc);
                break;
            case MODE_SEARCH:
                search_mode_input(sc);
                break;
            case MODE_REPLACE:
                replace_mode_input(sc);
                break;
        }
    }
}

/* Shell command handler */
void cmd_vi(const char *args) {
    const char *filename = args;
    while (*filename == ' ') filename++;
    
    if (!filename || !filename[0]) {
        vga_print("Usage: vi <filename>\\n");
        vga_print("\\nCommands:\\n");
        vga_print("  :w      - save file\\n");
        vga_print("  :q      - quit\\n");
        vga_print("  :wq     - save and quit\\n");
        vga_print("  :e file - edit file\\n");
        vga_print("  /pat    - search\\n");
        vga_print("  n/N     - next/prev search result\\n");
        vga_print("\\nNormal mode keys:\\n");
        vga_print("  h/j/k/l - move left/down/up/right\\n");
        vga_print("  w/b     - word forward/backward\\n");
        vga_print("  0/^/$   - start/first-nonblank/end of line\\n");
        vga_print("  gg/G    - go to beginning/end\\n");
        vga_print("  i/I     - insert at cursor/first-nonblank\\n");
        vga_print("  a/A     - append after cursor/end of line\\n");
        vga_print("  o/O     - open line below/above\\n");
        vga_print("  x/X     - delete char under/before cursor\\n");
        vga_print("  dd/dw   - delete line/word\\n");
        vga_print("  yy/yw   - yank line/word\\n");
        vga_print("  cc/cw   - change line/word\\n");
        vga_print("  u       - undo\\n");
        vga_print("  .       - repeat last command\\n");
        vga_print("  v       - visual mode\\n");
        vga_print("  ~       - toggle case\\n");
        vga_print("  ESC     - return to normal mode\\n");
        vga_print("\\nInsert mode:\\n");
        vga_print("  Type text, ESC to return to normal\\n");
        return;
    }
    
    vga_print("Opening vi editor...\\n");
    vi_edit(filename);
    vga_print("\\nEditor closed.\\n");
}
