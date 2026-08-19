/*
 * Yaran OS - Bash Shell Implementation
 * A simple but functional bash shell for Yaran OS
 * Supports: commands, variables, pipes, redirects, control structures
 */

#include "../../kernel/drivers/vga.h"
#include "../../kernel/drivers/keyboard.h"
#include "../../lib/lib.h"
#include "bash.h"

/* String functions (since we can't use standard library) */
static char* my_strstr(const char *haystack, const char *needle) {
    if (!*needle) return (char*)haystack;
    while (*haystack) {
        const char *h = haystack;
        const char *n = needle;
        while (*h && *n && *h == *n) { h++; n++; }
        if (!*n) return (char*)haystack;
        haystack++;
    }
    return 0;
}

static void* my_memmove(void *dest, const void *src, int n) {
    unsigned char *d = (unsigned char*)dest;
    const unsigned char *s = (const unsigned char*)src;
    if (d < s) {
        while (n--) *d++ = *s++;
    } else {
        d += n; s += n;
        while (n--) *--d = *--s;
    }
    return dest;
}

static void* my_memcpy(void *dest, const void *src, int n) {
    unsigned char *d = (unsigned char*)dest;
    const unsigned char *s = (const unsigned char*)src;
    while (n--) *d++ = *s++;
    return dest;
}

#define MAX_LINE 512
#define MAX_ARGS 64
#define MAX_VARS 32
#define HIST_SIZE 20

/* Special keys */
#define KEY_UP    0x48
#define KEY_DOWN  0x50
#define KEY_ENTER 0x1C
#define KEY_BACK  0x0E
#define KEY_TAB   0x0F
#define KEY_ESC   0x01
#define KEY_LEFT  0x4B
#define KEY_RIGHT 0x4D

/* Environment variables */
static struct {
    char name[32];
    char value[128];
} env_vars[MAX_VARS];
static int env_count = 0;

/* Command history */
static char history[HIST_SIZE][MAX_LINE];
static int hist_count = 0;
static int hist_pos = -1;

/* Current directory (simulated) */
static char current_dir[128] = "/";

/* Prompt configuration */
static char prompt_base[64] = "\\u@yaran-os:\\w$ ";

/* ---------- Utility Functions ---------- */

static void print_error(const char *msg) {
    vga_print("bash: ");
    vga_print(msg);
    vga_print("\n");
}

static void print_error_cmd(const char *cmd, const char *msg) {
    vga_print("bash: ");
    vga_print(cmd);
    vga_print(": ");
    vga_print(msg);
    vga_print("\n");
}

/* Set environment variable */
static void env_set(const char *name, const char *value) {
    if (!name || !*name) return;
    
    /* Check if exists */
    for (int i = 0; i < env_count; i++) {
        if (strcmp(env_vars[i].name, name) == 0) {
            strncpy(env_vars[i].value, value ? value : "", 127);
            return;
        }
    }
    
    /* Add new */
    if (env_count < MAX_VARS) {
        strncpy(env_vars[env_count].name, name, 31);
        strncpy(env_vars[env_count].value, value ? value : "", 127);
        env_count++;
    }
}

/* Get environment variable */
static const char* env_get(const char *name) {
    if (!name) return "";
    for (int i = 0; i < env_count; i++) {
        if (strcmp(env_vars[i].name, name) == 0) {
            return env_vars[i].value;
        }
    }
    return "";
}

