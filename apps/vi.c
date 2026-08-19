/*
 * Tiny vi clone for Yaran OS
 * A minimal modal text editor inspired by vi
 */

#include "kernel/drivers/vga.h"
#include "kernel/drivers/keyboard.h"
#include "kernel/vfs/vfs.h"
#include "lib/lib.h"

#define MAX_LINES 100
#define MAX_LINE_LEN 256
#define SCREEN_HEIGHT 25
#define SCREEN_WIDTH 80

/* Editor modes */
#define MODE_NORMAL  0
#define MODE_INSERT  1
#define MODE_COMMAND 2

/* File buffer */
static char lines[MAX_LINES][MAX_LINE_LEN];
static int line_count = 0;
static int cursor_x = 0;
static int cursor_y = 0;
static int scroll_offset = 0;
static int current_mode = MODE_NORMAL;

/* Command buffer */
static char cmd_buf[64];
static int cmd_len = 0;

/* Status message */
static char status_msg[80] = "";

/* Original file content for comparison */
static char original_content[1024] = "";

/* Load file into buffer */
static int load_file(const char *filename) {
    VFile *f = vfs_find(filename);
    if (!f) {
        strcpy(status_msg, "New file");
        return 0;
    }
    
    /* Copy original content */
    if (f->data && f->data[0]) {
        strncpy(original_content, f->data, sizeof(original_content) - 1);
    }
    
    /* Parse content into lines */
    line_count = 0;
    const char *p = f->data;
    int pos = 0;
    
    while (*p && line_count < MAX_LINES) {
        if (*p == '\n' || pos >= MAX_LINE_LEN - 1) {
            lines[line_count][pos] = '\0';
            line_count++;
            pos = 0;
        } else {
            lines[line_count][pos++] = *p;
        }
        p++;
    }
    
    /* Last line without newline */
    if (pos > 0 && line_count < MAX_LINES) {
        lines[line_count][pos] = '\0';
        line_count++;
    }
    
    if (line_count == 0) {
        strcpy(lines[0], "");
        line_count = 1;
    }
    
    strcpy(status_msg, "File loaded");
    return 1;
}

/* Save buffer to file */
static int save_file(const char *filename) {
    VFile *f = vfs_find(filename);
    if (!f) {
        f = vfs_create(filename);
        if (!f) {
            strcpy(status_msg, "Cannot create file");
            return 0;
        }
    }
    
    /* Build content from lines */
    char buffer[2048];
    int pos = 0;
    
    for (int i = 0; i < line_count && pos < sizeof(buffer) - 2; i++) {
        int len = strlen(lines[i]);
        if (pos + len + 1 >= sizeof(buffer)) break;
        
        for (int j = 0; j < len; j++) {
            buffer[pos++] = lines[i][j];
        }
        buffer[pos++] = '\n';
    }
    
    if (pos > 0) buffer[pos - 1] = '\0';  /* Remove last newline */
    else buffer[0] = '\0';
    
    vfs_write(f, buffer, strlen(buffer));
    strcpy(original_content, buffer);
    strcpy(status_msg, "File saved");
    return 1;
}

