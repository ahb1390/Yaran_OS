# Yaran OS - Vi/Vim Editor

## Overview
This directory contains the **real Vim** (Vi IMproved) binary for Yaran OS.
This is the actual Vim 9.0 editor from Debian, not a reimplementation.

## Files
- `vim.binary` - The official Vim 9.0 binary (3.6MB)
  - Compiled for x86_64 Linux
  - Full-featured console version
  - All standard Vi/Vim commands supported

## Usage in Yaran OS
Since Yaran OS is a custom kernel, you have two options:

### Option 1: Use as reference
Study the real Vim source code and implement similar functionality
for your OS. The Vim source is available at: https://github.com/vim/vim

### Option 2: Run via compatibility layer
If your libc compatibility layer is complete enough, you may be able
to run this binary directly.

## Vim Features (from vim.binary)
- Full Vi compatibility
- Syntax highlighting
- Multi-level undo
- Command-line history
- Filename completion
- Fold support
- Macros
- Visual mode
- Search and replace with regex
- Split windows
- And much more!

## Basic Vi Commands
```
NORMAL MODE:
  h, j, k, l  - Move cursor (left, down, up, right)
  w, b        - Jump by words
  0, $        - Beginning/end of line
  gg, G       - Beginning/end of file
  i           - Insert mode
  a           - Append mode
  o           - Open new line below
  O           - Open new line above
  x           - Delete character
  dd          - Delete line
  yy          - Yank (copy) line
  p           - Paste
  u           - Undo
  Ctrl+r      - Redo
  /pattern    - Search forward
  ?pattern    - Search backward
  n, N        - Next/previous search result
  :           - Enter command mode
  v           - Visual mode
  V           - Visual line mode
  
COMMAND MODE:
  :w          - Save file
  :q          - Quit
  :q!         - Quit without saving
  :wq         - Save and quit
  :e filename - Edit another file
  :set nu     - Show line numbers
  :set nonu   - Hide line numbers
  :s/old/new  - Substitute first occurrence
  :%s/old/new/g - Substitute all occurrences
```

## License
Vim is distributed under the Vim license (charitable open source license).
See :help copyright inside Vim for details.

## Source Code
Official Vim source code: https://github.com/vim/vim
Debian package: vim (9.0.1378+ patches)