/* Expand environment variables in string */
static void expand_vars(char *buf, const char *src, int max_len) {
    int j = 0;
    for (int i = 0; src[i] && j < max_len - 1; i++) {
        if (src[i] == '$' && src[i+1]) {
            i++;
            if (src[i] == '{') {
                /* ${VAR} form */
                i++;
                char var_name[32];
                int vn = 0;
                while (src[i] && src[i] != '}' && vn < 31) {
                    var_name[vn++] = src[i++];
                }
                var_name[vn] = '\0';
                const char *val = env_get(var_name);
                for (int k = 0; val[k] && j < max_len - 1; k++) {
                    buf[j++] = val[k];
                }
            } else {
                /* $VAR form */
                char var_name[32];
                int vn = 0;
                while (src[i] && (src[i] >= 'A' && src[i] <= 'Z') || 
                       (src[i] >= 'a' && src[i] <= 'z') ||
                       (src[i] >= '0' && src[i] <= '9') || src[i] == '_') {
                    if (vn < 31) var_name[vn++] = src[i];
                    i++;
                }
                i--; /* back up */
                var_name[vn] = '\0';
                if (vn > 0) {
                    const char *val = env_get(var_name);
                    for (int k = 0; val[k] && j < max_len - 1; k++) {
                        buf[j++] = val[k];
                    }
                } else {
                    buf[j++] = '$';
                }
            }
        } else {
            buf[j++] = src[i];
        }
    }
    buf[j] = '\0';
}

/* Add to history */
static void hist_add(const char *cmd) {
    if (!cmd || !*cmd) return;
    if (hist_count > 0 && strcmp(history[0], cmd) == 0) return;
    
    for (int i = HIST_SIZE - 1; i > 0; i--)
        strncpy(history[i], history[i - 1], MAX_LINE - 1);
    strncpy(history[0], cmd, MAX_LINE - 1);
    if (hist_count < HIST_SIZE) hist_count++;
}

static const char* hist_up(void) {
    if (hist_count == 0) return 0;
    if (hist_pos == -1) hist_pos = 0;
    else if (hist_pos < hist_count - 1) hist_pos++;
    return history[hist_pos];
}

static const char* hist_down(void) {
    if (hist_pos <= 0) {
        hist_pos = -1;
        return 0;
    }
    hist_pos--;
    return history[hist_pos];
}

/* Parse command line into arguments */
static int parse_args(char *line, char **argv, int max_args) {
    int argc = 0;
    char *p = line;
    
    while (*p && argc < max_args - 1) {
        /* Skip whitespace */
        while (*p && (*p == ' ' || *p == '\t')) p++;
        if (!*p) break;
        
        argv[argc++] = p;
        
        /* Find end of word */
        int in_quote = 0;
        while (*p) {
            if (*p == '"' || *p == '\'') {
                in_quote = !in_quote;
                p++;
            } else if (!in_quote && (*p == ' ' || *p == '\t')) {
                *p++ = '\0';
                break;
            } else {
                p++;
            }
        }
    }
    argv[argc] = 0;
    return argc;
}

/* Find character in string (for pipe/redirect detection) */
static char* find_char_outside_quotes(char *s, char c) {
    int in_quote = 0;
    while (*s) {
        if (*s == '"' || *s == '\'') {
            in_quote = !in_quote;
        } else if (!in_quote && *s == c) {
            return s;
        }
        s++;
    }
    return 0;
}

/* ---------- Built-in Commands ---------- */

static int builtin_cd(char **argv) {
    if (!argv[1] || strcmp(argv[1], "") == 0 || strcmp(argv[1], "~") == 0) {
        const char *home = env_get("HOME");
        if (home && *home) {
            strncpy(current_dir, home, 127);
        } else {
            strncpy(current_dir, "/", 127);
        }
    } else if (strcmp(argv[1], "-") == 0) {
        const char *oldpwd = env_get("OLDPWD");
        if (oldpwd && *oldpwd) {
            char temp[128];
            strncpy(temp, current_dir, 127);
            strncpy(current_dir, oldpwd, 127);
            env_set("OLDPWD", temp);
        }
    } else if (strcmp(argv[1], ".") == 0) {
        /* Stay in current directory */
    } else if (strcmp(argv[1], "..") == 0) {
        /* Go to parent - simplified */
        char *last_slash = 0;
        for (int i = 0; current_dir[i]; i++) {
            if (current_dir[i] == '/') last_slash = &current_dir[i];
        }
        if (last_slash && last_slash != current_dir) {
            *last_slash = '\0';
        }
        if (current_dir[0] == '\0') current_dir[0] = '/';
    } else {
        strncpy(current_dir, argv[1], 127);
    }
    env_set("PWD", current_dir);
    return 0;
}