/* Draw the editor screen */
static void draw_screen(void) {
    vga_clear();
    
    /* Draw visible lines */
    int visible_lines = SCREEN_HEIGHT - 2;  /* Reserve space for status bar */
    int start_line = scroll_offset;
    
    for (int i = 0; i < visible_lines && (start_line + i) < line_count; i++) {
        int line_idx = start_line + i;
        const char *line = lines[line_idx];
        int len = strlen(line);
        
        /* Apply horizontal scroll if needed */
        int start_col = 0;
        if (cursor_x >= SCREEN_WIDTH - 1) {
            start_col = cursor_x - (SCREEN_WIDTH - 2);
        }
        
        int display_col = 0;
        for (int j = start_col; j < len && display_col < SCREEN_WIDTH - 1; j++) {
            vga_put_at(display_col, i, lines[line_idx][j]);
            display_col++;
        }
        
        /* Clear rest of line */
        for (int j = display_col; j < SCREEN_WIDTH - 1; j++) {
            vga_put_at(j, i, ' ');
        }
    }
    
    /* Clear unused lines */
    for (int i = line_count - scroll_offset; i < visible_lines; i++) {
        for (int j = 0; j < SCREEN_WIDTH - 1; j++) {
            vga_put_at(j, i, ' ');
        }
    }
    
    /* Draw status bar */
    int status_row = SCREEN_HEIGHT - 2;
    for (int j = 0; j < SCREEN_WIDTH; j++) {
        vga_putchar_attr(' ', 0x70);  /* White on black */
    }
    
    /* Mode indicator */
    const char *mode_str = current_mode == MODE_NORMAL ? "NORMAL" :
                          (current_mode == MODE_INSERT ? "INSERT" : "COMMAND");
    
    vga_set_cursor(0);
    vga_putchar_attr('[', 0x70);
    for (int i = 0; mode_str[i]; i++) {
        vga_putchar_attr(mode_str[i], 0x70);
    }
    vga_putchar_attr(']', 0x70);
    vga_putchar_attr(' ', 0x70);
    
    /* Filename or status */
    for (int i = 0; status_msg[i] && i < 40; i++) {
        vga_putchar_attr(status_msg[i], 0x70);
    }
    
    /* Position indicator */
    char pos_str[20];
    itoa(cursor_y + 1, pos_str);
    int pos_len = strlen(pos_str);
    for (int i = 0; i < pos_len; i++) {
        status_msg[i] = pos_str[i];
    }
    status_msg[pos_len] = ':';
    pos_len++;
    
    char col_str[20];
    itoa(cursor_x + 1, col_str);
    int col_len = strlen(col_str);
    for (int i = 0; i < col_len; i++) {
        status_msg[pos_len + i] = col_str[i];
    }
    pos_len += col_len;
    status_msg[pos_len] = '\0';
    
    pos_len = strlen(status_msg);
    vga_set_cursor((SCREEN_WIDTH - 1 - pos_len));
    for (int i = 0; i < pos_len; i++) {
        vga_putchar_attr(pos_str[i], 0x70);
    }
    
    /* Draw command line if in command mode */
    if (current_mode == MODE_COMMAND) {
        vga_set_cursor(0);
        vga_putchar_attr(':', 0x70);
        for (int i = 0; i < cmd_len; i++) {
            vga_putchar_attr(cmd_buf[i], 0x70);
        }
    }
    
    /* Update hardware cursor */
    int cursor_offset = (cursor_y - scroll_offset) * SCREEN_WIDTH + cursor_x;
    vga_set_cursor(cursor_offset);
}

/* Adjust scroll to keep cursor visible */
static void adjust_scroll(void) {
    int visible_lines = SCREEN_HEIGHT - 2;
    
    if (cursor_y < scroll_offset) {
        scroll_offset = cursor_y;
    } else if (cursor_y >= scroll_offset + visible_lines) {
        scroll_offset = cursor_y - visible_lines + 1;
    }
    
    /* Bounds check */
    if (scroll_offset < 0) scroll_offset = 0;
    if (scroll_offset >= line_count) scroll_offset = line_count - 1;
    if (scroll_offset < 0) scroll_offset = 0;
}

/* Move cursor with bounds checking */
static void move_cursor(int dx, int dy) {
    cursor_x += dx;
    cursor_y += dy;
    
    /* Horizontal bounds */
    if (cursor_x < 0) cursor_x = 0;
    int current_line_len = strlen(lines[cursor_y]);
    if (cursor_x > current_line_len) cursor_x = current_line_len;
    
    /* Vertical bounds */
    if (cursor_y < 0) cursor_y = 0;
    if (cursor_y >= line_count) cursor_y = line_count - 1;
    
    adjust_scroll();
}

/* Insert character at cursor */
static void insert_char(char c) {
    if (cursor_y >= MAX_LINES) return;
    
    int len = strlen(lines[cursor_y]);
    if (len >= MAX_LINE_LEN - 1) return;
    
    /* Shift characters right */
    for (int i = len; i > cursor_x; i--) {
        lines[cursor_y][i] = lines[cursor_y][i - 1];
    }
    lines[cursor_y][cursor_x] = c;
    lines[cursor_y][len + 1] = '\0';
    
    cursor_x++;
}

/* Delete character at cursor */
static void delete_char(void) {
    int len = strlen(lines[cursor_y]);
    if (cursor_x >= len) return;
    
    /* Shift characters left */
    for (int i = cursor_x; i < len; i++) {
        lines[cursor_y][i] = lines[cursor_y][i + 1];
    }
}

/* Delete character before cursor (backspace) */
static void backspace_char(void) {
    if (cursor_x == 0 && cursor_y == 0) return;
    
    if (cursor_x > 0) {
        cursor_x--;
        delete_char();
    } else if (cursor_y > 0) {
        /* Join with previous line */
        int prev_len = strlen(lines[cursor_y - 1]);
        int curr_len = strlen(lines[cursor_y]);
        
        if (prev_len + curr_len < MAX_LINE_LEN) {
            strcat(lines[cursor_y - 1], lines[cursor_y]);
            
            /* Shift lines up */
            for (int i = cursor_y; i < line_count - 1; i++) {
                strcpy(lines[i], lines[i + 1]);
            }
            line_count--;
            cursor_y--;
            cursor_x = prev_len;
        }
    }
}

