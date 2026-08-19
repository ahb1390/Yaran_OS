# Yaran Bash - Bash Shell for Yaran OS

## Overview

Yaran Bash is a bash-compatible shell implementation for Yaran OS, providing advanced command-line features beyond the basic Yaran Shell.

## Features

### Built-in Commands
- `cd [dir]` - Change directory
- `echo [-n] ...` - Print arguments with variable expansion
- `export [var=val]` - Set environment variable
- `unset var` - Remove variable
- `pwd` - Print working directory
- `env` - Show environment variables
- `set` - Show all variables
- `type name` - Show command type (builtin vs external)
- `exit [code]` - Exit shell
- `help` - Show help message
- `true` / `false` - Return success/failure

### Advanced Features

1. **Variable Expansion**
   - `$VAR` - Simple variable reference
   - `${VAR}` - Braced variable reference
   - Automatic expansion in echo and other commands

2. **Command History**
   - Up/Down arrow keys to navigate history
   - 20 commands stored in history buffer

3. **Line Editing**
   - Left/Right arrow keys for cursor movement
   - Backspace for deletion
   - Tab completion (placeholder)
   - ESC to clear line

4. **Pipes** (`|`)
   - Chain multiple commands together
   - Note: Full pipe support requires process management

5. **Redirects**
   - `>` - Output redirect
   - `>>` - Output append
   - `<` - Input redirect

6. **Command Chaining**
   - `;` - Sequential execution
   - `&&` - Execute if previous succeeded
   - `||` - Execute if previous failed

7. **Background Jobs** (`&`)
   - Placeholder for future process management

8. **Quoting**
   - Single quotes `'...'` - Literal strings
   - Double quotes `"..."` - Strings with variable expansion

## Usage

### Starting Bash

From Yaran Shell, simply type:
```
bash
```

This will launch the Bash shell with its enhanced features.

### Examples

```bash
# Set and use variables
NAME=Yaran
echo "Hello, $NAME!"

# Change directory
cd /root
pwd

# Command chaining
echo "first" && echo "second"
echo "first" || echo "second"

# Pipes (simulated)
ls | cat

# Redirects
echo "test" > file.txt
cat < file.txt

# Environment
export PATH=/bin:/usr/bin
env
```

## Architecture

### Files
- `bash.c` - Main implementation (~870 lines)
- `bash.h` - Header file with entry points

### Key Functions
- `bash_run()` - Main event loop
- `read_line()` - Line input with editing
- `handle_assignment()` - Variable assignments
- `handle_separators()` - Command chaining
- `handle_redirects()` - I/O redirection
- `handle_pipes()` - Pipe handling
- `execute_command()` - Command dispatch
- `exec_builtin()` - Built-in command execution
- `exec_external()` - External command execution

### Integration with Yaran OS

Bash integrates with Yaran OS by:
1. Using VGA driver for output
2. Using keyboard driver for input
3. Calling kernel functions for games and system commands
4. Simulating file operations through VFS

## Limitations

As this runs on a minimal OS without full process management:
- Pipes don't actually connect stdout/stdin between processes
- Background jobs are not truly asynchronous
- File redirects show messages but don't create files
- External commands are simulated or mapped to Yaran OS equivalents

## Future Enhancements

Potential improvements:
1. Real process management with fork/exec
2. Job control (fg, bg, jobs)
3. Better tab completion for commands/files
4. Script execution (#!/bin/bash)
5. More built-in commands (test, read, etc.)
6. Arithmetic expansion $((...))
7. Command substitution $(...)
8. Arrays and associative arrays
9. Functions and sourcing
10. Better error handling and signals

## Building

Bash is automatically built as part of Yaran OS:
```bash
make clean && make
```

The object file `apps/bash/bash.o` is linked into the kernel.

## License

GNU GPL v3 (same as Yaran OS)