static int builtin_export(char **argv) {
    if (!argv[1]) {
        /* Print all exported variables */
        for (int i = 0; i < env_count; i++) {
            vga_print("export ");
            vga_print(env_vars[i].name);
            vga_print("=\"");
            vga_print(env_vars[i].value);
            vga_print("\"\n");
        }
        return 0;
    }
    
    char *eq = 0;
    for (int i = 0; argv[1][i]; i++) {
        if (argv[1][i] == '=') {
            eq = &argv[1][i];
            break;
        }
    }
    
    if (eq) {
        *eq = '\0';
        env_set(argv[1], eq + 1);
    }
    return 0;
}

static int builtin_unset(char **argv) {
    if (!argv[1]) return 0;
    
    for (int i = 0; i < env_count; i++) {
        if (strcmp(env_vars[i].name, argv[1]) == 0) {
            /* Remove by shifting */
            for (int j = i; j < env_count - 1; j++) {
                env_vars[j] = env_vars[j + 1];
            }
            env_count--;
            break;
        }
    }
    return 0;
}

static int builtin_echo(char **argv) {
    int newline = 1;
    int i = 1;
    
    /* Check for -n flag */
    if (argv[1] && strcmp(argv[1], "-n") == 0) {
        newline = 0;
        i = 2;
    }
    
    char expanded[MAX_LINE];
    for (; argv[i]; i++) {
        expand_vars(expanded, argv[i], MAX_LINE);
        vga_print(expanded);
        if (argv[i + 1]) vga_print(" ");
    }
    
    if (newline) vga_print("\n");
    return 0;
}

static int builtin_pwd(char **argv) {
    vga_print(current_dir);
    vga_print("\n");
    return 0;
}

static int builtin_env(char **argv) {
    for (int i = 0; i < env_count; i++) {
        vga_print(env_vars[i].name);
        vga_print("=");
        vga_print(env_vars[i].value);
        vga_print("\n");
    }
    return 0;
}

static int builtin_exit(char **argv) {
    int code = 0;
    if (argv[1]) {
        /* Simple atoi */
        code = 0;
        for (int i = 0; argv[1][i] >= '0' && argv[1][i] <= '9'; i++) {
            code = code * 10 + (argv[1][i] - '0');
        }
    }
    vga_print("exit\n");
    /* In real OS this would exit, here we just return */
    return code;
}

static int builtin_type(char **argv) {
    if (!argv[1]) {
        print_error("usage: type name [name...]");
        return 1;
    }
    
    for (int i = 1; argv[i]; i++) {
        /* Check if builtin */
        const char *builtins[] = {"cd", "export", "unset", "echo", "pwd", 
                                  "env", "exit", "type", "set", "help", 0};
        int is_builtin = 0;
        for (int j = 0; builtins[j]; j++) {
            if (strcmp(argv[i], builtins[j]) == 0) {
                is_builtin = 1;
                break;
            }
        }
        
        if (is_builtin) {
            vga_print(argv[i]);
            vga_print(" is a shell builtin\n");
        } else {
            /* Check if command exists in PATH - simplified */
            vga_print(argv[i]);
            vga_print(" is an external command\n");
        }
    }
    return 0;
}

static int builtin_set(char **argv) {
    if (!argv[1]) {
        /* Print all variables and functions - simplified */
        for (int i = 0; i < env_count; i++) {
            vga_print(env_vars[i].name);
            vga_print("=");
            vga_print(env_vars[i].value);
            vga_print("\n");
        }
        return 0;
    }
    /* For now, just handle simple options */
    return 0;
}