/* Handle normal mode input */
static void normal_mode_input(unsigned char sc) {
    char c = kbd_scancode_to_ascii(sc);
    
    switch (sc) {
        case 0x4B: /* Left arrow */
            move_cursor(-1, 0);
            break;
        case 0x4D: /* Right arrow */
            move_cursor(1, 0);
            break;
        case 0x48: /* Up arrow */
            move_cursor(0, -1);
            break;
        case 0x50: /* Down arrow */
            move_cursor(0, 1);
            break;
        case 0x1C: /* Enter */
            /* Split line */
            if (cursor_y < MAX_LINES - 1) {
                int len = strlen(lines[cursor_y]);
                if (cursor_x < len) {
                    /* Move second part to new line */
                    char temp[MAX_LINE_LEN];
                    strcpy(temp, lines[cursor_y] + cursor_x);
                    lines[cursor_y][cursor_x] = '\0';
                    
                    /* Shift lines down */
                    for (int i = line_count; i > cursor_y + 1; i--) {
                        strcpy(lines[i], lines[i - 1]);
                    }
                    strcpy(lines[cursor_y + 1], temp);
                    line_count++;
                    
                    cursor_y++;
                    cursor_x = 0;
                } else {
                    /* Empty new line */
                    for (int i = line_count; i > cursor_y + 1; i--) {
                        strcpy(lines[i], lines[i - 1]);
                    }
                    strcpy(lines[cursor_y + 1], "");
                    line_count++;
                    cursor_y++;
                    cursor_x = 0;
                }
                adjust_scroll();
            }
            break;
        case 0x0E: /* Backspace */
            backspace_char();
            break;
        case 0x2E: /* '.' - repeat last command (simplified: just show status) */
            strcpy(status_msg, "Repeat not implemented");
            break;
        case 0x30: /* 'a' - append after cursor */
            move_cursor(1, 0);
            current_mode = MODE_INSERT;
            strcpy(status_msg, "-- INSERT --");
            break;
        case 0x22: /* 'i' - insert before cursor */
            current_mode = MODE_INSERT;
            strcpy(status_msg, "-- INSERT --");
            break;
        case 0x20: /* 'o' - open new line below */
            if (line_count < MAX_LINES) {
                /* Shift lines down */
                for (int i = line_count; i > cursor_y + 1; i--) {
                    strcpy(lines[i], lines[i - 1]);
                }
                strcpy(lines[cursor_y + 1], "");
                line_count++;
                cursor_y++;
                cursor_x = 0;
                current_mode = MODE_INSERT;
                strcpy(status_msg, "-- INSERT --");
                adjust_scroll();
            }
            break;
        case 0x18: /* 'x' - delete character under cursor */
            delete_char();
            strcpy(status_msg, "Character deleted");
            break;
        case 0x2F: /* ':' - enter command mode */
            current_mode = MODE_COMMAND;
            cmd_len = 0;
            cmd_buf[0] = '\0';
            break;
        case 0x01: /* Esc - ensure normal mode */
            strcpy(status_msg, "");
            break;
        default:
            if (c) {
                /* Single character commands could go here */
                int len = strlen(status_msg);
                status_msg[len] = 'U';
                status_msg[len+1] = 'n';
                status_msg[len+2] = 'k';
                status_msg[len+3] = ':';
                status_msg[len+4] = c;
                status_msg[len+5] = '\0';
            }
            break;
    }
}

/* Handle insert mode input */
static void insert_mode_input(unsigned char sc) {
    char c = kbd_scancode_to_ascii(sc);
    
    switch (sc) {
        case 0x4B: /* Left */
            move_cursor(-1, 0);
            break;
        case 0x4D: /* Right */
            move_cursor(1, 0);
            break;
        case 0x48: /* Up */
            move_cursor(0, -1);
            break;
        case 0x50: /* Down */
            move_cursor(0, 1);
            break;
        case 0x1C: /* Enter */
            if (cursor_y < MAX_LINES - 1) {
                /* Split line */
                int len = strlen(lines[cursor_y]);
                char temp[MAX_LINE_LEN];
                strcpy(temp, lines[cursor_y] + cursor_x);
                lines[cursor_y][cursor_x] = '\0';
                
                for (int i = line_count; i > cursor_y + 1; i--) {
                    strcpy(lines[i], lines[i - 1]);
                }
                strcpy(lines[cursor_y + 1], temp);
                line_count++;
                cursor_y++;
                cursor_x = 0;
                adjust_scroll();
            }
            break;
        case 0x0E: /* Backspace */
            backspace_char();
            break;
        case 0x01: /* Esc - return to normal mode */
            current_mode = MODE_NORMAL;
            strcpy(status_msg, "");
            break;
        default:
            if (c && c >= 32 && c < 127) {
                insert_char(c);
            }
            break;
    }
}