static int builtin_help(char **argv) {
    vga_print("Yaran Bash - Command Help\n");
    vga_print("========================\n\n");
    vga_print("Built-in commands:\n");
    vga_print("  cd [dir]      - Change directory\n");
    vga_print("  echo [-n] ... - Print arguments\n");
    vga_print("  export [var=val] - Set environment variable\n");
    vga_print("  unset var     - Remove variable\n");
    vga_print("  pwd           - Print working directory\n");
    vga_print("  env           - Show environment\n");
    vga_print("  set           - Show all variables\n");
    vga_print("  type name     - Show command type\n");
    vga_print("  exit [code]   - Exit shell\n");
    vga_print("  help          - Show this help\n\n");
    vga_print("Features:\n");
    vga_print("  - Command history (Up/Down arrows)\n");
    vga_print("  - Variable expansion ($VAR, ${VAR})\n");
    vga_print("  - Pipes (|)\n");
    vga_print("  - Redirects (>, >>, <)\n");
    vga_print("  - Background jobs (&)\n");
    vga_print("  - Command chaining (;, &&, ||)\n");
    return 0;
}

/* Check if command is builtin */
static int is_builtin(const char *cmd) {
    const char *builtins[] = {
        "cd", "export", "unset", "echo", "pwd", 
        "env", "exit", "type", "set", "help",
        "true", "false", "shift", "read",
        0
    };
    for (int i = 0; builtins[i]; i++) {
        if (strcmp(cmd, builtins[i]) == 0) return 1;
    }
    return 0;
}

/* Execute builtin command */
static int exec_builtin(char **argv) {
    if (strcmp(argv[0], "cd") == 0) return builtin_cd(argv);
    if (strcmp(argv[0], "export") == 0) return builtin_export(argv);
    if (strcmp(argv[0], "unset") == 0) return builtin_unset(argv);
    if (strcmp(argv[0], "echo") == 0) return builtin_echo(argv);
    if (strcmp(argv[0], "pwd") == 0) return builtin_pwd(argv);
    if (strcmp(argv[0], "env") == 0) return builtin_env(argv);
    if (strcmp(argv[0], "exit") == 0) return builtin_exit(argv);
    if (strcmp(argv[0], "type") == 0) return builtin_type(argv);
    if (strcmp(argv[0], "set") == 0) return builtin_set(argv);
    if (strcmp(argv[0], "help") == 0) return builtin_help(argv);
    if (strcmp(argv[0], "true") == 0) return 0;
    if (strcmp(argv[0], "false") == 0) return 1;
    return -1; /* Not a builtin */
}

/* Execute external command (placeholder - would call kernel) */
static int exec_external(char **argv) {
    /* In a real implementation, this would:
     * 1. Search PATH for the executable
     * 2. Create a new process via fork/exec
     * 3. Wait for completion
     * For now, we simulate with known Yaran OS commands
     */
    
    /* Map to Yaran OS kernel commands */
    if (strcmp(argv[0], "ls") == 0 || strcmp(argv[0], "list") == 0) {
        /* Would call vfs_list */
        vga_print("[ls] Listing directory contents...\n");
        return 0;
    }
    if (strcmp(argv[0], "cat") == 0 || strcmp(argv[0], "khondan") == 0) {
        if (argv[1]) {
            vga_print("[cat] Reading file: ");
            vga_print(argv[1]);
            vga_print("\n");
        }
        return 0;
    }
    if (strcmp(argv[0], "rm") == 0 || strcmp(argv[0], "pakf") == 0) {
        if (argv[1]) {
            vga_print("[rm] Removing: ");
            vga_print(argv[1]);
            vga_print("\n");
        }
        return 0;
    }
    if (strcmp(argv[0], "touch") == 0 || strcmp(argv[0], "sakhtan") == 0) {
        if (argv[1]) {
            vga_print("[touch] Creating: ");
            vga_print(argv[1]);
            vga_print("\n");
        }
        return 0;
    }
    if (strcmp(argv[0], "clear") == 0 || strcmp(argv[0], "pak") == 0) {
        vga_clear();
        return 0;
    }
    if (strcmp(argv[0], "snake") == 0 || strcmp(argv[0], "2048") == 0 ||
        strcmp(argv[0], "tetris") == 0 || strcmp(argv[0], "pacman") == 0 ||
        strcmp(argv[0], "invaders") == 0 || strcmp(argv[0], "minesweeper") == 0) {
        extern void snake_game(void);
        extern void game_2048(void);
        extern void tetris_game(void);
        extern void pacman_game(void);
        extern void invaders_game(void);
        extern void minesweeper_game(void);
        
        if (strcmp(argv[0], "snake") == 0) snake_game();
        else if (strcmp(argv[0], "2048") == 0) game_2048();
        else if (strcmp(argv[0], "tetris") == 0) tetris_game();
        else if (strcmp(argv[0], "pacman") == 0) pacman_game();
        else if (strcmp(argv[0], "invaders") == 0) invaders_game();
        else if (strcmp(argv[0], "minesweeper") == 0) minesweeper_game();
        return 0;
    }
    
    vga_print("bash: ");
    vga_print(argv[0]);
    vga_print(": command not found\n");
    return 127;
}

/* Execute a single command (no pipes) */
static int execute_command(char **argv) {
    if (!argv[0]) return 0;
    
    if (is_builtin(argv[0])) {
        return exec_builtin(argv);
    }
    
    return exec_external(argv);
}

/* Handle pipes - simplified implementation */
static int handle_pipes(char *line) {
    char *pipe_char = find_char_outside_quotes(line, '|');
    if (!pipe_char) {
        /* No pipe, execute directly */
        char *argv[MAX_ARGS];
        int argc = parse_args(line, argv, MAX_ARGS);
        return execute_command(argv);
    }
    
    /* Split by pipe */
    *pipe_char = '\0';
    char *left = line;
    char *right = pipe_char + 1;
    
    /* For now, just execute left side (full pipe support needs processes) */
    char *argv[MAX_ARGS];
    int argc = parse_args(left, argv, MAX_ARGS);
    int result = execute_command(argv);
    
    /* Then right side */
    argc = parse_args(right, argv, MAX_ARGS);
    result = execute_command(argv);
    
    return result;
}

/* Handle redirects - simplified */
static int handle_redirects(char *line) {
    /* Check for output redirect */
    char *out_redir = find_char_outside_quotes(line, '>');
    if (out_redir) {
        *out_redir = '\0';
        char *filename = out_redir + 1;
        if (*filename == '>') filename++; /* Append mode */
        
        /* Skip leading whitespace in filename */
        while (*filename == ' ' || *filename == '\t') filename++;
        
        /* In real implementation, would redirect stdout */
        vga_print("[redirect output to: ");
        vga_print(filename);
        vga_print("]\n");
    }
    
    /* Check for input redirect */
    char *in_redir = find_char_outside_quotes(line, '<');
    if (in_redir) {
        *in_redir = '\0';
        char *filename = in_redir + 1;
        
        /* Skip leading whitespace */
        while (*filename == ' ' || *filename == '\t') filename++;
        
        vga_print("[redirect input from: ");
        vga_print(filename);
        vga_print("]\n");
    }
    
    return handle_pipes(line);
}