/* Execute command */
static void execute_command(void) {
    cmd_buf[cmd_len] = '\0';
    
    if (strcmp(cmd_buf, "w") == 0 || strcmp(cmd_buf, "write") == 0) {
        /* Save command - need filename */
        strcpy(status_msg, "Use :w <filename> or :save");
    } else if (strcmp(cmd_buf, "q") == 0 || strcmp(cmd_buf, "quit") == 0) {
        /* Quit without saving */
        strcpy(status_msg, "Quit command - exit editor");
        /* In a real implementation, this would exit */
    } else if (strcmp(cmd_buf, "wq") == 0 || strcmp(cmd_buf, "x") == 0) {
        /* Write and quit */
        strcpy(status_msg, "Use :wq <filename>");
    } else if (strncmp(cmd_buf, "w ", 2) == 0 || strncmp(cmd_buf, "write ", 6) == 0) {
        /* Save with filename */
        const char *fname = cmd_buf[1] == ' ' ? cmd_buf + 2 : cmd_buf + 6;
        fname = skip_spaces(fname);
        if (*fname) {
            save_file(fname);
        }
    } else if (strncmp(cmd_buf, "e ", 2) == 0) {
        /* Edit file */
        const char *fname = cmd_buf + 2;
        fname = skip_spaces(fname);
        if (*fname) {
            load_file(fname);
            cursor_x = 0;
            cursor_y = 0;
            scroll_offset = 0;
        }
    } else if (strcmp(cmd_buf, "set nu") == 0 || strcmp(cmd_buf, "set number") == 0) {
        strcpy(status_msg, "Line numbers not supported");
    } else if (cmd_buf[0] >= '1' && cmd_buf[0] <= '9') {
        /* Go to line number */
        int line_num = 0;
        int i = 0;
        while (cmd_buf[i] >= '0' && cmd_buf[i] <= '9') {
            line_num = line_num * 10 + (cmd_buf[i] - '0');
            i++;
        }
        if (line_num > 0 && line_num <= line_count) {
            cursor_y = line_num - 1;
            cursor_x = 0;
            adjust_scroll();
            strcpy(status_msg, "Moved to line");
        }
    } else {
        sprintf(status_msg, "Unknown command: %s", cmd_buf);
    }
    
    current_mode = MODE_NORMAL;
    cmd_len = 0;
    cmd_buf[0] = '\0';
}

/* Handle command mode input */
static void command_mode_input(unsigned char sc) {
    char c = kbd_scancode_to_ascii(sc);
    
    switch (sc) {
        case 0x1C: /* Enter - execute command */
            execute_command();
            break;
        case 0x0E: /* Backspace */
            if (cmd_len > 0) {
                cmd_len--;
                cmd_buf[cmd_len] = '\0';
            } else {
                current_mode = MODE_NORMAL;
            }
            break;
        case 0x01: /* Esc - cancel command */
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

/* Main vi editor function */
void vi_edit(const char *filename) {
    /* Initialize editor state */
    line_count = 1;
    strcpy(lines[0], "");
    cursor_x = 0;
    cursor_y = 0;
    scroll_offset = 0;
    current_mode = MODE_NORMAL;
    cmd_len = 0;
    cmd_buf[0] = '\0';
    strcpy(status_msg, "Yaran vi - Tiny vi clone");
    
    /* Load file if specified */
    if (filename && filename[0]) {
        load_file(filename);
    }
    
    /* Main editor loop */
    int running = 1;
    while (running) {
        draw_screen();
        
        unsigned char sc = kbd_read_scancode();
        
        /* Check for Ctrl+Q to quit (scan code for Q is 0x10, check if Ctrl is held) */
        /* Simplified: use a special key combination or command */
        
        switch (current_mode) {
            case MODE_NORMAL:
                normal_mode_input(sc);
                break;
            case MODE_INSERT:
                insert_mode_input(sc);
                break;
            case MODE_COMMAND:
                command_mode_input(sc);
                break;
        }
        
        /* Simple quit detection - could be improved */
        /* For now, user must use :q command conceptually */
    }
}

/* Shell command handler */
void cmd_vi(const char *filename) {
    if (!filename || !filename[0]) {
        vga_print("Usage: vi <filename>\\n");
        return;
    }
    
    vga_print("Opening vi editor...\\n");
    vi_edit(filename);
    vga_print("\\nEditor closed.\\n");
}