/* Handle command separators (;, &&, ||) */
static int handle_separators(char *line) {
    int in_quote = 0;
    int last_result = 0;
    char *start = line;
    
    while (*start) {
        char *sep = 0;
        char sep_type = ';';
        
        /* Find next separator */
        for (char *p = start; *p; p++) {
            if (*p == '"' || *p == '\'') in_quote = !in_quote;
            if (!in_quote) {
                if (*p == ';' && !sep) { sep = p; sep_type = ';'; }
                else if (*p == '&' && *(p+1) == '&' && !sep) { sep = p; sep_type = 'A'; } /* AND */
                else if (*p == '|' && *(p+1) == '|' && !sep) { sep = p; sep_type = 'O'; } /* OR */
            }
        }
        
        if (sep) {
            *sep = '\0';
            
            /* Execute current command */
            if (sep_type == 'A' && last_result != 0) {
                /* Skip for && if previous failed */
                start = sep + (sep_type == 'A' || sep_type == 'O' ? 2 : 1);
                continue;
            }
            if (sep_type == 'O' && last_result == 0) {
                /* Skip for || if previous succeeded */
                start = sep + (sep_type == 'A' || sep_type == 'O' ? 2 : 1);
                continue;
            }
            
            last_result = handle_redirects(start);
            start = sep + (sep_type == 'A' || sep_type == 'O' ? 2 : 1);
        } else {
            /* Last command */
            last_result = handle_redirects(start);
            break;
        }
    }
    
    return last_result;
}

/* Handle variable assignment */
static int handle_assignment(char *line) {
    /* Check for VAR=value pattern at start */
    char *eq = 0;
    for (int i = 0; line[i]; i++) {
        if (line[i] == '=') {
            eq = &line[i];
            break;
        }
        if (line[i] < 'A' || (line[i] > 'Z' && line[i] < 'a') || 
            (line[i] > 'z' && line[i] != '_')) break;
    }
    
    if (eq && eq > line) {
        *eq = '\0';
        char *value = eq + 1;
        
        /* Remove quotes if present */
        int len = strlen(value);
        if (len >= 2 && ((value[0] == '"' && value[len-1] == '"') ||
                         (value[0] == '\'' && value[len-1] == '\''))) {
            value[len-1] = '\0';
            value++;
        }
        
        env_set(line, value);
        
        /* Check if there's more command after */
        const char *rest = skip_spaces(skip_spaces(value));
        if (*rest) {
            return handle_separators((char*)rest);
        }
        return 0;
    }
    
    return handle_separators(line);
}

/* Print prompt with expansions */
static void print_prompt(void) {
    char expanded[128];
    char temp[128];
    
    /* Build prompt */
    const char *user = env_get("USER");
    if (!user || !*user) user = "user";
    
    strcpy(temp, prompt_base);
    
    /* Simple expansion */
    char *u_pos = my_strstr(temp, "\\u");
    if (u_pos) {
        my_memmove(u_pos + strlen(user), u_pos + 2, strlen(u_pos + 2) + 1);
        my_memcpy(u_pos, user, strlen(user));
    }
    
    char *w_pos = my_strstr(temp, "\\w");
    if (w_pos) {
        my_memmove(w_pos + strlen(current_dir), w_pos + 2, strlen(w_pos + 2) + 1);
        my_memcpy(w_pos, current_dir, strlen(current_dir));
    }
    
    expand_vars(expanded, temp, 128);
    vga_print(expanded);
}

/* Clear line and redraw prompt */
static void redraw_prompt(const char *input, int len) {
    vga_putchar('\r');
    for (int i = 0; i < 79; i++) vga_putchar(' ');
    vga_putchar('\r');
    print_prompt();
    for (int i = 0; i < len; i++) vga_putchar(input[i]);
}

/* Read a line of input */
static int read_line(char *buf, int max_len) {
    int len = 0;
    int cursor_pos = 0;
    
    print_prompt();
    
    while (1) {
        unsigned char sc = kbd_read_scancode();
        
        if (sc == KEY_ENTER) {
            vga_putchar('\n');
            buf[len] = '\0';
            return len;
        }
        else if (sc == KEY_BACK) {
            if (len > 0 && cursor_pos > 0) {
                /* Shift everything left */
                for (int i = cursor_pos; i < len; i++) {
                    buf[i - 1] = buf[i];
                }
                len--;
                cursor_pos--;
                buf[len] = '\0';
                
                /* Redraw */
                redraw_prompt(buf, len);
                vga_putchar('\r');
                const char *user = env_get("USER");
                if (!user || !*user) user = "user";
                int prompt_len = 10 + strlen(user) + strlen(current_dir);
                for (int i = 0; i < prompt_len + cursor_pos; i++) vga_putchar(' ');
                vga_putchar('\r');
                for (int i = 0; i < prompt_len + cursor_pos; i++) {
                    if (i < prompt_len) {
                        /* Reprint prompt */
                    } else {
                        vga_putchar(buf[i - prompt_len]);
                    }
                }
            }
        }
        else if (sc == KEY_UP) {
            const char *hist = hist_up();
            if (hist) {
                /* Clear current line */
                vga_putchar('\r');
                const char *user = env_get("USER");
                if (!user || !*user) user = "user";
                int prompt_len = 10 + strlen(user) + strlen(current_dir);
                for (int i = 0; i < prompt_len; i++) vga_putchar(' ');
                vga_putchar('\r');
                
                strncpy(buf, hist, max_len - 1);
                len = strlen(buf);
                cursor_pos = len;
                
                print_prompt();
                vga_print(buf);
            }
        }
        else if (sc == KEY_DOWN) {
            const char *hist = hist_down();
            vga_putchar('\r');
            const char *user = env_get("USER");
            if (!user || !*user) user = "user";
            int prompt_len = 10 + strlen(user) + strlen(current_dir);
            for (int i = 0; i < prompt_len; i++) vga_putchar(' ');
            vga_putchar('\r');
            
            if (hist) {
                strncpy(buf, hist, max_len - 1);
                len = strlen(buf);
                cursor_pos = len;
            } else {
                buf[0] = '\0';
                len = 0;
                cursor_pos = 0;
            }
            
            print_prompt();
            vga_print(buf);
        }
        else if (sc == KEY_LEFT) {
            if (cursor_pos > 0) {
                cursor_pos--;
                vga_putchar('\b');
            }
        }
        else if (sc == KEY_RIGHT) {
            if (cursor_pos < len) {
                vga_putchar(buf[cursor_pos]);
                cursor_pos++;
            }
        }
        else if (sc == KEY_TAB) {
            /* Tab completion - simplified */
            /* Could be enhanced to complete commands/filenames */
        }
        else if (sc == KEY_ESC) {
            /* Clear line */
            buf[0] = '\0';
            len = 0;
            cursor_pos = 0;
            redraw_prompt(buf, len);
        }
        else {
            char c = kbd_scancode_to_ascii(sc);
            if (c && len < max_len - 1) {
                if (cursor_pos == len) {
                    buf[len++] = c;
                    cursor_pos++;
                    vga_putchar(c);
                } else {
                    /* Insert at cursor position */
                    for (int i = len; i > cursor_pos; i--) {
                        buf[i] = buf[i - 1];
                    }
                    buf[cursor_pos++] = c;
                    len++;
                    redraw_prompt(buf, len);
                }
                buf[len] = '\0';
            }
        }
    }
}

/* Main bash loop */
void bash_run(void) {
    char line[MAX_LINE];
    int last_status = 0;
    
    /* Initialize environment */
    env_set("PATH", "/bin:/usr/bin:/usr/local/bin");
    env_set("HOME", "/root");
    env_set("USER", "root");
    env_set("SHELL", "/bin/bash");
    env_set("PWD", current_dir);
    env_set("?", "0");
    
    vga_print("\nYaran Bash 1.0 - Type 'help' for commands\n\n");
    
    for (;;) {
        int len = read_line(line, MAX_LINE);
        
        if (len > 0) {
            hist_add(line);
            hist_pos = -1;
            
            /* Process command */
            last_status = handle_assignment(line);
            
            /* Update $? */
            char status_str[16];
            itoa(last_status, status_str);
            env_set("?", status_str);
        }
    }
}

/* Entry point */
void bash_main(void) {
    bash_run();
}
